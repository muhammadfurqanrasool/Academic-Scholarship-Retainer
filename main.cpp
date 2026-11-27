#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

// ============================================================================
// 1. DATA MODELS
// ============================================================================
namespace Models {

struct Component {
    double weight = 0.0;     // Percentage weight (e.g., 20.0 for 20%)
    double score = 0.0;      // Percentage scored in this component (0 - 100)
    bool completed = false;  // Whether marks have been entered yet
};

struct Course {
    std::string code;
    std::string title;
    int creditHours = 3;

    // Default weightages: Mid 20%, Project 20%, Sendups 10%, Finals 50%
    Component mid{20.0, 0.0, false};
    Component project{20.0, 0.0, false};
    Component sendups{10.0, 0.0, false};
    Component finals{50.0, 0.0, false};

    double totalWeight() const {
        return mid.weight + project.weight + sendups.weight + finals.weight;
    }

    double earnedWeightedMarks() const {
        double earned = 0.0;
        if (mid.completed)     earned += (mid.score / 100.0) * mid.weight;
        if (project.completed) earned += (project.score / 100.0) * project.weight;
        if (sendups.completed) earned += (sendups.score / 100.0) * sendups.weight;
        if (finals.completed)  earned += (finals.score / 100.0) * finals.weight;
        return earned;
    }

    double completedWeight() const {
        double done = 0.0;
        if (mid.completed)     done += mid.weight;
        if (project.completed) done += project.weight;
        if (sendups.completed) done += sendups.weight;
        if (finals.completed)  done += finals.weight;
        return done;
    }

    double remainingWeight() const {
        return std::max(0.0, totalWeight() - completedWeight());
    }

    // Current standing percentage among completed assessments
    double currentAveragePercent() const {
        double done = completedWeight();
        if (done <= 0.0) return 0.0;
        return (earnedWeightedMarks() / done) * 100.0;
    }

    // Best mathematically possible final course percentage (assuming 100% on remaining)
    double maxPossiblePercent() const {
        return earnedWeightedMarks() + remainingWeight();
    }
};

struct StudentProfile {
    std::string name = "Ayaan Siddiqui";
    std::string studentId = "CS-2024-084";
    int currentSemester = 4;
    int plannedCourses = 4;
    double previousCgpa = 3.58;
    int previousCredits = 48;
    double targetCgpa = 3.75;
    double scholarshipCgpa = 3.50;
    std::vector<Course> courses;
};

} // namespace Models

