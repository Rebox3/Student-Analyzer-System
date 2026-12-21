    #include "Database.h"

#include <iostream>
#include <vector>
#include <utility>

using namespace std;

static string escapeSql(MYSQL* connection, const string& value)
{
    string escaped(value.size() * 2 + 1, '\0');
    unsigned long length = mysql_real_escape_string(
        connection, escaped.data(), value.c_str(),
        static_cast<unsigned long>(value.size()));
    escaped.resize(length);
    return escaped;
}

// ===============================
// CONSTRUCTOR
// ===============================

Database::Database()
{
    connection = mysql_init(nullptr);
}

// ===============================
// DESTRUCTOR
// ===============================

Database::~Database()
{
    close();
}

// ===============================
// CONNECT
// ===============================

bool Database::connect(
    string host,
    string username,
    string password,
    string database)
{
    if (connection == nullptr)
    {
        connection = mysql_init(nullptr);
    }

    if (!mysql_real_connect(
            connection,
            host.c_str(),
            username.c_str(),
            password.c_str(),
            database.c_str(),
            3306,
            nullptr,
            0))
    {
        cout << "\033[31m";
        cout << "MySQL Connection Failed!\n";
        cout << mysql_error(connection);
        cout << "\033[0m\n";

        return false;
    }

    cout << "\033[32m";
    cout << "MySQL Connected Successfully!\n";
    cout << "\033[0m";

    return true;
}

// ===============================
// EXECUTE QUERY
// ===============================

bool Database::execute(string query)
{
    if (mysql_query(
            connection,
            query.c_str()) != 0)
    {
        cout << "\033[31m";
        cout << "SQL Error: "
             << mysql_error(connection);
        cout << "\033[0m\n";

        return false;
    }

    return true;
}

vector<pair<int, string>> Database::listClasses()
{
    vector<pair<int, string>> classes;
    if (mysql_query(connection,
        "SELECT class_id,class_name FROM classes ORDER BY class_name") != 0)
        return classes;
    MYSQL_RES* result = mysql_store_result(connection);
    if (!result) return classes;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(result)) != nullptr)
        classes.push_back({stoi(row[0]), row[1] ? row[1] : ""});
    mysql_free_result(result);
    return classes;
}

int Database::createClass(const string& className)
{
    string name = escapeSql(connection, className);
    if (!execute("INSERT INTO classes(class_name) VALUES('" + name + "')"))
        return -1;
    return static_cast<int>(mysql_insert_id(connection));
}

bool Database::addClassSubject(int classId, const string& subjectName)
{
    string subject = escapeSql(connection, subjectName);
    if (!execute("INSERT IGNORE INTO subjects(subject_name) VALUES('" + subject + "')"))
        return false;
    int subjectId = getSubjectId(subjectName);
    if (subjectId < 0) return false;
    return execute("INSERT IGNORE INTO class_subjects(class_id,subject_id) VALUES(" +
                   to_string(classId) + "," + to_string(subjectId) + ")");
}

bool Database::loadClassData(int classId, vector<Student>& students,
                             vector<string>& subjects)
{
    students.clear();
    subjects.clear();
    vector<int> subjectIds;
    string query = "SELECT s.subject_id,s.subject_name FROM class_subjects cs "
        "JOIN subjects s ON s.subject_id=cs.subject_id WHERE cs.class_id=" +
        to_string(classId) + " ORDER BY s.subject_id";
    if (mysql_query(connection, query.c_str()) != 0) return false;
    MYSQL_RES* result = mysql_store_result(connection);
    if (!result) return false;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(result)) != nullptr)
    {
        subjectIds.push_back(stoi(row[0]));
        subjects.push_back(row[1] ? row[1] : "");
    }
    mysql_free_result(result);

    query = "SELECT student_id,roll_no,name FROM students WHERE class_id=" +
            to_string(classId) + " ORDER BY roll_no";
    if (mysql_query(connection, query.c_str()) != 0) return false;
    result = mysql_store_result(connection);
    if (!result) return false;
    while ((row = mysql_fetch_row(result)) != nullptr)
    {
        Student student;
        student.id = stoi(row[0]);
        student.rollNo = stoi(row[1]);
        student.name = row[2] ? row[2] : "";
        student.marks.assign(subjectIds.size(), 0.0);
        for (size_t j = 0; j < subjectIds.size(); ++j)
        {
            string markQuery = "SELECT marks_obtained FROM marks WHERE student_id=" +
                to_string(student.id) + " AND subject_id=" +
                to_string(subjectIds[j]) + " AND semester_id=1 ORDER BY mark_id DESC LIMIT 1";
            if (mysql_query(connection, markQuery.c_str()) == 0)
            {
                MYSQL_RES* markResult = mysql_store_result(connection);
                if (markResult)
                {
                    MYSQL_ROW markRow = mysql_fetch_row(markResult);
                    if (markRow && markRow[0]) student.marks[j] = stod(markRow[0]);
                    mysql_free_result(markResult);
                }
            }
        }
        students.push_back(student);
    }
    mysql_free_result(result);
    return true;
}

