// Academic Scholarship Retainer Program
// Single-file Win32 + GDI+ C++ GUI Application (No Qt)

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <objidl.h>
#include <commctrl.h>
#include <gdiplus.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#ifdef _MSC_VER
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")
#endif

// ============================================================================
// Data Structures (Structs & Enums)
// ============================================================================

struct AssessmentComponent {
    double weightage = 0.0;
    double obtained = 0.0;
    bool available = false;
};

struct Course {
    std::wstring code;
    std::wstring title;
    double creditHours = 3.0;

    AssessmentComponent mids{20.0, 0.0, false};
    AssessmentComponent sendups{10.0, 0.0, false};
    AssessmentComponent finals{50.0, 0.0, false};
    AssessmentComponent project{20.0, 0.0, false};

    double totalWeightage() const {
        return mids.weightage + sendups.weightage + finals.weightage + project.weightage;
    }

    double completedWeightage() const {
        double sum = 0.0;
        if (mids.available) sum += mids.weightage;
        if (sendups.available) sum += sendups.weightage;
        if (finals.available) sum += finals.weightage;
        if (project.available) sum += project.weightage;
        return sum;
    }

    double obtainedWeightage() const {
        double sum = 0.0;
        if (mids.available) sum += mids.obtained;
        if (sendups.available) sum += sendups.obtained;
        if (finals.available) sum += finals.obtained;
        if (project.available) sum += project.obtained;
        return sum;
    }

    double remainingWeightage() const {
        return std::max(0.0, totalWeightage() - completedWeightage());
    }

    bool hasAnyAvailable() const {
        return (mids.available && mids.weightage > 0.0) ||
               (sendups.available && sendups.weightage > 0.0) ||
               (finals.available && finals.weightage > 0.0) ||
               (project.available && project.weightage > 0.0);
    }

    double currentPacePct() const {
        double comp = completedWeightage();
        if (comp <= 0.0001) return 0.0;
        return std::clamp((obtainedWeightage() / comp) * 100.0, 0.0, 100.0);
    }

    double minPossiblePct() const {
        double tot = totalWeightage();
        if (tot <= 0.0001) return 0.0;
        return std::clamp((obtainedWeightage() / tot) * 100.0, 0.0, 100.0);
    }

    double maxPossiblePct() const {
        double tot = totalWeightage();
        if (tot <= 0.0001) return 0.0;
        return std::clamp(((obtainedWeightage() + remainingWeightage()) / tot) * 100.0, 0.0, 100.0);
    }

    double projectedPct(double fallbackPacePct) const {
        double tot = totalWeightage();
        if (tot <= 0.0001) return 0.0;
        double pace = hasAnyAvailable() ? currentPacePct() : fallbackPacePct;
        double projectedObtained = obtainedWeightage() + (pace / 100.0) * remainingWeightage();
        return std::clamp((projectedObtained / tot) * 100.0, 0.0, 100.0);
    }
};

struct StudentProfile {
    std::wstring name;
    std::wstring department;
    int currentSemester = 1;
    double prevCGPA = 0.0;
    double prevCreditHours = 0.0;
    double targetGPA = 3.50;
    double scholarshipThreshold = 3.00;
    std::vector<Course> courses;
};

enum class ScholarshipStatus {
    NoData,
    Pending,
    Safe,
    Risk,
    Lost
};

struct CourseAnalysis {
    std::wstring code;
    std::wstring title;
    double creditHours = 0.0;
    double totalWeight = 100.0;
    double completedWeight = 0.0;
    double obtainedWeight = 0.0;
    double remainingWeight = 0.0;
    double missedWeight = 0.0;
    double currentPacePct = 0.0;
    double minPct = 0.0;
    double projectedPct = 0.0;
    double maxPct = 0.0;
    double projectedGPA = 0.0;
    std::wstring projectedGrade;
    bool hasGraded = false;
};

struct AnalysisResult {
    ScholarshipStatus status = ScholarshipStatus::NoData;
    std::wstring statusLabel = L"NO DATA";
    std::wstring statusSummary;
    std::wstring statusDetail;

    double currentSemCredits = 0.0;
    double overallGradedRatio = 0.0; // 0..100%
    double gradedPacePct = 0.0;
    bool hasGradedAssessments = false;
    bool allAssessmentsGraded = false;

    double projectedSemGPA = 0.0;
    double minSemGPA = 0.0;
    double maxSemGPA = 0.0;

    double projectedCGPA = 0.0;
    double minCGPA = 0.0;
    double maxCGPA = 0.0;

    double requiredSemGPAForThreshold = 0.0;
    double requiredSemGPAForTarget = 0.0;

    std::vector<CourseAnalysis> courseAnalyses;
};

// ============================================================================
// String & Number Formatting Helpers
// ============================================================================

namespace Utils {

inline std::wstring trim(const std::wstring& s) {
    size_t start = s.find_first_not_of(L" \t\r\n");
    if (start == std::wstring::npos) return L"";
    size_t end = s.find_last_not_of(L" \t\r\n");
    return s.substr(start, end - start + 1);
}

inline std::wstring fmtDouble(double val, int decimals = 2) {
    std::wostringstream oss;
    oss << std::fixed << std::setprecision(decimals) << val;
    return oss.str();
}

inline bool parseDouble(const std::wstring& s, double& out) {
    std::wstring t = trim(s);
    if (t.empty()) return false;
    wchar_t* endPtr = nullptr;
    double v = std::wcstod(t.c_str(), &endPtr);
    if (endPtr == t.c_str() || *endPtr != L'\0' || std::isnan(v) || std::isinf(v)) {
        return false;
    }
    out = v;
    return true;
}

inline bool parseInt(const std::wstring& s, int& out) {
    std::wstring t = trim(s);
    if (t.empty()) return false;
    wchar_t* endPtr = nullptr;
    long v = std::wcstol(t.c_str(), &endPtr, 10);
    if (endPtr == t.c_str() || *endPtr != L'\0') {
        return false;
    }
    out = static_cast<int>(v);
    return true;
}

inline std::string wideToUtf8(const std::wstring& wstr) {
    if (wstr.empty()) return {};
    int size = WideCharToMultiByte(CP_UTF8, 0, wstr.data(), static_cast<int>(wstr.size()),
                                   nullptr, 0, nullptr, nullptr);
    std::string result(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wstr.data(), static_cast<int>(wstr.size()),
                        result.data(), size, nullptr, nullptr);
    return result;
}

inline std::wstring utf8ToWide(const std::string& str) {
    if (str.empty()) return {};
    int size = MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()),
                                   nullptr, 0);
    std::wstring result(size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()),
                        result.data(), size);
    return result;
}

inline std::wstring getWindowTextStr(HWND hwnd) {
    int len = GetWindowTextLengthW(hwnd);
    if (len <= 0) return L"";
    std::wstring buf(len + 1, L'\0');
    GetWindowTextW(hwnd, buf.data(), len + 1);
    buf.resize(len);
    return buf;
}

} // namespace Utils

// ============================================================================
// GradeCalculator Class: GPA Conversion & Scholarship Status Analysis
// ============================================================================

class GradeCalculator {
public:
    static double percentageToGPA(double pct) {
        if (pct >= 85.0) return 4.00;
        if (pct >= 80.0) return 3.67;
        if (pct >= 75.0) return 3.33;
        if (pct >= 70.0) return 3.00;
        if (pct >= 65.0) return 2.67;
        if (pct >= 60.0) return 2.33;
        if (pct >= 55.0) return 2.00;
        if (pct >= 50.0) return 1.67;
        return 0.00;
    }

    static std::wstring percentageToLetter(double pct) {
        if (pct >= 85.0) return L"A";
        if (pct >= 80.0) return L"A-";
        if (pct >= 75.0) return L"B+";
        if (pct >= 70.0) return L"B";
        if (pct >= 65.0) return L"B-";
        if (pct >= 60.0) return L"C+";
        if (pct >= 55.0) return L"C";
        if (pct >= 50.0) return L"C-";
        return L"F";
    }

    static double gpaToApproxPct(double gpa) {
        if (gpa >= 4.00) return 88.0;
        if (gpa >= 3.67) return 82.0;
        if (gpa >= 3.33) return 77.0;
        if (gpa >= 3.00) return 72.0;
        if (gpa >= 2.67) return 67.0;
        if (gpa >= 2.33) return 62.0;
        if (gpa >= 2.00) return 57.0;
        if (gpa >= 1.67) return 52.0;
        return 40.0;
    }

    static AnalysisResult analyze(const StudentProfile& profile) {
        AnalysisResult res;

        if (profile.name.empty()) {
            res.status = ScholarshipStatus::NoData;
            res.statusLabel = L"NO PROFILE";
            res.statusSummary = L"Create a student profile to begin.";
            res.statusDetail = L"Go to the Student Profile tab to add your academic details.";
            return res;
        }

        if (profile.courses.empty()) {
            res.status = ScholarshipStatus::NoData;
            res.statusLabel = L"NO COURSES";
            res.statusSummary = L"Add at least one course for analysis.";
            res.statusDetail = L"Go to the Courses & Assessments tab to add courses and marks.";
            if (profile.currentSemester > 1 && profile.prevCreditHours > 0.0) {
                res.projectedCGPA = profile.prevCGPA;
                res.minCGPA = profile.prevCGPA;
                res.maxCGPA = profile.prevCGPA;
            }
            return res;
        }

        // Compute aggregate pace across graded assessments in this semester
        double totalCompletedW = 0.0;
        double totalObtainedW = 0.0;
        double totalPossibleW = 0.0;
        double totalSemCredits = 0.0;

        for (const auto& c : profile.courses) {
            totalSemCredits += c.creditHours;
            totalPossibleW += c.totalWeightage();
            totalCompletedW += c.completedWeightage();
            totalObtainedW += c.obtainedWeightage();
        }

        res.currentSemCredits = totalSemCredits;
        res.hasGradedAssessments = (totalCompletedW > 0.0001);
        res.allAssessmentsGraded = (totalPossibleW > 0.0 && std::abs(totalCompletedW - totalPossibleW) < 0.01);
        res.overallGradedRatio = (totalPossibleW > 0.0) ? (totalCompletedW / totalPossibleW) * 100.0 : 0.0;

        double fallbackPace = 0.0;
        if (res.hasGradedAssessments) {
            res.gradedPacePct = std::clamp((totalObtainedW / totalCompletedW) * 100.0, 0.0, 100.0);
            fallbackPace = res.gradedPacePct;
        } else if (profile.currentSemester > 1 && profile.prevCreditHours > 0.0) {
            fallbackPace = gpaToApproxPct(profile.prevCGPA);
            res.gradedPacePct = fallbackPace;
        } else {
            fallbackPace = 75.0; // neutral prior when no grades at all in sem 1
            res.gradedPacePct = 0.0;
        }

        double weightedProjGPA = 0.0;
        double weightedMinGPA = 0.0;
        double weightedMaxGPA = 0.0;

        for (const auto& c : profile.courses) {
            CourseAnalysis ca;
            ca.code = c.code;
            ca.title = c.title;
            ca.creditHours = c.creditHours;
            ca.totalWeight = c.totalWeightage();
            ca.completedWeight = c.completedWeightage();
            ca.obtainedWeight = c.obtainedWeightage();
            ca.remainingWeight = c.remainingWeightage();
            ca.missedWeight = std::max(0.0, ca.completedWeight - ca.obtainedWeight);
            ca.hasGraded = c.hasAnyAvailable();
            ca.currentPacePct = c.currentPacePct();
            ca.minPct = c.minPossiblePct();
            ca.maxPct = c.maxPossiblePct();
            ca.projectedPct = c.projectedPct(fallbackPace);
            ca.projectedGPA = percentageToGPA(ca.projectedPct);
            ca.projectedGrade = percentageToLetter(ca.projectedPct);

            weightedProjGPA += ca.projectedGPA * c.creditHours;
            weightedMinGPA += percentageToGPA(ca.minPct) * c.creditHours;
            weightedMaxGPA += percentageToGPA(ca.maxPct) * c.creditHours;

            res.courseAnalyses.push_back(ca);
        }

        if (totalSemCredits > 0.0) {
            res.projectedSemGPA = weightedProjGPA / totalSemCredits;
            res.minSemGPA = weightedMinGPA / totalSemCredits;
            res.maxSemGPA = weightedMaxGPA / totalSemCredits;
        }

        const bool hasPrevious = (profile.currentSemester > 1 && profile.prevCreditHours > 0.0);
        if (hasPrevious) {
            double totalCredits = profile.prevCreditHours + totalSemCredits;
            res.projectedCGPA = (profile.prevCGPA * profile.prevCreditHours + res.projectedSemGPA * totalSemCredits) / totalCredits;
            res.minCGPA = (profile.prevCGPA * profile.prevCreditHours + res.minSemGPA * totalSemCredits) / totalCredits;
            res.maxCGPA = (profile.prevCGPA * profile.prevCreditHours + res.maxSemGPA * totalSemCredits) / totalCredits;

            if (totalSemCredits > 0.0) {
                res.requiredSemGPAForThreshold =
                    (profile.scholarshipThreshold * totalCredits - profile.prevCGPA * profile.prevCreditHours) / totalSemCredits;
                res.requiredSemGPAForTarget =
                    (profile.targetGPA * totalCredits - profile.prevCGPA * profile.prevCreditHours) / totalSemCredits;
            }
        } else {
            res.projectedCGPA = res.projectedSemGPA;
            res.minCGPA = res.minSemGPA;
            res.maxCGPA = res.maxSemGPA;
            res.requiredSemGPAForThreshold = profile.scholarshipThreshold;
            res.requiredSemGPAForTarget = profile.targetGPA;
        }

        double thresh = profile.scholarshipThreshold;

        // If Semester 1 and zero assessments entered yet
        if (!res.hasGradedAssessments && !hasPrevious) {
            res.status = ScholarshipStatus::Pending;
            res.statusLabel = L"PENDING";
            res.statusSummary = L"No obtained marks entered yet.";
            res.statusDetail = L"Mark at least one assessment as available in Courses to project your status.";
            return res;
        }

        // Determine Safe / Risk / Lost
        constexpr double kSafeBuffer = 0.15;

        if (res.maxCGPA + 1e-6 < thresh || (res.allAssessmentsGraded && res.projectedCGPA + 1e-6 < thresh)) {
            res.status = ScholarshipStatus::Lost;
            res.statusLabel = L"LOST";
            if (res.allAssessmentsGraded) {
                res.statusSummary = L"All assessments are graded and CGPA (" + Utils::fmtDouble(res.projectedCGPA) +
                                    L") is below threshold (" + Utils::fmtDouble(thresh) + L").";
                res.statusDetail = L"Final projected CGPA falls short by " + Utils::fmtDouble(thresh - res.projectedCGPA) + L" GPA points.";
            } else {
                res.statusSummary = L"Max possible CGPA (" + Utils::fmtDouble(res.maxCGPA) +
                                    L") cannot reach threshold (" + Utils::fmtDouble(thresh) + L").";
                res.statusDetail = L"Even scoring 100% in all remaining assessments cannot retain the scholarship.";
            }
        } else if (res.minCGPA >= thresh - 1e-6 || res.projectedCGPA >= thresh + kSafeBuffer) {
            res.status = ScholarshipStatus::Safe;
            res.statusLabel = L"SAFE";
            if (res.minCGPA >= thresh - 1e-6) {
                res.statusSummary = L"Scholarship guaranteed! Minimum possible CGPA is " + Utils::fmtDouble(res.minCGPA) + L".";
                res.statusDetail = L"Your worst-case CGPA already meets or exceeds the " + Utils::fmtDouble(thresh) + L" threshold.";
            } else {
                res.statusSummary = L"On track! Projected CGPA (" + Utils::fmtDouble(res.projectedCGPA) +
                                    L") is comfortably above " + Utils::fmtDouble(thresh) + L".";
                res.statusDetail = L"Safety margin of +" + Utils::fmtDouble(res.projectedCGPA - thresh) +
                                   L" above threshold. Keep up the current pace!";
            }
        } else {
            res.status = ScholarshipStatus::Risk;
            res.statusLabel = L"RISK";
            if (res.projectedCGPA < thresh) {
                res.statusSummary = L"Below threshold (" + Utils::fmtDouble(res.projectedCGPA) +
                                    L" < " + Utils::fmtDouble(thresh) + L"), but still recoverable!";
                res.statusDetail = L"Max possible CGPA is " + Utils::fmtDouble(res.maxCGPA) +
                                   L". You need strong scores in remaining assessments.";
            } else {
                res.statusSummary = L"Borderline! Projected CGPA (" + Utils::fmtDouble(res.projectedCGPA) +
                                    L") is close to threshold (" + Utils::fmtDouble(thresh) + L").";
                res.statusDetail = L"Margin is only +" + Utils::fmtDouble(res.projectedCGPA - thresh) +
                                   L" (below 0.15 safety buffer). A small drop risks the scholarship.";
            }
        }

        return res;
    }
};

