# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [2.0.0] - 2026-12-25

### Added
- CSV persistence with RFC-4180 quoting/escaping for names and fields containing commas or quotes.
- Full record editing (`updatePlayer`) with validation and uniqueness enforcement.
- Case-insensitive search and position filtering.
- Integrity checks for duplicated shirt numbers across roster and priority queue.
- Squad statistics (position counts, average age, unique nationalities) and text/CSV report builders.
- Undo of the last player addition via the action stack.
- Portable unit test suite that is always active in Release builds, plus sanitizer CI (ASan/UBSan, `-Werror`).
- GitHub Actions CI on Linux and Windows, and a tagged release workflow publishing binaries for Linux, Windows, and macOS with `SHA256SUMS.txt`.

### Changed
- Priority queue keeps stable ascending order by priority and supports direct removal by shirt number.
- Building with MSVC now uses `/W4` instead of GCC flags.

### Fixed
- Loading a corrupt CSV file no longer wipes the live roster.
- Rejected additions can no longer desynchronise roster, queue, and history.

## [1.0.0] - 2026-06-12

### Added
- Initial command-line roster management system (doubly linked roster, priority queue, action stack).
