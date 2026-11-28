// LifePilot analytics: kadaisi 7 naal charts (app.js-ku aprem load aagum)

// Inniki varaikkum 7 dates, pazhaya date first
function lastSevenDays() {
    const pad = n => String(n).padStart(2, '0');
    return [6, 5, 4, 3, 2, 1, 0].map(back => {
        const d = new Date();
        d.setDate(d.getDate() - back);
        return {
            date: `${d.getFullYear()}-${pad(d.getMonth() + 1)}-${pad(d.getDate())}`,
            label: d.toLocaleDateString('en-GB', { weekday: 'short' }),
            day: d.getDate()
        };
    });
}

function makeElement(tag, className, text) {
    const element = document.createElement(tag);
    element.className = className;
    if (text !== undefined) element.textContent = text;
    return element;
}

// Oru bar chart: values = 7 numbers, max = chart-oda full height
function drawChart(id, days, values, max, labels = values) {
    const chart = byId(id);
    chart.replaceChildren();
    values.forEach((value, index) => {
        const column = makeElement('div', 'bar-column');
        const area = makeElement('div', 'bar-area');
        const bar = makeElement('div', 'bar');
        bar.style.height = `${max ? Math.min(value / max, 1) * 100 : 0}%`;
        area.appendChild(bar);
        column.append(
            makeElement('span', 'bar-value', labels[index]),
            area,
            makeElement('span', 'bar-day', `${days[index].label} ${days[index].day}`)
        );
        chart.appendChild(column);
    });
}

const round = number => Math.round(number * 10) / 10;
const sum = numbers => numbers.reduce((total, n) => total + n, 0);
let analyticsRequest = 0;

async function loadAnalytics() {
    const request = ++analyticsRequest;
    const days = lastSevenDays();
    const status = byId('analytics-message');
    status.textContent = '';
    try {
        const [tracking, taskData] = await Promise.all([
            api('/api/tracking?date=' + days[6].date),
            api('/api/tasks')
        ]);
        if (request !== analyticsRequest) return; // pazhaya reply

        const records = days.map(d => tracking.history.find(row => row.date === d.date));
        const water = records.map(r => r ? r.water_glasses : 0);
        const sleep = records.map(r => r ? r.sleep_hours : 0);
        const study = records.map(r => r ? r.study_hours : 0);
        const workout = records.map(r => r && r.workout_done ? 1 : 0);

        const perDay = days.map(d => taskData.tasks.filter(t => t.task_date === d.date));
        const total = perDay.map(list => list.length);
        const done = perDay.map(list => list.filter(t => t.status === 'Completed').length);

        // Average: record panna naatkal mattum
        const recorded = records.filter(Boolean).length;
        const average = list => recorded ? round(sum(list) / recorded) : 0;

        byId('stat-tasks').textContent = `${sum(done)} / ${sum(total)}`;
        byId('stat-water').textContent = average(water);
        byId('stat-sleep').textContent = average(sleep);
        byId('stat-study').textContent = round(sum(study));
        byId('stat-workout').textContent = `${sum(workout)} / 7`;
        byId('stat-recorded').textContent = recorded;

        // Task bar = andha naal-la evlo percent mudinjudhu
        drawChart('chart-tasks', days, done.map((n, i) => total[i] ? n / total[i] : 0), 1,
            done.map((n, i) => `${n}/${total[i]}`));
        drawChart('chart-water', days, water, Math.max(...water, tracking.water_goal));
        drawChart('chart-sleep', days, sleep, Math.max(...sleep, tracking.sleep_goal));
        drawChart('chart-study', days, study, Math.max(...study, tracking.study_goal));
        drawChart('chart-workout', days, workout, 1, workout.map(n => n ? 'Yes' : '-'));
        ['water', 'sleep', 'study'].forEach(key =>
            byId(key + '-chart-goal').textContent = tracking[key + '_goal']);
    } catch (error) {
        status.textContent = error.message;
    }
}

document.querySelector('.sidebar a[data-section="analytics"]')
    .addEventListener('click', loadAnalytics);
