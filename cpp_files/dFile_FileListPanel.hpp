/**
 * @author Shamar Pennant
 * @date 08/02/26
 * 
 * responsible for displaying direcotry contents, handling double 
 * click navigation, selection, and methods of loading and 
 * refreshing the list
 */

#ifndef DFILE_FILELISTPANEL_HPP
    #define DFILE_FILELISTPANEL_HPP

#include "wx/listctrl.h"
#include "wx/wx.h"
#include "dFile_DirectoryScanner.hpp" // using for file meta data

// Forward declaration
class dFile_Frame;

class dFile_FileListPanel : public wxPanel {
    private:
        wxListCtrl* listCtrl; // gives control over the list in the panel
        wxString currentPath; // will hold the current path being used
        std::vector<fMetaData> files; // current path files info
        dFile_Frame *df_frame; // used to help refresh the frame title

        // item data markers for rows that are not entries in files
        static const wxUIntPtr PARENT_ROW = static_cast<wxUIntPtr>(-1); // the ".." row
        static const wxUIntPtr EMPTY_ROW = static_cast<wxUIntPtr>(-2);  // "(this folder is empty)"

        int currentSortColumn = 0; // used to indicate the volumn being used for sorting
        bool sortAscending = true; // indicating the direction of the sort

        //--internal helpers
        /** given file data is processed with the directory scanner, it populates the
         * list ctrl object in the frame with enries representing files and directories
        */
        void PopulateListCtrl(); 
        void ClearList(); // clears list ctrl to help prime for new files
        void AutoSizeColumns(); // sizes each column to its header, or to its widest entry if that is wider
        wxString GetFullPath(const fMetaData& file) const; // builds the full path of an entry in the current folder
        bool HasParentDirectory() const; // false when the current folder is the root
        bool OpenFile(const fMetaData& file); // opens a file with its default application
        void SortFiles(); // sorts files using currentSortColumn and sortAscending (does not refresh the list)

        // event handlers
        void OnItemActivated(wxListEvent& evt); // envent handler for when an item in the list is activated via double click or enter
        void OnItemSelected(wxListEvent& evt); // event handler for when an item in the list is selected
        void OnColumnClicked(wxListEvent& evt); // event handler for when a column is clicked
        void OnKeyDown(wxKeyEvent& evt); // Backspace / Alt+Up go to the parent folder

    public:
        /**constructory. takes in a parent object pointer, an assigned window id (left as default), 
         * and a pointer to the over all frame to allow communication when changing the window text
         * during directory changes
        */
        dFile_FileListPanel(wxWindow* parent, wxWindowID id = wxID_ANY, dFile_Frame *frame = nullptr);

        /**uses the directory scanner to load file meta for the given path. on failure the current
         * folder and file list are left untouched and false is returned
         */
        bool LoadDirectory(const wxString& path);
        /**loads the given folder, refreshes the list and updates the frame title. shows an error
         * and stays put if the folder can't be opened
         */
        bool NavigateTo(const wxString& path);
        bool NavigateUp(); // goes to the parent folder. does nothing at the root
        /**refreshes the list ctrl. uses bool load to indicate whether or not to load the directory
         * again
         */
        void RefreshList(bool load);

        // takes in the columnindex to sort by and the direction (ascedning or decending)
        void SortByColumn(int columnIndex, bool ascending);

        int GetSelectedIndex() const; // gets the selected index within list ctrl
        fMetaData GetSelectedFile() const; // retrieves the selected file meta data

        wxString GetCurrentPath() const { return currentPath; } // returns the path last saved

        void set_df_frame(dFile_Frame &dff); // links dFile_Frame dff to this object to allow communication among one another
};

#endif