// ============================================================================
// DataManager Class: Single .dat Persistence via std::fstream
// ============================================================================

class DataManager {
private:
    static constexpr uint32_t kMagic = 0x50525341; // 'ASRP'
    static constexpr uint32_t kVersion = 1;

    static void writeString(std::fstream& fs, const std::wstring& ws) {
        std::string utf8 = Utils::wideToUtf8(ws);
        uint32_t len = static_cast<uint32_t>(utf8.size());
        fs.write(reinterpret_cast<const char*>(&len), sizeof(len));
        if (len > 0) {
            fs.write(utf8.data(), len);
        }
    }

    static bool readString(std::fstream& fs, std::wstring& ws) {
        uint32_t len = 0;
        fs.read(reinterpret_cast<char*>(&len), sizeof(len));
        if (!fs || len > 100000) return false;
        if (len == 0) {
            ws.clear();
            return true;
        }
        std::string utf8(len, '\0');
        fs.read(utf8.data(), len);
        if (!fs) return false;
        ws = Utils::utf8ToWide(utf8);
        return true;
    }

    static void writeComponent(std::fstream& fs, const AssessmentComponent& comp) {
        fs.write(reinterpret_cast<const char*>(&comp.weightage), sizeof(comp.weightage));
        fs.write(reinterpret_cast<const char*>(&comp.obtained), sizeof(comp.obtained));
        uint8_t avail = comp.available ? 1 : 0;
        fs.write(reinterpret_cast<const char*>(&avail), sizeof(avail));
    }

    static bool readComponent(std::fstream& fs, AssessmentComponent& comp) {
        fs.read(reinterpret_cast<char*>(&comp.weightage), sizeof(comp.weightage));
        fs.read(reinterpret_cast<char*>(&comp.obtained), sizeof(comp.obtained));
        uint8_t avail = 0;
        fs.read(reinterpret_cast<char*>(&avail), sizeof(avail));
        comp.available = (avail != 0);
        return static_cast<bool>(fs);
    }

public:
    static std::wstring getDefaultDataPath() {
        wchar_t exePath[MAX_PATH] = {0};
        DWORD len = GetModuleFileNameW(nullptr, exePath, MAX_PATH);
        if (len > 0 && len < MAX_PATH) {
            std::wstring dir(exePath);
            size_t slash = dir.find_last_of(L"\\/");
            if (slash != std::wstring::npos) {
                return dir.substr(0, slash + 1) + L"scholarship_data.dat";
            }
        }
        return L"scholarship_data.dat";
    }

    static bool save(const std::wstring& path, const std::vector<StudentProfile>& profiles, int activeIndex) {
        std::fstream fs(std::filesystem::path(path), std::ios::out | std::ios::binary | std::ios::trunc);
        if (!fs.is_open()) {
            return false;
        }

        uint32_t magic = kMagic;
        uint32_t version = kVersion;
        int32_t activeIdx = static_cast<int32_t>(activeIndex);
        uint32_t profileCount = static_cast<uint32_t>(profiles.size());

        fs.write(reinterpret_cast<const char*>(&magic), sizeof(magic));
        fs.write(reinterpret_cast<const char*>(&version), sizeof(version));
        fs.write(reinterpret_cast<const char*>(&activeIdx), sizeof(activeIdx));
        fs.write(reinterpret_cast<const char*>(&profileCount), sizeof(profileCount));

        for (const auto& p : profiles) {
            writeString(fs, p.name);
            writeString(fs, p.department);
            int32_t sem = static_cast<int32_t>(p.currentSemester);
            fs.write(reinterpret_cast<const char*>(&sem), sizeof(sem));
            fs.write(reinterpret_cast<const char*>(&p.prevCGPA), sizeof(p.prevCGPA));
            fs.write(reinterpret_cast<const char*>(&p.prevCreditHours), sizeof(p.prevCreditHours));
            fs.write(reinterpret_cast<const char*>(&p.targetGPA), sizeof(p.targetGPA));
            fs.write(reinterpret_cast<const char*>(&p.scholarshipThreshold), sizeof(p.scholarshipThreshold));

            uint32_t courseCount = static_cast<uint32_t>(p.courses.size());
            fs.write(reinterpret_cast<const char*>(&courseCount), sizeof(courseCount));

            for (const auto& c : p.courses) {
                writeString(fs, c.code);
                writeString(fs, c.title);
                fs.write(reinterpret_cast<const char*>(&c.creditHours), sizeof(c.creditHours));
                writeComponent(fs, c.mids);
                writeComponent(fs, c.sendups);
                writeComponent(fs, c.finals);
                writeComponent(fs, c.project);
            }
        }

        fs.flush();
        bool ok = static_cast<bool>(fs);
        fs.close();
        return ok;
    }

    static bool load(const std::wstring& path, std::vector<StudentProfile>& profiles, int& activeIndex) {
        std::fstream fs(std::filesystem::path(path), std::ios::in | std::ios::binary);
        if (!fs.is_open()) {
            return false;
        }

        uint32_t magic = 0;
        uint32_t version = 0;
        int32_t activeIdx = 0;
        uint32_t profileCount = 0;

        fs.read(reinterpret_cast<char*>(&magic), sizeof(magic));
        fs.read(reinterpret_cast<char*>(&version), sizeof(version));
        fs.read(reinterpret_cast<char*>(&activeIdx), sizeof(activeIdx));
        fs.read(reinterpret_cast<char*>(&profileCount), sizeof(profileCount));

        if (!fs || magic != kMagic || version != kVersion || profileCount > 1000) {
            return false;
        }

        std::vector<StudentProfile> loaded;
        loaded.reserve(profileCount);

        for (uint32_t i = 0; i < profileCount; ++i) {
            StudentProfile p;
            if (!readString(fs, p.name)) return false;
            if (!readString(fs, p.department)) return false;

            int32_t sem = 1;
            fs.read(reinterpret_cast<char*>(&sem), sizeof(sem));
            p.currentSemester = sem;
            fs.read(reinterpret_cast<char*>(&p.prevCGPA), sizeof(p.prevCGPA));
            fs.read(reinterpret_cast<char*>(&p.prevCreditHours), sizeof(p.prevCreditHours));
            fs.read(reinterpret_cast<char*>(&p.targetGPA), sizeof(p.targetGPA));
            fs.read(reinterpret_cast<char*>(&p.scholarshipThreshold), sizeof(p.scholarshipThreshold));
            if (!fs) return false;

            uint32_t courseCount = 0;
            fs.read(reinterpret_cast<char*>(&courseCount), sizeof(courseCount));
            if (!fs || courseCount > 500) return false;

            p.courses.reserve(courseCount);
            for (uint32_t j = 0; j < courseCount; ++j) {
                Course c;
                if (!readString(fs, c.code)) return false;
                if (!readString(fs, c.title)) return false;
                fs.read(reinterpret_cast<char*>(&c.creditHours), sizeof(c.creditHours));
                if (!readComponent(fs, c.mids)) return false;
                if (!readComponent(fs, c.sendups)) return false;
                if (!readComponent(fs, c.finals)) return false;
                if (!readComponent(fs, c.project)) return false;
                p.courses.push_back(std::move(c));
            }
            loaded.push_back(std::move(p));
        }

        profiles = std::move(loaded);
        if (profiles.empty()) {
            activeIndex = -1;
        } else {
            activeIndex = std::clamp(static_cast<int>(activeIdx), 0, static_cast<int>(profiles.size()) - 1);
        }
        fs.close();
        return true;
    }
};

// ============================================================================
// Win32 Control IDs & Theme Palette
// ============================================================================

enum ControlId {
    // Header controls
    IDC_COMBO_PROFILE = 101,
    IDC_BTN_NEW_PROFILE,
    IDC_BTN_SAVE_ALL,

    // Tab buttons
    IDC_TAB_DASHBOARD = 110,
    IDC_TAB_PROFILE,
    IDC_TAB_COURSES,

    // Profile form controls
    IDC_EDIT_NAME = 201,
    IDC_EDIT_DEPT,
    IDC_EDIT_SEMESTER,
    IDC_EDIT_PREV_CGPA,
    IDC_EDIT_PREV_CREDITS,
    IDC_EDIT_TARGET_GPA,
    IDC_EDIT_THRESHOLD,
    IDC_LBL_PREV_NOTE,
    IDC_BTN_SAVE_PROFILE,
    IDC_BTN_DELETE_PROFILE,

    // Courses form controls
    IDC_LIST_COURSES = 301,
    IDC_EDIT_C_CODE,
    IDC_EDIT_C_TITLE,
    IDC_EDIT_C_CREDITS,

    IDC_EDIT_W_MIDS,
    IDC_EDIT_W_SENDUPS,
    IDC_EDIT_W_FINALS,
    IDC_EDIT_W_PROJECT,

    IDC_CHK_AVAIL_MIDS,
    IDC_CHK_AVAIL_SENDUPS,
    IDC_CHK_AVAIL_FINALS,
    IDC_CHK_AVAIL_PROJECT,

    IDC_EDIT_OBT_MIDS,
    IDC_EDIT_OBT_SENDUPS,
    IDC_EDIT_OBT_FINALS,
    IDC_EDIT_OBT_PROJECT,

    IDC_LBL_COURSE_SUMMARY,
    IDC_BTN_ADD_COURSE,
    IDC_BTN_UPDATE_COURSE,
    IDC_BTN_DELETE_COURSE,
    IDC_BTN_RESET_COURSE_FORM,

    // Labels stored for show/hide
    IDC_LBL_FIRST = 400
};

// ============================================================================
// ScholarshipApp Class: Main Window, Layout, GDI+ Charts, Event Handling
// ============================================================================

class ScholarshipApp {
private:
    HINSTANCE hInst = nullptr;
    HWND hwndMain = nullptr;
    float dpiScale = 1.0f;

    // App State
    std::vector<StudentProfile> profiles;
    int activeProfileIndex = -1;
    int selectedCourseIndex = -1;
    int activeTab = 0; // 0: Dashboard, 1: Profile, 2: Courses
    bool creatingNewProfile = false;
    bool isUpdatingUI = false;
    bool hasUnsavedChanges = false;
    std::wstring dataFilePath;
    std::wstring statusMessage = L"Ready";
    AnalysisResult currentAnalysis;

    // Fonts & Brushes
    HFONT hFontTitle = nullptr;
    HFONT hFontSubtitle = nullptr;
    HFONT hFontCardTitle = nullptr;
    HFONT hFontBody = nullptr;
    HFONT hFontBodyBold = nullptr;
    HFONT hFontSmall = nullptr;
    HBRUSH hBrushBg = nullptr;
    HBRUSH hBrushWhite = nullptr;

    // Header & Tab Controls
    HWND hComboProfile = nullptr;
    HWND hBtnNewProfile = nullptr;
    HWND hBtnSaveAll = nullptr;
    HWND hTabDashboard = nullptr;
    HWND hTabProfile = nullptr;
    HWND hTabCourses = nullptr;

    // Profile Controls
    std::vector<HWND> profileTabControls;
    HWND hEditName = nullptr;
    HWND hEditDept = nullptr;
    HWND hEditSemester = nullptr;
    HWND hEditPrevCGPA = nullptr;
    HWND hEditPrevCredits = nullptr;
    HWND hEditTargetGPA = nullptr;
    HWND hEditThreshold = nullptr;
    HWND hLblPrevNote = nullptr;
    HWND hBtnSaveProfile = nullptr;
    HWND hBtnDeleteProfile = nullptr;

    // Courses Controls
    std::vector<HWND> coursesTabControls;
    HWND hListCourses = nullptr;
    HWND hEditCCode = nullptr;
    HWND hEditCTitle = nullptr;
    HWND hEditCCredits = nullptr;

    HWND hEditWMids = nullptr;
    HWND hEditWSendups = nullptr;
    HWND hEditWFinals = nullptr;
    HWND hEditWProject = nullptr;

    HWND hChkMids = nullptr;
    HWND hChkSendups = nullptr;
    HWND hChkFinals = nullptr;
    HWND hChkProject = nullptr;

    HWND hEditObtMids = nullptr;
    HWND hEditObtSendups = nullptr;
    HWND hEditObtFinals = nullptr;
    HWND hEditObtProject = nullptr;

