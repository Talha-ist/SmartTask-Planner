
<div align="center">

# SMARTTASK PLANNER

### Qt Edition 2.0

**Intelligent Task Management Powered by Data Structures & Algorithms**

![C++](https://img.shields.io/badge/C++-17-00599C?style=for-the-badge&logo=cplusplus)
![Qt](https://img.shields.io/badge/Qt-6-41CD52?style=for-the-badge&logo=qt&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-Build-064F8C?style=for-the-badge&logo=cmake)
![Windows](https://img.shields.io/badge/Platform-Windows-0078D4?style=for-the-badge)
![Version](https://img.shields.io/badge/Version-2.0-blue?style=for-the-badge)
![Project](https://img.shields.io/badge/Project-Academic-orange?style=for-the-badge)

**Organize. Prioritize. Achieve.**

[![Download Project](https://img.shields.io/badge/Download-Complete_Project-2EA44F?style=for-the-badge&logo=github)](https://github.com/Talha-ist/SmartTask-Planner/raw/refs/heads/main/Smart%20task%20planner.zip)

[Features](#features) •
[Architecture](#system-architecture) •
[Installation](#installation) •
[Testing](#testing) •
[Screenshots](#application-screenshots)

</div>

---

## Project Overview

SmartTask Planner is a native Windows desktop task
management application developed using C++17 and Qt 6
Widgets.

The project demonstrates the practical implementation
of Data Structures and Algorithms through an integrated
graphical task management system.

It combines task organization, priority management,
reminders, daily recurrence, dependency tracking,
searching, sorting and persistent local storage.

Developed as an academic Data Structures project,
SmartTask Planner connects theoretical computer
science concepts with practical software engineering.

---

## Features

| Module | Functionality |
|---|---|
| Dashboard | Task statistics and progress monitoring |
| Task Management | Create, update, search and delete tasks |
| Navigation | First, previous, next and last task navigation |
| Priority Management | Organize tasks according to priority |
| Pending Tasks | FIFO task processing |
| Daily Recurrence | Manage repeating daily tasks |
| Reminders | One-time and repeating reminders |
| Categories | Create and organize task categories |
| Dependencies | Manage relationships between tasks |
| Calendar | Month and date-based task selection |
| Undo & Redo | Maintain task operation history |
| Search & Sort | Search by title or ID and organize records |
| Data Storage | Local JSON-based persistence |
| Settings | Theme, accent, import, export and backup |

The graphical interface contains 14 planner pages.

---

## Data Structures & Algorithms

| Data Structure | Implementation |
|---|---|
| Array | Task category management |
| Singly Linked List | Primary task record storage |
| Doubly Linked List | Bidirectional task navigation |
| Circular Linked List | Daily recurring tasks |
| Stack | Undo and redo history |
| Queue | FIFO pending task processing |
| Circular Queue | Reminder management |
| Priority Queue / Heap | Priority-based task processing |
| Binary Search Tree | Task organization and retrieval |
| Graph | Task dependency relationships |
| Hash Table | Numeric task ID lookup |
| Merge Sort | Normal task sorting |
| Linear Search | Case-insensitive ASCII title searching |

The application retains 35 C++ backend files.
The graphical table acts as a display projection rather
than the primary task storage structure.

---

## System Architecture

```mermaid
flowchart TD
    A[User] --> B[Qt Widgets Frontend]
    B --> C[C++ Backend]
    C --> D[Data Structures]
    C --> E[Searching and Sorting]
    C --> F[Reminder Management]
    C --> G[File Management]
    G --> H[Local JSON Storage]
    D --> I[Task Records]
    D --> J[Priority and Pending Tasks]
    D --> K[History and Dependencies]
```

The Qt frontend provides the interface and interaction
logic, while the C++ backend manages the underlying
data structures and task operations.

---

## Technology Stack

<div align="center">

<img src="https://skillicons.dev/icons?i=cpp,qt,cmake,visualstudio,github&theme=dark" alt="Technology stack"/>

</div>

| Technology | Purpose |
|---|---|
| C++17 | Core application logic |
| Qt 6 Widgets | Graphical user interface |
| CMake | Build configuration |
| MSVC 2022 x64 | Windows C++ compiler |
| Ninja | Build automation |
| JSON | Local data persistence |
| GitHub | Source code management |

---

## Project Structure

```text
SmartTask-Planner/
|
|-- backend/          C++ data structures and algorithms
|-- frontend/         Qt graphical user interface
|   `-- main.cpp
|-- resources/        Application resources
|-- examples/         Sample data
|-- tests/            Backend regression tests
|-- CMakeLists.txt    Build configuration
|-- .gitignore        Git exclusion rules
`-- README.md         Project documentation
```

### Backend

The backend contains the original 35 C++ source and
header files, including implementations for linked lists,
stacks, queues, trees, graphs, hashing and algorithms.

### Frontend

The graphical interface is implemented in
`frontend/main.cpp` using Qt Widgets, layouts,
signals, slots and timer integration.

No Qt Designer `.ui` file is required.
No Win32 or GDI+ code is used in this frontend.

---



## Application Screenshots

Explore the modern graphical interface of SmartTask Planner — Qt Edition 2.0.

### Dashboard

<p align="center">
  <img src="./SCREENSHOTS/dashboard.png" width="95%" alt="SmartTask Planner Dashboard"/>
</p>

### Task Management & Priority Management

| Task Management | Priority Management |
|:---:|:---:|
| <img src="./SCREENSHOTS/task-management.png" width="100%" alt="Task Management"/> | <img src="./SCREENSHOTS/priority.png" width="100%" alt="Priority Management"/> |

### Pending Tasks & Calendar

| Pending Tasks | Calendar |
|:---:|:---:|
| <img src="./SCREENSHOTS/pending-tasks.png" width="100%" alt="Pending Tasks"/> | <img src="./SCREENSHOTS/calendar.png" width="100%" alt="Calendar"/> |

### Reminders & Dependencies

| Reminders | Dependencies |
|:---:|:---:|
| <img src="./SCREENSHOTS/reminders.png" width="100%" alt="Reminders"/> | <img src="./SCREENSHOTS/dependencies.png" width="100%" alt="Dependencies"/> |

### Application Settings

<p align="center">
  <img src="./SCREENSHOTS/settings.png" width="95%" alt="Application Settings"/>
</p>

---

### Application Settings

<p align="center">
  <img src="screenshots/settings.png" width="95%" alt="Application Settings"/>
</p>

---

## Installation

### System Requirements

- Windows with a compatible 64-bit environment
- Visual Studio 2022 C++ build tools
- MSVC v143 and Windows SDK
- Qt 6.8 or newer compatible Qt 6 version
- Qt Creator
- CMake
- Ninja

### Step 1 — Download the Project

Clone this repository:

```bash
git clone https://github.com/Talha-ist/SmartTask-Planner.git
cd SmartTask-Planner
```

Alternatively, select **Code > Download ZIP**
and extract the project into a writable folder.

### Step 2 — Install Required Tools

Install the appropriate tools:

- [Visual Studio](https://visualstudio.microsoft.com/)
- [Qt](https://www.qt.io/download-open-source)

Choose the applicable Qt license and the MSVC 2022
64-bit desktop kit. Install Qt Creator, CMake and Ninja.

Do not mix MSVC and MinGW build kits.

### Step 3 — Open the Project

1. Launch Qt Creator.
2. Select File > Open File or Project.
3. Open `CMakeLists.txt`.
4. Select the Desktop Qt MSVC 2022 64-bit kit.
5. Configure the project.
6. Select Debug for the initial build.
7. Build and run using Ctrl+R.

---

## Data Storage

SmartTask Planner uses Qt's per-user
AppLocalDataLocation for local JSON storage.

The exact workspace path is available in Settings.

Supported operations include:

- Import JSON
- Export JSON
- Backup and restore
- Legacy JSON v1/v2 compatibility

To import existing tasks, select Settings > Import JSON
and choose a copy of the old data file.

Import replaces the current workspace after confirmation.

The file `examples/legacy_sample.json` provides optional
sample data and a legacy schema regression fixture.

Local JSON data is not encrypted. A workspace lock
prevents simultaneous use by two Qt instances.

---

## Testing

The project contains 13 backend regression programs
and an existing test log.

### Run Backend Tests

Configure without the Qt graphical interface:

```bash
cmake -S . -B build-core -DBUILD_QT_GUI=OFF -DCMAKE_BUILD_TYPE=Release
```

Build the project:

```bash
cmake --build build-core
```

Run regression tests:

```bash
ctest --test-dir build-core --output-on-failure
```

For multi-configuration generators, select the
Release configuration using `--config Release`
for the build and `-C Release` for CTest.

### Verification Status

| Test Area | Status |
|---|---|
| Linux backend regression tests | Previously reported passed |
| Windows Qt GUI compilation | Pending documented verification |
| GUI rendering | Pending documented verification |
| Windows deployment | Pending documented verification |
| Performance testing | Not verified |

The backend regression results do not independently
confirm Windows GUI functionality.

---

## Acceptance Checklist

- [ ] Build and run the Qt application on Windows
- [ ] Verify all 14 planner pages and display scaling
- [ ] Verify task creation, editing and deletion
- [ ] Verify duplicate and blank-title validation
- [ ] Verify ID and title searching
- [ ] Verify DLL navigation independently of sorting
- [ ] Verify FIFO and priority task processing
- [ ] Verify daily recurrence and reminders
- [ ] Verify category management and deletion rules
- [ ] Verify dependency and cycle detection
- [ ] Verify calendar and dashboard information
- [ ] Verify undo and redo functionality
- [ ] Verify JSON import, export and backup restore
- [ ] Verify restart and data persistence
- [ ] Test Release deployment on another Windows PC

Use copies of data files for destructive and malformed
JSON testing.

---

## Windows Deployment

After successful verification, build the project in
Release mode.

Copy `SmartTaskPlanner.exe` into a clean deployment folder.

Use the matching Qt installation and MSVC x64
environment to deploy dependencies:

```powershell
windeployqt.exe --release "C:\path\to\distribution\SmartTaskPlanner.exe"
```

Preserve the generated DLLs and platforms directory.
The target system may require a compatible Microsoft
Visual C++ x64 Redistributable.

Distribution must comply with the applicable Qt license
and required notices.

References:

- [Qt Windows Deployment](https://doc.qt.io/qt-6/windows-deployment.html)
- [Qt Licensing](https://www.qt.io/licensing/)

---

## Known Limitations

- Desktop-focused Windows application.
- Calendar supports month and date selection.
- Daily recurrence is supported; other recurrence
  intervals are not implemented.
- Reminder scheduling runs while the application is open.
- Scheduling pauses during modal dialogs and skips
  missed occurrences.
- Automatic task changes clear operation history.
- Delivered reminder logs are session-based.
- Local JSON data is unencrypted.
- No account login or cloud synchronization.
- No application access lock.
- No animated cursor or click ripple effects.
- Windows GUI performance and deployment require
  documented verification.

The Qt frontend is a redesigned interface rather than
a byte-for-byte port of the previous Win32 interface.

---

## Academic Objectives

This project demonstrates:

- Practical implementation of Data Structures.
- Application of searching and sorting algorithms.
- Object-oriented C++ programming.
- Integration of frontend and backend components.
- Desktop graphical interface development.
- File handling and persistent storage.
- Software testing and documentation.

---

## Future Improvements

- Advanced recurrence scheduling
- Additional calendar views
- Improved reporting and analytics
- Enhanced data protection
- Cross-platform compatibility testing
- Accessibility improvements

---

## Project Repository

**GitHub:**

https://github.com/Talha-ist/SmartTask-Planner

---

## Licensing

No project license is currently declared in this README.

Third-party components, including Qt, are subject to
their respective licenses. Distribution and modification
permissions must be determined from the applicable terms.

---

<div align="center">

**SmartTask Planner — Qt Edition 2.0**

Academic Data Structures Project

Built with C++17 and Qt 6

**Learn • Build • Innovate**

</div>

