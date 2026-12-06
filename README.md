# Academic Scholarship Retainer Program

A native Windows desktop GUI application written in a **single C++17 file (`main.cpp`)** using the **Win32 API + GDI+** (without Qt). It helps university students track course assessments, project semester and cumulative GPAs, and monitor whether their scholarship status is **SAFE**, **RISK**, or **LOST** with automatic binary `.dat` file persistence.

---

## Project Team

- **Institution:** Salim Habib University
- **Department:** BS Cybersecurity
- **Group Members:**
  - **Muhammad Furqan Rasool** (`F26CYS043`)
  - **Eyman Asim Khan** (`F26CSYS034`)
  - **Zahid Abbas** (`F26CYS002`)

---

## Features

- **Student Profile Management**
  - Create, switch, edit, and delete student profiles.
  - Captures **Name**, **Department**, **Current Semester**, **Target GPA**, and **Scholarship Threshold** (defaults to `3.00`).
  - **Previous CGPA** and **Previous Credit Hours** are automatically enabled only when `Current Semester > 1` (disabled for Semester 1).
- **Course & Assessment Tracking**
  - Add, edit, and remove courses with **Course Code**, **Course Title**, and **Credit Hours**.
  - Configurable weightage distribution per course (validated to total `100%`), with defaults:
    - **Mids:** `20%`
    - **Sendups:** `10%`
    - **Finals:** `50%`
    - **Project:** `20%`
  - Per-component **Available** checkboxes so you can enter partial obtained marks as results are released while pending assessments remain open.
- **Dashboard & GDI+ Chart Analysis**
  - **Scholarship Status Gauge & KPI Cards:** Displays **SAFE**, **RISK**, **LOST**, or **PENDING / NO DATA**, Projected CGPA, Current Semester GPA, Required Semester GPA for Threshold/Target, and Achievable Min–Max CGPA range.
  - **GPA Trajectory vs. Scholarship Threshold Chart:** Bar chart comparing Previous CGPA, Min Possible CGPA, Projected CGPA, Max Possible CGPA, and Target GPA against a dashed threshold reference line.
  - **Course Weightage & Score Breakdown Chart:** Horizontal stacked bar chart per course showing Obtained %, Missed (Graded) %, and Remaining % alongside projected percentage and letter grade.
- **Automatic File Persistence (`std::fstream`)**
  - Automatically loads saved profiles and courses from `scholarship_data.dat` on startup.
  - Saves data when clicking **Save Data** and automatically on application exit (`WM_CLOSE`).

---

## Grading Scale & Scholarship Status Rules

### Percentage-to-GPA Scale (`4.00` Scale)

| Percentage | Letter Grade | GPA |
| :--- | :---: | :---: |
| `85% - 100%` | A | `4.00` |
| `80% - 84.9%` | A- | `3.67` |
| `75% - 79.9%` | B+ | `3.33` |
| `70% - 74.9%` | B | `3.00` |
| `65% - 69.9%` | B- | `2.67` |
| `60% - 64.9%` | C+ | `2.33` |
| `55% - 59.9%` | C | `2.00` |
| `50% - 54.9%` | C- | `1.67` |
| `< 50%` | F | `0.00` |

### Status Classification

| Status | Rule |
| :--- | :--- |
| **SAFE** | `minCGPA >= threshold` **or** `projectedCGPA >= threshold + 0.15` |
| **RISK** | `projectedCGPA` within `[threshold, threshold + 0.15)` **or** `projectedCGPA < threshold` while `maxCGPA >= threshold` |
| **LOST** | `maxCGPA < threshold` **or** (all assessments graded and `projectedCGPA < threshold`) |
| **PENDING / NO DATA** | No profile, no courses, or Semester 1 with zero graded assessments |

---

## Build & Run (Windows)

### Prerequisites
- Windows 10 / 11
- MinGW-w64 / MSYS2 UCRT64 `g++` (tested with `g++ 15.2.0`)

### Compile

```powershell
g++ -std=c++17 -Wall -Wextra -O2 main.cpp -o AcademicScholarshipRetainer.exe -lgdi32 -lgdiplus -lcomctl32 -luser32 -mwindows
```

### Run

```powershell
.\AcademicScholarshipRetainer.exe
```

> On first run without an existing `scholarship_data.dat`, the application opens on the **Student Profile** tab so you can create your profile and add courses.

---

## Code Organization (`main.cpp`)

The application is structured cleanly with structs and classes in [main.cpp](main.cpp):

- `AssessmentComponent` — Weightage %, obtained weightage, and availability flag.
- `Course` — Course metadata, four assessment components, and percentage projection helpers.
- `StudentProfile` — Student details, prior academic history, thresholds, and enrolled courses.
- `CourseAnalysis` & `AnalysisResult` — Computed GPA bounds, required GPAs, and status summary.
- `GradeCalculator` — Percentage-to-GPA conversion, credit-weighted GPA aggregation, and status classification.
- `DataManager` — Binary `.dat` serialization and deserialization via `std::fstream`.
- `ScholarshipApp` — DPI-aware Win32 window, tabbed controls, input validation, and double-buffered GDI+ chart rendering.

---

## Repository Contents

- `main.cpp` — Complete single-file C++17 Win32 + GDI+ application source code.
- `Academic_Scholarship_Retainer_Program_Report.docx` — Technical project report (introduction, tech stack, architecture, math, limitations, conclusion).
- `Academic_Scholarship_Retainer_Program_Presentation.pptx` — 7-slide project presentation.

---

## Limitations

- **Windows Only:** Built directly on the Win32 API and GDI+.
- **Fixed Grading Table:** Uses a built-in `4.00` percentage-to-GPA scale.
- **Fixed 4 Assessment Categories:** Courses track Mids, Sendups, Finals, and Project (quizzes/labs must be aggregated into these categories).
- **Binary Storage Format:** `scholarship_data.dat` is compact and fast for `std::fstream`, not directly human-editable as plain text/CSV.
