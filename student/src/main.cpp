#include <iostream>
#include <vector>
#include <string>

#include "Student.h"
#include "Analyzer.h"
#include "Database.h"
#include "OSManager.h"
#include <cstdlib>

using namespace std;

static bool chooseClass(Database& db, int& activeClassId,
                        string& activeClassName,
                        vector<Student>& students,
                        vector<string>& subjects)
{
    auto classes = db.listClasses();
    cout << "\nClasses:\n";
    for (size_t i = 0; i < classes.size(); ++i)
        cout << (i + 1) << ". " << classes[i].second << "\n";
    cout << "0. Create a new class\nChoose: ";
    int choice;
    if (!(cin >> choice)) return false;

    if (choice == 0)
    {
        cout << "Class name (for example, Grade 10-A): ";
        cin >> ws;
        getline(cin, activeClassName);
        activeClassId = db.createClass(activeClassName);
        if (activeClassId < 0) return false;
        int count;
        cout << "Number of subjects: ";
        cin >> count;
        if (count < 1 || count > 30) { cout << "Enter 1 to 30 subjects.\n"; return false; }
        subjects.clear();
        for (int i = 0; i < count; ++i)
        {
            string subject;
            cout << "Subject " << i + 1 << ": ";
            cin >> ws;
            getline(cin, subject);
            if (!db.addClassSubject(activeClassId, subject)) return false;
            subjects.push_back(subject);
        }
        students.clear();
    }
    else
    {
        if (choice < 1 || static_cast<size_t>(choice) > classes.size())
        { cout << "Invalid class choice.\n"; return false; }
        activeClassId = classes[choice - 1].first;
        activeClassName = classes[choice - 1].second;
        if (!db.loadClassData(activeClassId, students, subjects)) return false;
        calculateResults(students);
    }
    cout << "Active class: " << activeClassName << "\n";
    return true;
}

static void addStudent(Database& db, int classId,
                       const vector<string>& subjects,
                       vector<Student>& students)
{
    if (classId == 0 || subjects.empty())
    { cout << "Select or create a class first.\n"; return; }

    Student student;
    cout << "Roll No: "; cin >> student.rollNo;
    cout << "Name: "; cin >> ws; getline(cin, student.name);
    student.marks.resize(subjects.size());
    for (size_t i = 0; i < subjects.size(); ++i)
    {
        do
        {
            cout << "Marks in " << subjects[i] << " (0-100): ";
            cin >> student.marks[i];
            if (!cin) { cin.clear(); cin.ignore(10000, '\n'); student.marks[i] = -1; }
        } while (student.marks[i] < 0 || student.marks[i] > 100);
    }

    int id = db.insertStudent(classId, student);
    if (id < 0)
    { cout << "Could not save student. Check whether that roll number is already used in this class.\n"; return; }
    student.id = id;
    for (size_t i = 0; i < subjects.size(); ++i)
    {
        db.insertSubject(subjects[i]);
        int subjectId = db.getSubjectId(subjects[i]);
        if (subjectId < 0 || !db.insertMarks(id, subjectId, student.marks[i]))
        { cout << "A mark could not be saved; check the database error above.\n"; return; }
    }
    students.push_back(student);
    calculateResults(students);
    for (const Student& item : students)
        if (item.id == id) db.saveAnalysisResult(item);
    cout << "Student and marks saved.\n";
}

static void printMenu(const string& className)
{
    cout << "\n========== STUDENT ANALYZER =========="
         << "\nActive class: " << (className.empty() ? "(none)" : className)
         << "\n1. Select or create class"
         << "\n2. Add student and marks"
         << "\n3. Display saved student records"
         << "\n4. Search student"
         << "\n5. Show topper"
         << "\n6. Class summary"
         << "\n7. Failed students"
         << "\n8. Subject toppers"
         << "\n9. Delete one student by roll number"
         << "\n10. Delete all student records in active class"
         << "\n11. Delete a class"
         << "\n12. Run OS process analysis"
         << "\n13. Exit\n";
}

