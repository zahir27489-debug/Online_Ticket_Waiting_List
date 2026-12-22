# Online Ticket Waiting List

A beginner-friendly C++ / Qt 6 desktop project for a university Data Structures and Algorithms course.

## Features
- Dashboard with customer, booked, waiting, and available ticket counts
- Add customers and assign tickets while capacity remains
- FIFO waiting list (first customer to join is promoted first)
- Cancel a booked ticket and automatically promote the next waiting customer
- Remove a waiting request
- Search customers by name, phone, or event
- Change ticket capacity
- SQLite database stored locally as `ticketflow.db` beside the application

## Requirements
- Windows 10 or 11
- Qt 6 with the **Widgets** and **SQL** modules
- CMake 3.21 or newer
- A C++17 compiler supported by your Qt installation (for example MinGW 64-bit or MSVC)

## Build with Qt Creator
1. Install Qt 6 using the Qt Online Installer. Select a Desktop kit, Qt Widgets, Qt SQL, and CMake.
2. Extract this folder.
3. Open `CMakeLists.txt` in Qt Creator.
4. Select a Desktop kit and configure the project.
5. Press the green Run button.

## Build from a terminal
Open the Qt command prompt for your installed compiler and run:

```bash
cmake -S . -B build
cmake --build build --config Release
```

Run the generated `SUDAIS` executable from its build folder. If Qt runtime libraries are missing on another Windows computer, use Qt's `windeployqt` tool on the executable to collect the required Qt DLLs and platform plugins.

## DSA concepts demonstrated
- **Queue / FIFO:** waiting customers are selected in ascending join order (`id`).
- **Searching:** customer search uses SQL `LIKE` matching across name, phone, and event.
- **Basic record management:** add, find, and remove customer records.

The SQLite database is created automatically on first launch. Keep the database file if you want to preserve your records. This is a local desktop demonstration project, not a live internet-connected booking service.


## Design update
The interface uses a colorful purple and violet theme with SUDAIS branding. The original SQLite storage, FIFO queue handling, booking, cancellation, search, and capacity settings are retained.


## Application title
The application window and project target are named **Online Ticket Waiting List**. SUDAIS appears as the creator branding inside the interface.


Application name: Online Ticket Waiting List
Creator: Sudais Khan
