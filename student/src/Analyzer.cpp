#include "Analyzer.h"

#include <iostream>
#include <iomanip>
#include <algorithm>
#include <limits>

using namespace std;

// ===============================
// GRADE
// ===============================

string calculateGrade(double percentage)
{
    if (percentage >= 90)
        return "A+";

    if (percentage >= 80)
        return "A";

    if (percentage >= 70)
        return "B+";

    if (percentage >= 60)
        return "B";

    if (percentage >= 50)
        return "C";

    if (percentage >= 40)
        return "D";

    return "F";
}

// ===============================
// CALCULATE RESULTS
// ===============================

void calculateResults(vector<Student>& students)
{
    for (Student& student : students)
    {
        student.total = 0;

        for (double mark : student.marks)
        {
            student.total += mark;
        }

        if (!student.marks.empty())
        {
            student.average =
                student.total / student.marks.size();

            student.percentage =
                (student.total /
                (student.marks.size() * 100.0)) * 100.0;
        }

        student.grade =
            calculateGrade(student.percentage);
    }

    // ===============================
    // RANK CALCULATION
    // ===============================

    vector<int> indexes(students.size());

    for (int i = 0; i < students.size(); i++)
    {
        indexes[i] = i;
    }

    sort(
        indexes.begin(),
        indexes.end(),
        [&](int a, int b)
        {
            return students[a].percentage >
                   students[b].percentage;
        }
    );

    for (int i = 0; i < indexes.size(); i++)
    {
        students[indexes[i]].rank = i + 1;
    }
}

// ===============================
// VIEW ALL STUDENTS
// ===============================

void viewAllStudents(
    const vector<Student>& students,
    const vector<string>& subjects)
{
    if (students.empty())
    {
        cout << "\033[31mNo student data available!\033[0m\n";
        return;
    }

    cout << "\n============================================\n";
    cout << "           STUDENT REPORT\n";
    cout << "============================================\n";

    cout << fixed << setprecision(2);

    for (const Student& student : students)
    {
        cout << "\nRoll No     : " << student.rollNo;
        cout << "\nName        : " << student.name;

        cout << "\nMarks:\n";

        for (int i = 0; i < subjects.size(); i++)
        {
            cout << "  "
                 << subjects[i]
                 << " : "
                 << student.marks[i]
                 << endl;
        }

        cout << "Total       : " << student.total << endl;
        cout << "Average     : " << student.average << endl;
        cout << "Percentage  : " << student.percentage << "%" << endl;
        cout << "Grade       : " << student.grade << endl;
        cout << "Rank        : " << student.rank << endl;

        if (student.percentage >= 40)
            cout << "Status      : \033[32mPASS\033[0m\n";
        else
            cout << "Status      : \033[31mFAIL\033[0m\n";

        cout << "--------------------------------------------\n";
    }
}

// ===============================
// SEARCH STUDENT
// ===============================

void searchStudent(
    const vector<Student>& students)
{
    if (students.empty())
    {
        cout << "No data available!\n";
        return;
    }

    int roll;

    cout << "Enter Roll No: ";
    cin >> roll;

    for (const Student& student : students)
    {
        if (student.rollNo == roll)
        {
            cout << "\nStudent Found!\n";

            cout << "Name       : "
                 << student.name << endl;

            cout << fixed << setprecision(2);

            cout << "Percentage : "
                 << student.percentage
                 << "%\n";

            cout << "Grade      : "
                 << student.grade << endl;

            cout << "Rank       : "
                 << student.rank << endl;

            return;
        }
    }

    cout << "\033[31mStudent not found!\033[0m\n";
}

// ===============================
// TOPPER
// ===============================

void showTopper(
    const vector<Student>& students)
{
    if (students.empty())
    {
        cout << "No data available!\n";
        return;
    }

    int topper = 0;

    for (int i = 1; i < students.size(); i++)
    {
        if (students[i].percentage >
            students[topper].percentage)
        {
            topper = i;
        }
    }

    cout << "\n================================\n";
    cout << "             TOPPER\n";
    cout << "================================\n";

    cout << "Roll No    : "
         << students[topper].rollNo << endl;

    cout << "Name       : "
         << students[topper].name << endl;

    cout << fixed << setprecision(2);

    cout << "Percentage : "
         << students[topper].percentage
         << "%\n";

    cout << "Grade      : "
         << students[topper].grade << endl;
}

// ===============================
// CLASS SUMMARY
// ===============================

void classSummary(
    const vector<Student>& students)
{
    if (students.empty())
    {
        cout << "No data available!\n";
        return;
    }

    double sum = 0;

    int pass = 0;
    int fail = 0;

    for (const Student& student : students)
    {
        sum += student.percentage;

        if (student.percentage >= 40)
            pass++;
        else
            fail++;
    }

    double classAverage =
        sum / students.size();

    cout << "\n================================\n";
    cout << "          CLASS SUMMARY\n";
    cout << "================================\n";

    cout << fixed << setprecision(2);

    cout << "Students       : "
         << students.size() << endl;

    cout << "Class Average  : "
         << classAverage << "%\n";

    cout << "Passed         : "
         << pass << endl;

    cout << "Failed         : "
         << fail << endl;
}

// ===============================
// FAILED STUDENTS
// ===============================

void failedStudents(
    const vector<Student>& students)
{
    cout << "\n================================\n";
    cout << "         FAILED STUDENTS\n";
    cout << "================================\n";

    bool found = false;

    for (const Student& student : students)
    {
        if (student.percentage < 40)
        {
            cout << "Roll No: "
                 << student.rollNo
                 << " | "
                 << student.name
                 << endl;

            found = true;
        }
    }

    if (!found)
    {
        cout << "\033[32mNo failed students!\033[0m\n";
    }
}

// ===============================
// SUBJECT TOPPER
// ===============================

void subjectTopper(
    const vector<Student>& students,
    const vector<string>& subjects)
{
    if (students.empty())
    {
        cout << "No data available!\n";
        return;
    }

    cout << "\n================================\n";
    cout << "         SUBJECT TOPPERS\n";
    cout << "================================\n";

    for (int j = 0; j < subjects.size(); j++)
    {
        int topper = 0;

        for (int i = 1; i < students.size(); i++)
        {
            if (students[i].marks[j] >
                students[topper].marks[j])
            {
                topper = i;
            }
        }

        cout << subjects[j]
             << " : "
             << students[topper].name
             << " ("
             << students[topper].marks[j]
             << ")\n";
    }
}