int main()
{
    vector<Student> students;
    vector<string> subjects;
    int activeClassId = 0;
    string activeClassName;
    Database database;
    const char* password = std::getenv("MYSQL_PASSWORD");
if (password == nullptr) {
    std::cerr << "Set MYSQL_PASSWORD first.\n";
    return 1;
}
string mysqlPassword = password;
    if (!database.connect("localhost", "root", mysqlPassword, "student_analyzer"))
    { cout << "Database connection failed.\n"; return 1; }

    bool running = true;
    while (running)
    {
        printMenu(activeClassName);
        int choice;
        cout << "Enter choice: ";
        if (!(cin >> choice)) break;
        switch (choice)
        {
            case 1:
                if (!chooseClass(database, activeClassId, activeClassName, students, subjects))
                    cout << "Could not open that class.\n";
                break;
            case 2:
                addStudent(database, activeClassId, subjects, students);
                break;
            case 3:
                if (activeClassId == 0) cout << "Select a class first.\n";
                else viewAllStudents(students, subjects);
                break;
            case 4: if (activeClassId) searchStudent(students); else cout << "Select a class first.\n"; break;
            case 5: if (activeClassId) showTopper(students); else cout << "Select a class first.\n"; break;
            case 6: if (activeClassId) classSummary(students); else cout << "Select a class first.\n"; break;
            case 7: if (activeClassId) failedStudents(students); else cout << "Select a class first.\n"; break;
            case 8: if (activeClassId) subjectTopper(students, subjects); else cout << "Select a class first.\n"; break;
            case 9:
            {
                if (!activeClassId) { cout << "Select a class first.\n"; break; }
                int roll; cout << "Roll number to delete: "; cin >> roll;
                if (database.deleteStudent(activeClassId, roll))
                { database.loadClassData(activeClassId, students, subjects); calculateResults(students); cout << "Student and related marks deleted.\n"; }
                else cout << "Student was not found or could not be deleted.\n";
                break;
            }
            case 10:
                if (!activeClassId) cout << "Select a class first.\n";
                else
                {
                    cout << "Delete every student and mark in " << activeClassName << "? Type YES to confirm: ";
                    string confirm; cin >> confirm;
                    if (confirm == "YES" && database.clearClass(activeClassId))
                    { students.clear(); cout << "Records cleared for this class.\n"; }
                    else if (confirm != "YES") cout << "Cancelled.\n";
                }
                break;
            case 11:
            {
                auto classes = database.listClasses();
                if (classes.empty()) { cout << "No classes to delete.\n"; break; }
                cout << "Classes:\n";
                for (size_t i = 0; i < classes.size(); ++i)
                    cout << (i + 1) << ". " << classes[i].second << "\n";
                cout << "Choose class number to delete (0 cancels): ";
                int selection; cin >> selection;
                if (selection == 0) { cout << "Cancelled.\n"; break; }
                if (selection < 1 || static_cast<size_t>(selection) > classes.size())
                { cout << "Invalid class choice.\n"; break; }
                int classId = classes[selection - 1].first;
                string className = classes[selection - 1].second;
                cout << "This deletes class '" << className
                     << "' and all its students, marks, and analysis. Type DELETE to confirm: ";
                string confirm; cin >> confirm;
                if (confirm == "DELETE" && database.deleteClass(classId))
                {
                    cout << "Class and its records deleted.\n";
                    if (activeClassId == classId)
                    {
                        activeClassId = 0;
                        activeClassName.clear();
                        subjects.clear();
                        students.clear();
                    }
                }
                else if (confirm != "DELETE") cout << "Cancelled.\n";
                break;
            }
            case 12: if (activeClassId) runOSAnalysis(students, database); else cout << "Select a class first.\n"; break;
            case 13: running = false; break;
            default: cout << "Invalid choice.\n";
        }
    }
    return 0;
}
