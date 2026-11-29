// LifePilot dashboard script

// 1. Yaaru login pannirukaanga nu server kitta ketkum
async function checkAuth() {
    const nameEl = document.getElementById('user-name');
    try {
        const response = await fetch('/api/me');
        if (response.status === 401) {
            window.location.replace('/login.html');
            return;
        }
        if (!response.ok) {
            nameEl.textContent = 'Server error: ' + response.status;
            return;
        }
        const data = await response.json();
        const user = data.user || data;
        const name = user.name || 'User';
        nameEl.textContent = 'Welcome, ' + name;
        document.getElementById('user-initials').textContent = name.charAt(0).toUpperCase();
    } catch (error) {
        console.error(error);
        nameEl.textContent = 'Could not load user';
    }
}

// 2. Logout button
async function logout() {
    try {
        const response = await fetch('/api/logout', { method: 'POST' });
        if (!response.ok) throw new Error('Status ' + response.status);
        window.location.replace('/login.html');
    } catch (error) {
        console.error(error);
        alert('Logout failed. Please try again.');
    }
}

// 3. Menu click panna andha section mattum kaattum
function showSection(id) {
    document.querySelectorAll('main section').forEach(section => {
        section.hidden = section.id !== id;
    });
    document.querySelectorAll('.sidebar a').forEach(link => {
        link.classList.toggle('active', link.dataset.section === id);
    });
}

// 4. Tasks
let tasks = [];
let editing = null; // edit panra task

// Overall progress: tasks + water, sleep, study, workout
let taskRatio = null; // inniki task illaina null
let dayRatios = null; // tracking load aagura varaikkum null
let tasksLoaded = false;

function updateOverall() {
    if (!tasksLoaded || !dayRatios) return;
    const parts = taskRatio === null ? dayRatios : [taskRatio, ...dayRatios];
    const percent = Math.round(parts.reduce((a, b) => a + b, 0) / parts.length * 100);
    document.getElementById('overall-text').textContent = percent + '%';
    document.getElementById('overall-ring').style.strokeDashoffset = 100 - percent;
}

const form = document.getElementById('task-form');
const nameInput = document.getElementById('task-name');
const dateInput = document.getElementById('task-date');
const message = document.getElementById('task-message');

// Unga computer date (YYYY-MM-DD)
function todayString() {
    const d = new Date();
    const pad = n => String(n).padStart(2, '0');
    return `${d.getFullYear()}-${pad(d.getMonth() + 1)}-${pad(d.getDate())}`;
}

// Ella task API call-um indha function vazhiya
async function api(url, method = 'GET', body) {
    const options = { method };
    if (body) {
        options.headers = { 'Content-Type': 'application/json' };
        options.body = JSON.stringify(body);
    }
    const response = await fetch(url, options);
    if (response.status === 401) {
        window.location.replace('/login.html');
        throw new Error('Please log in');
    }
    const data = await response.json().catch(() => ({}));
    if (!response.ok) throw new Error(data.error || 'Server error: ' + response.status);
    return data;
}

async function loadTasks() {
    try {
        tasks = (await api('/api/tasks')).tasks;
        renderTasks();
        renderSummary();
    } catch (error) {
        message.textContent = error.message;
        document.getElementById('task-summary').textContent = 'Could not load tasks';
    }
}

function makeButton(text, className, onClick) {
    const button = document.createElement('button');
    button.type = 'button';
    button.textContent = text;
    button.className = className;
    button.addEventListener('click', onClick);
    return button;
}

function renderTasks() {
    const list = document.getElementById('task-list');
    list.replaceChildren();
    if (tasks.length === 0) {
        const empty = document.createElement('li');
        empty.textContent = 'No tasks yet. Add your first task.';
        list.appendChild(empty);
        return;
    }
    tasks.forEach(task => {
        const done = task.status === 'Completed';
        const item = document.createElement('li');
        item.classList.toggle('done', done);

        const info = document.createElement('div');
        info.className = 'task-info';
        const title = document.createElement('strong');
        title.textContent = task.task_name; // textContent = safe
        const detail = document.createElement('span');
        detail.textContent = `${task.task_date} - ${task.status}`;
        info.append(title, detail);

        item.append(
            info,
            makeButton(done ? 'Reopen' : 'Complete', 'success', () =>
                change(task, 'PUT', { ...task, status: done ? 'Pending' : 'Completed' })),
            makeButton('Edit', 'secondary', () => startEdit(task)),
            makeButton('Delete', 'danger', () => {
                if (confirm('Delete this task?')) change(task, 'DELETE');
            })
        );
        list.appendChild(item);
    });
}

function renderSummary() {
    const todays = tasks.filter(task => task.task_date === todayString());
    const done = todays.filter(task => task.status === 'Completed').length;
    document.getElementById('task-summary').textContent =
        todays.length ? `${done} / ${todays.length} completed` : 'No tasks for today';
    document.getElementById('task-fill').style.width =
        todays.length ? `${(done / todays.length) * 100}%` : '0%';
    renderStreak(tasks);
    taskRatio = todays.length ? done / todays.length : null;
    tasksLoaded = true;
    updateOverall();
}

async function change(task, method, body) {
    message.textContent = '';
    try {
        await api('/api/tasks/' + task.task_id, method, body);
        if (editing && editing.task_id === task.task_id) resetForm();
        await loadTasks();
    } catch (error) {
        message.textContent = error.message;
    }
}

function startEdit(task) {
    editing = task;
    nameInput.value = task.task_name;
    dateInput.value = task.task_date;
    document.getElementById('task-submit').textContent = 'Save';
    document.getElementById('task-cancel').hidden = false;
    nameInput.focus();
}

