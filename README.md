# RosterFlow — Team Roster Management System

[![CI](https://github.com/tahadeab/rosterflow/actions/workflows/ci.yml/badge.svg)](https://github.com/tahadeab/rosterflow/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/tahadeab/rosterflow?style=flat&logo=github)](https://github.com/tahadeab/rosterflow/releases/latest)

> **In 30 seconds:** a C++17 CLI that manages a team roster (CSV-backed) using a doubly linked list, a stable priority queue and an undo stack — with input validation and unit tests. Build with CMake in three commands and run the `rosterflow` binary (Windows/macOS/Linux binaries are attached to [Releases](https://github.com/tahadeab/rosterflow/releases/latest)).

**RosterFlow** is a practical command-line roster management system built with modern C++. It demonstrates how core data structures can support a real team-management workflow instead of remaining isolated classroom examples.

### Sample session

```text
$ ./build/rosterflow
==============================================================================
RosterFlow | Team Roster Management System
------------------------------------------
 Roster                Views                 Data
  1. List roster         6. Priority queue     10. Save now
  2. Add player          7. Next pick          11. Reload file
  3. Edit player         8. Squad stats        12. Export report
  4. Remove player       9. Search / filter    13. Import CSV
  5. Set priority        14. Undo last add     15. Integrity check
  0. Exit (auto-saves)
==============================================================================
> 7
Next pick: #4 Ronald Araújo (Defender, priority 1)
> 8
Squad statistics
------------------------
Players       : 5
Youngest      : #8 Pedri
Oldest        : #9 Robert Lewandowski
```

## Practical Purpose

RosterFlow helps a coach or team administrator maintain a player roster, search by shirt number, remove records, update selection priorities, identify the next priority player, undo the latest addition, and persist the roster in a portable CSV file.

## Features

| Feature | Practical use |
|---|---|
| Player management | Add, list, search, remove, and update player records |
| Doubly linked list | Preserve roster order and support linked-node operations |
| Priority queue | Select the next player according to priority |
| Action stack | Undo the most recent player addition |
| CSV persistence | Automatically save changes and reload roster data between sessions |
| Input validation | Prevent duplicate numbers and invalid core values |
| CMake build | Provide a portable build workflow for supported C++ environments |

## Project Structure

```text
RosterFlow/
├── CMakeLists.txt
├── LICENSE
├── README.md
├── include/
│   └── roster.hpp
├── src/
│   ├── main.cpp
│   └── roster.cpp
├── tests/
│   └── roster_tests.cpp
└── data/
    └── players.csv
```

The original generic filenames such as `DrTaqreadFinal.cpp`, `Source1.cpp`, and `Declareation.h` were replaced with descriptive names that communicate each file's responsibility. This makes the project easier to read, assess, maintain, and extend.

## Requirements

The project requires a C++17-compatible compiler and CMake 3.16 or newer.

## Build and Run on Linux or macOS

```bash
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
./build/rosterflow
```

## Build on Windows

Open the repository in Visual Studio with CMake support, or run the same CMake commands from PowerShell after installing CMake and a C++ compiler.

## API Documentation

Detailed public API reference is available in [`docs/API.md`](docs/API.md), including data models, class methods, validation rules, persistence behavior, error handling, and usage examples.

## Design Notes

The project uses C++17 and separates public declarations in `include/roster.hpp`, implementation logic in `src/roster.cpp`, and the command-line interface in `src/main.cpp`. Generated binaries and build artifacts are excluded from Git, while the sample CSV file remains versioned so the application starts with usable demonstration data. The command-line application loads this file automatically at startup, saves after successful mutations, and performs a final save on exit.

## Author and License

**Author:** taha deab

This project is distributed under the [MIT License](LICENSE).
