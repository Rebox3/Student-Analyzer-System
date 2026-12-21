const $ = id => document.getElementById(id);
let classes = [], activeClass = null, subjects = [], students = [];
let toastTimer;

async function api(url, options = {}) {
  const response = await fetch(url, { ...options, headers: { "Content-Type": "application/json", ...(options.headers || {}) } });
  const data = await response.json();
  if (!response.ok) throw new Error(data.error || "Request failed");
  return data;
}

function showToast(message, error = false) {
  const toast = $("toast");
  toast.textContent = message;
  toast.classList.toggle("error", error);
  toast.hidden = false;
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => toast.hidden = true, 3200);
}

function setActiveView(name) {
  document.querySelectorAll(".view-panel").forEach(panel => panel.hidden = panel.dataset.view !== name);
  document.querySelectorAll(".menu-item").forEach(button => button.classList.toggle("active", button.dataset.view === name));
}

function escapeHtml(value) {
  return String(value).replace(/[&<>"']/g, ch => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[ch]));
}

async function loadClasses(selectId) {
  classes = await api("/api/classes");
  const select = $("classSelect");
  select.innerHTML = '<option value="">Choose a class</option>' + classes.map(c => `<option value="${c.id}">${escapeHtml(c.name)}</option>`).join("");
  if (selectId) {
    select.value = String(selectId);
    await selectClass(Number(selectId));
  } else {
    activeClass = null;
    $("activeClassLabel").textContent = "Choose a class";
    setActiveView("class");
  }
}

async function selectClass(id) {
  activeClass = classes.find(c => Number(c.id) === Number(id)) || null;
  if (!activeClass) {
    $("activeClassLabel").textContent = "Choose a class";
    return;
  }
  $("activeClassLabel").textContent = activeClass.name;
  try {
    [subjects, students] = await Promise.all([
      api(`/api/classes/${activeClass.id}/subjects`),
      api(`/api/classes/${activeClass.id}/students`)
    ]);
    render();
    setActiveView("records");
  } catch (error) { showToast(error.message, true); }
}

function initials(name) {
  return name.trim().split(/\s+/).slice(0, 2).map(s => s[0] || "").join("").toUpperCase();
}

function getStats(student) {
  const scores = subjects.map(subject => Number(student.marks?.[subject] || 0));
  const total = scores.reduce((a, b) => a + b, 0);
  const average = scores.length ? total / scores.length : 0;
  return { total, average, scores };
}

function render() {
  $("subjectCount").textContent = `${subjects.length} subject${subjects.length === 1 ? "" : "s"}`;
  $("tableHead").innerHTML = `<tr><th>Roll</th><th>Student</th>${subjects.map(s => `<th>${escapeHtml(s)}</th>`).join("")}<th>Total</th><th>Average</th><th>Status</th><th></th></tr>`;
  $("marksFields").innerHTML = subjects.map(s => `<label>${escapeHtml(s)}<input name="mark:${escapeHtml(s)}" type="number" min="0" max="100" step="0.01" required placeholder="0–100"></label>`).join("");
  const rows = [...students].sort((a, b) => Number(a.rollNo) - Number(b.rollNo));
  $("studentRows").innerHTML = rows.map(student => {
    const stats = getStats(student), passed = stats.average >= 40;
    return `<tr><td class="roll">${escapeHtml(student.rollNo)}</td><td><div class="student-cell"><span class="avatar">${escapeHtml(initials(student.name))}</span>${escapeHtml(student.name)}</div></td>${stats.scores.map(mark => `<td class="score">${mark.toFixed(1)}</td>`).join("")}<td class="score">${stats.total.toFixed(1)}</td><td class="score">${stats.average.toFixed(1)}%</td><td><span class="status ${passed ? "pass" : "fail"}">${passed ? "PASS" : "FAIL"}</span></td><td><button class="delete-row" data-roll="${Number(student.rollNo)}" title="Delete student" aria-label="Delete ${escapeHtml(student.name)}">×</button></td></tr>`;
  }).join("");
  $("noStudents").hidden = rows.length > 0;
  $("studentRows").closest("table").hidden = rows.length === 0;

  const average = rows.length ? rows.reduce((sum, s) => sum + getStats(s).average, 0) / rows.length : 0;
  const failed = rows.filter(s => getStats(s).average < 40);
  $("sumStudents").textContent = String(rows.length);
  $("sumAverage").textContent = `${average.toFixed(1)}%`;
  $("sumPassed").textContent = String(rows.length - failed.length);
  $("sumFailed").textContent = String(failed.length);
  $("failedRows").innerHTML = failed.map(s => `<tr><td class="roll">${escapeHtml(s.rollNo)}</td><td>${escapeHtml(s.name)}</td><td>${getStats(s).average.toFixed(1)}%</td><td><span class="status fail">FAIL</span></td></tr>`).join("");
  $("noFailed").hidden = failed.length > 0;
  $("failedRows").closest("table").hidden = failed.length === 0;

  const ranked = [...rows].sort((a, b) => getStats(b).average - getStats(a).average);
  const topper = ranked[0];
  $("topperView").innerHTML = topper ? `<div class="topper-card"><span class="stat-icon green">♛</span><p class="eyebrow">CLASS TOPPER</p><h2>${escapeHtml(topper.name)}</h2><p>Roll number ${escapeHtml(topper.rollNo)}</p><strong>${getStats(topper).average.toFixed(2)}%</strong><small>Class average</small></div>` : '<div class="no-data"><span>No student records</span><p>Add students to calculate the class topper.</p></div>';

  const subjectRows = subjects.map(subject => {
    const candidates = rows.filter(s => s.marks && s.marks[subject] != null).sort((a, b) => Number(b.marks[subject]) - Number(a.marks[subject]));
    return candidates[0] ? `<tr><td>${escapeHtml(subject)}</td><td>${escapeHtml(candidates[0].name)}</td><td class="score">${Number(candidates[0].marks[subject]).toFixed(1)}</td></tr>` : "";
  }).join("");
  $("subjectTopperRows").innerHTML = subjectRows;
  const hasSubjectRows = Boolean(subjectRows);
  $("noSubjectToppers").hidden = hasSubjectRows;
  $("subjectTopperRows").closest("table").hidden = !hasSubjectRows;
}

function addSubjectInput(value = "") {
  const row = document.createElement("div");
  row.className = "subject-row";
  row.innerHTML = `<input class="subject-input" required placeholder="Subject name" value="${escapeHtml(value)}"><button type="button" class="remove-subject" aria-label="Remove subject">×</button>`;
  row.querySelector(".remove-subject").addEventListener("click", () => {
    if (document.querySelectorAll(".subject-row").length > 1) row.remove();
  });
  $("subjectInputs").append(row);
}

function openClassDialog() {
  $("classForm").reset();
  $("subjectInputs").innerHTML = "";
  addSubjectInput(); addSubjectInput();
  $("classDialog").showModal();
}

document.querySelectorAll(".menu-item").forEach(button => button.addEventListener("click", () => {
  if (button.dataset.view !== "class" && !activeClass) {
    setActiveView("class"); showToast("Select or create a class first", true); return;
  }
  setActiveView(button.dataset.view);
}));
$("classSelect").addEventListener("change", event => {
  if (event.target.value) selectClass(Number(event.target.value));
  else { activeClass = null; $("activeClassLabel").textContent = "Choose a class"; }
});
$("newClassBtn").addEventListener("click", openClassDialog);
$("addSubjectBtn").addEventListener("click", () => addSubjectInput());
$("closeDialog").addEventListener("click", () => $("classDialog").close());
$("cancelDialog").addEventListener("click", () => $("classDialog").close());

$("classForm").addEventListener("submit", async event => {
  event.preventDefault();
  const name = new FormData(event.currentTarget).get("name").trim();
  const subjectNames = [...document.querySelectorAll(".subject-input")].map(input => input.value.trim()).filter(Boolean);
  try {
    const created = await api("/api/classes", { method: "POST", body: JSON.stringify({ name, subjects: subjectNames }) });
    $("classDialog").close();
    await loadClasses(created.id);
    showToast("Class created");
  } catch (error) { showToast(error.message, true); }
});

$("studentForm").addEventListener("submit", async event => {
  event.preventDefault();
  if (!activeClass) return;
  const studentForm = event.currentTarget;
  const form = new FormData(studentForm), marks = {};
  subjects.forEach(subject => marks[subject] = Number(form.get(`mark:${subject}`)));
  try {
    await api(`/api/classes/${activeClass.id}/students`, { method: "POST", body: JSON.stringify({ rollNo: Number(form.get("rollNo")), name: form.get("name").trim(), marks }) });
    studentForm.reset();
    await selectClass(activeClass.id);
    showToast("Student record saved");
  } catch (error) { showToast(error.message, true); }
});

$("studentRows").addEventListener("click", async event => {
  const button = event.target.closest("[data-roll]");
  if (!button || !activeClass) return;
  const student = students.find(s => Number(s.rollNo) === Number(button.dataset.roll));
  if (!confirm(`Delete ${student?.name || "this student"} and their marks?`)) return;
  try {
    await api(`/api/classes/${activeClass.id}/students/${button.dataset.roll}`, { method: "DELETE" });
    await selectClass(activeClass.id); showToast("Student and marks deleted");
  } catch (error) { showToast(error.message, true); }
});

$("searchForm").addEventListener("submit", event => {
  event.preventDefault();
  const student = students.find(s => Number(s.rollNo) === Number($("searchRoll").value));
  if (!student) { $("searchResult").innerHTML = '<div class="no-data"><span>Student not found</span></div>'; return; }
  const stats = getStats(student);
  $("searchResult").innerHTML = `<div class="result-card"><p class="eyebrow">STUDENT FOUND</p><h2>${escapeHtml(student.name)}</h2><p>Roll number ${escapeHtml(student.rollNo)}</p><strong>${stats.average.toFixed(2)}%</strong><span>${stats.average >= 40 ? "PASS" : "FAIL"} · ${stats.total.toFixed(1)} total marks</span></div>`;
});

$("deleteStudentForm").addEventListener("submit", async event => {
  event.preventDefault();
  if (!activeClass) return;
  const deleteForm = event.currentTarget;
  const roll = Number($("deleteRoll").value);
  const student = students.find(s => Number(s.rollNo) === roll);
  if (!student) { showToast("That roll number is not in this class", true); return; }
  if (!confirm(`Delete ${student.name} and all their marks?`)) return;
  try {
    await api(`/api/classes/${activeClass.id}/students/${roll}`, { method: "DELETE" });
    deleteForm.reset();
    await selectClass(activeClass.id); showToast("Student and marks deleted");
  } catch (error) { showToast(error.message, true); }
});

$("clearClassBtn").addEventListener("click", async () => {
  if (!activeClass || !confirm(`Delete all students and marks in ${activeClass.name}?`)) return;
  try {
    await api(`/api/classes/${activeClass.id}/students`, { method: "DELETE" });
    await selectClass(activeClass.id); showToast("Class records cleared");
  } catch (error) { showToast(error.message, true); }
});

$("deleteClassBtn").addEventListener("click", async () => {
  if (!activeClass || !confirm(`Delete class ${activeClass.name}, its students, marks, and analysis results?`)) return;
  try { await api(`/api/classes/${activeClass.id}`, { method: "DELETE" }); await loadClasses(); showToast("Class deleted"); }
  catch (error) { showToast(error.message, true); }
});

$("runOsAnalysis").addEventListener("click", async () => {
  if (!activeClass) return;
  const button = $("runOsAnalysis"); button.disabled = true; button.textContent = "Running processes…";
  try {
    const results = await api(`/api/classes/${activeClass.id}/os-analysis`, { method: "POST", body: "{}" });
    $("osResults").innerHTML = results.map(item => `<article class="os-result"><span>${escapeHtml(item.title)}</span><strong>${escapeHtml(item.value)}</strong><small>${escapeHtml(item.detail)} · PID <b class="pid">${Number(item.pid)}</b></small></article>`).join("");
    $("osResults").hidden = false; showToast("Three analysis processes completed and were logged");
  } catch (error) { showToast(error.message, true); }
  finally { button.disabled = false; button.innerHTML = 'Run analysis <span>→</span>'; }
});

loadClasses().catch(error => showToast(error.message, true));
