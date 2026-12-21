#ifndef DATABASE_H
#define DATABASE_H

#include "Student.h"

#include <vector>
#include <string>
#include <utility>

#include <mysql/mysql.h>

using namespace std;

class Database
{
private:

    MYSQL* connection;

public:

    Database();

    ~Database();

    bool connect(
        string host,
        string username,
        string password,
        string database
    );

    bool execute(string query);

    vector<pair<int, string>> listClasses();
    int createClass(const string& className);
    bool addClassSubject(int classId, const string& subjectName);
    bool loadClassData(int classId, vector<Student>& students,
                       vector<string>& subjects);
    bool deleteStudent(int classId, int rollNo);
    bool clearClass(int classId);
    bool deleteClass(int classId);

    int insertStudent(
        int classId,
        const Student& student
    );

    int getSubjectId(
        const string& subject
    );

    void insertSubject(
        const string& subject
    );

    bool insertMarks(
        int studentId,
        int subjectId,
        double marks
    );

    void saveAnalysisResult(
        const Student& student
    );

    void saveProcessLog(
        const string& processName,
        int processId,
        const string& operation,
        const string& status
    );

    void close();

    bool isConnected();
};

#endif