// ============================================================================
// 2. BINARY .DAT SERIALIZATION
// ============================================================================
namespace Storage {

constexpr char MAGIC[4] = {'S', 'C', 'H', 'L'};
constexpr uint32_t FILE_VERSION = 1;

void writeString(std::ofstream& out, const std::string& str) {
    uint32_t len = static_cast<uint32_t>(str.size());
    out.write(reinterpret_cast<const char*>(&len), sizeof(len));
    if (len > 0) {
        out.write(str.data(), static_cast<std::streamsize>(len));
    }
}

bool readString(std::ifstream& in, std::string& str) {
    uint32_t len = 0;
    if (!in.read(reinterpret_cast<char*>(&len), sizeof(len))) return false;
    if (len > 10000) return false; // Sanity guard against corrupted files
    str.resize(len);
    if (len > 0 && !in.read(str.data(), static_cast<std::streamsize>(len))) return false;
    return true;
}

void writeComponent(std::ofstream& out, const Models::Component& c) {
    out.write(reinterpret_cast<const char*>(&c.weight), sizeof(c.weight));
    out.write(reinterpret_cast<const char*>(&c.score), sizeof(c.score));
    uint8_t done = c.completed ? 1 : 0;
    out.write(reinterpret_cast<const char*>(&done), sizeof(done));
}

bool readComponent(std::ifstream& in, Models::Component& c) {
    uint8_t done = 0;
    if (!in.read(reinterpret_cast<char*>(&c.weight), sizeof(c.weight))) return false;
    if (!in.read(reinterpret_cast<char*>(&c.score), sizeof(c.score))) return false;
    if (!in.read(reinterpret_cast<char*>(&done), sizeof(done))) return false;
    c.completed = (done != 0);
    return true;
}

bool saveToDat(const std::string& filename, const Models::StudentProfile& profile) {
    std::ofstream out(filename, std::ios::binary | std::ios::trunc);
    if (!out) return false;

    out.write(MAGIC, sizeof(MAGIC));
    out.write(reinterpret_cast<const char*>(&FILE_VERSION), sizeof(FILE_VERSION));

    writeString(out, profile.name);
    writeString(out, profile.studentId);
    out.write(reinterpret_cast<const char*>(&profile.currentSemester), sizeof(profile.currentSemester));
    out.write(reinterpret_cast<const char*>(&profile.plannedCourses), sizeof(profile.plannedCourses));
    out.write(reinterpret_cast<const char*>(&profile.previousCgpa), sizeof(profile.previousCgpa));
    out.write(reinterpret_cast<const char*>(&profile.previousCredits), sizeof(profile.previousCredits));
    out.write(reinterpret_cast<const char*>(&profile.targetCgpa), sizeof(profile.targetCgpa));
    out.write(reinterpret_cast<const char*>(&profile.scholarshipCgpa), sizeof(profile.scholarshipCgpa));

    uint32_t courseCount = static_cast<uint32_t>(profile.courses.size());
    out.write(reinterpret_cast<const char*>(&courseCount), sizeof(courseCount));

    for (const auto& course : profile.courses) {
        writeString(out, course.code);
        writeString(out, course.title);
        out.write(reinterpret_cast<const char*>(&course.creditHours), sizeof(course.creditHours));
        writeComponent(out, course.mid);
        writeComponent(out, course.project);
        writeComponent(out, course.sendups);
        writeComponent(out, course.finals);
    }

    return out.good();
}

bool loadFromDat(const std::string& filename, Models::StudentProfile& profile) {
    std::ifstream in(filename, std::ios::binary);
    if (!in) return false;

    char magic[4] = {};
    uint32_t version = 0;
    if (!in.read(magic, sizeof(magic))) return false;
    if (std::string(magic, 4) != std::string(MAGIC, 4)) return false;
    if (!in.read(reinterpret_cast<char*>(&version), sizeof(version)) || version != FILE_VERSION) return false;

    if (!readString(in, profile.name)) return false;
    if (!readString(in, profile.studentId)) return false;
    if (!in.read(reinterpret_cast<char*>(&profile.currentSemester), sizeof(profile.currentSemester))) return false;
    if (!in.read(reinterpret_cast<char*>(&profile.plannedCourses), sizeof(profile.plannedCourses))) return false;
    if (!in.read(reinterpret_cast<char*>(&profile.previousCgpa), sizeof(profile.previousCgpa))) return false;
    if (!in.read(reinterpret_cast<char*>(&profile.previousCredits), sizeof(profile.previousCredits))) return false;
    if (!in.read(reinterpret_cast<char*>(&profile.targetCgpa), sizeof(profile.targetCgpa))) return false;
    if (!in.read(reinterpret_cast<char*>(&profile.scholarshipCgpa), sizeof(profile.scholarshipCgpa))) return false;

    uint32_t courseCount = 0;
    if (!in.read(reinterpret_cast<char*>(&courseCount), sizeof(courseCount)) || courseCount > 50) return false;

    profile.courses.clear();
    profile.courses.reserve(courseCount);

    for (uint32_t i = 0; i < courseCount; ++i) {
        Models::Course c;
        if (!readString(in, c.code)) return false;
        if (!readString(in, c.title)) return false;
        if (!in.read(reinterpret_cast<char*>(&c.creditHours), sizeof(c.creditHours))) return false;
        if (!readComponent(in, c.mid)) return false;
        if (!readComponent(in, c.project)) return false;
        if (!readComponent(in, c.sendups)) return false;
        if (!readComponent(in, c.finals)) return false;
        profile.courses.push_back(std::move(c));
    }

    return true;
}

Models::StudentProfile createDefaultSeedProfile() {
    Models::StudentProfile p;
    p.name = "Ayaan Siddiqui";
    p.studentId = "CS-2024-084";
    p.currentSemester = 4;
    p.plannedCourses = 4;
    p.previousCgpa = 3.56;
    p.previousCredits = 45;
    p.targetCgpa = 3.70;
    p.scholarshipCgpa = 3.50;

    // Course 1: Strong performance (Green)
    Models::Course c1;
    c1.code = "CS-204";
    c1.title = "Data Structures & Algorithms";
    c1.creditHours = 4;
    c1.mid     = {20.0, 88.0, true};
    c1.project = {20.0, 92.0, true};
    c1.sendups = {10.0, 85.0, true};
    c1.finals  = {50.0, 0.0, false};

    // Course 2: Borderline / At Risk (Yellow)
    Models::Course c2;
    c2.code = "CS-212";
    c2.title = "Operating Systems";
    c2.creditHours = 3;
    c2.mid     = {20.0, 64.0, true};
    c2.project = {20.0, 74.0, true};
    c2.sendups = {10.0, 68.0, true};
    c2.finals  = {50.0, 0.0, false};

    // Course 3: Critical / Severe Risk (Red)
    Models::Course c3;
    c3.code = "MT-208";
    c3.title = "Linear Algebra";
    c3.creditHours = 3;
    c3.mid     = {20.0, 42.0, true};
    c3.project = {20.0, 50.0, true};
    c3.sendups = {10.0, 45.0, true};
    c3.finals  = {50.0, 0.0, false};

    // Course 4: Moderate standing (Yellow/Green)
    Models::Course c4;
    c4.code = "SE-201";
    c4.title = "Software Engineering";
    c4.creditHours = 3;
    c4.mid     = {20.0, 78.0, true};
    c4.project = {20.0, 84.0, true};
    c4.sendups = {10.0, 0.0, false};
    c4.finals  = {50.0, 0.0, false};

    p.courses = {c1, c2, c3, c4};
    return p;
}

} // namespace Storage

