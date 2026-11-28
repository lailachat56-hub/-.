#include <iostream>
#include <vector>
#include <string>

using namespace std;

// عدد المناوبات والأطباء
const int SHIFTS = 6;
const int DOCTORS = 3;

// القيمة -1 تعني أن المناوبة غير مسندة
const int UNASSIGNED = -1;


// ========================================
// Class Variables - المتغيرات
// ========================================

class Variables {
public:

    // أسماء المناوبات الست
    vector<string> names = {
        "Fri-Day",
        "Fri-Night",
        "Sat-Day",
        "Sat-Night",
        "Sun-Day",
        "Sun-Night"
    };
};


// ========================================
// Class Domains - المجالات
// ========================================

class Domains {
public:

    // أسماء الأطباء المتاحين
    vector<string> doctors = {
        "Adams", "Baker", "Clark"
    };

    vector<vector<int>> values;

    Domains(int specialist = 0) {

        // تحديد المجال لكل مناوبة
        values = vector<vector<int>>(
            SHIFTS, {0, 1, 2}
        );

        // تطبيق قيد التخصص
        values[3] = {specialist};
    }
};


// ========================================
// Class Constraints - القيود
// ========================================

class Constraints {
private:

    int specialist;

public:

    Constraints(int doctor = 0) {
        specialist = doctor;
    }

    // التحقق من قيود الراحة والتخصص
    bool isValid(const vector<int>& assignment) {

        // التحقق من فترة الراحة بين الجمعة والسبت
        if (assignment[1] != UNASSIGNED &&
            assignment[2] != UNASSIGNED &&
            assignment[1] == assignment[2]) {

            return false;
        }

        // التحقق من فترة الراحة بين السبت والأحد
        if (assignment[3] != UNASSIGNED &&
            assignment[4] != UNASSIGNED &&
            assignment[3] == assignment[4]) {

            return false;
        }

        // التحقق من قيد التخصص
        if (assignment[3] != UNASSIGNED &&
            assignment[3] != specialist) {

            return false;
        }

        return true;
    }


    // التحقق من قيد العدالة
    bool checkFairness(const vector<int>& assignment) {

        vector<bool> worked(DOCTORS, false);

        // تسجيل الأطباء الذين حصلوا على مناوبات
        for (int doctor : assignment) {

            if (doctor != UNASSIGNED) {
                worked[doctor] = true;
            }
        }

        // التأكد من عمل جميع الأطباء
        for (int i = 0; i < DOCTORS; i++) {

            if (!worked[i]) {

                // طباعة رسالة عند فشل قيد العدالة
                cout << "[Fairness] Failed: Missing doctor "
                     << i << endl;

                return false;
            }
        }

        // طباعة رسالة نجاح قيد العدالة
        cout << "[Fairness] Passed" << endl;

        return true;
    }
};


// ========================================
// Class Solver - خوارزميات الحل
// ========================================

class Solver {
private:

    Variables variables;
    Domains domains;
    Constraints constraints;

    vector<int> assignment;

    int nodes;
    int backtracks;


    // التحقق من اكتمال الحل
    bool isComplete() {

        for (int value : assignment) {

            if (value == UNASSIGNED) {
                return false;
            }
        }

        return true;
    }


    // ========================================
    // Backtracking العادية
    // ========================================

    bool backtracking(int index) {

        nodes++;

        // التحقق من اكتمال الإسناد
        if (index == SHIFTS) {

            return constraints.isValid(assignment)
                && constraints.checkFairness(assignment);
        }

        // تجربة الأطباء المتاحين
        for (int doctor : domains.values[index]) {

            assignment[index] = doctor;

            // طباعة الاختيار الحالي
            cout << "[Try] "
                 << variables.names[index]
                 << " = "
                 << domains.doctors[doctor]
                 << endl;

            // التحقق من صحة الاختيار
            if (constraints.isValid(assignment)) {

                if (backtracking(index + 1)) {
                    return true;
                }

                backtracks++;

                // طباعة عملية التراجع
                cout << "[Backtrack] Undo "
                     << variables.names[index]
                     << " = "
                     << domains.doctors[doctor]
                     << endl;

            } else {

                // طباعة الاختيار المخالف للقيود
                cout << "[Rejected] Constraint violation"
                     << endl;
            }

            // إلغاء الإسناد السابق
            assignment[index] = UNASSIGNED;
        }

        return false;
    }


    // ========================================
    // MRV - اختيار أصغر مجال
    // ========================================

    int selectMRV(
        const vector<vector<int>>& currentDomains) {

        int selected = -1;
        int minimum = DOCTORS + 1;

        // البحث عن المناوبة صاحبة أصغر مجال
        for (int i = 0; i < SHIFTS; i++) {

            if (assignment[i] == UNASSIGNED &&
                (int)currentDomains[i].size() < minimum) {

                minimum = currentDomains[i].size();
                selected = i;
            }
        }

        return selected;
    }


    // ========================================
    // Forward Checking - الفحص الأمامي
    // ========================================

