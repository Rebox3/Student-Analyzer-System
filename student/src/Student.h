#ifndef STUDENT_H
#define STUDENT_H

#include <string>
#include <vector>

using namespace std;

struct Student
{
    int id;
    int rollNo;

    string name;

    vector<double> marks;

    double total;
    double average;
    double percentage;

    string grade;
    int rank;

    Student()
    {
        id = 0;
        rollNo = 0;
        total = 0;
        average = 0;
        percentage = 0;
        rank = 0;
    }
};

#endif