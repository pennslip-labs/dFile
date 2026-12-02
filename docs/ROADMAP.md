# dFile Development Roadmap

Dec 1, 2026

## Overview

Fix the crash-prone sort first, then finish navigation, then build the empty panels and file operations. Each phase depends on the one before it.

dFile can open a directory, list its files in four columns (Name, Type, Size, Date) and open subfolders with a double-click. The last commit (April 30, 2026) updated `compile_code.sh`. Four source files are still empty or hold only a comment.

| Phase | Focus | Why at this point |
| --- | --- | --- |
| 1 | Critical bugs | Can crash or show the wrong order |
| 2 | Core navigation | The list is a dead end without it |
| 3 | Cleanup and repo hygiene | Cheap, and makes later work easier to review |
| 4 | Unbuilt panels | Need a working list to attach to |
| 5 | File operations | Need selection, refresh and panels in place |

## Phase 1: Critical bugs and crash risks

The sort comparators in `dFile_FileListPanel::SortByColumn` can crash the app. Fix them before anything calls the sort.

- [x] **Fix the folders-first rule in all four comparators.** Each one only checks "a is a folder and b is not". When b is the folder, it falls through to comparing names. That breaks the ordering rules `std::sort` depends on, which can mean wrong order or an out-of-bounds crash. Check both directions: `if (a.isDirectory != b.isDirectory) return a.isDirectory;`
- [x] **Use the `ascending` parameter.** It is never read, so every column sorts descending only (`> 0`, `>`).
- [x] **Make name sorting ignore case.** `Cmp` puts "Zebra" before "apple". Use `CmpNoCase`.
- [x] **Fix the empty-folder placeholder.** The "current directory has nothing..." row is stored as a file (`isDirectory` is false). It only ever appears on its own, so sorting can't move it, but the click guard in `OnItemActivated` sits in the folder branch and never runs. Better to show it as a disabled row that isn't part of `files`.
- [x] **Check `GetSelectedFile` for signed/unsigned mixing.** `index < files.size()` compares an `int` with a `size_t`. It is safe now because of the `index >= 0` check, but cast it explicitly so compiler warnings stay quiet.

## Phase 2: Core navigation

Right now you can go into a folder but never back out. This phase makes the list fully usable on its own.

- [x] **Add a way up a directory.** Add a ".." row at the top of the list, and make Backspace or Alt+Up go to the parent folder (`wxFileName::GetPath`). Don't let it go above the root.
- [x] **Hook up column-header sorting.** Fill in `OnColumnClicked` so it calls `SortByColumn(col, ascending)`. Clicking the same column again should flip the direction. Show an arrow on the sorted column (`wxListCtrl::ShowSortIndicator`).
- [x] **Open files with their default app.** In `OnItemActivated`, call `wxLaunchDefaultApplication` for anything that isn't a folder. Show an error dialog if it fails.
- [x] **Handle folders that won't open.** When `scan_dir()` fails (no permission, or the path is gone), the error only goes to `cout` and the list ends up empty. Show a message instead, and stay in the folder you were in.
- [x] **Build paths with `wxFileName`, not string concatenation.** That keeps separators consistent on Windows and avoids doubled or trailing slashes.
- [ ] **Keep one current path, owned by the frame.** The frame and the list panel each store their own copy, and the panel has to push updates to the frame by hand. Let the frame hold it and have the panel tell the frame when it changes. *Partly done: the panel now updates the frame through a single `on_directory_changed` call, but both still keep a copy of the path.*

## Phase 3: Cleanup and repo hygiene

These are small fixes, best done before adding more code.

- [ ] **Remove the debug output marked `TODO: REMOVE`.** There are four in `dFile_FileListPanel.cpp`. Replace them with `wxLogDebug` so they only show up in debug builds.
- [ ] **Merge the two `dFile_Frame` constructors.** They are near copies of each other. Make the default one call the other with `"~/"`.
- [ ] **Stop committing compiled programs.** Add a `.gitignore` covering `*.exe` and `*.o`, then `git rm --cached cpp_files/dFileApp.exe`.
- [ ] **Move to a real build system.** Replace `compile_code.sh` with a `CMakeLists.txt` that leaves out `hello.cpp` (or move that file to `extras/`). The README already says CMake is optional.
- [x] **Fix the clone URL in the README.** It points to `slipnut44/dFile`, but the repo is now `pennslip-labs/dFile`.
- [ ] **Fix the typos in the comments.** For example "sued" should be "used" and "seciton" should be "section" (`dFile_SidebarPanel.cpp`), and "over riden" should be "overridden" (`dFile_Launcher.cpp`).

## Phase 4: Unbuilt panels

Three panel files are empty. Build them around the file list, following the layout in `extras/dFile_wireframe.f0`.

| Panel | File | State now | What to build |
| --- | --- | --- | --- |
| Sidebar | `dFile_SidebarPanel.cpp` | One comment, no header | Shortcuts to Home, Desktop, Documents, Downloads and the drives. Clicking one tells the frame to change folder. |
| Details | `dFile_DetailsPanel.cpp` | Empty, no header | Details for the selected item: full path, size, modified date, permissions. Updated from `OnItemSelected`. |
| Filter bar | `dFile_FilterBar.cpp` | Empty, no header | A text box that hides non-matching rows as you type, plus a toggle for hidden files. The scanner currently always skips them. |

- [ ] Change the frame layout from one vertical sizer to a horizontal split: sidebar, then file list, then details. Put the filter bar above the file list.
- [ ] Add the menu bar shown in the wireframe (File, Edit, View) so Phase 5 actions have somewhere to live.
- [ ] Fill in `OnItemSelected` so it updates the details panel.

## Phase 5: File handling operations

`dFile_Controller.cpp` is meant to handle copy, cut, paste, delete and rename, but it has no code yet. Build it as a class the panels call into, and reload the list after every action.

| Operation | wxWidgets call | Shortcut | Watch out for |
| --- | --- | --- | --- |
| Rename | `wxRenameFile` | F2 | Name already taken, invalid characters |
| Delete | `wxRemoveFile` / `wxFileName::Rmdir(wxPATH_RMDIR_RECURSIVE)` | Delete | Always ask first. Consider moving to the trash instead. |
| Copy / Cut | Save the selected paths in the controller | Ctrl+C / Ctrl+X | Keep the list when changing folders |
| Paste | `wxCopyFile`, or a recursive copy for folders; `wxRenameFile` for cut | Ctrl+V | Name clashes, pasting a folder into itself |
| New folder | `wxFileName::Mkdir` | Ctrl+Shift+N | Pick a unique default name |

- [ ] Write a header for `dFile_Controller` and connect it to the frame.
- [ ] Change the list control from `wxLC_SINGLE_SEL` to multi-select so operations can work on several files.
- [ ] Add a right-click menu on the file list for these actions.
- [ ] Copy large folders on a background thread with a progress dialog so the window doesn't freeze.
- [ ] Decide how to handle symlinks. The scanner skips them entirely now, so the user can't see or manage them.