    HWND hLblCourseSummary = nullptr;
    HWND hBtnAddCourse = nullptr;
    HWND hBtnUpdateCourse = nullptr;
    HWND hBtnDeleteCourse = nullptr;
    HWND hBtnResetCourseForm = nullptr;

    // Coordinate DPI scaling helper
    int S(int px) const {
        return static_cast<int>(std::lround(px * dpiScale));
    }

    static Gdiplus::Color statusGdiColor(ScholarshipStatus st) {
        switch (st) {
            case ScholarshipStatus::Safe:    return Gdiplus::Color(255, 16, 185, 129);  // Emerald
            case ScholarshipStatus::Risk:    return Gdiplus::Color(255, 245, 158, 11);  // Amber
            case ScholarshipStatus::Lost:    return Gdiplus::Color(255, 239, 68, 68);   // Red
            case ScholarshipStatus::Pending: return Gdiplus::Color(255, 59, 130, 246);  // Blue
            default:                         return Gdiplus::Color(255, 100, 116, 139); // Slate
        }
    }

    static Gdiplus::Color statusBgGdiColor(ScholarshipStatus st) {
        switch (st) {
            case ScholarshipStatus::Safe:    return Gdiplus::Color(255, 209, 250, 229);
            case ScholarshipStatus::Risk:    return Gdiplus::Color(255, 254, 243, 199);
            case ScholarshipStatus::Lost:    return Gdiplus::Color(255, 254, 226, 226);
            case ScholarshipStatus::Pending: return Gdiplus::Color(255, 219, 234, 254);
            default:                         return Gdiplus::Color(255, 241, 245, 249);
        }
    }

