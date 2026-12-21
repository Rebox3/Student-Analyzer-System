#ifndef OSMANAGER_H
#define OSMANAGER_H

#include "Student.h"
#include "Database.h"

#include <vector>

using namespace std;

void runOSAnalysis(
    const vector<Student>& students,
    Database& database
);

#endif