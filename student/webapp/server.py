#!/usr/bin/env python3
"""Small local web UI for the Student Analyzer MySQL database."""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import getpass
import json
import os
import subprocess
import sys
from urllib.parse import urlparse

ROOT = Path(__file__).resolve().parent
PORT = 8000
DB_NAME = "student_analyzer"
DB_USER = os.environ.get("DB_USER", "root")
DB_PASSWORD = os.environ.get("DB_PASSWORD", "")


def sql_quote(value):
    return "'" + str(value).replace("\\", "\\\\").replace("'", "\\'") + "'"


def run_sql(statement, json_result=False):
    env = os.environ.copy()
    env["MYSQL_PWD"] = DB_PASSWORD
    args = ["mysql", "--batch", "--raw", "--skip-column-names", "-u", DB_USER, DB_NAME, "-e", statement]
    completed = subprocess.run(args, text=True, capture_output=True, env=env)
    if completed.returncode != 0:
        raise RuntimeError(completed.stderr.strip() or "MySQL command failed")
    output = completed.stdout.strip()
    return json.loads(output or "[]") if json_result else output


def number(value, minimum=None, maximum=None):
    result = float(value)
    if minimum is not None and result < minimum or maximum is not None and result > maximum:
        raise ValueError("A number is outside the allowed range")
    return result


def run_os_analysis(class_id):
    query = f"""SELECT COALESCE(JSON_ARRAYAGG(JSON_OBJECT(
        'name',s.name,'rollNo',s.roll_no,
        'average',COALESCE((SELECT AVG(m.marks_obtained) FROM marks m
            WHERE m.student_id=s.student_id AND m.semester_id=1),0)
        )),JSON_ARRAY()) FROM students s WHERE s.class_id={class_id}"""
    records = run_sql(query, True)
    if not records:
        raise ValueError("Add students to this class before running OS analysis")

    payload = json.dumps(records)
    jobs = [("Average Calculator", "average"),
            ("Topper Calculator", "topper"),
            ("Failed Student Calculator", "failed")]
    children = []
    for label, task in jobs:
        children.append((label, subprocess.Popen(
            [sys.executable, str(Path(__file__).resolve()), "--worker", task],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            stderr=subprocess.PIPE, text=True)))
    results = []
    for label, child in children:
        stdout, stderr = child.communicate(payload)
        if child.returncode != 0:
            raise RuntimeError(stderr.strip() or f"{label} process failed")
        result = json.loads(stdout)
        result["label"] = label
        results.append(result)
        log_query = "INSERT INTO process_logs(process_name,process_id,operation,status) VALUES(" + sql_quote(label) + "," + str(int(result["pid"])) + ",'PIPE','COMPLETED')"
        run_sql(log_query)
    return results


def run_worker(task):
    records = json.loads(sys.stdin.read() or "[]")
    pid = os.getpid()
    if task == "average":
        value = sum(float(row["average"]) for row in records) / len(records) if records else 0
        result = {"pid": pid, "title": "Class average", "value": round(value, 2), "detail": f"{value:.2f}% overall"}
    elif task == "topper":
        top = max(records, key=lambda row: float(row["average"])) if records else {"name": "—", "average": 0}
        result = {"pid": pid, "title": "Topper", "value": top["name"], "detail": f"{float(top['average']):.2f}% average"}
    elif task == "failed":
        count = sum(1 for row in records if float(row["average"]) < 40)
        result = {"pid": pid, "title": "Failed students", "value": count, "detail": "below 40%"}
    else:
        raise ValueError("Unknown worker task")
    print(json.dumps(result))


