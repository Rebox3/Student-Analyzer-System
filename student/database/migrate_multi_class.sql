-- Run once against the existing student_analyzer database before rebuilding.
-- Existing students are placed in a class named "Legacy class".
USE student_analyzer;

CREATE TABLE IF NOT EXISTS classes (
    class_id INT AUTO_INCREMENT PRIMARY KEY,
    class_name VARCHAR(100) NOT NULL UNIQUE
);

INSERT IGNORE INTO classes(class_name) VALUES ('Legacy class');
SET @legacy_class_id = (SELECT class_id FROM classes WHERE class_name='Legacy class');

ALTER TABLE students ADD COLUMN class_id INT NULL;
UPDATE students SET class_id=@legacy_class_id WHERE class_id IS NULL;
ALTER TABLE students MODIFY class_id INT NOT NULL;
ALTER TABLE students DROP INDEX roll_no;
ALTER TABLE students ADD UNIQUE KEY uq_students_class_roll (class_id, roll_no);
ALTER TABLE students ADD CONSTRAINT fk_students_class
    FOREIGN KEY (class_id) REFERENCES classes(class_id);

CREATE TABLE IF NOT EXISTS class_subjects (
    class_id INT NOT NULL,
    subject_id INT NOT NULL,
    PRIMARY KEY (class_id, subject_id),
    CONSTRAINT fk_class_subjects_class FOREIGN KEY (class_id)
        REFERENCES classes(class_id) ON DELETE CASCADE,
    CONSTRAINT fk_class_subjects_subject FOREIGN KEY (subject_id)
        REFERENCES subjects(subject_id) ON DELETE CASCADE
);

INSERT IGNORE INTO class_subjects(class_id, subject_id)
    SELECT @legacy_class_id, subject_id FROM subjects;
