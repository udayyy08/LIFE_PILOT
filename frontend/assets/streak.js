// Task streak: oru naal-oda ella tasks-um complete aana, andha naal "done"

function dayKey(date) {
    const pad = n => String(n).padStart(2, '0');
    return `${date.getFullYear()}-${pad(date.getMonth() + 1)}-${pad(date.getDate())}`;
}

// 'YYYY-MM-DD' + naatkal (negative = pinnadi)
function shiftDay(key, amount) {
    const [year, month, day] = key.split('-').map(Number);
    return dayKey(new Date(year, month - 1, day + amount, 12));
}

function completedDays(taskList) {
    const days = new Map(); // date -> ellaam mudinjadha?
    taskList.forEach(task => {
        const sofar = days.has(task.task_date) ? days.get(task.task_date) : true;
        days.set(task.task_date, sofar && task.status === 'Completed');
    });
    return new Set([...days].filter(([, done]) => done).map(([date]) => date));
}

function calculateStreak(taskList, today) {
    const done = completedDays(taskList);

    // Inniki innum mudiyalana, nethu varaikkum irukka streak uyiroda irukkum
    let day = done.has(today) ? today : shiftDay(today, -1);
    let current = 0;
    while (done.has(day)) {
        current++;
        day = shiftDay(day, -1);
    }

    let best = 0;
    let run = 0;
    let previous = null;
    [...done].filter(date => date <= today).sort().forEach(date => {
        run = previous && shiftDay(previous, 1) === date ? run + 1 : 1;
        best = Math.max(best, run);
        previous = date;
    });
    return { current, best, done };
}

function renderStreak(taskList) {
    const today = dayKey(new Date());
    const { current, best, done } = calculateStreak(taskList, today);
    const get = id => document.getElementById(id);

    get('streak-count').textContent = current;
    get('streak-best').textContent = best;
    get('streak-card').classList.toggle('lit', done.has(today));

    const todays = taskList.filter(task => task.task_date === today);
    const left = todays.filter(task => task.status !== 'Completed').length;
    let hint = 'Add a task for today to build your streak.';
    if (done.has(today)) hint = 'Today complete! Streak safe.';
    else if (left) hint = `Finish ${left} more task${left === 1 ? '' : 's'} today.`;
    get('streak-hint').textContent = hint;

    const week = get('streak-week');
    week.replaceChildren();
    for (let back = 6; back >= 0; back--) {
        const key = shiftDay(today, -back);
        const dot = document.createElement('li');
        dot.classList.toggle('done', done.has(key));
        dot.classList.toggle('today', back === 0);
        const [year, month, date] = key.split('-').map(Number);
        const name = new Date(year, month - 1, date).toLocaleDateString('en-GB', { weekday: 'short' });
        dot.title = `${key}: ${done.has(key) ? 'complete' : 'not complete'}`;
        dot.setAttribute('aria-label', dot.title);
        const mark = document.createElement('span');
        mark.textContent = done.has(key) ? '✓' : '';
        const label = document.createElement('small');
        label.textContent = name;
        dot.append(mark, label);
        week.appendChild(dot);
    }
}

// Time-ku etha greeting
(function () {
    const hour = new Date().getHours();
    const part = hour < 12 ? 'morning' : hour < 17 ? 'afternoon' : 'evening';
    document.getElementById('greeting').textContent = `Good ${part}`;
})();