    HWND makeLabel(const wchar_t* text, int id, HFONT font, std::vector<HWND>* group = nullptr) {
        HWND h = CreateWindowExW(0, L"STATIC", text, WS_CHILD | SS_LEFT | SS_NOPREFIX,
                                 0, 0, 10, 10, hwndMain, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), hInst, nullptr);
        SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
        if (group) group->push_back(h);
        return h;
    }

    HWND makeEdit(const wchar_t* text, int id, DWORD extraStyle, std::vector<HWND>* group = nullptr) {
        HWND h = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", text,
                                 WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL | extraStyle,
                                 0, 0, 10, 10, hwndMain, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), hInst, nullptr);
        SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(hFontBody), TRUE);
        if (group) group->push_back(h);
        return h;
    }

    HWND makeButton(const wchar_t* text, int id, std::vector<HWND>* group = nullptr) {
        HWND h = CreateWindowExW(0, L"BUTTON", text,
                                 WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
                                 0, 0, 10, 10, hwndMain, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), hInst, nullptr);
        SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(hFontBodyBold), TRUE);
        if (group) group->push_back(h);
        return h;
    }

    HWND makeCheck(const wchar_t* text, int id, std::vector<HWND>* group = nullptr) {
        HWND h = CreateWindowExW(0, L"BUTTON", text,
                                 WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX,
                                 0, 0, 10, 10, hwndMain, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), hInst, nullptr);
        SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(hFontBody), TRUE);
        if (group) group->push_back(h);
        return h;
    }

    void initResources() {
        HDC hdc = GetDC(hwndMain);
        dpiScale = GetDeviceCaps(hdc, LOGPIXELSX) / 96.0f;
        ReleaseDC(hwndMain, hdc);

        auto createFont = [&](int heightPt, int weight, const wchar_t* face) {
            return CreateFontW(-S(heightPt), 0, 0, 0, weight, FALSE, FALSE, FALSE,
                               DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                               CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, face);
        };

        hFontTitle     = createFont(20, FW_BOLD, L"Segoe UI");
        hFontSubtitle  = createFont(12, FW_NORMAL, L"Segoe UI");
        hFontCardTitle = createFont(16, FW_SEMIBOLD, L"Segoe UI");
        hFontBody      = createFont(14, FW_NORMAL, L"Segoe UI");
        hFontBodyBold  = createFont(14, FW_SEMIBOLD, L"Segoe UI");
        hFontSmall     = createFont(12, FW_NORMAL, L"Segoe UI");

        hBrushBg    = CreateSolidBrush(RGB(241, 245, 249));
        hBrushWhite = CreateSolidBrush(RGB(255, 255, 255));
    }

    void createControls() {
        int nextLblId = IDC_LBL_FIRST;

        // Header controls (always visible)
        hComboProfile = CreateWindowExW(0, L"COMBOBOX", nullptr,
                                        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                                        0, 0, 10, 10, hwndMain, reinterpret_cast<HMENU>(IDC_COMBO_PROFILE), hInst, nullptr);
        SendMessageW(hComboProfile, WM_SETFONT, reinterpret_cast<WPARAM>(hFontBody), TRUE);

        hBtnNewProfile = makeButton(L"+ New Profile", IDC_BTN_NEW_PROFILE);
        ShowWindow(hBtnNewProfile, SW_SHOW);

        hBtnSaveAll = makeButton(L"Save Data", IDC_BTN_SAVE_ALL);
        ShowWindow(hBtnSaveAll, SW_SHOW);

        // Tab buttons (always visible)
        hTabDashboard = makeButton(L"Dashboard & Charts", IDC_TAB_DASHBOARD);
        hTabProfile   = makeButton(L"Student Profile", IDC_TAB_PROFILE);
        hTabCourses   = makeButton(L"Courses & Assessments", IDC_TAB_COURSES);
        ShowWindow(hTabDashboard, SW_SHOW);
        ShowWindow(hTabProfile, SW_SHOW);
        ShowWindow(hTabCourses, SW_SHOW);

        // ---------------- Profile Tab Controls ----------------
        makeLabel(L"Full Name:", nextLblId++, hFontBodyBold, &profileTabControls);
        hEditName = makeEdit(L"", IDC_EDIT_NAME, 0, &profileTabControls);

        makeLabel(L"Department:", nextLblId++, hFontBodyBold, &profileTabControls);
        hEditDept = makeEdit(L"", IDC_EDIT_DEPT, 0, &profileTabControls);

        makeLabel(L"Current Semester:", nextLblId++, hFontBodyBold, &profileTabControls);
        hEditSemester = makeEdit(L"1", IDC_EDIT_SEMESTER, ES_NUMBER, &profileTabControls);

        makeLabel(L"Previous CGPA:", nextLblId++, hFontBodyBold, &profileTabControls);
        hEditPrevCGPA = makeEdit(L"0.00", IDC_EDIT_PREV_CGPA, 0, &profileTabControls);

        makeLabel(L"Previous Credit Hours:", nextLblId++, hFontBodyBold, &profileTabControls);
        hEditPrevCredits = makeEdit(L"0", IDC_EDIT_PREV_CREDITS, 0, &profileTabControls);

        hLblPrevNote = makeLabel(L"(Previous CGPA & credit hours apply only when Current Semester > 1)",
                                 IDC_LBL_PREV_NOTE, hFontSmall, &profileTabControls);

        makeLabel(L"Target GPA (0.0 - 4.0):", nextLblId++, hFontBodyBold, &profileTabControls);
        hEditTargetGPA = makeEdit(L"3.50", IDC_EDIT_TARGET_GPA, 0, &profileTabControls);

        makeLabel(L"Scholarship Threshold (default 3.0):", nextLblId++, hFontBodyBold, &profileTabControls);
        hEditThreshold = makeEdit(L"3.00", IDC_EDIT_THRESHOLD, 0, &profileTabControls);

        hBtnSaveProfile   = makeButton(L"Save / Update Profile", IDC_BTN_SAVE_PROFILE, &profileTabControls);
        hBtnDeleteProfile = makeButton(L"Delete Profile", IDC_BTN_DELETE_PROFILE, &profileTabControls);

        // ---------------- Courses Tab Controls ----------------
        hListCourses = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                                       WS_CHILD | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                                       0, 0, 10, 10, hwndMain, reinterpret_cast<HMENU>(IDC_LIST_COURSES), hInst, nullptr);
        SendMessageW(hListCourses, WM_SETFONT, reinterpret_cast<WPARAM>(hFontBody), TRUE);
        ListView_SetExtendedListViewStyle(hListCourses, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
        coursesTabControls.push_back(hListCourses);

        auto addCol = [&](int idx, const wchar_t* text, int width) {
            LVCOLUMNW col{};
            col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
            col.pszText = const_cast<wchar_t*>(text);
            col.cx = S(width);
            col.iSubItem = idx;
            SendMessageW(hListCourses, LVM_INSERTCOLUMNW, idx, reinterpret_cast<LPARAM>(&col));
        };
        addCol(0, L"Code", 70);
        addCol(1, L"Course Title", 142);
        addCol(2, L"Cr", 34);
        addCol(3, L"Dist (M/S/F/P)", 96);
        addCol(4, L"Obt / Graded", 84);
        addCol(5, L"Proj %", 58);
        addCol(6, L"GPA", 68);

        makeLabel(L"Course Code:", nextLblId++, hFontBodyBold, &coursesTabControls);
        hEditCCode = makeEdit(L"", IDC_EDIT_C_CODE, 0, &coursesTabControls);

        makeLabel(L"Credit Hours:", nextLblId++, hFontBodyBold, &coursesTabControls);
        hEditCCredits = makeEdit(L"3", IDC_EDIT_C_CREDITS, 0, &coursesTabControls);

        makeLabel(L"Course Title:", nextLblId++, hFontBodyBold, &coursesTabControls);
        hEditCTitle = makeEdit(L"", IDC_EDIT_C_TITLE, 0, &coursesTabControls);

        makeLabel(L"Assessment", nextLblId++, hFontSmall, &coursesTabControls);
        makeLabel(L"Weight (%)", nextLblId++, hFontSmall, &coursesTabControls);
        makeLabel(L"Result Avail?", nextLblId++, hFontSmall, &coursesTabControls);
        makeLabel(L"Obtained Wt", nextLblId++, hFontSmall, &coursesTabControls);

        makeLabel(L"Mids:", nextLblId++, hFontBodyBold, &coursesTabControls);
        hEditWMids   = makeEdit(L"20", IDC_EDIT_W_MIDS, 0, &coursesTabControls);
        hChkMids     = makeCheck(L"Available", IDC_CHK_AVAIL_MIDS, &coursesTabControls);
        hEditObtMids = makeEdit(L"0", IDC_EDIT_OBT_MIDS, 0, &coursesTabControls);

        makeLabel(L"Sendups:", nextLblId++, hFontBodyBold, &coursesTabControls);
        hEditWSendups   = makeEdit(L"10", IDC_EDIT_W_SENDUPS, 0, &coursesTabControls);
        hChkSendups     = makeCheck(L"Available", IDC_CHK_AVAIL_SENDUPS, &coursesTabControls);
        hEditObtSendups = makeEdit(L"0", IDC_EDIT_OBT_SENDUPS, 0, &coursesTabControls);

        makeLabel(L"Finals:", nextLblId++, hFontBodyBold, &coursesTabControls);
        hEditWFinals   = makeEdit(L"50", IDC_EDIT_W_FINALS, 0, &coursesTabControls);
        hChkFinals     = makeCheck(L"Available", IDC_CHK_AVAIL_FINALS, &coursesTabControls);
        hEditObtFinals = makeEdit(L"0", IDC_EDIT_OBT_FINALS, 0, &coursesTabControls);

        makeLabel(L"Project:", nextLblId++, hFontBodyBold, &coursesTabControls);
        hEditWProject   = makeEdit(L"20", IDC_EDIT_W_PROJECT, 0, &coursesTabControls);
        hChkProject     = makeCheck(L"Available", IDC_CHK_AVAIL_PROJECT, &coursesTabControls);
        hEditObtProject = makeEdit(L"0", IDC_EDIT_OBT_PROJECT, 0, &coursesTabControls);

        hLblCourseSummary = makeLabel(L"Total Weightage: 100% | Graded: 0% | Obtained: 0%",
                                      IDC_LBL_COURSE_SUMMARY, hFontSmall, &coursesTabControls);

        hBtnAddCourse       = makeButton(L"Add Course", IDC_BTN_ADD_COURSE, &coursesTabControls);
        hBtnUpdateCourse    = makeButton(L"Update Selected", IDC_BTN_UPDATE_COURSE, &coursesTabControls);
        hBtnDeleteCourse    = makeButton(L"Delete Selected", IDC_BTN_DELETE_COURSE, &coursesTabControls);
        hBtnResetCourseForm = makeButton(L"Reset Defaults", IDC_BTN_RESET_COURSE_FORM, &coursesTabControls);
    }

    void layoutControls() {
        RECT rc{};
        GetClientRect(hwndMain, &rc);
        int W = rc.right - rc.left;
        int H = rc.bottom - rc.top;
        if (W <= 0 || H <= 0) return;

        int headerH = S(64);
        int tabH    = S(44);
        int footerH = S(28);
        int pad     = S(20);

        // Header right controls
        int btnSaveW = S(106);
        int btnNewW  = S(116);
        int comboW   = S(210);
        int ctrlH    = S(30);
        int headerY  = (headerH - ctrlH) / 2;

        MoveWindow(hBtnSaveAll, W - pad - btnSaveW, headerY, btnSaveW, ctrlH, TRUE);
        MoveWindow(hBtnNewProfile, W - pad - btnSaveW - S(10) - btnNewW, headerY, btnNewW, ctrlH, TRUE);
        MoveWindow(hComboProfile, W - pad - btnSaveW - S(10) - btnNewW - S(10) - comboW, headerY + S(2), comboW, S(220), TRUE);

        // Tab strip
        int tabY = headerH + S(4);
        int tabBtnH = tabH - S(6);
        MoveWindow(hTabDashboard, pad, tabY, S(180), tabBtnH, TRUE);
        MoveWindow(hTabProfile,   pad + S(188), tabY, S(160), tabBtnH, TRUE);
        MoveWindow(hTabCourses,   pad + S(356), tabY, S(196), tabBtnH, TRUE);

        // Content area bounds
        int contentTop = headerH + tabH + S(16);
        int contentBottom = H - footerH - S(16);
        int contentW = W - 2 * pad;
        int contentH = std::max(S(200), contentBottom - contentTop);

        // ---------------- Layout Profile Tab ----------------
        {
            int leftCardW = static_cast<int>(contentW * 0.56);
            int cardX = pad;
            int cardY = contentTop;
            int formX = cardX + S(24);
            int labelW = S(225);
            int inputX = formX + labelW + S(12);
            int inputW = std::max(S(160), leftCardW - S(48) - labelW - S(12));
            int rowH = S(30);
            int gapY = S(42);
            int y = cardY + S(64);

            // Profile controls in exact creation order:
            // 0: lblName, 1: editName, 2: lblDept, 3: editDept, 4: lblSem, 5: editSem,
            // 6: lblPrevCGPA, 7: editPrevCGPA, 8: lblPrevCr, 9: editPrevCr, 10: lblNote,
            // 11: lblTarget, 12: editTarget, 13: lblThresh, 14: editThresh,
            // 15: btnSave, 16: btnDelete
            auto placeRow = [&](size_t lblIdx, HWND editHwnd) {
                MoveWindow(profileTabControls[lblIdx], formX, y + S(5), labelW, S(22), TRUE);
                MoveWindow(editHwnd, inputX, y, inputW, rowH, TRUE);
                y += gapY;
            };

            placeRow(0, hEditName);
            placeRow(2, hEditDept);
            placeRow(4, hEditSemester);
            placeRow(6, hEditPrevCGPA);
            placeRow(8, hEditPrevCredits);

            MoveWindow(hLblPrevNote, inputX, y - S(10), inputW + S(20), S(20), TRUE);
            y += S(16);

            placeRow(11, hEditTargetGPA);
            placeRow(13, hEditThreshold);

            y += S(12);
            int btnW = S(180);
            MoveWindow(hBtnSaveProfile, formX, y, btnW, S(36), TRUE);
            MoveWindow(hBtnDeleteProfile, formX + btnW + S(14), y, S(145), S(36), TRUE);
        }

        // ---------------- Layout Courses Tab ----------------
        {
            int gapX = S(18);
            int leftW = static_cast<int>((contentW - gapX) * 0.54);
            int rightX = pad + leftW + gapX;
            int rightW = contentW - leftW - gapX;

            // ListView inside left card
            int listX = pad + S(16);
            int listY = contentTop + S(52);
            int listW = leftW - S(32);
            int listH = std::max(S(180), contentH - S(116));
            MoveWindow(hListCourses, listX, listY, listW, listH, TRUE);

            // Delete button below list
            MoveWindow(hBtnDeleteCourse, listX + listW - S(150), listY + listH + S(14), S(150), S(34), TRUE);

            // Right card form
            int fx = rightX + S(20);
            int fw = rightW - S(40);
            int fy = contentTop + S(52);

            // Row 1: Code + Credit Hours
            int codeW = static_cast<int>(fw * 0.58);
            int crX = fx + codeW + S(14);
            int crW = fw - codeW - S(14);

            // Indexes in coursesTabControls:
            // 0: list, 1: lblCode, 2: editCode, 3: lblCr, 4: editCr, 5: lblTitle, 6: editTitle,
            // 7..10: table headers, 11..14: Mids, 15..18: Sendups, 19..22: Finals, 23..26: Project,
            // 27: lblSummary, 28..31: buttons
            MoveWindow(coursesTabControls[1], fx, fy, codeW, S(20), TRUE);
            MoveWindow(coursesTabControls[3], crX, fy, crW, S(20), TRUE);
            fy += S(22);
            MoveWindow(hEditCCode, fx, fy, codeW, S(28), TRUE);
            MoveWindow(hEditCCredits, crX, fy, crW, S(28), TRUE);
            fy += S(38);

            // Row 2: Course Title
            MoveWindow(coursesTabControls[5], fx, fy, fw, S(20), TRUE);
            fy += S(22);
            MoveWindow(hEditCTitle, fx, fy, fw, S(28), TRUE);
            fy += S(44);

            // Weightage table header
            int col1W = S(82);
            int col2W = S(78);
            int col3W = S(96);
            int col4W = std::max(S(70), fw - col1W - col2W - col3W - S(24));
            int c1X = fx;
            int c2X = c1X + col1W + S(8);
            int c3X = c2X + col2W + S(8);
            int c4X = c3X + col3W + S(8);

            MoveWindow(coursesTabControls[7], c1X, fy, col1W, S(18), TRUE);
            MoveWindow(coursesTabControls[8], c2X, fy, col2W, S(18), TRUE);
            MoveWindow(coursesTabControls[9], c3X, fy, col3W, S(18), TRUE);
            MoveWindow(coursesTabControls[10], c4X, fy, col4W, S(18), TRUE);
            fy += S(24);

            auto placeAssessRow = [&](size_t baseIdx, HWND editW, HWND chk, HWND editObt) {
                MoveWindow(coursesTabControls[baseIdx], c1X, fy + S(4), col1W, S(22), TRUE);
                MoveWindow(editW, c2X, fy, col2W, S(28), TRUE);
                MoveWindow(chk, c3X, fy + S(3), col3W, S(24), TRUE);
                MoveWindow(editObt, c4X, fy, col4W, S(28), TRUE);
                fy += S(36);
            };

            placeAssessRow(11, hEditWMids, hChkMids, hEditObtMids);
            placeAssessRow(15, hEditWSendups, hChkSendups, hEditObtSendups);
            placeAssessRow(19, hEditWFinals, hChkFinals, hEditObtFinals);
            placeAssessRow(23, hEditWProject, hChkProject, hEditObtProject);

            fy += S(6);
            MoveWindow(hLblCourseSummary, fx, fy, fw, S(22), TRUE);
            fy += S(30);

            int bGap = S(10);
            int b1W = (fw - 2 * bGap) / 3;
            MoveWindow(hBtnAddCourse, fx, fy, b1W, S(34), TRUE);
            MoveWindow(hBtnUpdateCourse, fx + b1W + bGap, fy, b1W, S(34), TRUE);
            MoveWindow(hBtnResetCourseForm, fx + 2 * (b1W + bGap), fy, fw - 2 * (b1W + bGap), S(34), TRUE);
        }
    }

    void switchTab(int tab) {
        activeTab = tab;
        for (HWND h : profileTabControls) {
            ShowWindow(h, (tab == 1) ? SW_SHOW : SW_HIDE);
        }
        for (HWND h : coursesTabControls) {
            ShowWindow(h, (tab == 2) ? SW_SHOW : SW_HIDE);
        }
        recalculate();
        InvalidateRect(hwndMain, nullptr, FALSE);
    }

    StudentProfile* getActiveProfile() {
        if (activeProfileIndex < 0 || activeProfileIndex >= static_cast<int>(profiles.size())) {
            return nullptr;
        }
        return &profiles[activeProfileIndex];
    }

    const StudentProfile* getActiveProfile() const {
        if (activeProfileIndex < 0 || activeProfileIndex >= static_cast<int>(profiles.size())) {
            return nullptr;
        }
        return &profiles[activeProfileIndex];
    }

    void recalculate() {
        const StudentProfile* p = getActiveProfile();
        if (p) {
            currentAnalysis = GradeCalculator::analyze(*p);
        } else {
            currentAnalysis = GradeCalculator::analyze(StudentProfile{});
        }
    }

    void refreshProfileCombo() {
        isUpdatingUI = true;
        SendMessageW(hComboProfile, CB_RESETCONTENT, 0, 0);
        if (profiles.empty()) {
            SendMessageW(hComboProfile, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"(No Profile Yet)"));
            SendMessageW(hComboProfile, CB_SETCURSEL, 0, 0);
            EnableWindow(hComboProfile, FALSE);
        } else {
            EnableWindow(hComboProfile, TRUE);
            for (const auto& p : profiles) {
                std::wstring item = p.name + L" (Sem " + std::to_wstring(p.currentSemester) + L")";
                SendMessageW(hComboProfile, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item.c_str()));
            }
            if (activeProfileIndex >= 0 && activeProfileIndex < static_cast<int>(profiles.size())) {
                SendMessageW(hComboProfile, CB_SETCURSEL, activeProfileIndex, 0);
            }
        }
        isUpdatingUI = false;
    }

    void updateSemesterDependentFields() {
        int sem = 1;
        bool parsed = Utils::parseInt(Utils::getWindowTextStr(hEditSemester), sem);
        bool enablePrev = (parsed && sem > 1);
        EnableWindow(hEditPrevCGPA, enablePrev ? TRUE : FALSE);
        EnableWindow(hEditPrevCredits, enablePrev ? TRUE : FALSE);
        if (!enablePrev && parsed && sem <= 1) {
            SetWindowTextW(hLblPrevNote, L"(Semester 1 selected: Previous CGPA & Credits disabled)");
        } else {
            SetWindowTextW(hLblPrevNote, L"(Enter cumulative CGPA & credit hours before this semester)");
        }
    }

    void populateProfileForm() {
        isUpdatingUI = true;
        const StudentProfile* p = getActiveProfile();
        if (p && !creatingNewProfile) {
            SetWindowTextW(hEditName, p->name.c_str());
            SetWindowTextW(hEditDept, p->department.c_str());
            SetWindowTextW(hEditSemester, std::to_wstring(p->currentSemester).c_str());
            SetWindowTextW(hEditPrevCGPA, Utils::fmtDouble(p->prevCGPA, 2).c_str());
            SetWindowTextW(hEditPrevCredits, Utils::fmtDouble(p->prevCreditHours, 1).c_str());
            SetWindowTextW(hEditTargetGPA, Utils::fmtDouble(p->targetGPA, 2).c_str());
            SetWindowTextW(hEditThreshold, Utils::fmtDouble(p->scholarshipThreshold, 2).c_str());
            SetWindowTextW(hBtnSaveProfile, L"Update Profile");
            EnableWindow(hBtnDeleteProfile, TRUE);
        } else {
            SetWindowTextW(hEditName, L"");
            SetWindowTextW(hEditDept, L"");
            SetWindowTextW(hEditSemester, L"1");
            SetWindowTextW(hEditPrevCGPA, L"0.00");
            SetWindowTextW(hEditPrevCredits, L"0");
            SetWindowTextW(hEditTargetGPA, L"3.50");
            SetWindowTextW(hEditThreshold, L"3.00");
            SetWindowTextW(hBtnSaveProfile, L"Create Profile");
            EnableWindow(hBtnDeleteProfile, FALSE);
        }
        updateSemesterDependentFields();
        isUpdatingUI = false;
    }

    void updateObtainedFieldStates() {
        EnableWindow(hEditObtMids,    SendMessageW(hChkMids, BM_GETCHECK, 0, 0) == BST_CHECKED);
        EnableWindow(hEditObtSendups, SendMessageW(hChkSendups, BM_GETCHECK, 0, 0) == BST_CHECKED);
        EnableWindow(hEditObtFinals,  SendMessageW(hChkFinals, BM_GETCHECK, 0, 0) == BST_CHECKED);
        EnableWindow(hEditObtProject, SendMessageW(hChkProject, BM_GETCHECK, 0, 0) == BST_CHECKED);
    }

    void updateCourseLiveSummary() {
        auto getD = [](HWND h) {
            double v = 0.0;
            Utils::parseDouble(Utils::getWindowTextStr(h), v);
            return v;
        };
        double wM = getD(hEditWMids), wS = getD(hEditWSendups), wF = getD(hEditWFinals), wP = getD(hEditWProject);
        double totalW = wM + wS + wF + wP;

        double graded = 0.0, obt = 0.0;
        if (SendMessageW(hChkMids, BM_GETCHECK, 0, 0) == BST_CHECKED) {
            graded += wM; obt += getD(hEditObtMids);
        }
        if (SendMessageW(hChkSendups, BM_GETCHECK, 0, 0) == BST_CHECKED) {
            graded += wS; obt += getD(hEditObtSendups);
        }
        if (SendMessageW(hChkFinals, BM_GETCHECK, 0, 0) == BST_CHECKED) {
            graded += wF; obt += getD(hEditObtFinals);
        }
        if (SendMessageW(hChkProject, BM_GETCHECK, 0, 0) == BST_CHECKED) {
            graded += wP; obt += getD(hEditObtProject);
        }

        std::wstring msg = L"Weightage Total: " + Utils::fmtDouble(totalW, 1) + L"%" +
                           (std::abs(totalW - 100.0) < 0.01 ? L" (OK)" : L" (Must be 100%)") +
                           L"  |  Graded: " + Utils::fmtDouble(graded, 1) +
                           L"%  |  Obtained: " + Utils::fmtDouble(obt, 1) + L"%";
        SetWindowTextW(hLblCourseSummary, msg.c_str());
    }

    void resetCourseForm() {
        isUpdatingUI = true;
        selectedCourseIndex = -1;
        SetWindowTextW(hEditCCode, L"");
        SetWindowTextW(hEditCTitle, L"");
        SetWindowTextW(hEditCCredits, L"3");

        SetWindowTextW(hEditWMids, L"20");
        SetWindowTextW(hEditWSendups, L"10");
        SetWindowTextW(hEditWFinals, L"50");
        SetWindowTextW(hEditWProject, L"20");

        SendMessageW(hChkMids, BM_SETCHECK, BST_UNCHECKED, 0);
        SendMessageW(hChkSendups, BM_SETCHECK, BST_UNCHECKED, 0);
        SendMessageW(hChkFinals, BM_SETCHECK, BST_UNCHECKED, 0);
        SendMessageW(hChkProject, BM_SETCHECK, BST_UNCHECKED, 0);

        SetWindowTextW(hEditObtMids, L"0");
        SetWindowTextW(hEditObtSendups, L"0");
        SetWindowTextW(hEditObtFinals, L"0");
        SetWindowTextW(hEditObtProject, L"0");

        updateObtainedFieldStates();
        updateCourseLiveSummary();
        EnableWindow(hBtnUpdateCourse, FALSE);
        EnableWindow(hBtnDeleteCourse, FALSE);
        isUpdatingUI = false;
    }

    void populateCourseFormFromIndex(int idx) {
        const StudentProfile* p = getActiveProfile();
        if (!p || idx < 0 || idx >= static_cast<int>(p->courses.size())) {
            resetCourseForm();
            return;
        }
        isUpdatingUI = true;
        selectedCourseIndex = idx;
        const Course& c = p->courses[idx];

        SetWindowTextW(hEditCCode, c.code.c_str());
        SetWindowTextW(hEditCTitle, c.title.c_str());
        SetWindowTextW(hEditCCredits, Utils::fmtDouble(c.creditHours, 1).c_str());

        SetWindowTextW(hEditWMids, Utils::fmtDouble(c.mids.weightage, 1).c_str());
        SetWindowTextW(hEditWSendups, Utils::fmtDouble(c.sendups.weightage, 1).c_str());
        SetWindowTextW(hEditWFinals, Utils::fmtDouble(c.finals.weightage, 1).c_str());
        SetWindowTextW(hEditWProject, Utils::fmtDouble(c.project.weightage, 1).c_str());

        SendMessageW(hChkMids, BM_SETCHECK, c.mids.available ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(hChkSendups, BM_SETCHECK, c.sendups.available ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(hChkFinals, BM_SETCHECK, c.finals.available ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(hChkProject, BM_SETCHECK, c.project.available ? BST_CHECKED : BST_UNCHECKED, 0);

        SetWindowTextW(hEditObtMids, Utils::fmtDouble(c.mids.obtained, 2).c_str());
        SetWindowTextW(hEditObtSendups, Utils::fmtDouble(c.sendups.obtained, 2).c_str());
        SetWindowTextW(hEditObtFinals, Utils::fmtDouble(c.finals.obtained, 2).c_str());
        SetWindowTextW(hEditObtProject, Utils::fmtDouble(c.project.obtained, 2).c_str());

        updateObtainedFieldStates();
        updateCourseLiveSummary();
        EnableWindow(hBtnUpdateCourse, TRUE);
        EnableWindow(hBtnDeleteCourse, TRUE);
        isUpdatingUI = false;
    }

    void refreshCoursesList() {
        isUpdatingUI = true;
        SendMessageW(hListCourses, LVM_DELETEALLITEMS, 0, 0);
        const StudentProfile* p = getActiveProfile();
        if (p) {
            for (size_t i = 0; i < p->courses.size(); ++i) {
                const Course& c = p->courses[i];
                const CourseAnalysis* ca = (i < currentAnalysis.courseAnalyses.size()) ? &currentAnalysis.courseAnalyses[i] : nullptr;

                LVITEMW item{};
                item.mask = LVIF_TEXT;
                item.iItem = static_cast<int>(i);
                item.iSubItem = 0;
                item.pszText = const_cast<wchar_t*>(c.code.c_str());
                SendMessageW(hListCourses, LVM_INSERTITEMW, 0, reinterpret_cast<LPARAM>(&item));

                auto setSub = [&](int sub, const std::wstring& txt) {
                    LVITEMW subItem{};
                    subItem.iSubItem = sub;
                    subItem.pszText = const_cast<wchar_t*>(txt.c_str());
                    SendMessageW(hListCourses, LVM_SETITEMTEXTW, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(&subItem));
                };

                setSub(1, c.title);
                setSub(2, Utils::fmtDouble(c.creditHours, 1));

                std::wstring dist = Utils::fmtDouble(c.mids.weightage, 0) + L"/" +
                                    Utils::fmtDouble(c.sendups.weightage, 0) + L"/" +
                                    Utils::fmtDouble(c.finals.weightage, 0) + L"/" +
                                    Utils::fmtDouble(c.project.weightage, 0);
                setSub(3, dist);

                std::wstring obtStr = Utils::fmtDouble(c.obtainedWeightage(), 1) + L" / " +
                                      Utils::fmtDouble(c.completedWeightage(), 1);
                setSub(4, obtStr);

                if (ca) {
                    setSub(5, Utils::fmtDouble(ca->projectedPct, 1) + L"%");
                    setSub(6, Utils::fmtDouble(ca->projectedGPA, 2) + L" (" + ca->projectedGrade + L")");
                }
            }
        }
        isUpdatingUI = false;
    }

    bool readAndValidateProfileForm(StudentProfile& out, bool preserveCourses) {
        std::wstring name = Utils::trim(Utils::getWindowTextStr(hEditName));
        std::wstring dept = Utils::trim(Utils::getWindowTextStr(hEditDept));
        if (name.empty()) {
            MessageBoxW(hwndMain, L"Please enter the student's full name.", L"Validation Error", MB_ICONWARNING);
            return false;
        }
        if (dept.empty()) {
            MessageBoxW(hwndMain, L"Please enter the department name.", L"Validation Error", MB_ICONWARNING);
            return false;
        }

        int sem = 0;
        if (!Utils::parseInt(Utils::getWindowTextStr(hEditSemester), sem) || sem < 1 || sem > 20) {
            MessageBoxW(hwndMain, L"Current Semester must be a whole number between 1 and 20.", L"Validation Error", MB_ICONWARNING);
            return false;
        }

        double prevCGPA = 0.0, prevCr = 0.0;
        if (sem > 1) {
            if (!Utils::parseDouble(Utils::getWindowTextStr(hEditPrevCGPA), prevCGPA) || prevCGPA < 0.0 || prevCGPA > 4.0) {
                MessageBoxW(hwndMain, L"Previous CGPA must be between 0.00 and 4.00.", L"Validation Error", MB_ICONWARNING);
                return false;
            }
            if (!Utils::parseDouble(Utils::getWindowTextStr(hEditPrevCredits), prevCr) || prevCr <= 0.0 || prevCr > 300.0) {
                MessageBoxW(hwndMain, L"Previous Credit Hours must be greater than 0 when Current Semester > 1.", L"Validation Error", MB_ICONWARNING);
                return false;
            }
        }

        double target = 0.0, thresh = 0.0;
        if (!Utils::parseDouble(Utils::getWindowTextStr(hEditTargetGPA), target) || target < 0.0 || target > 4.0) {
            MessageBoxW(hwndMain, L"Target GPA must be between 0.00 and 4.00.", L"Validation Error", MB_ICONWARNING);
            return false;
        }
        if (!Utils::parseDouble(Utils::getWindowTextStr(hEditThreshold), thresh) || thresh < 0.0 || thresh > 4.0) {
            MessageBoxW(hwndMain, L"Scholarship Threshold must be between 0.00 and 4.00.", L"Validation Error", MB_ICONWARNING);
            return false;
        }

        if (preserveCourses && getActiveProfile()) {
            out.courses = getActiveProfile()->courses;
        }
        out.name = name;
        out.department = dept;
        out.currentSemester = sem;
        out.prevCGPA = prevCGPA;
        out.prevCreditHours = prevCr;
        out.targetGPA = target;
        out.scholarshipThreshold = thresh;
        return true;
    }

    bool readAndValidateCourseForm(Course& out) {
        if (!getActiveProfile()) {
            MessageBoxW(hwndMain, L"Please create or select a Student Profile first.", L"No Active Profile", MB_ICONINFORMATION);
            return false;
        }

        out.code = Utils::trim(Utils::getWindowTextStr(hEditCCode));
        out.title = Utils::trim(Utils::getWindowTextStr(hEditCTitle));
        if (out.code.empty() || out.title.empty()) {
            MessageBoxW(hwndMain, L"Please enter both Course Code and Course Title.", L"Validation Error", MB_ICONWARNING);
            return false;
        }

        if (!Utils::parseDouble(Utils::getWindowTextStr(hEditCCredits), out.creditHours) || out.creditHours <= 0.0 || out.creditHours > 12.0) {
            MessageBoxW(hwndMain, L"Credit Hours must be between 0.5 and 12.", L"Validation Error", MB_ICONWARNING);
            return false;
        }

        auto readComp = [&](const wchar_t* label, HWND hW, HWND hChk, HWND hObt, AssessmentComponent& comp) -> bool {
            if (!Utils::parseDouble(Utils::getWindowTextStr(hW), comp.weightage) || comp.weightage < 0.0 || comp.weightage > 100.0) {
                MessageBoxW(hwndMain, (std::wstring(label) + L" weightage must be between 0 and 100.").c_str(),
                            L"Validation Error", MB_ICONWARNING);
                return false;
            }
            comp.available = (SendMessageW(hChk, BM_GETCHECK, 0, 0) == BST_CHECKED);
            if (comp.available) {
                if (!Utils::parseDouble(Utils::getWindowTextStr(hObt), comp.obtained) || comp.obtained < 0.0 || comp.obtained > comp.weightage + 0.001) {
                    MessageBoxW(hwndMain,
                                (std::wstring(label) + L" obtained weightage must be between 0 and " + Utils::fmtDouble(comp.weightage, 1) + L".").c_str(),
                                L"Validation Error", MB_ICONWARNING);
                    return false;
                }
            } else {
                comp.obtained = 0.0;
            }
            return true;
        };

        if (!readComp(L"Mids", hEditWMids, hChkMids, hEditObtMids, out.mids)) return false;
        if (!readComp(L"Sendups", hEditWSendups, hChkSendups, hEditObtSendups, out.sendups)) return false;
        if (!readComp(L"Finals", hEditWFinals, hChkFinals, hEditObtFinals, out.finals)) return false;
        if (!readComp(L"Project", hEditWProject, hChkProject, hEditObtProject, out.project)) return false;

        double totalW = out.totalWeightage();
        if (std::abs(totalW - 100.0) > 0.05) {
            MessageBoxW(hwndMain,
                        (L"Total weightage distribution (Mids + Sendups + Finals + Project) must equal 100%. Currently: " +
                         Utils::fmtDouble(totalW, 1) + L"%.").c_str(),
                        L"Weightage Mismatch", MB_ICONWARNING);
            return false;
        }
        return true;
    }

    void handleSaveProfile() {
        StudentProfile edited;
        bool isUpdate = (!creatingNewProfile && getActiveProfile() != nullptr);
        if (!readAndValidateProfileForm(edited, isUpdate)) return;

        if (isUpdate) {
            profiles[activeProfileIndex] = std::move(edited);
            statusMessage = L"Profile updated (unsaved changes)";
        } else {
            profiles.push_back(std::move(edited));
            activeProfileIndex = static_cast<int>(profiles.size()) - 1;
            creatingNewProfile = false;
            statusMessage = L"New profile added (unsaved changes)";
        }

        hasUnsavedChanges = true;
        recalculate();
        refreshProfileCombo();
        populateProfileForm();
        refreshCoursesList();
        resetCourseForm();
        InvalidateRect(hwndMain, nullptr, FALSE);
    }

    void handleDeleteProfile() {
        if (activeProfileIndex < 0 || activeProfileIndex >= static_cast<int>(profiles.size())) return;
        std::wstring msg = L"Delete profile \"" + profiles[activeProfileIndex].name + L"\" and all its courses?";
        if (MessageBoxW(hwndMain, msg.c_str(), L"Confirm Delete", MB_YESNO | MB_ICONQUESTION) != IDYES) {
            return;
        }

        profiles.erase(profiles.begin() + activeProfileIndex);
        if (profiles.empty()) {
            activeProfileIndex = -1;
            creatingNewProfile = true;
        } else {
            activeProfileIndex = std::min(activeProfileIndex, static_cast<int>(profiles.size()) - 1);
        }

        hasUnsavedChanges = true;
        statusMessage = L"Profile deleted (unsaved changes)";
        recalculate();
        refreshProfileCombo();
        populateProfileForm();
        refreshCoursesList();
        resetCourseForm();
        InvalidateRect(hwndMain, nullptr, FALSE);
    }

    void handleAddCourse() {
        Course c;
        if (!readAndValidateCourseForm(c)) return;

        StudentProfile* p = getActiveProfile();
        if (!p) return;
        p->courses.push_back(std::move(c));

        hasUnsavedChanges = true;
        statusMessage = L"Course added (unsaved changes)";
        recalculate();
        refreshCoursesList();
        resetCourseForm();
        InvalidateRect(hwndMain, nullptr, FALSE);
    }

    void handleUpdateCourse() {
        StudentProfile* p = getActiveProfile();
        if (!p || selectedCourseIndex < 0 || selectedCourseIndex >= static_cast<int>(p->courses.size())) {
            MessageBoxW(hwndMain, L"Select a course from the table first to update it.", L"No Course Selected", MB_ICONINFORMATION);
            return;
        }
        Course c;
        if (!readAndValidateCourseForm(c)) return;

        p->courses[selectedCourseIndex] = std::move(c);
        hasUnsavedChanges = true;
        statusMessage = L"Course updated (unsaved changes)";
        recalculate();
        refreshCoursesList();
        populateCourseFormFromIndex(selectedCourseIndex);
        InvalidateRect(hwndMain, nullptr, FALSE);
    }

    void handleDeleteCourse() {
        StudentProfile* p = getActiveProfile();
        if (!p || selectedCourseIndex < 0 || selectedCourseIndex >= static_cast<int>(p->courses.size())) return;

        std::wstring msg = L"Remove course \"" + p->courses[selectedCourseIndex].code + L"\"?";
        if (MessageBoxW(hwndMain, msg.c_str(), L"Confirm Delete", MB_YESNO | MB_ICONQUESTION) != IDYES) return;

        p->courses.erase(p->courses.begin() + selectedCourseIndex);
        selectedCourseIndex = -1;
        hasUnsavedChanges = true;
        statusMessage = L"Course deleted (unsaved changes)";
        recalculate();
        refreshCoursesList();
        resetCourseForm();
        InvalidateRect(hwndMain, nullptr, FALSE);
    }

    bool saveDataToFile(bool silentOnError = false) {
        if (DataManager::save(dataFilePath, profiles, activeProfileIndex)) {
            hasUnsavedChanges = false;
            statusMessage = L"Saved to scholarship_data.dat";
            InvalidateRect(hwndMain, nullptr, FALSE);
            return true;
        }
        if (!silentOnError) {
            MessageBoxW(hwndMain, (L"Failed to write file:\n" + dataFilePath).c_str(), L"Save Error", MB_ICONERROR);
        }
        return false;
    }

    // ========================================================================
    // GDI+ Custom Painting & Charts
    // ========================================================================

    static void addRoundedRectPath(Gdiplus::GraphicsPath& path, Gdiplus::RectF r, float radius) {
        float d = radius * 2.0f;
        path.AddArc(r.X, r.Y, d, d, 180.0f, 90.0f);
        path.AddArc(r.X + r.Width - d, r.Y, d, d, 270.0f, 90.0f);
        path.AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0.0f, 90.0f);
        path.AddArc(r.X, r.Y + r.Height - d, d, d, 90.0f, 90.0f);
        path.CloseFigure();
    }

    void drawCard(Gdiplus::Graphics& g, float x, float y, float w, float h,
                  Gdiplus::Color fill = Gdiplus::Color(255, 255, 255, 255),
                  Gdiplus::Color border = Gdiplus::Color(255, 226, 232, 240)) {
        Gdiplus::GraphicsPath path;
        addRoundedRectPath(path, Gdiplus::RectF(x, y, w, h), static_cast<float>(S(10)));
        Gdiplus::SolidBrush br(fill);
        g.FillPath(&br, &path);
        Gdiplus::Pen pen(border, 1.0f);
        g.DrawPath(&pen, &path);
    }

    void drawDashboard(Gdiplus::Graphics& g, int W, int contentTop, int contentH) {
        int pad = S(20);
        int contentW = W - 2 * pad;

        Gdiplus::FontFamily ff(L"Segoe UI");
        Gdiplus::Font fCardLbl(&ff, static_cast<float>(S(11)), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fBigNum(&ff, static_cast<float>(S(26)), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fMedTitle(&ff, static_cast<float>(S(15)), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fBody(&ff, static_cast<float>(S(12)), Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        Gdiplus::Font fSmall(&ff, static_cast<float>(S(11)), Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        Gdiplus::Font fBadge(&ff, static_cast<float>(S(16)), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

        Gdiplus::SolidBrush brDark(Gdiplus::Color(255, 15, 23, 42));
        Gdiplus::SolidBrush brMuted(Gdiplus::Color(255, 100, 116, 139));

        const StudentProfile* prof = getActiveProfile();
        if (!prof || prof->courses.empty()) {
            drawCard(g, static_cast<float>(pad), static_cast<float>(contentTop),
                     static_cast<float>(contentW), static_cast<float>(contentH));

            Gdiplus::StringFormat sf;
            sf.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);

            std::wstring headline = !prof ? L"Welcome to Academic Scholarship Retainer Program"
                                          : L"Profile Ready: " + prof->name + L" (" + prof->department + L")";
            std::wstring subline = !prof
                ? L"Click the 'Student Profile' tab above to create your academic profile, then add your courses."
                : L"Click the 'Courses & Assessments' tab above to add courses and enter any available obtained weightages.";

            Gdiplus::RectF rTitle(static_cast<float>(pad), static_cast<float>(contentTop + contentH / 2 - S(40)),
                                  static_cast<float>(contentW), static_cast<float>(S(34)));
            Gdiplus::RectF rSub(static_cast<float>(pad + S(40)), static_cast<float>(contentTop + contentH / 2),
                                static_cast<float>(contentW - S(80)), static_cast<float>(S(40)));
            g.DrawString(headline.c_str(), -1, &fMedTitle, rTitle, &sf, &brDark);
            g.DrawString(subline.c_str(), -1, &fBody, rSub, &sf, &brMuted);
            return;
        }

        // Top KPI Row: 4 cards
        int gap = S(14);
        int kpiH = S(142);
        float cardW = (contentW - 3.0f * gap) / 4.0f;
        float yTop = static_cast<float>(contentTop);

        Gdiplus::Color stColor = statusGdiColor(currentAnalysis.status);
        Gdiplus::Color stBg    = statusBgGdiColor(currentAnalysis.status);

        // ---- Card 1: Scholarship Status & Gauge ----
        {
            float cx = static_cast<float>(pad);
            drawCard(g, cx, yTop, cardW, static_cast<float>(kpiH));

            // Mini Gauge Arc on left of card
            float gaugeSize = static_cast<float>(S(74));
            float gx = cx + S(14);
            float gy = yTop + S(40);
            Gdiplus::Pen trackPen(Gdiplus::Color(255, 226, 232, 240), static_cast<float>(S(8)));
            trackPen.SetStartCap(Gdiplus::LineCapRound);
            trackPen.SetEndCap(Gdiplus::LineCapRound);
            g.DrawArc(&trackPen, gx, gy, gaugeSize, gaugeSize, 135.0f, 270.0f);

            float ratio = static_cast<float>(std::clamp(currentAnalysis.projectedCGPA / 4.0, 0.0, 1.0));
            if (ratio > 0.01f) {
                Gdiplus::Pen valPen(stColor, static_cast<float>(S(8)));
                valPen.SetStartCap(Gdiplus::LineCapRound);
                valPen.SetEndCap(Gdiplus::LineCapRound);
                g.DrawArc(&valPen, gx, gy, gaugeSize, gaugeSize, 135.0f, 270.0f * ratio);
            }

            Gdiplus::StringFormat sfC;
            sfC.SetAlignment(Gdiplus::StringAlignmentCenter);
            sfC.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            std::wstring gpaStr = Utils::fmtDouble(currentAnalysis.projectedCGPA, 2);
            g.DrawString(gpaStr.c_str(), -1, &fMedTitle, Gdiplus::RectF(gx, gy, gaugeSize, gaugeSize), &sfC, &brDark);

            g.DrawString(L"SCHOLARSHIP STATUS", -1, &fCardLbl, Gdiplus::PointF(cx + S(14), yTop + S(12)), &brMuted);

            // Pill Badge
            float bx = gx + gaugeSize + S(12);
            float by = yTop + S(38);
            float bw = std::max(static_cast<float>(S(70)), cardW - gaugeSize - S(38));
            float bh = static_cast<float>(S(30));
            Gdiplus::GraphicsPath pill;
            addRoundedRectPath(pill, Gdiplus::RectF(bx, by, bw, bh), static_cast<float>(S(8)));
            Gdiplus::SolidBrush brPill(stBg);
            g.FillPath(&brPill, &pill);
            Gdiplus::SolidBrush brStTxt(stColor);
            g.DrawString(currentAnalysis.statusLabel.c_str(), -1, &fBadge, Gdiplus::RectF(bx, by, bw, bh), &sfC, &brStTxt);

            // Detail text
            Gdiplus::RectF rDet(bx, by + bh + S(6), bw, static_cast<float>(S(56)));
            g.DrawString(currentAnalysis.statusSummary.c_str(), -1, &fSmall, rDet, nullptr, &brDark);
        }

        // ---- Card 2: Projected CGPA ----
        {
            float cx = pad + (cardW + gap) * 1.0f;
            drawCard(g, cx, yTop, cardW, static_cast<float>(kpiH));
            g.DrawString(L"PROJECTED CGPA", -1, &fCardLbl, Gdiplus::PointF(cx + S(16), yTop + S(12)), &brMuted);

            std::wstring big = Utils::fmtDouble(currentAnalysis.projectedCGPA, 2) + L" / 4.00";
            g.DrawString(big.c_str(), -1, &fBigNum, Gdiplus::PointF(cx + S(16), yTop + S(36)), &brDark);

            std::wstring l1 = L"Current Sem GPA: " + Utils::fmtDouble(currentAnalysis.projectedSemGPA, 2) +
                              L" (" + Utils::fmtDouble(currentAnalysis.currentSemCredits, 0) + L" cr)";
            std::wstring l2 = (prof->currentSemester > 1 && prof->prevCreditHours > 0.0)
                ? (L"Previous CGPA: " + Utils::fmtDouble(prof->prevCGPA, 2) + L" (" + Utils::fmtDouble(prof->prevCreditHours, 0) + L" cr)")
                : L"Semester 1 (No prior credits)";
            g.DrawString(l1.c_str(), -1, &fBody, Gdiplus::PointF(cx + S(16), yTop + S(82)), &brDark);
            g.DrawString(l2.c_str(), -1, &fSmall, Gdiplus::PointF(cx + S(16), yTop + S(106)), &brMuted);
        }

        // ---- Card 3: Threshold & Target ----
        {
            float cx = pad + (cardW + gap) * 2.0f;
            drawCard(g, cx, yTop, cardW, static_cast<float>(kpiH));
            g.DrawString(L"THRESHOLD & TARGET", -1, &fCardLbl, Gdiplus::PointF(cx + S(16), yTop + S(12)), &brMuted);

            std::wstring big = Utils::fmtDouble(prof->scholarshipThreshold, 2) + L" Min";
            g.DrawString(big.c_str(), -1, &fBigNum, Gdiplus::PointF(cx + S(16), yTop + S(36)), &brDark);

            std::wstring reqKeep = (currentAnalysis.requiredSemGPAForThreshold > 4.0)
                ? L"Req. Sem (Keep): >4.00 (Unreachable)"
                : L"Req. Sem (Keep): " + Utils::fmtDouble(std::max(0.0, currentAnalysis.requiredSemGPAForThreshold), 2);
            std::wstring reqTarg = L"Target CGPA: " + Utils::fmtDouble(prof->targetGPA, 2) +
                                   L" (Need " + Utils::fmtDouble(std::max(0.0, currentAnalysis.requiredSemGPAForTarget), 2) + L" sem)";

            g.DrawString(reqKeep.c_str(), -1, &fBody, Gdiplus::PointF(cx + S(16), yTop + S(82)), &brDark);
            g.DrawString(reqTarg.c_str(), -1, &fSmall, Gdiplus::PointF(cx + S(16), yTop + S(106)), &brMuted);
        }

        // ---- Card 4: Achievable Range & Completion ----
        {
            float cx = pad + (cardW + gap) * 3.0f;
            drawCard(g, cx, yTop, cardW, static_cast<float>(kpiH));
            g.DrawString(L"ACHIEVABLE RANGE", -1, &fCardLbl, Gdiplus::PointF(cx + S(16), yTop + S(12)), &brMuted);

            std::wstring range = Utils::fmtDouble(currentAnalysis.minCGPA, 2) + L" - " +
                                 Utils::fmtDouble(currentAnalysis.maxCGPA, 2);
            g.DrawString(range.c_str(), -1, &fBigNum, Gdiplus::PointF(cx + S(16), yTop + S(36)), &brDark);

            std::wstring compStr = L"Semester Graded: " + Utils::fmtDouble(currentAnalysis.overallGradedRatio, 1) + L"%";
            g.DrawString(compStr.c_str(), -1, &fBody, Gdiplus::PointF(cx + S(16), yTop + S(80)), &brDark);

            // Progress bar
            float barX = cx + S(16);
            float barY = yTop + S(108);
            float barW = cardW - S(32);
            float barH = static_cast<float>(S(10));
            Gdiplus::GraphicsPath bgP;
            addRoundedRectPath(bgP, Gdiplus::RectF(barX, barY, barW, barH), barH / 2.0f);
            Gdiplus::SolidBrush brTrack(Gdiplus::Color(255, 226, 232, 240));
            g.FillPath(&brTrack, &bgP);

            float fillW = static_cast<float>(barW * std::clamp(currentAnalysis.overallGradedRatio / 100.0, 0.0, 1.0));
            if (fillW >= barH) {
                Gdiplus::GraphicsPath fgP;
                addRoundedRectPath(fgP, Gdiplus::RectF(barX, barY, fillW, barH), barH / 2.0f);
                Gdiplus::SolidBrush brFill(Gdiplus::Color(255, 59, 130, 246));
                g.FillPath(&brFill, &fgP);
            }
        }

        // ---------------- Bottom Row: Two Charts ----------------
        float chartTop = yTop + kpiH + S(16);
        float chartH = std::max(static_cast<float>(S(220)), static_cast<float>(contentH - kpiH - S(16)));
        float chartW = (contentW - gap) / 2.0f;

        drawGpaTrajectoryChart(g, static_cast<float>(pad), chartTop, chartW, chartH, *prof);
        drawCourseBreakdownChart(g, static_cast<float>(pad) + chartW + gap, chartTop, chartW, chartH);
    }

    void drawGpaTrajectoryChart(Gdiplus::Graphics& g, float x, float y, float w, float h, const StudentProfile& prof) {
        drawCard(g, x, y, w, h);

        Gdiplus::FontFamily ff(L"Segoe UI");
        Gdiplus::Font fTitle(&ff, static_cast<float>(S(15)), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fAxis(&ff, static_cast<float>(S(11)), Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        Gdiplus::Font fVal(&ff, static_cast<float>(S(11)), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

        Gdiplus::SolidBrush brDark(Gdiplus::Color(255, 15, 23, 42));
        Gdiplus::SolidBrush brMuted(Gdiplus::Color(255, 100, 116, 139));

        g.DrawString(L"GPA Trajectory vs. Scholarship Threshold", -1, &fTitle,
                     Gdiplus::PointF(x + S(18), y + S(14)), &brDark);
        g.DrawString(currentAnalysis.statusDetail.c_str(), -1, &fAxis,
                     Gdiplus::PointF(x + S(18), y + S(36)), &brMuted);

        float plotX = x + S(52);
        float plotY = y + S(66);
        float plotW = w - S(74);
        float plotH = h - S(114);
        if (plotW <= 40 || plotH <= 40) return;

        // Gridlines 0.0 to 4.0
        Gdiplus::Pen gridPen(Gdiplus::Color(255, 226, 232, 240), 1.0f);
        Gdiplus::StringFormat sfR;
        sfR.SetAlignment(Gdiplus::StringAlignmentFar);
        sfR.SetLineAlignment(Gdiplus::StringAlignmentCenter);

        for (int i = 0; i <= 4; ++i) {
            float val = static_cast<float>(i);
            float gy = plotY + plotH - (val / 4.0f) * plotH;
            g.DrawLine(&gridPen, plotX, gy, plotX + plotW, gy);
            std::wstring lbl = Utils::fmtDouble(val, 1);
            g.DrawString(lbl.c_str(), -1, &fAxis,
                         Gdiplus::RectF(x + S(6), gy - S(10), static_cast<float>(S(40)), static_cast<float>(S(20))),
                         &sfR, &brMuted);
        }

        struct BarItem {
            std::wstring label;
            double value;
            Gdiplus::Color color;
        };
        std::vector<BarItem> bars;
        if (prof.currentSemester > 1 && prof.prevCreditHours > 0.0) {
            bars.push_back({L"Prev CGPA", prof.prevCGPA, Gdiplus::Color(255, 100, 116, 139)});
        }
        bars.push_back({L"Min CGPA", currentAnalysis.minCGPA, Gdiplus::Color(255, 148, 163, 184)});
        bars.push_back({L"Projected", currentAnalysis.projectedCGPA, statusGdiColor(currentAnalysis.status)});
        bars.push_back({L"Max CGPA", currentAnalysis.maxCGPA, Gdiplus::Color(255, 59, 130, 246)});
        bars.push_back({L"Target", prof.targetGPA, Gdiplus::Color(255, 139, 92, 246)});

        int n = static_cast<int>(bars.size());
        float slotW = plotW / n;
        float barW = std::min(static_cast<float>(S(48)), slotW * 0.56f);

        Gdiplus::StringFormat sfC;
        sfC.SetAlignment(Gdiplus::StringAlignmentCenter);
        sfC.SetLineAlignment(Gdiplus::StringAlignmentCenter);

        for (int i = 0; i < n; ++i) {
            double v = std::clamp(bars[i].value, 0.0, 4.0);
            float bh = static_cast<float>((v / 4.0) * plotH);
            float bx = plotX + i * slotW + (slotW - barW) * 0.5f;
            float by = plotY + plotH - bh;

            if (bh > 2.0f) {
                Gdiplus::GraphicsPath path;
                float r = std::min(static_cast<float>(S(6)), bh * 0.5f);
                path.AddArc(bx, by, r * 2, r * 2, 180.0f, 90.0f);
                path.AddArc(bx + barW - r * 2, by, r * 2, r * 2, 270.0f, 90.0f);
                path.AddLine(bx + barW, by + r, bx + barW, plotY + plotH);
                path.AddLine(bx, plotY + plotH, bx, by + r);
                path.CloseFigure();

                Gdiplus::SolidBrush br(bars[i].color);
                g.FillPath(&br, &path);
            }

            std::wstring vStr = Utils::fmtDouble(bars[i].value, 2);
            g.DrawString(vStr.c_str(), -1, &fVal,
                         Gdiplus::RectF(bx - S(10), by - S(20), barW + S(20), static_cast<float>(S(18))),
                         &sfC, &brDark);

            g.DrawString(bars[i].label.c_str(), -1, &fAxis,
                         Gdiplus::RectF(plotX + i * slotW, plotY + plotH + S(6), slotW, static_cast<float>(S(22))),
                         &sfC, &brMuted);
        }

        // Scholarship Threshold horizontal dashed line
        float threshY = plotY + plotH - static_cast<float>((std::clamp(prof.scholarshipThreshold, 0.0, 4.0) / 4.0) * plotH);
        Gdiplus::Pen threshPen(Gdiplus::Color(255, 220, 38, 38), 2.0f);
        threshPen.SetDashStyle(Gdiplus::DashStyleDash);
        g.DrawLine(&threshPen, plotX, threshY, plotX + plotW, threshY);

        std::wstring tLbl = L"Threshold: " + Utils::fmtDouble(prof.scholarshipThreshold, 2);
        Gdiplus::SolidBrush brRed(Gdiplus::Color(255, 220, 38, 38));
        g.DrawString(tLbl.c_str(), -1, &fVal,
                     Gdiplus::PointF(plotX + S(4), std::max(plotY, threshY - S(18))), &brRed);
    }

    void drawCourseBreakdownChart(Gdiplus::Graphics& g, float x, float y, float w, float h) {
        drawCard(g, x, y, w, h);

        Gdiplus::FontFamily ff(L"Segoe UI");
        Gdiplus::Font fTitle(&ff, static_cast<float>(S(15)), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fAxis(&ff, static_cast<float>(S(11)), Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        Gdiplus::Font fVal(&ff, static_cast<float>(S(11)), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

        Gdiplus::SolidBrush brDark(Gdiplus::Color(255, 15, 23, 42));
        Gdiplus::SolidBrush brMuted(Gdiplus::Color(255, 100, 116, 139));

        g.DrawString(L"Course Weightage & Score Breakdown", -1, &fTitle,
                     Gdiplus::PointF(x + S(18), y + S(14)), &brDark);

        // Legend at top
        Gdiplus::Color cObt(255, 16, 185, 129);
        Gdiplus::Color cMiss(255, 248, 113, 113);
        Gdiplus::Color cRem(255, 203, 213, 225);

        float legY = y + S(38);
        auto drawLegendItem = [&](float lx, Gdiplus::Color col, const wchar_t* text) {
            Gdiplus::SolidBrush br(col);
            g.FillRectangle(&br, lx, legY + S(3), static_cast<float>(S(10)), static_cast<float>(S(10)));
            g.DrawString(text, -1, &fAxis, Gdiplus::PointF(lx + S(14), legY), &brMuted);
        };
        drawLegendItem(x + S(18), cObt, L"Obtained %");
        drawLegendItem(x + S(106), cMiss, L"Missed (Graded) %");
        drawLegendItem(x + S(230), cRem, L"Remaining %");

        float listY = y + S(66);
        float listH = h - S(82);
        const auto& items = currentAnalysis.courseAnalyses;
        if (items.empty() || listH <= 20) return;

        int maxRows = std::min(static_cast<int>(items.size()), std::max(1, static_cast<int>(listH / S(36))));
        float rowH = std::min(static_cast<float>(S(48)), listH / maxRows);

        float codeW = S(84);
        float rightInfoW = S(118);
        float barX = x + S(18) + codeW;
        float barW = std::max(static_cast<float>(S(80)), w - S(36) - codeW - rightInfoW);

        Gdiplus::StringFormat sfL, sfR;
        sfL.SetAlignment(Gdiplus::StringAlignmentNear);
        sfL.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sfR.SetAlignment(Gdiplus::StringAlignmentFar);
        sfR.SetLineAlignment(Gdiplus::StringAlignmentCenter);

        for (int i = 0; i < maxRows; ++i) {
            const auto& ca = items[i];
            float ry = listY + i * rowH;
            float bh = std::min(static_cast<float>(S(18)), rowH * 0.52f);
            float by = ry + (rowH - bh) * 0.5f;

            // Course code
            std::wstring codeTxt = ca.code;
            g.DrawString(codeTxt.c_str(), -1, &fVal,
                         Gdiplus::RectF(x + S(18), ry, codeW - S(6), rowH), &sfL, &brDark);

            // Stacked bar (Obtained | Missed | Remaining)
            double tot = std::max(1.0, ca.totalWeight);
            float wObt  = static_cast<float>((ca.obtainedWeight / tot) * barW);
            float wMiss = static_cast<float>((ca.missedWeight / tot) * barW);
            float wRem  = std::max(0.0f, barW - wObt - wMiss);

            Gdiplus::SolidBrush brObt(cObt), brMiss(cMiss), brRem(cRem);
            if (wObt > 0.5f)  g.FillRectangle(&brObt, barX, by, wObt, bh);
            if (wMiss > 0.5f) g.FillRectangle(&brMiss, barX + wObt, by, wMiss, bh);
            if (wRem > 0.5f)  g.FillRectangle(&brRem, barX + wObt + wMiss, by, wRem, bh);

            Gdiplus::Pen borderPen(Gdiplus::Color(255, 148, 163, 184), 1.0f);
            g.DrawRectangle(&borderPen, barX, by, barW, bh);

            // Right summary: Proj % & Grade
            std::wstring info = Utils::fmtDouble(ca.projectedPct, 0) + L"% (" +
                                Utils::fmtDouble(ca.projectedGPA, 2) + L" " + ca.projectedGrade + L")";
            g.DrawString(info.c_str(), -1, &fAxis,
                         Gdiplus::RectF(barX + barW + S(8), ry, rightInfoW - S(8), rowH), &sfR, &brDark);
        }
    }

    void drawProfileTabBackground(Gdiplus::Graphics& g, int W, int contentTop, int contentH) {
        int pad = S(20);
        int contentW = W - 2 * pad;
        int gapX = S(18);
        int leftW = static_cast<int>(contentW * 0.56);
        int rightX = pad + leftW + gapX;
        int rightW = contentW - leftW - gapX;

        drawCard(g, static_cast<float>(pad), static_cast<float>(contentTop),
                 static_cast<float>(leftW), static_cast<float>(contentH));
        drawCard(g, static_cast<float>(rightX), static_cast<float>(contentTop),
                 static_cast<float>(rightW), static_cast<float>(contentH));

        Gdiplus::FontFamily ff(L"Segoe UI");
        Gdiplus::Font fTitle(&ff, static_cast<float>(S(16)), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fSub(&ff, static_cast<float>(S(13)), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fBody(&ff, static_cast<float>(S(12)), Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        Gdiplus::SolidBrush brDark(Gdiplus::Color(255, 15, 23, 42));
        Gdiplus::SolidBrush brMuted(Gdiplus::Color(255, 71, 85, 105));

        std::wstring formTitle = creatingNewProfile ? L"Create New Student Profile" : L"Edit Student Profile";
        g.DrawString(formTitle.c_str(), -1, &fTitle, Gdiplus::PointF(static_cast<float>(pad + S(24)), static_cast<float>(contentTop + S(18))), &brDark);

        // Right card: Grading scale & Scholarship logic reference
        float rx = static_cast<float>(rightX + S(22));
        float ry = static_cast<float>(contentTop + S(18));
        g.DrawString(L"Grading Scale & Status Rules", -1, &fTitle, Gdiplus::PointF(rx, ry), &brDark);
        ry += S(36);

        g.DrawString(L"Percentage to GPA (4.00 Scale)", -1, &fSub, Gdiplus::PointF(rx, ry), &brDark);
        ry += S(24);

        const wchar_t* leftScale[] = {
            L"85% - 100%  ->  4.00 (A)",
            L"80% - 84.9% ->  3.67 (A-)",
            L"75% - 79.9% ->  3.33 (B+)",
            L"70% - 74.9% ->  3.00 (B)",
            L"65% - 69.9% ->  2.67 (B-)"
        };
        const wchar_t* rightScale[] = {
            L"60% - 64.9% ->  2.33 (C+)",
            L"55% - 59.9% ->  2.00 (C)",
            L"50% - 54.9% ->  1.67 (C-)",
            L"Below 50%   ->  0.00 (F)",
            L""
        };
        for (int i = 0; i < 5; ++i) {
            g.DrawString(leftScale[i], -1, &fBody, Gdiplus::PointF(rx, ry), &brMuted);
            if (rightScale[i][0] != L'\0') {
                g.DrawString(rightScale[i], -1, &fBody, Gdiplus::PointF(rx + S(205), ry), &brMuted);
            }
            ry += S(22);
        }

        ry += S(20);
        g.DrawString(L"Scholarship Status Classification", -1, &fSub, Gdiplus::PointF(rx, ry), &brDark);
        ry += S(26);

        auto drawRule = [&](Gdiplus::Color c, const wchar_t* tag, const wchar_t* desc) {
            Gdiplus::SolidBrush br(c);
            g.FillEllipse(&br, rx, ry + S(4), static_cast<float>(S(10)), static_cast<float>(S(10)));
            g.DrawString(tag, -1, &fSub, Gdiplus::PointF(rx + S(18), ry), &brDark);
            Gdiplus::RectF rDesc(rx + S(74), ry, rightW - S(110), static_cast<float>(S(42)));
            g.DrawString(desc, -1, &fBody, rDesc, nullptr, &brMuted);
            ry += S(44);
        };

        drawRule(statusGdiColor(ScholarshipStatus::Safe), L"SAFE:",
                 L"Projected CGPA >= Threshold + 0.15, or Minimum Possible CGPA already meets Threshold.");
        drawRule(statusGdiColor(ScholarshipStatus::Risk), L"RISK:",
                 L"Projected CGPA is within 0.15 above Threshold, or currently below Threshold while Max Possible >= Threshold.");
        drawRule(statusGdiColor(ScholarshipStatus::Lost), L"LOST:",
                 L"Max Possible CGPA < Threshold (unreachable even with 100% in remaining assessments), or all graded < Threshold.");
    }

    void drawCoursesTabBackground(Gdiplus::Graphics& g, int W, int contentTop, int contentH) {
        int pad = S(20);
        int contentW = W - 2 * pad;
        int gapX = S(18);
        int leftW = static_cast<int>((contentW - gapX) * 0.54);
        int rightX = pad + leftW + gapX;
        int rightW = contentW - leftW - gapX;

        drawCard(g, static_cast<float>(pad), static_cast<float>(contentTop),
                 static_cast<float>(leftW), static_cast<float>(contentH));
        drawCard(g, static_cast<float>(rightX), static_cast<float>(contentTop),
                 static_cast<float>(rightW), static_cast<float>(contentH));

        Gdiplus::FontFamily ff(L"Segoe UI");
        Gdiplus::Font fTitle(&ff, static_cast<float>(S(16)), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fBody(&ff, static_cast<float>(S(12)), Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        Gdiplus::SolidBrush brDark(Gdiplus::Color(255, 15, 23, 42));
        Gdiplus::SolidBrush brMuted(Gdiplus::Color(255, 100, 116, 139));

        g.DrawString(L"Enrolled Courses (Select a row to edit)", -1, &fTitle,
                     Gdiplus::PointF(static_cast<float>(pad + S(16)), static_cast<float>(contentTop + S(16))), &brDark);

        std::wstring footerStats = L"Courses: " + std::to_wstring(currentAnalysis.courseAnalyses.size()) +
                                   L"   |   Total Credits: " + Utils::fmtDouble(currentAnalysis.currentSemCredits, 1) +
                                   L"   |   Sem Proj GPA: " + Utils::fmtDouble(currentAnalysis.projectedSemGPA, 2);
        g.DrawString(footerStats.c_str(), -1, &fBody,
                     Gdiplus::PointF(static_cast<float>(pad + S(16)), static_cast<float>(contentTop + contentH - S(42))), &brMuted);

        g.DrawString(L"Course Details & Weightage", -1, &fTitle,
                     Gdiplus::PointF(static_cast<float>(rightX + S(20)), static_cast<float>(contentTop + S(16))), &brDark);
    }

    void onPaint() {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwndMain, &ps);

        RECT rc{};
        GetClientRect(hwndMain, &rc);
        int W = rc.right - rc.left;
        int H = rc.bottom - rc.top;
        if (W <= 0 || H <= 0) {
            EndPaint(hwndMain, &ps);
            return;
        }

        // Double-buffered painting
        HDC memDC = CreateCompatibleDC(hdc);
        HBITMAP memBmp = CreateCompatibleBitmap(hdc, W, H);
        HBITMAP oldBmp = static_cast<HBITMAP>(SelectObject(memDC, memBmp));

        {
            Gdiplus::Graphics g(memDC);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

            // Background
            Gdiplus::SolidBrush brBg(Gdiplus::Color(255, 241, 245, 249));
            g.FillRectangle(&brBg, 0, 0, W, H);

            int headerH = S(64);
            int tabH    = S(44);
            int footerH = S(28);
            int pad     = S(20);

            // Top Header Banner
            Gdiplus::SolidBrush brHeader(Gdiplus::Color(255, 15, 23, 42));
            g.FillRectangle(&brHeader, 0, 0, W, headerH);

            Gdiplus::FontFamily ff(L"Segoe UI");
            Gdiplus::Font fHeaderTitle(&ff, static_cast<float>(S(18)), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
            Gdiplus::Font fHeaderSub(&ff, static_cast<float>(S(11)), Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
            Gdiplus::Font fSmall(&ff, static_cast<float>(S(11)), Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);

            Gdiplus::SolidBrush brWhite(Gdiplus::Color(255, 255, 255, 255));
            Gdiplus::SolidBrush brLightSlate(Gdiplus::Color(255, 148, 163, 184));

            g.DrawString(L"Academic Scholarship Retainer Program", -1, &fHeaderTitle,
                         Gdiplus::PointF(static_cast<float>(pad), static_cast<float>(S(11))), &brWhite);
            g.DrawString(L"Profile, Weightage & Scholarship Status Analytics", -1, &fHeaderSub,
                         Gdiplus::PointF(static_cast<float>(pad), static_cast<float>(S(36))), &brLightSlate);

            // Tab Strip
            g.FillRectangle(&brWhite, 0, headerH, W, tabH);
            Gdiplus::Pen borderPen(Gdiplus::Color(255, 226, 232, 240), 1.0f);
            g.DrawLine(&borderPen, 0, headerH + tabH, W, headerH + tabH);

            // Status message on right of tab strip
            Gdiplus::StringFormat sfR;
            sfR.SetAlignment(Gdiplus::StringAlignmentFar);
            sfR.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            Gdiplus::SolidBrush brStat(hasUnsavedChanges ? Gdiplus::Color(255, 217, 119, 6) : Gdiplus::Color(255, 16, 185, 129));
            g.DrawString(statusMessage.c_str(), -1, &fSmall,
                         Gdiplus::RectF(static_cast<float>(W - S(340)), static_cast<float>(headerH),
                                        static_cast<float>(S(320)), static_cast<float>(tabH)),
                         &sfR, &brStat);

            // Content Area
            int contentTop = headerH + tabH + S(16);
            int contentBottom = H - footerH - S(16);
            int contentH = std::max(S(200), contentBottom - contentTop);

            if (activeTab == 0) {
                drawDashboard(g, W, contentTop, contentH);
            } else if (activeTab == 1) {
                drawProfileTabBackground(g, W, contentTop, contentH);
            } else if (activeTab == 2) {
                drawCoursesTabBackground(g, W, contentTop, contentH);
            }

            // Bottom Footer Bar
            Gdiplus::SolidBrush brFooter(Gdiplus::Color(255, 226, 232, 240));
            g.FillRectangle(&brFooter, 0, H - footerH, W, footerH);
            Gdiplus::SolidBrush brFooterTxt(Gdiplus::Color(255, 71, 85, 105));
            std::wstring footerLeft = L"Data File: " + dataFilePath + L"   (Auto-loaded on startup & auto-saved on exit)";
            g.DrawString(footerLeft.c_str(), -1, &fSmall,
                         Gdiplus::PointF(static_cast<float>(pad), static_cast<float>(H - footerH + S(6))), &brFooterTxt);
        }

        BitBlt(hdc, 0, 0, W, H, memDC, 0, 0, SRCCOPY);
        SelectObject(memDC, oldBmp);
        DeleteObject(memBmp);
        DeleteDC(memDC);
        EndPaint(hwndMain, &ps);
    }

    void onDrawItem(const DRAWITEMSTRUCT* dis) {
        if (!dis) return;
        HDC hdc = dis->hDC;
        RECT r = dis->rcItem;
        int w = r.right - r.left;
        int h = r.bottom - r.top;

        Gdiplus::Graphics g(hdc);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

        bool pressed  = (dis->itemState & ODS_SELECTED) != 0;
        bool disabled = (dis->itemState & ODS_DISABLED) != 0;
        int id = static_cast<int>(dis->CtlID);

        // Tab buttons
        if (id == IDC_TAB_DASHBOARD || id == IDC_TAB_PROFILE || id == IDC_TAB_COURSES) {
            bool isActive = ((id == IDC_TAB_DASHBOARD && activeTab == 0) ||
                             (id == IDC_TAB_PROFILE   && activeTab == 1) ||
                             (id == IDC_TAB_COURSES   && activeTab == 2));

            Gdiplus::SolidBrush bg(Gdiplus::Color(255, 255, 255, 255));
            g.FillRectangle(&bg, 0, 0, w, h);

            if (isActive) {
                Gdiplus::SolidBrush bar(Gdiplus::Color(255, 37, 99, 235));
                g.FillRectangle(&bar, 0, h - S(3), w, S(3));
            }

            std::wstring text = Utils::getWindowTextStr(dis->hwndItem);
            Gdiplus::FontFamily ff(L"Segoe UI");
            Gdiplus::Font font(&ff, static_cast<float>(S(13)),
                               isActive ? Gdiplus::FontStyleBold : Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
            Gdiplus::SolidBrush fg(isActive ? Gdiplus::Color(255, 37, 99, 235) : Gdiplus::Color(255, 71, 85, 105));
            Gdiplus::StringFormat sf;
            sf.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            g.DrawString(text.c_str(), -1, &font, Gdiplus::RectF(0, 0, static_cast<float>(w), static_cast<float>(h - S(2))), &sf, &fg);
            return;
        }

        // Standard styled rounded buttons
        Gdiplus::Color parentBg(255, 255, 255, 255);
        if (id == IDC_BTN_NEW_PROFILE || id == IDC_BTN_SAVE_ALL) {
            parentBg = Gdiplus::Color(255, 15, 23, 42);
        }
        Gdiplus::SolidBrush pBr(parentBg);
        g.FillRectangle(&pBr, 0, 0, w, h);

        Gdiplus::Color btnBg(255, 37, 99, 235);
        Gdiplus::Color btnFg(255, 255, 255, 255);

        if (id == IDC_BTN_SAVE_ALL) {
            btnBg = Gdiplus::Color(255, 16, 185, 129);
        } else if (id == IDC_BTN_NEW_PROFILE) {
            btnBg = Gdiplus::Color(255, 51, 65, 85);
        } else if (id == IDC_BTN_DELETE_PROFILE || id == IDC_BTN_DELETE_COURSE) {
            btnBg = Gdiplus::Color(255, 220, 38, 38);
        } else if (id == IDC_BTN_RESET_COURSE_FORM) {
            btnBg = Gdiplus::Color(255, 226, 232, 240);
            btnFg = Gdiplus::Color(255, 30, 41, 59);
        } else if (id == IDC_BTN_UPDATE_COURSE) {
            btnBg = Gdiplus::Color(255, 14, 116, 144);
        }

        if (disabled) {
            btnBg = Gdiplus::Color(255, 203, 213, 225);
            btnFg = Gdiplus::Color(255, 148, 163, 184);
        } else if (pressed) {
            btnBg = Gdiplus::Color(255,
                                   static_cast<BYTE>(std::max(0, static_cast<int>(btnBg.GetR()) - 25)),
                                   static_cast<BYTE>(std::max(0, static_cast<int>(btnBg.GetG()) - 25)),
                                   static_cast<BYTE>(std::max(0, static_cast<int>(btnBg.GetB()) - 25)));
        }

        Gdiplus::GraphicsPath path;
        addRoundedRectPath(path, Gdiplus::RectF(0.5f, 0.5f, static_cast<float>(w - 1), static_cast<float>(h - 1)), static_cast<float>(S(6)));
        Gdiplus::SolidBrush fillBr(btnBg);
        g.FillPath(&fillBr, &path);

        std::wstring text = Utils::getWindowTextStr(dis->hwndItem);
        Gdiplus::FontFamily ff(L"Segoe UI");
        Gdiplus::Font font(&ff, static_cast<float>(S(13)), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::SolidBrush fgBr(btnFg);
        Gdiplus::StringFormat sf;
        sf.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(text.c_str(), -1, &font, Gdiplus::RectF(0, 0, static_cast<float>(w), static_cast<float>(h)), &sf, &fgBr);
    }

    LRESULT handleMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
        switch (msg) {
            case WM_CREATE: {
                initResources();
                createControls();
                dataFilePath = DataManager::getDefaultDataPath();

                if (DataManager::load(dataFilePath, profiles, activeProfileIndex)) {
                    statusMessage = L"Loaded data from scholarship_data.dat";
                } else {
                    statusMessage = L"No saved file yet - add a profile to start";
                }

                creatingNewProfile = profiles.empty();
                recalculate();
                refreshProfileCombo();
                populateProfileForm();
                refreshCoursesList();
                resetCourseForm();
                layoutControls();

                // Open on Profile tab if no profile exists yet, else Dashboard
                switchTab(profiles.empty() ? 1 : 0);
                return 0;
            }

            case WM_SIZE:
                layoutControls();
                InvalidateRect(hwndMain, nullptr, FALSE);
                return 0;

            case WM_GETMINMAXINFO: {
                MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
                mmi->ptMinTrackSize.x = S(980);
                mmi->ptMinTrackSize.y = S(680);
                return 0;
            }

            case WM_ERASEBKGND:
                return 1; // Prevent flicker; WM_PAINT paints entire client area

            case WM_PAINT:
                onPaint();
                return 0;

            case WM_DRAWITEM:
                onDrawItem(reinterpret_cast<const DRAWITEMSTRUCT*>(lParam));
                return TRUE;

            case WM_CTLCOLORSTATIC: {
                HDC hdc = reinterpret_cast<HDC>(wParam);
                SetBkMode(hdc, TRANSPARENT);
                SetTextColor(hdc, RGB(30, 41, 59));
                return reinterpret_cast<LRESULT>(hBrushWhite);
            }

            case WM_NOTIFY: {
                NMHDR* nm = reinterpret_cast<NMHDR*>(lParam);
                if (nm->idFrom == IDC_LIST_COURSES && nm->code == LVN_ITEMCHANGED && !isUpdatingUI) {
                    NMLISTVIEW* nmlv = reinterpret_cast<NMLISTVIEW*>(lParam);
                    if ((nmlv->uNewState & LVIS_SELECTED) && !(nmlv->uOldState & LVIS_SELECTED)) {
                        populateCourseFormFromIndex(nmlv->iItem);
                    }
                }
                return 0;
            }

            case WM_COMMAND: {
                int id = LOWORD(wParam);
                int code = HIWORD(wParam);

                if (id == IDC_TAB_DASHBOARD) { switchTab(0); return 0; }
                if (id == IDC_TAB_PROFILE)   { switchTab(1); return 0; }
                if (id == IDC_TAB_COURSES)   { switchTab(2); return 0; }

                if (id == IDC_COMBO_PROFILE && code == CBN_SELCHANGE && !isUpdatingUI) {
                    int sel = static_cast<int>(SendMessageW(hComboProfile, CB_GETCURSEL, 0, 0));
                    if (sel >= 0 && sel < static_cast<int>(profiles.size())) {
                        activeProfileIndex = sel;
                        creatingNewProfile = false;
                        recalculate();
                        populateProfileForm();
                        refreshCoursesList();
                        resetCourseForm();
                        InvalidateRect(hwndMain, nullptr, FALSE);
                    }
                    return 0;
                }

                if (id == IDC_BTN_NEW_PROFILE) {
                    creatingNewProfile = true;
                    populateProfileForm();
                    switchTab(1);
                    SetFocus(hEditName);
                    return 0;
                }

                if (id == IDC_BTN_SAVE_ALL) {
                    saveDataToFile(false);
                    return 0;
                }

                if (id == IDC_EDIT_SEMESTER && code == EN_CHANGE && !isUpdatingUI) {
                    updateSemesterDependentFields();
                    return 0;
                }

                if (id == IDC_BTN_SAVE_PROFILE) {
                    handleSaveProfile();
                    return 0;
                }
                if (id == IDC_BTN_DELETE_PROFILE) {
                    handleDeleteProfile();
                    return 0;
                }

                if ((id == IDC_CHK_AVAIL_MIDS || id == IDC_CHK_AVAIL_SENDUPS ||
                     id == IDC_CHK_AVAIL_FINALS || id == IDC_CHK_AVAIL_PROJECT) && code == BN_CLICKED) {
                    updateObtainedFieldStates();
                    updateCourseLiveSummary();
                    return 0;
                }

                if ((id == IDC_EDIT_W_MIDS || id == IDC_EDIT_W_SENDUPS || id == IDC_EDIT_W_FINALS || id == IDC_EDIT_W_PROJECT ||
                     id == IDC_EDIT_OBT_MIDS || id == IDC_EDIT_OBT_SENDUPS || id == IDC_EDIT_OBT_FINALS || id == IDC_EDIT_OBT_PROJECT) &&
                    code == EN_CHANGE && !isUpdatingUI) {
                    updateCourseLiveSummary();
                    return 0;
                }

                if (id == IDC_BTN_ADD_COURSE)        { handleAddCourse(); return 0; }
                if (id == IDC_BTN_UPDATE_COURSE)     { handleUpdateCourse(); return 0; }
                if (id == IDC_BTN_DELETE_COURSE)     { handleDeleteCourse(); return 0; }
                if (id == IDC_BTN_RESET_COURSE_FORM) { resetCourseForm(); return 0; }
                return 0;
            }

            case WM_CLOSE:
                saveDataToFile(true);
                DestroyWindow(hwndMain);
                return 0;

            case WM_DESTROY:
                DeleteObject(hFontTitle);
                DeleteObject(hFontSubtitle);
                DeleteObject(hFontCardTitle);
                DeleteObject(hFontBody);
                DeleteObject(hFontBodyBold);
                DeleteObject(hFontSmall);
                DeleteObject(hBrushBg);
                DeleteObject(hBrushWhite);
                PostQuitMessage(0);
                return 0;
        }
        return DefWindowProcW(hwndMain, msg, wParam, lParam);
    }

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        ScholarshipApp* app = nullptr;
        if (msg == WM_NCCREATE) {
            CREATESTRUCTW* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            app = static_cast<ScholarshipApp*>(cs->lpCreateParams);
            app->hwndMain = hwnd;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
        } else {
            app = reinterpret_cast<ScholarshipApp*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        }
        if (app) {
            return app->handleMessage(msg, wParam, lParam);
        }
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

public:
    int run(HINSTANCE hInstance, int nCmdShow) {
        hInst = hInstance;

        SetProcessDPIAware();

        INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES};
        InitCommonControlsEx(&icc);

        Gdiplus::GdiplusStartupInput gdiplusStartupInput;
        ULONG_PTR gdiplusToken = 0;
        Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr);

        const wchar_t* kClassName = L"AcademicScholarshipRetainerWndClass";
        WNDCLASSEXW wc{};
        wc.cbSize        = sizeof(wc);
        wc.style         = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc   = WndProc;
        wc.hInstance     = hInstance;
        wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
        wc.hIcon         = LoadIconW(nullptr, IDI_APPLICATION);
        wc.hbrBackground = nullptr;
        wc.lpszClassName = kClassName;
        RegisterClassExW(&wc);

        HDC screenDC = GetDC(nullptr);
        float initScale = GetDeviceCaps(screenDC, LOGPIXELSX) / 96.0f;
        ReleaseDC(nullptr, screenDC);

        int initW = static_cast<int>(std::lround(1180 * initScale));
        int initH = static_cast<int>(std::lround(780 * initScale));

        hwndMain = CreateWindowExW(
            0, kClassName, L"Academic Scholarship Retainer Program",
            WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
            CW_USEDEFAULT, CW_USEDEFAULT, initW, initH,
            nullptr, nullptr, hInstance, this);

        ShowWindow(hwndMain, nCmdShow);
        UpdateWindow(hwndMain);

        MSG msg{};
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            if (!IsDialogMessageW(hwndMain, &msg)) {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
        }

        Gdiplus::GdiplusShutdown(gdiplusToken);
        return static_cast<int>(msg.wParam);
    }
};

// ============================================================================
// Application Entry Point
// ============================================================================

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    ScholarshipApp app;
    return app.run(hInstance, nCmdShow);
}
