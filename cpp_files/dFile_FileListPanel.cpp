// TODO: implement header file and class def. get to a point where file list is visible and interactable

#include "dFile_FileListPanel.hpp"
#include "dFile_DefSize.hpp"
#include "dFile_wxDataFormat.hpp"
#include <stdio.h>
#include <algorithm>
#include "dFile_Frame.hpp"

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

    wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(listCtrl, 1, wxEXPAND | wxALL, 0);
    SetSizer(sizer);
}   

void dFile_FileListPanel::PopulateListCtrl() {
    int i = 0;
    for (const fMetaData &fmd : files) {
        int row = listCtrl->InsertItem(i, fmd.isDirectory ? wxString::FromUTF8(fmd.name + " >") : wxString::FromUTF8(fmd.name));
        
        listCtrl->SetItem(row, 1, wxString::FromUTF8(fmd.type));
        listCtrl->SetItem(row, 2, format_size_to_wxStr(fmd.size));
        listCtrl->SetItem(row, 3, format_date_to_wxStr(fmd.modified));

        listCtrl->SetItemData(row, i);
        i++;
    }
}

void dFile_FileListPanel::ClearList() {
    listCtrl->DeleteAllItems();
}

void dFile_FileListPanel::OnItemActivated(wxListEvent &evt) {
    long listItemIndex = evt.GetIndex();
    
    if (listItemIndex == -1) {
        //TODO: REMOVE
        cout << "DEBUG: No item selected!" << endl;
        return;
    }
    
    long mfdIndex = listCtrl->GetItemData(listItemIndex);
    
    if (mfdIndex >= 0 && mfdIndex < (long)files.size()) {
        const fMetaData &file = files[mfdIndex];
        
        if (file.isDirectory) {
            // Handle special case for "current directory has nothing..."
            if (file.name == "current directory has nothing...") {
                //TODO: REMOVE
                cout << "DEBUG: Empty directory placeholder clicked" << endl;
                return;
            }
            
            // Build the new path
            wxString new_path = currentPath;
            
            // Ensure path ends with separator
            if (!new_path.EndsWith(wxFileName::GetPathSeparator())) {
                new_path += wxFileName::GetPathSeparator();
            }
            
            // Append directory name
            new_path += wxString::FromUTF8(file.name);
            
            // Ensure directory path ends with separator for display
            if (!new_path.EndsWith(wxFileName::GetPathSeparator())) {
                new_path += wxFileName::GetPathSeparator();
            }
            
            //TODO: REMOVE
            cout << "DEBUG: Navigating to directory: " << new_path.ToStdString() << endl;
            
            // Navigate to the new directory
            LoadDirectory(new_path);
            RefreshList(false);
            
            // Update frame title
            if (df_frame) {
                df_frame->set_current_directory(new_path);
                df_frame->update_title();
            }
        } else {
            // Handle file click (you might want to open the file)
            // TODO: REMOVE
            cout << "DEBUG: File clicked: " << file.name << endl;
            // TODO: Add file opening logic here
        }
    }
}

void dFile_FileListPanel::OnItemSelected(wxListEvent &evt) {
    // TODO: Implement if needed
}

void dFile_FileListPanel::OnColumnClicked(wxListEvent &evt) {
    int column = evt.GetColumn();
    if (column < 0) return; // clicked outside of any column header

    // clicking the same column flips the direction, a new column starts ascending
    bool ascending = (column == currentSortColumn) ? !sortAscending : true;
    SortByColumn(column, ascending);
}

void dFile_FileListPanel::LoadDirectory(const wxString &path) {
    currentPath = path;
    files.clear();
    
    dFile_DirectoryScanner dir_scanner(path);
    if (!dir_scanner.scan_dir()) {
        cout << "error in loading directory..." << endl;
    }
    
    files = dir_scanner.get_file_vect();
    SortFiles(); // keep the user's chosen sort when changing directories
}

void dFile_FileListPanel::RefreshList(bool load_dir) {
    ClearList();
    if (load_dir) LoadDirectory(currentPath);
    PopulateListCtrl();

    // Auto-size columns
    for (int i = 0; i < 4; i++) {
        listCtrl->SetColumnWidth(i, wxLIST_AUTOSIZE);
    }

#if wxCHECK_VERSION(3, 1, 6)
    // show an arrow on the sorted column header
    listCtrl->ShowSortIndicator(currentSortColumn, sortAscending);
#endif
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
    return listCtrl->GetItemData(selected);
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