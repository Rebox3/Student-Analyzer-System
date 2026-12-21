#include "Student.h"

#include <iostream>

using namespace std;

void printStudent(const Student& student)
{
    cout << "Roll No: " << student.rollNo << endl;
    cout << "Name: " << student.name << endl;
    cout << "Total: " << student.total << endl;
    cout << "Average: " << student.average << endl;
    cout << "Percentage: " << student.percentage << "%" << endl;
    cout << "Grade: " << student.grade << endl;
    cout << "Rank: " << student.rank << endl;
}