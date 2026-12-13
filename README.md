# SmartTask Planner — Qt Edition 2.0

Native C++17 + Qt 6 Widgets, MSVC 2022 x64 on Windows. Independent project; no modifications to console or Win32 projects. No Qt Designer .ui file is required: the widgets and layouts are constructed in frontend/main.cpp.

## Windows setup
1. In Visual Studio Installer, verify Desktop development with C++, MSVC v143 and Windows SDK.
2. Download Qt Online Installer from https://www.qt.io/download-open-source. Choose Custom Installation, Qt 6.8 or a newer compatible Qt 6 release, MSVC 2022 64-bit, Qt Creator, CMake and Ninja. Qt Widgets is part of the desktop Qt base. Do not mix MSVC with MinGW.
3. Extract the ZIP to a writable folder. Open Qt Creator > File > Open File or Project > select this CMakeLists.txt. Choose Desktop Qt MSVC 2022 64-bit kit and configure. Use Debug for first build. Click Build then Run (Ctrl+R).
4. For the existing tasks: Settings > Import JSON > select a COPY of your old smarttask_gui_data.json. It replaces the current Qt workspace after confirmation. No data is imported automatically. `examples/legacy_sample.json` is optional sample data and also the legacy schema regression fixture. Never share personal data unintentionally.
5. Settings displays the exact workspace data path. The application uses Qt's per-user AppLocalDataLocation; it is not written next to the executable. A lock prevents simultaneous use by two Qt instances. JSON is local and unencrypted.

## Deployment to another Windows PC
Build Release in Qt Creator. Copy SmartTaskPlanner.exe into a fresh distribution folder. Open the matching x64 Native Tools Command Prompt for VS 2022 and call the actual Qt installation's `bin\qtenv2.bat` (if present), then run its `windeployqt.exe --release "C:\path\to\distribution\SmartTaskPlanner.exe"`. Keep all generated DLLs and the platforms subfolder. A target PC may need the official Microsoft Visual C++ 2015–2022 x64 Redistributable or current compatible version. Transfer the whole folder, not only the EXE. Install/deploy under the applicable Qt license, include required notices and license texts. See https://doc.qt.io/qt-6/windows-deployment.html and https://www.qt.io/licensing/.

## Structure
- `frontend/main.cpp`: all Qt UI, layout, signal/slot callbacks, settings and timer integration. Fourteen planner pages. No DSA Lab, Search Lab, Sorting Lab, benchmark, or trace screens. Storage is in Settings. No Win32 or GDI+ code. Qt manages DPI and layout. Standard system controls can still have native square edges.
- `backend/`: all 35 original C++ files unchanged. SLL stores actual records, DLL maintains navigation, CLL manages daily recurrence. Stack, FIFO queue, circular queue, heap, BST, graph, hash and category array are retained. The table is a display projection, not the repository. Normal task sorting uses manual Merge Sort and normal title search uses original backend linear search (ASCII case-insensitive), numeric ID search uses hash index.
- `tests/`: 13 original backend regression programs and current test log. They are separate from the Qt application and are never displayed in the GUI. To run only portable backend tests: `cmake -S . -B build-core -DBUILD_QT_GUI=OFF -DCMAKE_BUILD_TYPE=Release`, `cmake --build build-core`, `ctest --test-dir build-core --output-on-failure` (add `-C Release` for multi-config generators).

## Windows acceptance checklist (not performed in this environment)
- Build Qt application with the selected kit; run maximized and resize. Check all 14 pages at your display scaling.
- Add, display, search by ID/title, edit and delete tasks; reject blank title and identical duplicate (title, description, category, priority, deadline). Similar tasks with different details are allowed.
- Demonstrate first/previous/next/last; this follows the original DLL order, independent of sorting. Test pending FIFO and priority processing.
- Set daily recurrence, pause/resume/disable; test a one-time reminder and repeating reminder. Scheduler runs while app is open, pauses during modal dialogs, skips missed occurrences, clears history after automatic changes. Delivered log is session-based.
- Add/remove categories; reject General and in-use category deletion. Add dependency; reject self, duplicate, cycle. Try completing a blocked task.
- Verify calendar month and date selection, task counts, dashboard progress, settings, restart, undo/redo and JSON import/export/backup restore. Test malformed JSON using a copy only.
- Test a clean Release deployment on another compatible Windows PC. Capture real screenshots and demo video after Windows verification.

## Known differences from the old Win32 front end
Qt uses a new UI, not a byte-for-byte port. Calendar is month/date selection (no separate week/day modes); priority view can filter all four priorities; reminders use a session log and optional sound; only daily recurrence is implemented; default theme is dark with configurable accent. Existing JSON v1/v2 schema is supported. No account login, cloud sync, encryption, or app lock. No animated cursor, hover effects beyond instantaneous styling, or click ripple. Backend tests passed in Linux; Qt development headers and Windows MSVC were unavailable here, so Qt GUI build, rendering, page-switching speed and Windows deployment have not yet been verified.
