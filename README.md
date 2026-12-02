# dFile

A retro-styled file manager with a console-like theme. dFile is a lightweight, efficient file management application built with C++ and wxWidgets, offering a nostalgic computing experience with modern functionality.

## About the Project

dFile is a file manager application that combines retro aesthetics with practical file management features. Inspired by vintage terminal interfaces and early GUI file managers, it provides an intuitive way to navigate, organize, and manage files on your system.

### Core Features

- **Retro Console Aesthetic**: Classic terminal-inspired UI with modern responsiveness
- **File Navigation**: Browse directories with sidebar panel and file list view
- **File Operations**: View, organize, and manage files efficiently
- **Details Panel**: Display detailed information about selected files
- **Filter Bar**: Search and filter files by name and attributes
- **Lightweight**: Minimal resource footprint compared to modern file managers

## Requirements

### Build & Runtime Dependencies

#### System Requirements
- **Operating System**: Windows, macOS, or Linux
- **C++ Standard**: C++11 or later
- **RAM**: Minimum 512MB
- **Disk Space**: 50MB for compilation and artifacts

#### Build Dependencies

1. **wxWidgets 3.2.x or later** - Cross-platform GUI toolkit
   - Ubuntu/Debian: `sudo apt-get install libwxgtk3.2-dev`
   - Fedora: `sudo dnf install wxGTK-devel`
   - macOS: `brew install wxwidgets`
   - Windows: Download from [wxwidgets.org](https://www.wxwidgets.org/downloads/)

2. **C++ Compiler**
   - **Ubuntu/Debian**: GCC 7+ or Clang 5+
     ```bash
     sudo apt-get install build-essential
     ```
   - **Fedora**: GCC
     ```bash
     sudo dnf install gcc-c++
     ```
   - **macOS**: Xcode Command Line Tools
     ```bash
     xcode-select --install
     ```
   - **Windows**: MSVC 2017+ or MinGW

## Installation & Setup

### Clone the Repository

```bash
git clone https://github.com/pennslip-labs/dFile.git
cd dFile
```

### Install Dependencies

#### Linux (Ubuntu/Debian)
```bash
sudo apt-get update
sudo apt-get install libwxgtk3.2-dev build-essential
```

#### Linux (Fedora)
```bash
sudo dnf install wxGTK-devel gcc-c++
```

`wxGTK-devel` installs wxWidgets 3.2 for GTK 3 and pulls in `wxBase-devel`, which provides the `wx-config` tool the build uses. Check it is available with:

```bash
wx-config --version   # should print 3.2.x
```

#### macOS
```bash
brew install wxwidgets
```

#### Windows
- Install MSVC Build Tools or Visual Studio
- Download and install wxWidgets from [wxwidgets.org](https://www.wxwidgets.org/downloads/)

## Building

### Linux (Ubuntu/Debian or Fedora) and macOS

Use the build script in `cpp_files/`. It takes the source files followed by the name of the program to create, and skips `hello.cpp` (a separate wxWidgets test app):

```bash
cd cpp_files
./compile_code.sh *.cpp dFile
```

This creates the `dFile` program in `cpp_files/`. The build is the same on every Linux distribution once the dependencies above are installed.

### Manual Compilation (GCC/Clang)

If you'd rather run the compiler yourself, from `cpp_files/`:

```bash
g++ -std=c++17 dFile_Launcher.cpp dFile_Frame.cpp dFile_FileListPanel.cpp \
    dFile_DirectoryScanner.cpp -o dFile `wx-config --cxxflags --libs`
```

Don't include `hello.cpp`: it has its own entry point and the build will fail.

### Windows

There is no Visual Studio project yet. Build with MinGW from a shell where `wx-config` is available, using the manual command above, or add the source files (except `hello.cpp`) to a new Visual Studio project that links wxWidgets.

### CMake

A CMake build is planned (see `docs/ROADMAP.md`, Phase 3) but not available yet.

## Running the Application

### After Building

From `cpp_files/`:

```bash
# Linux (Ubuntu/Debian or Fedora) / macOS
./dFile

# Windows
dFile.exe

# Open a specific directory
./dFile ~/Documents
```

### Command Line Arguments

```bash
dFile [DIRECTORY]
```

**Examples:**
```bash
dFile                  # Opens your home folder
dFile ~/Documents      # Opens Documents folder
dFile /tmp             # Opens /tmp directory
```

If the directory can't be opened, dFile shows an error and opens your home folder instead.

### Navigating

| Action | How |
| --- | --- |
| Open a folder | Double-click it, or select it and press Enter |
| Go up a folder | Double-click the `..` row, or press Backspace or Alt+Up |
| Open a file | Double-click it to open it in its default application |
| Sort | Click a column header; click again to reverse |

## Project Structure

```
dFile/
├── cpp_files/
│   ├── dFile_Launcher.cpp           # Application entry point
│   ├── dFile_Frame.cpp/hpp          # Main application window
│   ├── dFile_Controller.cpp/hpp     # Application controller logic
│   ├── dFile_DirectoryScanner.cpp   # Directory traversal
│   ├── dFile_FileListPanel.cpp/hpp  # File list view component
│   ├── dFile_SidebarPanel.cpp/hpp   # Sidebar navigation
│   ├── dFile_DetailsPanel.cpp/hpp   # File details display
│   ├── dFile_FilterBar.cpp/hpp      # Search/filter component
│   └── hello.cpp                    # Hello world example
├── extras/
│   └── dFile_wireframe.f0           # UI wireframe
├── LICENSE                          # GNU General Public License v3.0
└── README.md
```

## Development

### Architecture

- **Launcher**: Entry point and wxApp initialization
- **Frame**: Main window and UI layout
- **Controller**: Business logic and event handling
- **Panels**: Individual UI components (sidebar, file list, details, filter)
- **DirectoryScanner**: File system traversal and directory reading

### Building from Source

1. Modify source files in `cpp_files/`
2. Rebuild using the appropriate build system
3. Test the new version

### Key Classes

- `dFile_Launcher`: wxApp subclass, handles command-line arguments
- `dFile_Frame`: Main application window and layout
- `dFile_Controller`: Application logic and state management
- `dFile_DirectoryScanner`: Safe directory traversal

## License

This project is licensed under the **GNU General Public License v3.0**. See [LICENSE](LICENSE) for details.

## Features & Roadmap

### Current Features
- Directory browsing
- File listing and details
- Search and filter functionality
- Retro UI theme

### Planned Features
- File operations (copy, move, delete)
- Custom themes
- Keyboard shortcuts
- Favorites/bookmarks

## Contributing

For contributions, feature requests, or bug reports, please open an issue or pull request on GitHub.

## Author

**Shamar Pennant**

---

For more detailed information about features, see the documentation in the `extras/` folder.
