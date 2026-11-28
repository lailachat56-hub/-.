#include <iostream>
#include <vector>
#include <string>
#include <chrono>

using namespace std;

// عدد المناوبات والأطباء
const int SHIFTS = 6;
const int DOCTORS = 3;

// القيمة -1 تعني أن المناوبة لم يتم إسنادها بعد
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

    // تمثيل الأطباء بالأرقام:
    // Adams = 0
    // Baker = 1
    // Clark = 2

    vector<string> doctors = {
        "Adams", "Baker", "Clark"
    };

    vector<vector<int>> values;

    Domains(int specialist = 0) {

        // في البداية كل مناوبة متاحة للأطباء الثلاثة
        values = vector<vector<int>>(
            SHIFTS, {0, 1, 2}
        );

        // تطبيق قيد التخصص على السبت بالليل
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

    // التحقق من القيود أثناء إسناد المناوبات
    bool isValid(const vector<int>& assignment) {

        // القيد الأول: فترة الراحة
        // طبيب الجمعة بالليل لا يعمل السبت صباحا

        if (assignment[1] != UNASSIGNED &&
            assignment[2] != UNASSIGNED &&
            assignment[1] == assignment[2]) {

            return false;
        }

        // طبيب السبت بالليل لا يعمل الأحد صباحا

        if (assignment[3] != UNASSIGNED &&
            assignment[4] != UNASSIGNED &&
            assignment[3] == assignment[4]) {

            return false;
        }

        // القيد الثاني: تغطية التخصص
        // السبت بالليل للطبيب المحدد

        if (assignment[3] != UNASSIGNED &&
            assignment[3] != specialist) {

            return false;
        }

        return true;
    }

    // التحقق من قيد العدالة بعد اكتمال الإسناد
    bool checkFairness(const vector<int>& assignment) {

        vector<bool> worked(DOCTORS, false);

        // تسجيل الأطباء الذين تم إسناد مناوبات لهم
        for (int doctor : assignment) {

            if (doctor != UNASSIGNED) {
                worked[doctor] = true;
            }
        }

        // يجب أن يكون كل طبيب قد عمل مرة على الأقل
        for (bool value : worked) {

            if (!value) {
                return false;
            }
        }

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

    // تخزين الحل الحالي
    vector<int> assignment;

    // عداد العقد المستكشفة
    int nodes;

    // عداد مرات التراجع
    int backtracks;


    // التحقق من اكتمال إسناد جميع المناوبات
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

        // زيادة عدد العقد عند دخول حالة جديدة
        nodes++;

        // إذا تم إسناد جميع المناوبات
        if (index == SHIFTS) {

            // التحقق من جميع القيود
            return constraints.isValid(assignment)
                && constraints.checkFairness(assignment);
        }

        // تجربة الأطباء المتاحين للمناوبة الحالية
        for (int doctor : domains.values[index]) {

            assignment[index] = doctor;

            // إذا كان الإسناد لا يخالف القيود
            if (constraints.isValid(assignment)) {

                // الانتقال إلى المناوبة التالية
                if (backtracking(index + 1)) {
                    return true;
                }

                // تسجيل التراجع عند فشل الفرع
                backtracks++;
            }

            // إلغاء الإسناد وتجربة طبيب آخر
            assignment[index] = UNASSIGNED;
        }

        return false;
    }


    // ========================================
    // MRV - أقل عدد من القيم المتبقية
    // ========================================

    int selectMRV(
        const vector<vector<int>>& currentDomains) {

        int selected = -1;
        int minimum = DOCTORS + 1;

        // المرور على جميع المناوبات
        for (int i = 0; i < SHIFTS; i++) {

            // اختيار المناوبة غير المسندة
            // التي لديها أقل عدد من القيم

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

            // مجال جديد لتخزين القيم الصحيحة فقط
            vector<int> legalValues;

            // تجربة كل طبيب موجود في المجال
            for (int doctor : currentDomains[i]) {

                // إسناد مؤقت للتحقق من القيود
                assignment[i] = doctor;

                if (constraints.isValid(assignment)) {

                    legalValues.push_back(doctor);
                }

                // إلغاء الإسناد المؤقت
                assignment[i] = UNASSIGNED;
            }

            // تحديث المجال بالقيم المسموح بها فقط
            currentDomains[i] = legalValues;

            // إذا أصبح المجال فارغا فلا يوجد حل
            // لهذا الفرع ويجب الرجوع للخلف

            if (currentDomains[i].empty()) {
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

        // إذا تم إسناد جميع المناوبات
        if (isComplete()) {

            return constraints.isValid(assignment)
                && constraints.checkFairness(assignment);
        }

        // اختيار المناوبة باستخدام MRV
        int index = selectMRV(currentDomains);

        // تجربة القيم المتبقية في مجال المناوبة
        for (int doctor : currentDomains[index]) {

            assignment[index] = doctor;

            if (constraints.isValid(assignment)) {

                // إنشاء نسخة من المجالات حتى لا نفقد
                // القيم الأصلية عند الرجوع للخلف

                vector<vector<int>> newDomains =
                    currentDomains;

                // تطبيق الفحص الأمامي
                if (forwardChecking(newDomains)) {

                    // متابعة البحث باستخدام المجالات الجديدة
                    if (improvedBacktracking(newDomains)) {

                        return true;
                    }
                }

                // تسجيل التراجع عند فشل الفرع
                backtracks++;
            }

            // إلغاء الإسناد عند فشل الاختيار
            assignment[index] = UNASSIGNED;
        }

        return false;
    }


    // عرض جدول المناوبات الناتج
    void printSolution() {

        for (int i = 0; i < SHIFTS; i++) {

            cout << variables.names[i]
                 << " : "
                 << domains.doctors[assignment[i]]
                 << endl;
        }
    }


public:

    // تهيئة الكائن وتحديد طبيب التخصص
    Solver(int specialist = 0)
        : domains(specialist),
          constraints(specialist) {

        assignment = vector<int>(
            SHIFTS, UNASSIGNED
        );

        nodes = 0;
        backtracks = 0;
    }


    // تشغيل الخوارزمية المطلوبة وحساب النتائج
    void solve(bool improved) {

        // إعادة تهيئة المتغيرات قبل كل تشغيل
        assignment.assign(SHIFTS, UNASSIGNED);

        nodes = 0;
        backtracks = 0;

        bool result;

        // تسجيل وقت بداية التنفيذ
        auto start =
            chrono::steady_clock::now();

        // اختيار طريقة الحل
        if (improved) {

            result = improvedBacktracking(
                domains.values
            );

        } else {

            result = backtracking(0);
        }

        // تسجيل وقت نهاية التنفيذ
        auto end =
            chrono::steady_clock::now();

        // حساب الزمن بالميكروثانية
        double time =
            chrono::duration<double, micro>(
                end - start
            ).count();

        // عرض اسم الخوارزمية
        if (improved) {

            cout << "\nBacktracking + MRV + FC\n";

        } else {

            cout << "\nNormal Backtracking\n";
        }

        cout << "----------------------------\n";

        // عرض الحل إذا تم العثور عليه
        if (result) {

            printSolution();

        } else {

            cout << "No solution found.\n";
        }

        // عرض نتائج التنفيذ للمقارنة
        cout << "\nExplored Nodes: "
             << nodes << endl;

        cout << "Backtracks: "
             << backtracks << endl;

        cout << "Execution Time: "
             << time << " microseconds\n";
    }
};


// ========================================
// Main - الدالة الرئيسية
// ========================================

int main() {

    // التجربة الأولى: القيود الأصلية
    // الطبيب Adams يعمل السبت بالليل

    cout << "Original Constraints\n";
    cout << "============================\n";

    Solver original(0);

    // تشغيل Backtracking العادية
    original.solve(false);

    // تشغيل Backtracking المحسنة
    original.solve(true);


    // التجربة الثانية: تغيير قيد التخصص
    // تعيين Baker بدلا من Adams

    cout << "\nModified Constraints\n";
    cout << "============================\n";

    Solver modified(1);

    // تشغيل الطريقتين بعد تغيير القيد
    modified.solve(false);
    modified.solve(true);

    return 0;
}