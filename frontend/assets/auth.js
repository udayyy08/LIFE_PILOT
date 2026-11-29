// Login + Register pages
const authForm = document.querySelector('form');
const authMessage = document.getElementById('auth-message');
const isRegister = authForm.id === 'register-form';

function showAuthMessage(text, ok = false) {
    authMessage.textContent = text;
    authMessage.classList.toggle('ok', ok);
}

if (new URLSearchParams(window.location.search).has('registered')) {
    showAuthMessage('Account created. Please log in.', true);
}

authForm.addEventListener('submit', async event => {
    event.preventDefault();
    const values = Object.fromEntries(new FormData(authForm));
    if (isRegister && values.password !== values.repeat) {
        return showAuthMessage('Passwords do not match');
    }
    delete values.repeat;

    const button = authForm.querySelector('button');
    button.disabled = true;
    showAuthMessage('');
    try {
        const response = await fetch(isRegister ? '/api/register' : '/api/login', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify(values)
        });
        const data = await response.json().catch(() => ({}));
        if (!response.ok) throw new Error(data.error || 'Server error: ' + response.status);
        window.location.assign(isRegister ? '/login.html?registered=1' : '/index.html');
    } catch (error) {
        showAuthMessage(error instanceof TypeError ? 'Cannot reach the server' : error.message);
        button.disabled = false;
    }
});