class Handler(BaseHTTPRequestHandler):
    def send_json(self, code, data):
        payload = json.dumps(data).encode()
        self.send_response(code)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(payload)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(payload)

    def read_json(self):
        length = int(self.headers.get("Content-Length", "0"))
        if length > 100_000:
            raise ValueError("Request too large")
        return json.loads(self.rfile.read(length) or b"{}")

    def do_GET(self):
        path = urlparse(self.path).path
        if path == "/api/classes":
            try:
                rows = run_sql("SELECT COALESCE(JSON_ARRAYAGG(JSON_OBJECT('id',class_id,'name',class_name)),JSON_ARRAY()) FROM classes", True)
                self.send_json(200, rows)
            except Exception as exc:
                self.send_json(500, {"error": str(exc)})
            return
        if path.startswith("/api/classes/") and path.endswith("/students"):
            try:
                class_id = int(path.split("/")[3])
                query = f"""SELECT COALESCE(JSON_ARRAYAGG(JSON_OBJECT(
                    'rollNo',s.roll_no,'name',s.name,
                    'marks',COALESCE((SELECT JSON_OBJECTAGG(sub.subject_name,m.marks_obtained)
                        FROM marks m JOIN subjects sub ON sub.subject_id=m.subject_id
                        WHERE m.student_id=s.student_id AND m.semester_id=1),JSON_OBJECT())
                    )),JSON_ARRAY()) FROM students s WHERE s.class_id={class_id}"""
                self.send_json(200, run_sql(query, True))
            except Exception as exc:
                self.send_json(500, {"error": str(exc)})
            return
        if path.startswith("/api/classes/") and path.endswith("/subjects"):
            try:
                class_id = int(path.split("/")[3])
                query = "SELECT COALESCE(JSON_ARRAYAGG(subject_name),JSON_ARRAY()) FROM (SELECT s.subject_name FROM class_subjects cs JOIN subjects s ON s.subject_id=cs.subject_id WHERE cs.class_id=" + str(class_id) + " ORDER BY s.subject_id) ordered_subjects"
                self.send_json(200, run_sql(query, True))
            except Exception as exc:
                self.send_json(500, {"error": str(exc)})
            return
        if path == "/" or path == "/index.html":
            data = (ROOT / "index.html").read_bytes()
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)
            return
        if path in ("/style.css", "/os.css", "/menu.css", "/app.js"):
            data = (ROOT / path.lstrip("/")).read_bytes()
            self.send_response(200)
            self.send_header("Content-Type", "text/css; charset=utf-8" if path.endswith(".css") else "text/javascript; charset=utf-8")
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)
            return
        self.send_json(404, {"error": "Not found"})

    def do_POST(self):
        path = urlparse(self.path).path
        try:
            body = self.read_json()
            parts = path.strip("/").split("/")
            if len(parts) == 4 and parts[:2] == ["api", "classes"] and parts[3] == "os-analysis":
                self.send_json(200, run_os_analysis(int(parts[2])))
                return
            if path == "/api/classes":
                name = str(body.get("name", "")).strip()
                subjects = [str(s).strip() for s in body.get("subjects", []) if str(s).strip()]
                if not name or not subjects:
                    raise ValueError("Enter a class name and at least one subject")
                statements = ["START TRANSACTION", "INSERT INTO classes(class_name) VALUES(" + sql_quote(name) + ")",
                              "SET @new_class=LAST_INSERT_ID()"]
                for subject in subjects:
                    q = sql_quote(subject)
                    statements += ["INSERT IGNORE INTO subjects(subject_name) VALUES(" + q + ")",
                                   "INSERT IGNORE INTO class_subjects(class_id,subject_id) SELECT @new_class,subject_id FROM subjects WHERE subject_name=" + q]
                statements += ["COMMIT", "SELECT @new_class"]
                class_id = int(run_sql(";".join(statements)).splitlines()[-1])
                self.send_json(201, {"id": class_id, "name": name})
                return
            if path.startswith("/api/classes/") and path.endswith("/students"):
                class_id = int(path.split("/")[3])
                roll = int(body.get("rollNo"))
                name = str(body.get("name", "")).strip()
                marks = body.get("marks", {})
                if roll < 0 or not name or not isinstance(marks, dict) or not marks:
                    raise ValueError("Enter a valid roll number, name, and marks")
                if any(number(v, 0, 100) > 100 for v in marks.values()):
                    raise ValueError("Marks must be between 0 and 100")
                statements = ["START TRANSACTION", "INSERT INTO students(class_id,roll_no,name) VALUES(" + str(class_id) + "," + str(roll) + "," + sql_quote(name) + ")",
                              "SET @new_student=LAST_INSERT_ID()"]
                for subject, mark in marks.items():
                    q = sql_quote(subject)
                    mark_value = number(mark, 0, 100)
                    val = str(mark_value)
                    statements.append("INSERT INTO marks(student_id,subject_id,marks_obtained,semester_id,marks) SELECT @new_student,subject_id," + val + ",1," + val + " FROM class_subjects WHERE class_id=" + str(class_id) + " AND subject_id=(SELECT subject_id FROM subjects WHERE subject_name=" + q + ")")
                statements.append("COMMIT")
                run_sql(";".join(statements))
                self.send_json(201, {"ok": True})
                return
            self.send_json(404, {"error": "Not found"})
        except Exception as exc:
            self.send_json(400, {"error": str(exc)})

    def do_DELETE(self):
        path = urlparse(self.path).path
        try:
            parts = path.strip("/").split("/")
            if len(parts) == 4 and parts[:2] == ["api", "classes"] and parts[3] == "students":
                class_id = int(parts[2])
                self.delete_class_students(class_id)
                self.send_json(200, {"ok": True})
                return
            if len(parts) == 5 and parts[:2] == ["api", "classes"] and parts[3] == "students":
                class_id, roll = int(parts[2]), int(parts[4])
                self.delete_one(class_id, roll)
                self.send_json(200, {"ok": True})
                return
            if len(parts) == 3 and parts[:2] == ["api", "classes"]:
                self.delete_class(int(parts[2]))
                self.send_json(200, {"ok": True})
                return
            self.send_json(404, {"error": "Not found"})
        except Exception as exc:
            self.send_json(400, {"error": str(exc)})

    def delete_class_students(self, class_id):
        ids = f"SELECT student_id FROM students WHERE class_id={class_id}"
        run_sql(";".join(["START TRANSACTION", f"DELETE FROM marks WHERE student_id IN ({ids})",
                          f"DELETE FROM analysis_results WHERE student_id IN ({ids})",
                          f"DELETE FROM students WHERE class_id={class_id}", "COMMIT"]))

    def delete_one(self, class_id, roll):
        ids = f"SELECT student_id FROM students WHERE class_id={class_id} AND roll_no={roll}"
        run_sql(";".join(["START TRANSACTION", f"DELETE FROM marks WHERE student_id IN ({ids})",
                          f"DELETE FROM analysis_results WHERE student_id IN ({ids})",
                          f"DELETE FROM students WHERE class_id={class_id} AND roll_no={roll}", "COMMIT"]))

    def delete_class(self, class_id):
        ids = f"SELECT student_id FROM students WHERE class_id={class_id}"
        run_sql(";".join(["START TRANSACTION", f"DELETE FROM marks WHERE student_id IN ({ids})",
                          f"DELETE FROM analysis_results WHERE student_id IN ({ids})",
                          f"DELETE FROM students WHERE class_id={class_id}",
                          f"DELETE FROM class_subjects WHERE class_id={class_id}",
                          f"DELETE FROM classes WHERE class_id={class_id}", "COMMIT"]))

    def log_message(self, format, *args):
        # Keep local server logs quiet; errors are returned in the browser.
        return


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "--worker":
        run_worker(sys.argv[2])
        raise SystemExit(0)
    if not DB_PASSWORD:
        DB_PASSWORD = getpass.getpass("MySQL password: ")
    server = ThreadingHTTPServer(("127.0.0.1", PORT), Handler)
    print(f"Student Analyzer is at http://localhost:{PORT}")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nServer stopped.")
        server.server_close()
