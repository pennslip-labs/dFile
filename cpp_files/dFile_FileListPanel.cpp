/**
 * @author Shamar Pennant
 * @date 08/02/26
 *
 * displays the contents of a directory and handles navigation:
 * opening folders, going up to the parent, opening files with
 * their default application, and sorting by column.
 */

#include "dFile_FileListPanel.hpp"
#include "dFile_DefSize.hpp"
#include "dFile_wxDataFormat.hpp"
#include <algorithm>
#include "dFile_Frame.hpp"
#include "wx/filename.h"
#include "wx/log.h"
#include "wx/utils.h"

using namespace std;

dFile_FileListPanel::dFile_FileListPanel(wxWindow* parent, wxWindowID id, dFile_Frame *frame) 
    : wxPanel(parent, id), df_frame(frame) 
{
    listCtrl = new wxListCtrl(
        this, 
        id,
        def_position,
        def_size,
        wxLC_REPORT | wxLC_SINGLE_SEL
    );

    listCtrl->InsertColumn(0, "Name", wxLIST_FORMAT_LEFT, wxLIST_AUTOSIZE);
    listCtrl->InsertColumn(1, "TYPE", wxLIST_FORMAT_LEFT, wxLIST_AUTOSIZE);
    listCtrl->InsertColumn(2, "SIZE", wxLIST_FORMAT_RIGHT, wxLIST_AUTOSIZE);
    listCtrl->InsertColumn(3, "DATE", wxLIST_FORMAT_LEFT, wxLIST_AUTOSIZE);

    // binding events 
    listCtrl->Bind(wxEVT_LIST_ITEM_ACTIVATED, &dFile_FileListPanel::OnItemActivated, this);
    listCtrl->Bind(wxEVT_LIST_ITEM_SELECTED, &dFile_FileListPanel::OnItemSelected, this);
    listCtrl->Bind(wxEVT_LIST_COL_CLICK, &dFile_FileListPanel::OnColumnClicked, this);
    listCtrl->Bind(wxEVT_KEY_DOWN, &dFile_FileListPanel::OnKeyDown, this);

    wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(listCtrl, 1, wxEXPAND | wxALL, 0);
    SetSizer(sizer);
}   

void dFile_FileListPanel::PopulateListCtrl() {
    long row = 0;

    // ".." row to go up a level, unless we are already at the root
    if (HasParentDirectory()) {
        listCtrl->InsertItem(row, "..");
        listCtrl->SetItem(row, 1, "parent");
        listCtrl->SetItemData(row, PARENT_ROW);
        row++;
    }

    if (files.empty()) {
        // greyed out row so an empty folder doesn't look broken
        listCtrl->InsertItem(row, "(this folder is empty)");
        listCtrl->SetItemData(row, EMPTY_ROW);
        listCtrl->SetItemTextColour(row, wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT));
        return;
    }

    for (size_t i = 0; i < files.size(); i++) {
        const fMetaData &fmd = files[i];
        wxString name = wxString::FromUTF8(fmd.name);

        listCtrl->InsertItem(row, fmd.isDirectory ? name + " >" : name);
        listCtrl->SetItem(row, 1, wxString::FromUTF8(fmd.type));
        listCtrl->SetItem(row, 2, fmd.isDirectory ? wxString() : format_size_to_wxStr(fmd.size));
        listCtrl->SetItem(row, 3, format_date_to_wxStr(fmd.modified));
        listCtrl->SetItemData(row, i);
        row++;
    }
}

void dFile_FileListPanel::ClearList() {
    listCtrl->DeleteAllItems();
}

wxString dFile_FileListPanel::GetFullPath(const fMetaData &file) const {
    wxFileName fn = wxFileName::DirName(currentPath);
    if (file.isDirectory) {
        fn.AppendDir(wxString::FromUTF8(file.name));
        return fn.GetPath();
    }
    fn.SetFullName(wxString::FromUTF8(file.name));
    return fn.GetFullPath();
}

