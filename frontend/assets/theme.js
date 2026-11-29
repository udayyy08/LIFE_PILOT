// Dark / Light theme. <head>-la load aagum, so page flash aagaadhu.
(function () {
    const KEY = 'lp-theme';
    const root = document.documentElement;
    let saved = null;
    try { saved = localStorage.getItem(KEY); } catch (error) { /* storage illa */ }
    const systemLight = window.matchMedia('(prefers-color-scheme: light)').matches;
    root.dataset.theme = saved === 'light' || saved === 'dark'
        ? saved : (systemLight ? 'light' : 'dark');

    document.addEventListener('DOMContentLoaded', () => {
        document.querySelectorAll('[data-theme-toggle]').forEach(button => {
            button.addEventListener('click', () => {
                root.dataset.theme = root.dataset.theme === 'dark' ? 'light' : 'dark';
                try { localStorage.setItem(KEY, root.dataset.theme); } catch (error) { /* ok */ }
            });
        });
    });
})();