// ============================================================================
// 3. GPA, SCHOLARSHIP & RISK CALCULATOR
// ============================================================================
namespace Calculator {

enum class RiskLevel {
    Safe,      // Green: comfortably on track
    AtRisk,    // Yellow: needs elevated effort in remaining assessments
    Critical   // Red: scholarship threshold breached / mathematically unattainable
};

struct CourseAnalysis {
    double currentStandingPct = 0.0;
    double projectedGpa = 0.0;
    double requiredFinalCoursePctForScholarship = 0.0;
    double requiredRemainingScorePctForScholarship = 0.0;
    double requiredRemainingScorePctForTarget = 0.0;
    bool scholarshipAchievable = true;
    bool targetAchievable = true;
    RiskLevel risk = RiskLevel::Safe;
    std::string statusNote;
};

struct SemesterSummary {
    int currentCredits = 0;
    double projectedSemesterGpa = 0.0;
    double projectedCumulativeCgpa = 0.0;
    double requiredSemesterGpaForScholarship = 0.0;
    double requiredSemesterGpaForTarget = 0.0;
    bool overallScholarshipSafe = true;
};

// Standard 4.0 GPA scale conversion
double percentToGradePoints(double pct) {
    if (pct >= 85.0) return 4.00;
    if (pct >= 80.0) return 3.70;
    if (pct >= 75.0) return 3.30;
    if (pct >= 70.0) return 3.00;
    if (pct >= 65.0) return 2.70;
    if (pct >= 61.0) return 2.30;
    if (pct >= 58.0) return 2.00;
    if (pct >= 55.0) return 1.70;
    if (pct >= 50.0) return 1.00;
    return 0.00;
}

// Inverse mapping: approximate course percentage needed to earn a given GPA
double gradePointsToRequiredPercent(double gpa) {
    if (gpa <= 0.00) return 0.0;
    if (gpa <= 1.00) return 50.0;
    if (gpa <= 1.70) return 55.0;
    if (gpa <= 2.00) return 58.0;
    if (gpa <= 2.30) return 61.0;
    if (gpa <= 2.70) return 65.0;
    if (gpa <= 3.00) return 70.0;
    if (gpa <= 3.30) return 75.0;
    if (gpa <= 3.70) return 80.0;
    if (gpa <= 4.00) return 85.0;
    return 101.0; // Beyond 4.00 scale
}

SemesterSummary evaluateSemester(const Models::StudentProfile& profile) {
    SemesterSummary sum;
    double totalWeightedGpa = 0.0;

    for (const auto& c : profile.courses) {
        sum.currentCredits += c.creditHours;
        double standing = (c.completedWeight() > 0.0) ? c.currentAveragePercent() : 80.0;
        totalWeightedGpa += percentToGradePoints(standing) * c.creditHours;
    }

    sum.projectedSemesterGpa = (sum.currentCredits > 0)
        ? (totalWeightedGpa / sum.currentCredits)
        : 0.0;

    if (profile.currentSemester <= 1 || profile.previousCredits <= 0) {
        sum.projectedCumulativeCgpa = sum.projectedSemesterGpa;
        sum.requiredSemesterGpaForScholarship = profile.scholarshipCgpa;
        sum.requiredSemesterGpaForTarget = profile.targetCgpa;
    } else {
        int totalCredits = profile.previousCredits + sum.currentCredits;
        double prevPoints = profile.previousCgpa * profile.previousCredits;
        sum.projectedCumulativeCgpa = (totalCredits > 0)
            ? ((prevPoints + totalWeightedGpa) / totalCredits)
            : profile.previousCgpa;

        if (sum.currentCredits > 0) {
            sum.requiredSemesterGpaForScholarship =
                ((profile.scholarshipCgpa * totalCredits) - prevPoints) / sum.currentCredits;
            sum.requiredSemesterGpaForTarget =
                ((profile.targetCgpa * totalCredits) - prevPoints) / sum.currentCredits;
        } else {
            sum.requiredSemesterGpaForScholarship = profile.scholarshipCgpa;
            sum.requiredSemesterGpaForTarget = profile.targetCgpa;
        }
    }

    sum.overallScholarshipSafe = (sum.projectedCumulativeCgpa >= profile.scholarshipCgpa);
    return sum;
}

CourseAnalysis analyzeCourse(const Models::Course& course, const SemesterSummary& semSummary) {
    CourseAnalysis res;
    res.currentStandingPct = course.currentAveragePercent();
    res.projectedGpa = percentToGradePoints(res.currentStandingPct);

    // Clamp required semester GPA to [0.0, 4.0] when finding per-course target percentage
    double effectiveReqGpa = std::clamp(semSummary.requiredSemesterGpaForScholarship, 0.0, 4.0);
    double effectiveTargetGpa = std::clamp(semSummary.requiredSemesterGpaForTarget, 0.0, 4.0);

    res.requiredFinalCoursePctForScholarship = gradePointsToRequiredPercent(effectiveReqGpa);
    double reqFinalTargetPct = gradePointsToRequiredPercent(effectiveTargetGpa);

    double remWeight = course.remainingWeight();
    double earned = course.earnedWeightedMarks();

    if (semSummary.requiredSemesterGpaForScholarship > 4.0) {
        res.scholarshipAchievable = false;
        res.requiredRemainingScorePctForScholarship = 101.0;
    } else if (remWeight <= 0.0) {
        res.scholarshipAchievable = (earned >= res.requiredFinalCoursePctForScholarship);
        res.requiredRemainingScorePctForScholarship = res.scholarshipAchievable ? 0.0 : 101.0;
    } else {
        double neededMarks = res.requiredFinalCoursePctForScholarship - earned;
        res.requiredRemainingScorePctForScholarship = (neededMarks / remWeight) * 100.0;
        res.scholarshipAchievable = (res.requiredRemainingScorePctForScholarship <= 100.0);
    }

    if (semSummary.requiredSemesterGpaForTarget > 4.0) {
        res.targetAchievable = false;
        res.requiredRemainingScorePctForTarget = 101.0;
    } else if (remWeight <= 0.0) {
        res.targetAchievable = (earned >= reqFinalTargetPct);
        res.requiredRemainingScorePctForTarget = res.targetAchievable ? 0.0 : 101.0;
    } else {
        double neededTargetMarks = reqFinalTargetPct - earned;
        res.requiredRemainingScorePctForTarget = (neededTargetMarks / remWeight) * 100.0;
        res.targetAchievable = (res.requiredRemainingScorePctForTarget <= 100.0);
    }

    // Determine Risk Classification
    if (!res.scholarshipAchievable || semSummary.requiredSemesterGpaForScholarship > 4.0) {
        res.risk = RiskLevel::Critical;
        res.statusNote = "SCHOLARSHIP LOST (Required remaining score exceeds 100%)";
    } else if (course.completedWeight() == 0.0) {
        res.risk = RiskLevel::Safe;
        res.statusNote = "PENDING (No assessments graded yet)";
    } else if (res.requiredRemainingScorePctForScholarship > 82.0 ||
               res.currentStandingPct < res.requiredFinalCoursePctForScholarship) {
        res.risk = RiskLevel::AtRisk;
        res.statusNote = "AT RISK (High score required in remaining assessments)";
    } else {
        res.risk = RiskLevel::Safe;
        res.statusNote = "ON TRACK (Comfortably meeting scholarship threshold)";
    }

    return res;
}

} // namespace Calculator