bool dFile_FileListPanel::HasParentDirectory() const {
    if (currentPath.empty()) return false;
    return wxFileName::DirName(currentPath).GetDirCount() > 0;
}

void dFile_FileListPanel::OnItemActivated(wxListEvent &evt) {
    long row = evt.GetIndex();
    if (row == -1) return;

    wxUIntPtr data = listCtrl->GetItemData(row);
    if (data == PARENT_ROW) {
        NavigateUp();
        return;
    }
    if (data == EMPTY_ROW || data >= files.size()) return;

    const fMetaData &file = files[data];
    if (file.isDirectory) {
        NavigateTo(GetFullPath(file));
    } else {
        OpenFile(file);
    }
}

void dFile_FileListPanel::OnItemSelected(wxListEvent &evt) {
    // will update the details panel once it exists (roadmap phase 4)
    evt.Skip();
}

void dFile_FileListPanel::OnKeyDown(wxKeyEvent &evt) {
    // Backspace or Alt+Up goes to the parent folder
    int key = evt.GetKeyCode();
    if (key == WXK_BACK || (key == WXK_UP && evt.AltDown())) {
        NavigateUp();
        return;
    }
    evt.Skip(); // let the list handle arrows, enter, etc.
}

void dFile_FileListPanel::OnColumnClicked(wxListEvent &evt) {
    int column = evt.GetColumn();
    if (column < 0) return; // clicked outside of any column header

    // clicking the same column flips the direction, a new column starts ascending
    bool ascending = (column == currentSortColumn) ? !sortAscending : true;
    SortByColumn(column, ascending);
}

// turns any folder path into one consistent form: absolute, ~ expanded,
// no trailing separator (except for the root itself)
static wxString CanonicalDirPath(const wxString &path) {
    wxFileName dn = wxFileName::DirName(expand_file_paths(path));
    if (dn.GetDirCount() == 0) {
        return dn.GetPath(wxPATH_GET_VOLUME | wxPATH_GET_SEPARATOR);
    }
    return dn.GetPath(wxPATH_GET_VOLUME);
}

bool dFile_FileListPanel::LoadDirectory(const wxString &path) {
    wxString expanded = CanonicalDirPath(path);

    dFile_DirectoryScanner dir_scanner(expanded);
    if (!dir_scanner.scan_dir()) {
        // leave the current folder and list untouched
        return false;
    }

    currentPath = expanded;
    files = dir_scanner.get_file_vect();
    SortFiles(); // keep the user's chosen sort when changing directories
    return true;
}

bool dFile_FileListPanel::NavigateTo(const wxString &path) {
    if (!LoadDirectory(path)) {
        wxLogError("Could not open folder \"%s\".\nIt may not exist, or you may not have permission to read it.", path);
        return false;
    }

    RefreshList(false);
    if (listCtrl->GetItemCount() > 0) {
        listCtrl->SetItemState(0, wxLIST_STATE_FOCUSED, wxLIST_STATE_FOCUSED);
    }

    if (df_frame) {
        df_frame->on_directory_changed(currentPath);
    }
    return true;
}