function resetForm() {
    editing = null;
    nameInput.value = '';
    dateInput.value = todayString();
    document.getElementById('task-submit').textContent = 'Add Task';
    document.getElementById('task-cancel').hidden = true;
}

form.addEventListener('submit', async event => {
    event.preventDefault();
    message.textContent = '';
    const name = nameInput.value.trim();
    if (!name) {
        message.textContent = 'Please enter a task name';
        return;
    }
    const button = document.getElementById('task-submit');
    button.disabled = true; // double click-a thadukkum
    try {
        const body = { task_name: name, task_date: dateInput.value };
        if (editing) {
            await api('/api/tasks/' + editing.task_id, 'PUT', { ...body, status: editing.status });
        } else {
            await api('/api/tasks', 'POST', body);
        }
        resetForm();
        await loadTasks();
    } catch (error) {
        message.textContent = error.message;
    } finally {
        button.disabled = false;
    }
});
document.getElementById('task-cancel').addEventListener('click', resetForm);
document.getElementById('today').textContent = new Date().toDateString();
resetForm();
loadTasks();

// 5. Daily tracking (water, sleep, study, workout)
const byId = id => document.getElementById(id);
const trackDate = byId('track-date');
const trackSave = byId('track-save');
const trackMessage = byId('track-message');

function setBar(key, value, goal) {
    byId(key + '-fill').style.width = `${Math.min((value / goal) * 100, 100)}%`;
}

// Dashboard cards: eppavum inniki data
async function loadDashboard() {
    try {
        const date = todayString();
        const data = await api('/api/tracking?date=' + date);
        const today = data.history.find(row => row.date === date);
        const values = {
            water: [today ? today.water_glasses : 0, data.water_goal],
            sleep: [today ? today.sleep_hours : 0, data.sleep_goal],
            study: [today ? today.study_hours : 0, data.study_goal]
        };
        Object.entries(values).forEach(([key, [value, goal]]) => {
            byId(key + '-today').textContent = value;
            byId(key + '-empty').hidden = Boolean(today);
            setBar(key, value, goal);
        });
        ['water', 'sleep', 'study', 'workout'].forEach(key =>
            byId(key + '-goal').textContent = data[key + '_goal']);
        byId('workout-today').textContent =
            today ? `Today: ${today.workout_done ? 'Done' : 'Not done'}` : 'Today: not recorded';
        const workouts = data.history.filter(row => row.workout_done).length;
        byId('workout-week').textContent = workouts;
        setBar('workout', workouts, data.workout_goal);
        dayRatios = Object.values(values).map(([value, goal]) => Math.min(value / goal, 1));
        dayRatios.push(today && today.workout_done ? 1 : 0);
        updateOverall();
    } catch (error) {
        ['water', 'sleep', 'study'].forEach(key => byId(key + '-empty').textContent = 'Could not load data');
    }
}

function renderHistory(rows) {
    const body = byId('history');
    body.replaceChildren();
    const addRow = (cells, span) => {
        const tr = document.createElement('tr');
        cells.forEach(text => {
            const td = document.createElement('td');
            td.textContent = text;
            if (span) td.colSpan = span;
            tr.appendChild(td);
        });
        body.appendChild(tr);
    };
    if (rows.length === 0) return addRow(['No data yet'], 5);
    rows.forEach(row => addRow([row.date, row.water_glasses, row.sleep_hours,
        row.study_hours, row.workout_done ? 'Yes' : 'No']));
}

// Select panna date-oda data-va form-la kaattum
async function loadDate() {
    const date = trackDate.value;
    trackSave.disabled = true; // load aagura varaikkum save venaam
    if (!date) return;
    try {
        const data = await api('/api/tracking?date=' + date);
        if (date !== trackDate.value) return; // pazhaya reply
        const row = data.history.find(item => item.date === date);
        byId('track-water').value = row ? row.water_glasses : 0;
        byId('track-sleep').value = row ? row.sleep_hours : 0;
        byId('track-study').value = row ? row.study_hours : 0;
        byId('track-workout').value = String(row ? row.workout_done : false);
        renderHistory(data.history);
        trackSave.disabled = false;
    } catch (error) {
        trackMessage.classList.remove('ok');
        trackMessage.textContent = error.message;
    }
}

trackDate.addEventListener('change', () => {
    trackMessage.textContent = '';
    trackMessage.classList.remove('ok');
    loadDate();
});

byId('track-form').addEventListener('submit', async event => {
    event.preventDefault();
    trackMessage.textContent = '';
    trackMessage.classList.remove('ok');
    trackSave.disabled = true;
    try {
        await api('/api/tracking', 'PUT', {
            date: trackDate.value,
            water_glasses: Number(byId('track-water').value),
            sleep_hours: Number(byId('track-sleep').value),
            study_hours: Number(byId('track-study').value),
            workout_done: byId('track-workout').value === 'true'
        });
        await Promise.all([loadDate(), loadDashboard()]);
        trackMessage.textContent = 'Saved';
        trackMessage.classList.add('ok');
    } catch (error) {
        trackMessage.classList.remove('ok');
        trackMessage.textContent = error.message;
        trackSave.disabled = false;
    }
});

trackDate.value = todayString();
loadDate();
loadDashboard();

document.getElementById('logout-btn').addEventListener('click', logout);
document.querySelectorAll('.sidebar a').forEach(link => {
    link.addEventListener('click', event => {
        event.preventDefault();
        showSection(link.dataset.section);
    });
});
checkAuth();