// ============================================================================
// 4. ANSI COLOR BAR GRAPH RENDERER
// ============================================================================
namespace Chart {

constexpr const char* RESET  = "\033[0m";
constexpr const char* BOLD   = "\033[1m";
constexpr const char* RED    = "\033[31m";
constexpr const char* GREEN  = "\033[32m";
constexpr const char* YELLOW = "\033[33m";
constexpr const char* CYAN   = "\033[36m";

void enableAnsiColors() {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) {
            SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    }
#endif
}

const char* colorForRisk(Calculator::RiskLevel risk) {
    switch (risk) {
        case Calculator::RiskLevel::Safe:     return GREEN;
        case Calculator::RiskLevel::AtRisk:   return YELLOW;
        case Calculator::RiskLevel::Critical: return RED;
    }
    return RESET;
}

void renderCourseProgressGraphs(const Models::StudentProfile& profile) {
    std::cout << "\n" << BOLD << CYAN
              << "========================================================================\n"
              << "                  COURSE PROGRESS & SCHOLARSHIP BAR GRAPH               \n"
              << "========================================================================"
              << RESET << "\n";

    std::cout << "Legend: "
              << GREEN  << "[###] Safe / Best Performance" << RESET << "  |  "
              << YELLOW << "[###] At Risk Warning"         << RESET << "  |  "
              << RED    << "[###] Scholarship Lost"        << RESET << "\n\n";

    if (profile.courses.empty()) {
        std::cout << "No courses added for this semester yet.\n";
        return;
    }

    auto semSummary = Calculator::evaluateSemester(profile);
    constexpr int BAR_WIDTH = 36;

    for (const auto& course : profile.courses) {
        auto analysis = Calculator::analyzeCourse(course, semSummary);
        const char* color = colorForRisk(analysis.risk);

        double pct = std::clamp(analysis.currentStandingPct, 0.0, 100.0);
        int filled = static_cast<int>(std::round((pct / 100.0) * BAR_WIDTH));

        std::cout << BOLD << std::left << std::setw(8) << course.code << RESET
                  << " | " << std::left << std::setw(26) << course.title.substr(0, 26)
                  << " [" << color;

        for (int i = 0; i < BAR_WIDTH; ++i) {
            std::cout << (i < filled ? '#' : '-');
        }

        std::cout << RESET << "] " << std::right << std::setw(5) << std::fixed
                  << std::setprecision(1) << pct << "%\n";

        std::cout << "         Status: " << color << analysis.statusNote << RESET << "\n";
        if (course.remainingWeight() > 0.0) {
            std::cout << "         Remaining Weight: " << std::fixed << std::setprecision(0)
                      << course.remainingWeight() << "% | Need avg "
                      << color << std::setprecision(1)
                      << std::max(0.0, analysis.requiredRemainingScorePctForScholarship)
                      << "%" << RESET << " on remaining to keep scholarship\n\n";
        } else {
            std::cout << "         All assessments completed (100% graded).\n\n";
        }
    }
}

} // namespace Chart

