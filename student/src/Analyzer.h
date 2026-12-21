#ifndef ANALYZER_H
#define ANALYZER_H

#include "Student.h"

#include <vector>
#include <string>

using namespace std;

string calculateGrade(double percentage);

void calculateResults(vector<Student>& students);

void viewAllStudents(
    const vector<Student>& students,
    const vector<string>& subjects
);

void searchStudent(
    const vector<Student>& students
);

void showTopper(
    const vector<Student>& students
);

void classSummary(
    const vector<Student>& students
);

void failedStudents(
    const vector<Student>& students
);

void subjectTopper(
    const vector<Student>& students,
    const vector<string>& subjects
);

#endif