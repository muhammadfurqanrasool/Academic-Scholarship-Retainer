# Scholarship & CGPA Risk Tracker (C++17 CLI)

A **Programming Fundamentals** project at **Salim Habib University**—a terminal-based C++17 application that tracks semester courses, calculates semester and cumulative GPA, flags at-risk courses, computes required remaining scores to retain a scholarship, and renders color-coded progress bar graphs in the console while persisting all data to a binary `.dat` file (`scholarship_tracker.dat`).

## Course & Team Members

- **Course:** Programming Fundamentals
- **Institution:** Salim Habib University
- **Group Members:**
  - **Muhammad Furqan Rasool** (`F26CYS043`)
  - **Eyman Asim Khan** (`F26CYS034`)
  - **Zahid Abbas** (`F26CYS002`)

## Features

- **Binary `.dat` Persistence:** Saves and loads student profiles, semester settings, course weights, and component scores using `std::fstream` in `std::ios::binary` mode with a magic header (`SCHL`), version check, and length-prefixed strings.
- **Seeded Profile & Live Editing:** Automatically initializes a sample multi-semester student profile and courses on first run, and lets you edit student details, semester count, previous CGPA and credits, target CGPA, and scholarship retention threshold at any time.
- **Course & Weightage Management:** Add, edit, or remove courses with credit hours, component scores, and weightage distributions (defaulting to **20% Mid**, **20% Project**, **10% Sendups**, and **50% Finals**, with validation to ensure weights sum to `100%`).
- **Risk Detection & Target Calculator:** Computes projected semester GPA and cumulative CGPA, identifies at-risk courses, and calculates the score needed across remaining assessments to retain the scholarship or hit a target CGPA—including detection when a threshold is no longer mathematically attainable.
- **Color-Coded Terminal Bar Graphs:** Renders ANSI-colored progress bars with a legend:
  - **Green:** Safe / on track
  - **Yellow:** At-risk warning
  - **Red:** Scholarship lost / critical threshold breached
- **Safe Console Input:** Validates numeric and text inputs without infinite input loops, and enables virtual terminal processing automatically on Windows.

## Build & Run

Requires a C++17 (or newer) compiler and the standard library only.

### Linux / macOS / MinGW
```bash
g++ -std=c++17 -O2 -Wall -Wextra main.cpp -o scholarship_tracker
./scholarship_tracker