// ============================================================================
// 5. SAFE INPUT HELPERS
// ============================================================================
namespace Input {

void clearBuffer() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

int readInt(const std::string& prompt, int minVal, int maxVal) {
    int value = 0;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value && value >= minVal && value <= maxVal) {
            clearBuffer();
            return value;
        }
        std::cout << "Invalid input. Enter a whole number between "
                  << minVal << " and " << maxVal << ".\n";
        clearBuffer();
    }
}

double readDouble(const std::string& prompt, double minVal, double maxVal) {
    double value = 0.0;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value && value >= minVal && value <= maxVal) {
            clearBuffer();
            return value;
        }
        std::cout << "Invalid input. Enter a number between "
                  << minVal << " and " << maxVal << ".\n";
        clearBuffer();
    }
}

std::string readLine(const std::string& prompt, bool allowEmpty = false) {
    std::string line;
    while (true) {
        std::cout << prompt;
        std::getline(std::cin, line);
        if (!line.empty() || allowEmpty) {
            return line;
        }
        std::cout << "Input cannot be empty. Please try again.\n";
    }
}

bool readYesNo(const std::string& prompt) {
    while (true) {
        std::string ans = readLine(prompt + " (y/n): ");
        if (ans == "y" || ans == "Y" || ans == "yes" || ans == "YES") return true;
        if (ans == "n" || ans == "N" || ans == "no"  || ans == "NO")  return false;
        std::cout << "Please enter 'y' or 'n'.\n";
    }
}

} // namespace Input