bool Database::deleteStudent(int classId, int rollNo)
{
    string query = "SELECT student_id FROM students WHERE class_id=" +
        to_string(classId) + " AND roll_no=" + to_string(rollNo);
    if (mysql_query(connection, query.c_str()) != 0) return false;
    MYSQL_RES* result = mysql_store_result(connection);
    if (!result) return false;
    MYSQL_ROW row = mysql_fetch_row(result);
    if (!row) { mysql_free_result(result); return false; }
    int studentId = stoi(row[0]);
    mysql_free_result(result);
    if (!execute("DELETE FROM marks WHERE student_id=" + to_string(studentId))) return false;
    if (!execute("DELETE FROM analysis_results WHERE student_id=" + to_string(studentId))) return false;
    return execute("DELETE FROM students WHERE student_id=" + to_string(studentId));
}

bool Database::clearClass(int classId)
{
    string ids = "SELECT student_id FROM students WHERE class_id=" + to_string(classId);
    if (!execute("DELETE FROM marks WHERE student_id IN (" + ids + ")")) return false;
    if (!execute("DELETE FROM analysis_results WHERE student_id IN (" + ids + ")")) return false;
    return execute("DELETE FROM students WHERE class_id=" + to_string(classId));
}

bool Database::deleteClass(int classId)
{
    if (!execute("START TRANSACTION")) return false;
    string studentIds = "SELECT student_id FROM students WHERE class_id=" + to_string(classId);
    bool ok = execute("DELETE FROM marks WHERE student_id IN (" + studentIds + ")") &&
              execute("DELETE FROM analysis_results WHERE student_id IN (" + studentIds + ")") &&
              execute("DELETE FROM students WHERE class_id=" + to_string(classId)) &&
              execute("DELETE FROM class_subjects WHERE class_id=" + to_string(classId)) &&
              execute("DELETE FROM classes WHERE class_id=" + to_string(classId));
    if (!ok)
    {
        execute("ROLLBACK");
        return false;
    }
    if (!execute("COMMIT"))
    {
        execute("ROLLBACK");
        return false;
    }
    return true;
}

// ===============================
// INSERT STUDENT
// ===============================

int Database::insertStudent(
    int classId,
    const Student& student)
{
    string query =
        "INSERT INTO students(class_id,roll_no,name) VALUES(" +
        to_string(classId) + "," +
        to_string(student.rollNo) +
        ",'" +
        escapeSql(connection, student.name) +
        "')";

    if (!execute(query))
        return -1;

    return mysql_insert_id(connection);
}

// ===============================
// INSERT SUBJECT
// ===============================

void Database::insertSubject(
    const string& subject)
{
    string query =
        "INSERT IGNORE INTO subjects(subject_name) VALUES('" +
        escapeSql(connection, subject) +
        "')";

    execute(query);
}

// ===============================
// GET SUBJECT ID
// ===============================

int Database::getSubjectId(
    const string& subject)
{
    string query =
        "SELECT subject_id "
        "FROM subjects "
        "WHERE subject_name='" +
        escapeSql(connection, subject) +
        "'";

    if (mysql_query(
            connection,
            query.c_str()) != 0)
    {
        return -1;
    }

    MYSQL_RES* result =
        mysql_store_result(connection);

    if (result == nullptr)
        return -1;

    MYSQL_ROW row =
        mysql_fetch_row(result);

    if (row == nullptr)
    {
        mysql_free_result(result);
        return -1;
    }

    int id =
        stoi(row[0]);

    mysql_free_result(result);

    return id;
}

// ===============================
// INSERT MARKS
// ===============================
bool Database::insertMarks(
    int studentId,
    int subjectId,
    double marks)
{
    string query =
        "INSERT INTO marks"
        "(student_id,subject_id,marks_obtained,semester_id,marks)"
        " VALUES(" +
        to_string(studentId) +
        "," +
        to_string(subjectId) +
        "," +
        to_string(marks) +
        ",1," +
        to_string(marks) +
        ")";

    return execute(query);
}

// ===============================
// SAVE ANALYSIS
// ===============================

void Database::saveAnalysisResult(
    const Student& student)
{
    string query =
        "INSERT INTO analysis_results"
        "(student_id,total,average,percentage,grade,rank_no)"
        " VALUES(" +
        to_string(student.id) +
        "," +
        to_string(student.total) +
        "," +
        to_string(student.average) +
        "," +
        to_string(student.percentage) +
        ",'" +
        student.grade +
        "'," +
        to_string(student.rank) +
        ")";

    execute(query);
}

// ===============================
// PROCESS LOG
// ===============================

void Database::saveProcessLog(
    const string& processName,
    int processId,
    const string& operation,
    const string& status)
{
    string query =
        "INSERT INTO process_logs"
        "(process_name,process_id,operation,status)"
        " VALUES('" +
        processName +
        "'," +
        to_string(processId) +
        ",'" +
        operation +
        "','" +
        status +
        "')";

    execute(query);
}

// ===============================
// CLOSE
// ===============================

void Database::close()
{
    if (connection != nullptr)
    {
        mysql_close(connection);
        connection = nullptr;
    }
}

// ===============================
// STATUS
// ===============================

bool Database::isConnected()
{
    return connection != nullptr;
}
