// LifePilot Goals + Profile pages (app.js-ku aprem load aagum)

function showMessage(id, text, ok = false) {
    const element = byId(id);
    element.textContent = text;
    element.classList.toggle('ok', ok);
}

// Form submit: button-a lock panni, result message kaattum
function onSubmit(formId, messageId, successText, action) {
    byId(formId).addEventListener('submit', async event => {
        event.preventDefault();
        const button = event.target.querySelector('button');
        button.disabled = true;
        showMessage(messageId, '');
        try {
            await action();
            showMessage(messageId, successText, true);
        } catch (error) {
            showMessage(messageId, error.message);
        } finally {
            button.disabled = false;
        }
    });
}

// Goals
const GOALS = ['water', 'sleep', 'study', 'workout'];

async function loadGoals() {
    byId('goal-save').disabled = true;
    showMessage('goal-message', '');
    try {
        const data = await api('/api/tracking?date=' + todayString());
        GOALS.forEach(key => byId('goal-' + key).value = data[key + '_goal']);
        byId('goal-save').disabled = false;
    } catch (error) {
        showMessage('goal-message', error.message);
    }
}

onSubmit('goal-form', 'goal-message', 'Goals saved', async () => {
    const body = {};
    GOALS.forEach(key => body[key + '_goal'] = Number(byId('goal-' + key).value));
    await api('/api/goals', 'PUT', body);
    await loadDashboard();
});

// Profile
async function loadProfile() {
    showMessage('profile-message', '');
    showMessage('password-message', '');
    byId('password-form').reset();
    try {
        const data = await api('/api/profile');
        byId('profile-email').textContent = data.email;
        byId('profile-joined').textContent = data.joined;
        byId('profile-name').value = data.name;
    } catch (error) {
        showMessage('profile-message', error.message);
    }
}

onSubmit('profile-form', 'profile-message', 'Name saved', async () => {
    const name = byId('profile-name').value.trim();
    if (!name) throw new Error('Please enter your name');
    await api('/api/profile', 'PUT', { name });
    await checkAuth(); // header-la pudhu name
});

onSubmit('password-form', 'password-message', 'Password changed', async () => {
    const next = byId('password-new').value;
    if (next !== byId('password-repeat').value) throw new Error('New passwords do not match');
    await api('/api/password', 'PUT', {
        current_password: byId('password-current').value,
        new_password: next
    });
    byId('password-form').reset();
});

document.querySelector('.sidebar a[data-section="goals"]').addEventListener('click', loadGoals);
document.querySelector('.sidebar a[data-section="profile"]').addEventListener('click', loadProfile);