    bool forwardChecking(
        vector<vector<int>>& currentDomains) {

        // المرور على المناوبات غير المسندة
        for (int i = 0; i < SHIFTS; i++) {

            if (assignment[i] != UNASSIGNED) {
                continue;
            }

            vector<int> legalValues;

            // فحص القيم الموجودة في المجال
            for (int doctor : currentDomains[i]) {

                assignment[i] = doctor;

                if (constraints.isValid(assignment)) {

                    legalValues.push_back(doctor);

                } else {

                    // طباعة القيم التي تم حذفها
                    cout << "[FC] Removed "
                         << domains.doctors[doctor]
                         << " from "
                         << variables.names[i]
                         << endl;
                }

                // إلغاء الإسناد المؤقت
                assignment[i] = UNASSIGNED;
            }

            // تحديث المجال
            currentDomains[i] = legalValues;

            // التحقق من وجود مجال فارغ
            if (currentDomains[i].empty()) {

                cout << "[FC] Empty domain: "
                     << variables.names[i]
                     << endl;

                return false;
            }
        }

        return true;
    }


    // ========================================
    // Backtracking + MRV + Forward Checking
    // ========================================

    bool improvedBacktracking(
        vector<vector<int>> currentDomains) {

        nodes++;

        // التحقق من اكتمال الحل
        if (isComplete()) {

            return constraints.isValid(assignment)
                && constraints.checkFairness(assignment);
        }

        // اختيار المناوبة باستخدام MRV
        int index = selectMRV(currentDomains);

        // طباعة المناوبة المختارة وحجم مجالها
        cout << "[MRV] Selected: "
             << variables.names[index]
             << " | Domain size: "
             << currentDomains[index].size()
             << endl;

        // تجربة الأطباء الموجودين في المجال
        for (int doctor : currentDomains[index]) {

            assignment[index] = doctor;

            cout << "[Try] "
                 << variables.names[index]
                 << " = "
                 << domains.doctors[doctor]
                 << endl;

            if (constraints.isValid(assignment)) {

                // الاحتفاظ بنسخة من المجالات الأصلية
                vector<vector<int>> newDomains =
                    currentDomains;

                // تطبيق الفحص الأمامي
                if (forwardChecking(newDomains)) {

                    // متابعة البحث
                    if (improvedBacktracking(newDomains)) {

                        return true;
                    }
                }

                // تسجيل عملية التراجع
                backtracks++;

                cout << "[Backtrack] Undo "
                     << variables.names[index]
                     << " = "
                     << domains.doctors[doctor]
                     << endl;

                // عرض المجالات المحفوظة عند التراجع
                cout << "[Domain Restoration]" << endl;

                for (int i = 0; i < SHIFTS; i++) {

                    if (assignment[i] == UNASSIGNED ||
                        i == index) {

                        cout << variables.names[i]
                             << ": ";

                        for (int value : currentDomains[i]) {

                            cout << domains.doctors[value]
                                 << " ";
                        }

                        cout << endl;
                    }
                }
            }

            // إلغاء الإسناد الحالي
            assignment[index] = UNASSIGNED;
        }

        return false;
    }


    // عرض الحل النهائي
    void printSolution() {

        cout << "\nFinal Solution:\n";

        for (int i = 0; i < SHIFTS; i++) {

            cout << variables.names[i]
                 << " : "
                 << domains.doctors[assignment[i]]
                 << endl;
        }
    }


public:

    // تهيئة الكائن
    Solver(int specialist = 0)
        : domains(specialist),
          constraints(specialist) {

        assignment = vector<int>(
            SHIFTS, UNASSIGNED
        );

        nodes = 0;
        backtracks = 0;
    }


    // تشغيل الخوارزمية المطلوبة
    void solve(bool improved) {

        // تصفير العدادات قبل كل تشغيل
        assignment.assign(SHIFTS, UNASSIGNED);

        nodes = 0;
        backtracks = 0;

        cout << "\n[Reset] Nodes = "
             << nodes
             << ", Backtracks = "
             << backtracks
             << endl;

        bool result;

        // اختيار الخوارزمية
        if (improved) {

            cout << "\nBacktracking + MRV + FC\n";
            cout << "================================\n";

            result = improvedBacktracking(
                domains.values
            );

        } else {

            cout << "\nNormal Backtracking\n";
            cout << "================================\n";

            result = backtracking(0);
        }

        // عرض نتيجة البحث
        if (result) {

            printSolution();

        } else {

            cout << "No solution found.\n";
        }

        // عرض العدادات النهائية
        cout << "\nExplored Nodes: "
             << nodes << endl;

        cout << "Backtracks: "
             << backtracks << endl;
    }
};


// ========================================
// Main - الدالة الرئيسية
// ========================================

int main() {

    cout << "CSP DEBUGGING TEST\n";
    cout << "================================\n";

    // استخدام القيود الأصلية للاختبار
    Solver original(0);

    // اختبار Backtracking العادية
    original.solve(false);

    // اختبار Backtracking المحسنة
    original.solve(true);

    return 0;
}