bool dFile_FileListPanel::NavigateUp() {
    if (!HasParentDirectory()) return false;

    wxFileName fn = wxFileName::DirName(currentPath);
    wxString leaving = fn.GetDirs().Last();
    fn.RemoveLastDir();

    if (!NavigateTo(fn.GetPath(wxPATH_GET_VOLUME | wxPATH_GET_SEPARATOR))) return false; // canonicalised in LoadDirectory

    // select the folder we just came out of so the user keeps their place
    for (long row = 0; row < listCtrl->GetItemCount(); row++) {
        wxUIntPtr data = listCtrl->GetItemData(row);
        if (data < files.size() && files[data].isDirectory &&
            wxString::FromUTF8(files[data].name) == leaving) {
            listCtrl->SetItemState(row, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED,
                                   wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
            listCtrl->EnsureVisible(row);
            break;
        }
    }
    return true;
}

bool dFile_FileListPanel::OpenFile(const fMetaData &file) {
    wxString path = GetFullPath(file);
    if (!wxLaunchDefaultApplication(path)) {
        wxLogError("Could not open \"%s\".\nNo application is set up to open this kind of file.", path);
        return false;
    }
    return true;
}

void dFile_FileListPanel::RefreshList(bool load_dir) {
    ClearList();
    if (load_dir) LoadDirectory(currentPath);
    PopulateListCtrl();

#if wxCHECK_VERSION(3, 1, 6)
    // show an arrow on the sorted column header. done before sizing so the
    // header width includes the arrow
    listCtrl->ShowSortIndicator(currentSortColumn, sortAscending);
#endif

    AutoSizeColumns();
}

void dFile_FileListPanel::AutoSizeColumns() {
    // each column is as wide as its header by default, and grows to fit the
    // widest entry in that column when an entry is wider than the header
    for (int i = 0; i < listCtrl->GetColumnCount(); i++) {
        listCtrl->SetColumnWidth(i, wxLIST_AUTOSIZE_USEHEADER);
        int header_width = listCtrl->GetColumnWidth(i);

        int content_width = 0;
        if (listCtrl->GetItemCount() > 0) {
            listCtrl->SetColumnWidth(i, wxLIST_AUTOSIZE);
            content_width = listCtrl->GetColumnWidth(i);
        }

        listCtrl->SetColumnWidth(i, std::max(header_width, content_width));
    }
}

void dFile_FileListPanel::SortFiles() {
    const int column = currentSortColumn;
    const bool ascending = sortAscending;

    // compares the chosen column only. returns <0, 0, or >0 like strcmp
    auto compareKey = [column](const fMetaData &a, const fMetaData &b) -> int {
        switch (column) {
            case 1: return wxString::FromUTF8(a.type).CmpNoCase(wxString::FromUTF8(b.type));
            case 2: return (a.size < b.size) ? -1 : (a.size > b.size) ? 1 : 0;
            case 3: return (a.modified < b.modified) ? -1 : (a.modified > b.modified) ? 1 : 0;
            default: return 0; // column 0 (name) is handled by the tie breaker below
        }
    };

    // strict weak ordering: directories always come first (in either direction),
    // then the chosen column, then the name as a tie breaker so equal keys keep a
    // predictable order.
    std::sort(files.begin(), files.end(),
        [&compareKey, ascending](const fMetaData &a, const fMetaData &b) {
            if (a.isDirectory != b.isDirectory) return a.isDirectory;

            int result = compareKey(a, b);
            if (result == 0) {
                result = wxString::FromUTF8(a.name).CmpNoCase(wxString::FromUTF8(b.name));
            }
            return ascending ? result < 0 : result > 0;
        });
}

void dFile_FileListPanel::SortByColumn(int columnIndex, bool ascending) {
    if (columnIndex < 0 || columnIndex > 3) return;

    currentSortColumn = columnIndex;
    sortAscending = ascending;
    SortFiles();
    RefreshList(false);
}

int dFile_FileListPanel::GetSelectedIndex() const {
    long selected = listCtrl->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    if (selected == -1) {
        return -1;
    }

    wxUIntPtr data = listCtrl->GetItemData(selected);
    if (data == PARENT_ROW || data == EMPTY_ROW) {
        return -1; // the ".." row and the empty folder row are not files
    }
    return static_cast<int>(data);
}

fMetaData dFile_FileListPanel::GetSelectedFile() const {
    int index = GetSelectedIndex();
    if (index >= 0 && static_cast<size_t>(index) < files.size()) {
        return files[index];
    }
    return fMetaData{"", "", 0, 0, false, false};
}

void dFile_FileListPanel::set_df_frame(dFile_Frame &dff) {
    df_frame = &dff;
}