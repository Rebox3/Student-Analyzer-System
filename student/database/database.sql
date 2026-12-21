

CREATE DATABASE IF NOT EXISTS student_analyzer;

USE student_analyzer;

-- =========================================
-- STUDENTS
-- =========================================

CREATE TABLE IF NOT EXISTS students
(
    student_id INT AUTO_INCREMENT PRIMARY KEY,
    roll_no INT NOT NULL UNIQUE,
    name VARCHAR(100) NOT NULL
);

-- =========================================
-- SUBJECTS
-- =========================================

CREATE TABLE IF NOT EXISTS subjects
(
    subject_id INT AUTO_INCREMENT PRIMARY KEY,
    subject_name VARCHAR(100) NOT NULL UNIQUE
);

-- =========================================
-- MARKS
-- =========================================

CREATE TABLE IF NOT EXISTS marks
(
    mark_id INT AUTO_INCREMENT PRIMARY KEY,

    student_id INT NOT NULL,

    subject_id INT NOT NULL,

    marks DECIMAL(5,2) NOT NULL,

    FOREIGN KEY(student_id)
        REFERENCES students(student_id)
        ON DELETE CASCADE,

    FOREIGN KEY(subject_id)
        REFERENCES subjects(subject_id)
        ON DELETE CASCADE
);

-- =========================================
-- ANALYSIS RESULTS
-- =========================================

CREATE TABLE IF NOT EXISTS analysis_results
(
    result_id INT AUTO_INCREMENT PRIMARY KEY,

    student_id INT NOT NULL,

    total DECIMAL(10,2),

    average DECIMAL(10,2),

    percentage DECIMAL(10,2),

    grade VARCHAR(5),

    rank_no INT,

    created_at TIMESTAMP
        DEFAULT CURRENT_TIMESTAMP,

    FOREIGN KEY(student_id)
        REFERENCES students(student_id)
        ON DELETE CASCADE
);

-- =========================================
-- OS PROCESS LOGS
-- =========================================

CREATE TABLE IF NOT EXISTS process_logs
(
    log_id INT AUTO_INCREMENT PRIMARY KEY,

    process_name VARCHAR(100),

    process_id INT,

    operation VARCHAR(100),

    status VARCHAR(30),

    created_at TIMESTAMP
        DEFAULT CURRENT_TIMESTAMP
);

-- =========================================
-- TEST
-- =========================================

SHOW TABLES;