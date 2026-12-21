# Student Analyzer System

A web-based Student Management and Academic Analysis System developed using C++, MySQL, and web technologies.

## About the Project

Student Analyzer System is designed to manage student information and academic records. It provides a web interface to manage student details, store subject marks, and support academic performance analysis.

## Features

- Add and manage student records.
- Store student information in a MySQL database.
- Manage subject-wise marks.
- Organize academic records.
- Analyze student performance.
- Web-based user interface.

*Note: Include only features that are implemented in the current version.*

## Technologies Used

- **Backend:** C++
- **Database:** MySQL
- **Frontend:** HTML, CSS, JavaScript
- **Web Server:** C++ HTTP server
- **Build System:** CMake
- **Development Environment:** VS Code, Ubuntu on WSL

## Project Structure

```text
StudentAnalyzer/
│
├── database/
│   └── database.sql
│
├── src/
│   ├── main.cpp
│   ├── Analyzer.cpp
│   ├── Analyzer.h
│   ├── Database.cpp
│   └── Database.h
│
├── CMakeLists.txt
├── README.md
└── .gitignore
```

## Requirements

- C++17 compatible compiler
- CMake
- MySQL Server
- MySQL development libraries
- C++ HTTP library

## Installation

Clone the repository:

```bash
git clone https://github.com/Rebox3/Student-Analyzer-System.git
```

Open the project directory:

```bash
cd Student-Analyzer-System/student
```

Install dependencies on Ubuntu:

```bash
sudo apt update
sudo apt install build-essential cmake \
libmysqlclient-dev mysql-server libcpp-httplib-dev
```

## Database Setup

Start MySQL:

```bash
sudo service mysql start
```

Import the database:

```bash
sudo mysql < database/database.sql
```

## Build and Run

Configure the project:

```bash
cmake -S . -B build
```

Build:

```bash
cmake --build build
```

Run the application using the generated executable:

```bash
./build/student_web
```

Open the website:

```text
http://localhost:8080
```

## Future Improvements

- Student authentication and login system.
- Advanced academic performance reports.
- Graphical performance visualization.
- Export student reports as PDF.
- Improved dashboard and user interface.

## Author

**Rebox3**

GitHub: https://github.com/Rebox3

## License

Add an appropriate open-source license before distributing this project.