// ============================================================================
// 6. APPLICATION CONTROLLER & MENU UI
// ============================================================================
namespace App {

const std::string DATA_FILE = "scholarship_tracker.dat";

void persist(const Models::StudentProfile& profile) {
    if (!Storage::saveToDat(DATA_FILE, profile)) {
        std::cout << Chart::RED << "[Warning] Could not save changes to "
                  << DATA_FILE << Chart::RESET << "\n";
    }
}

void viewProfileAndSummary(const Models::StudentProfile& profile) {
    auto sem = Calculator::evaluateSemester(profile);

    std::cout << "\n" << Chart::BOLD << Chart::CYAN
              << "========================================================================\n"
              << "                     STUDENT PROFILE & CGPA SUMMARY                     \n"
              << "========================================================================"
              << Chart::RESET << "\n";
    std::cout << "Name                  : " << profile.name << "\n"
              << "Student ID            : " << profile.studentId << "\n"
              << "Current Semester      : " << profile.currentSemester << "\n"
              << "Courses Planned/Added : " << profile.courses.size() << " / " << profile.plannedCourses << "\n";

    if (profile.currentSemester > 1) {
        std::cout << "Previous CGPA         : " << std::fixed << std::setprecision(2)
                  << profile.previousCgpa << " (" << profile.previousCredits << " prior credits)\n";
    } else {
        std::cout << "Previous CGPA         : N/A (First Semester)\n";
    }

    std::cout << "Target CGPA           : " << std::fixed << std::setprecision(2) << profile.targetCgpa << "\n"
              << "Scholarship Threshold : " << std::fixed << std::setprecision(2) << profile.scholarshipCgpa << "\n"
              << "------------------------------------------------------------------------\n"
              << "Current Sem Credits   : " << sem.currentCredits << "\n"
              << "Projected Sem GPA     : " << std::fixed << std::setprecision(2) << sem.projectedSemesterGpa << "\n"
              << "Projected Cum. CGPA   : "
              << (sem.overallScholarshipSafe ? Chart::GREEN : Chart::RED)
              << std::fixed << std::setprecision(2) << sem.projectedCumulativeCgpa << Chart::RESET << "\n"
              << "Min Sem GPA Needed    : " << std::fixed << std::setprecision(2)
              << std::max(0.0, sem.requiredSemesterGpaForScholarship) << " (for Scholarship) | "
              << std::max(0.0, sem.requiredSemesterGpaForTarget) << " (for Target)\n";
}

void editProfile(Models::StudentProfile& profile) {
    std::cout << "\n--- Edit Student Profile & Academic Targets ---\n";
    std::cout << "(Press Enter to keep current text values)\n";

    std::string newName = Input::readLine("Student Name [" + profile.name + "]: ", true);
    if (!newName.empty()) profile.name = newName;

    std::string newId = Input::readLine("Student ID [" + profile.studentId + "]: ", true);
    if (!newId.empty()) profile.studentId = newId;

    profile.currentSemester = Input::readInt("Current Semester (1-12): ", 1, 12);
    profile.plannedCourses  = Input::readInt("Number of courses taking this semester (1-10): ", 1, 10);

    if (profile.currentSemester > 1) {
        profile.previousCgpa    = Input::readDouble("Previous CGPA (0.00 - 4.00): ", 0.0, 4.0);
        profile.previousCredits = Input::readInt("Previous Completed Credit Hours (1 - 200): ", 1, 200);
    } else {
        profile.previousCgpa = 0.0;
        profile.previousCredits = 0;
    }

    profile.targetCgpa      = Input::readDouble("Target CGPA (0.00 - 4.00): ", 0.0, 4.0);
    profile.scholarshipCgpa = Input::readDouble("Scholarship Retention CGPA (0.00 - 4.00): ", 0.0, 4.0);

    persist(profile);
    std::cout << Chart::GREEN << "Profile updated and saved to " << DATA_FILE << "!\n" << Chart::RESET;
}

void configureCourseWeights(Models::Course& course) {
    std::cout << "Default weightage: Mid 20%, Project 20%, Sendups 10%, Finals 50%.\n";
    if (!Input::readYesNo("Do you want to customize the weightage distribution?")) {
        course.mid.weight     = 20.0;
        course.project.weight = 20.0;
        course.sendups.weight = 10.0;
        course.finals.weight  = 50.0;
        return;
    }

    while (true) {
        double wMid     = Input::readDouble("  Midterm weight (%): ", 0.0, 100.0);
        double wProj    = Input::readDouble("  Project weight (%): ", 0.0, 100.0);
        double wSendups = Input::readDouble("  Sendups weight (%): ", 0.0, 100.0);
        double wFinals  = Input::readDouble("  Finals weight (%): ", 0.0, 100.0);

        double sum = wMid + wProj + wSendups + wFinals;
        if (std::abs(sum - 100.0) < 0.001) {
            course.mid.weight     = wMid;
            course.project.weight = wProj;
            course.sendups.weight = wSendups;
            course.finals.weight  = wFinals;
            break;
        }
        std::cout << Chart::RED << "Total weightage must equal 100% (currently "
                  << sum << "%). Please re-enter.\n" << Chart::RESET;
    }
}

void enterComponentMarks(Models::Component& comp, const std::string& label) {
    if (comp.weight <= 0.0) {
        comp.completed = false;
        comp.score = 0.0;
        return;
    }
    if (Input::readYesNo("Has " + label + " (" + std::to_string(static_cast<int>(comp.weight)) + "%) been graded yet?")) {
        comp.score = Input::readDouble("  Enter " + label + " percentage score (0 - 100): ", 0.0, 100.0);
        comp.completed = true;
    } else {
        comp.score = 0.0;
        comp.completed = false;
    }
}

void addCourse(Models::StudentProfile& profile) {
    std::cout << "\n--- Add New Course ---\n";
    Models::Course c;
    c.code        = Input::readLine("Course Code (e.g., CS-301): ");
    c.title       = Input::readLine("Course Title (e.g., Database Systems): ");
    c.creditHours = Input::readInt("Credit Hours (1 - 6): ", 1, 6);

    configureCourseWeights(c);
    enterComponentMarks(c.mid, "Midterm");
    enterComponentMarks(c.project, "Project");
    enterComponentMarks(c.sendups, "Sendups");
    enterComponentMarks(c.finals, "Finals");

    profile.courses.push_back(std::move(c));
    persist(profile);
    std::cout << Chart::GREEN << "Course added and saved!\n" << Chart::RESET;
}

void editCourse(Models::StudentProfile& profile) {
    if (profile.courses.empty()) {
        std::cout << "No courses available to edit.\n";
        return;
    }

    std::cout << "\n--- Select Course to Edit ---\n";
    for (size_t i = 0; i < profile.courses.size(); ++i) {
        std::cout << (i + 1) << ". " << profile.courses[i].code
                  << " - " << profile.courses[i].title << "\n";
    }

    int idx = Input::readInt("Course number (0 to cancel): ", 0, static_cast<int>(profile.courses.size()));
    if (idx == 0) return;

    auto& c = profile.courses[static_cast<size_t>(idx - 1)];
    std::cout << "Editing " << c.code << " (" << c.title << ")\n";

    std::string newCode = Input::readLine("Course Code [" + c.code + "]: ", true);
    if (!newCode.empty()) c.code = newCode;

    std::string newTitle = Input::readLine("Course Title [" + c.title + "]: ", true);
    if (!newTitle.empty()) c.title = newTitle;

    c.creditHours = Input::readInt("Credit Hours (1 - 6): ", 1, 6);

    if (Input::readYesNo("Update weightage distribution?")) {
        configureCourseWeights(c);
    }
    if (Input::readYesNo("Update component marks/scores?")) {
        enterComponentMarks(c.mid, "Midterm");
        enterComponentMarks(c.project, "Project");
        enterComponentMarks(c.sendups, "Sendups");
        enterComponentMarks(c.finals, "Finals");
    }

    persist(profile);
    std::cout << Chart::GREEN << "Course updated and saved!\n" << Chart::RESET;
}

void removeCourse(Models::StudentProfile& profile) {
    if (profile.courses.empty()) {
        std::cout << "No courses available to remove.\n";
        return;
    }

    std::cout << "\n--- Select Course to Remove ---\n";
    for (size_t i = 0; i < profile.courses.size(); ++i) {
        std::cout << (i + 1) << ". " << profile.courses[i].code
                  << " - " << profile.courses[i].title << "\n";
    }

    int idx = Input::readInt("Course number (0 to cancel): ", 0, static_cast<int>(profile.courses.size()));
    if (idx == 0) return;

    profile.courses.erase(profile.courses.begin() + (idx - 1));
    persist(profile);
    std::cout << Chart::YELLOW << "Course removed and changes saved.\n" << Chart::RESET;
}

void showRiskAndTargetReport(const Models::StudentProfile& profile) {
    if (profile.courses.empty()) {
        std::cout << "\nNo courses enrolled yet. Add courses first.\n";
        return;
    }

    auto sem = Calculator::evaluateSemester(profile);

    std::cout << "\n" << Chart::BOLD << Chart::CYAN
              << "========================================================================\n"
              << "             AT-RISK COURSE REPORT & REQUIRED TARGET SCORES             \n"
              << "========================================================================"
              << Chart::RESET << "\n";

    std::cout << "Required Semester GPA to Retain Scholarship ("
              << std::fixed << std::setprecision(2) << profile.scholarshipCgpa << "): "
              << Chart::BOLD << std::max(0.0, sem.requiredSemesterGpaForScholarship) << Chart::RESET << "\n";
    std::cout << "Required Semester GPA to Hit Target ("
              << std::fixed << std::setprecision(2) << profile.targetCgpa << "):        "
              << Chart::BOLD << std::max(0.0, sem.requiredSemesterGpaForTarget) << Chart::RESET << "\n\n";

    for (const auto& c : profile.courses) {
        auto a = Calculator::analyzeCourse(c, sem);
        const char* color = Chart::colorForRisk(a.risk);

        std::cout << Chart::BOLD << c.code << " - " << c.title
                  << " (" << c.creditHours << " Cr. Hrs)" << Chart::RESET << "\n";

        std::cout << "  Weights : Mid " << c.mid.weight << "% | Proj " << c.project.weight
                  << "% | Sendups " << c.sendups.weight << "% | Finals " << c.finals.weight << "%\n";

        std::cout << "  Scores  : "
                  << "Mid="     << (c.mid.completed     ? std::to_string(static_cast<int>(c.mid.score)) + "%"     : "Pending") << ", "
                  << "Proj="    << (c.project.completed ? std::to_string(static_cast<int>(c.project.score)) + "%" : "Pending") << ", "
                  << "Sendups=" << (c.sendups.completed ? std::to_string(static_cast<int>(c.sendups.score)) + "%" : "Pending") << ", "
                  << "Finals="  << (c.finals.completed  ? std::to_string(static_cast<int>(c.finals.score)) + "%"  : "Pending") << "\n";

        std::cout << "  Earned  : " << std::fixed << std::setprecision(1)
                  << c.earnedWeightedMarks() << " / " << c.completedWeight()
                  << " weighted pts (" << a.currentStandingPct << "% avg so far)\n";

        std::cout << "  Status  : " << color << a.statusNote << Chart::RESET << "\n";

        if (c.remainingWeight() > 0.0) {
            std::cout << "  Target for Scholarship (" << a.requiredFinalCoursePctForScholarship << "% overall): ";
            if (a.scholarshipAchievable) {
                std::cout << color << "Need " << std::max(0.0, a.requiredRemainingScorePctForScholarship)
                          << "% average across remaining " << c.remainingWeight() << "% weightage"
                          << Chart::RESET << "\n";
            } else {
                std::cout << Chart::RED << "MATHEMATICALLY UNATTAINABLE (Max possible is "
                          << c.maxPossiblePercent() << "%)" << Chart::RESET << "\n";
            }

            std::cout << "  Target for Goal CGPA:                 ";
            if (a.targetAchievable) {
                std::cout << "Need " << std::max(0.0, a.requiredRemainingScorePctForTarget)
                          << "% average across remaining " << c.remainingWeight() << "% weightage\n";
            } else {
                std::cout << Chart::YELLOW << "Requires >100% on remaining weightage (Max possible: "
                          << c.maxPossiblePercent() << "%)" << Chart::RESET << "\n";
            }
        }
        std::cout << "------------------------------------------------------------------------\n";
    }
}

void run() {
    Chart::enableAnsiColors();

    Models::StudentProfile profile;
    if (Storage::loadFromDat(DATA_FILE, profile)) {
        std::cout << Chart::GREEN << "[Loaded existing profile from " << DATA_FILE << "]\n" << Chart::RESET;
    } else {
        profile = Storage::createDefaultSeedProfile();
        persist(profile);
        std::cout << Chart::CYAN << "[First run: Created default student profile in " << DATA_FILE << "]\n" << Chart::RESET;
    }

    while (true) {
        std::cout << "\n" << Chart::BOLD
                  << "==================== SCHOLARSHIP & CGPA TRACKER ====================\n"
                  << Chart::RESET
                  << "1. View Profile & CGPA Summary\n"
                  << "2. Edit Profile, Semester & Scholarship Thresholds\n"
                  << "3. View At-Risk Courses & Required Target Weightages\n"
                  << "4. View Color-Coded Course Progress Bar Graphs\n"
                  << "5. Add Course\n"
                  << "6. Edit Course (Weights / Marks)\n"
                  << "7. Remove Course\n"
                  << "8. Reset to Sample Seed Data\n"
                  << "0. Save & Exit\n";

        int choice = Input::readInt("Select an option: ", 0, 8);

        switch (choice) {
            case 1: viewProfileAndSummary(profile); break;
            case 2: editProfile(profile); break;
            case 3: showRiskAndTargetReport(profile); break;
            case 4: Chart::renderCourseProgressGraphs(profile); break;
            case 5: addCourse(profile); break;
            case 6: editCourse(profile); break;
            case 7: removeCourse(profile); break;
            case 8:
                if (Input::readYesNo("Overwrite current data with default sample profile?")) {
                    profile = Storage::createDefaultSeedProfile();
                    persist(profile);
                    std::cout << Chart::GREEN << "Reset to default sample data.\n" << Chart::RESET;
                }
                break;
            case 0:
                persist(profile);
                std::cout << "Data saved to " << DATA_FILE << ". Goodbye!\n";
                return;
        }
    }
}

} // namespace App

int main() {
    App::run();
    return 0;
}