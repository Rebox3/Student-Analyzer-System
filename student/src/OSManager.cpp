#include "OSManager.h"

#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <cstring>

using namespace std;

// ===============================
// PROCESS 1
// AVERAGE
// ===============================

void averageProcess(
    const vector<Student>& students,
    int writePipe)
{
    double sum = 0;

    for (const Student& student : students)
    {
        sum += student.percentage;
    }

    double average =
        sum / students.size();

    string message =
        "Class Average = " +
        to_string(average);

    write(
        writePipe,
        message.c_str(),
        message.size() + 1
    );

    close(writePipe);

    exit(0);
}

// ===============================
// PROCESS 2
// TOPPER
// ===============================

void topperProcess(
    const vector<Student>& students,
    int writePipe)
{
    int topper = 0;

    for (int i = 1; i < students.size(); i++)
    {
        if (students[i].percentage >
            students[topper].percentage)
        {
            topper = i;
        }
    }

    string message =
        "Topper = " +
        students[topper].name;

    write(
        writePipe,
        message.c_str(),
        message.size() + 1
    );

    close(writePipe);

    exit(0);
}

// ===============================
// PROCESS 3
// FAILED STUDENTS
// ===============================

void failedProcess(
    const vector<Student>& students,
    int writePipe)
{
    int count = 0;

    for (const Student& student : students)
    {
        if (student.percentage < 40)
        {
            count++;
        }
    }

    string message =
        "Failed Students = " +
        to_string(count);

    write(
        writePipe,
        message.c_str(),
        message.size() + 1
    );

    close(writePipe);

    exit(0);
}

// ===============================
// MAIN OS FUNCTION
// ===============================

void runOSAnalysis(
    const vector<Student>& students,
    Database& database)
{
    if (students.empty())
    {
        cout << "No students available!\n";
        return;
    }

    cout << "\n";
    cout << "============================================\n";
    cout << "        OS PROCESS ANALYSIS\n";
    cout << "============================================\n";

    // =========================================
    // THREE PIPES
    // =========================================

    int pipe1[2];
    int pipe2[2];
    int pipe3[2];

    pipe(pipe1);
    pipe(pipe2);
    pipe(pipe3);

    // =========================================
    // PROCESS 1
    // =========================================

    pid_t p1 = fork();

    if (p1 == 0)
    {
        close(pipe1[0]);

        averageProcess(
            students,
            pipe1[1]
        );
    }

    // =========================================
    // PROCESS 2
    // =========================================

    pid_t p2 = fork();

    if (p2 == 0)
    {
        close(pipe2[0]);

        topperProcess(
            students,
            pipe2[1]
        );
    }

    // =========================================
    // PROCESS 3
    // =========================================

    pid_t p3 = fork();

    if (p3 == 0)
    {
        close(pipe3[0]);

        failedProcess(
            students,
            pipe3[1]
        );
    }

    // =========================================
    // PARENT
    // =========================================

    close(pipe1[1]);
    close(pipe2[1]);
    close(pipe3[1]);

    char buffer1[256];
    char buffer2[256];
    char buffer3[256];

    memset(buffer1, 0, sizeof(buffer1));
    memset(buffer2, 0, sizeof(buffer2));
    memset(buffer3, 0, sizeof(buffer3));

    read(
        pipe1[0],
        buffer1,
        sizeof(buffer1)
    );

    read(
        pipe2[0],
        buffer2,
        sizeof(buffer2)
    );

    read(
        pipe3[0],
        buffer3,
        sizeof(buffer3)
    );

    close(pipe1[0]);
    close(pipe2[0]);
    close(pipe3[0]);

    // =========================================
    // WAIT FOR CHILDREN
    // =========================================

    waitpid(p1, nullptr, 0);
    waitpid(p2, nullptr, 0);
    waitpid(p3, nullptr, 0);

    // =========================================
    // DISPLAY
    // =========================================

    cout << "\n\033[36mPROCESS INFORMATION\033[0m\n";

    cout << "P1 Average Calculator\n";
    cout << "PID: " << p1 << endl;
    cout << "Status: \033[32mCOMPLETED\033[0m\n";

    cout << "\nP2 Topper Calculator\n";
    cout << "PID: " << p2 << endl;
    cout << "Status: \033[32mCOMPLETED\033[0m\n";

    cout << "\nP3 Failed Student Calculator\n";
    cout << "PID: " << p3 << endl;
    cout << "Status: \033[32mCOMPLETED\033[0m\n";

    cout << "\n============================================\n";
    cout << "             IPC RESULTS\n";
    cout << "============================================\n";

    cout << buffer1 << endl;
    cout << buffer2 << endl;
    cout << buffer3 << endl;

    // =========================================
    // DATABASE LOG
    // =========================================

    database.saveProcessLog(
        "Average Calculator",
        p1,
        "PIPE",
        "COMPLETED"
    );

    database.saveProcessLog(
        "Topper Calculator",
        p2,
        "PIPE",
        "COMPLETED"
    );

    database.saveProcessLog(
        "Failed Student Calculator",
        p3,
        "PIPE",
        "COMPLETED"
    );

    cout << "\n\033[32mOS ANALYSIS COMPLETED!\033[0m\n";
}