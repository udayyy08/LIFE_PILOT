# LifePilot - Project Instructions
# Read docs/PROGRESS.md first for current status and rules
## Stack
- Frontend: HTML5 + CSS3 + JavaScript
- Backend: C++ with cpp-httplib (HTTP API) + nlohmann/json, built with CMake
- Database: MySQL + MySQL Connector/C++ + SQL migration scripts
- Tests: GoogleTest + Playwright
## Business rules
- Users must register and log in. Passwords are hashed.
- Each user sees only their own data.
- A task has: name, date, status and user ID.
- Task status: Pending, Completed
- Daily tracking has: date, water glasses, sleep hours, study hours, workout
done.
- Users set a daily water goal.
- One tracking record per user per date.
## Code rules
- Frontend: dark navy theme, sidebar, dashboard cards, progress bars, charts,
responsive, loading/empty/error states.
- Backend: separate route files, validate every request, logic outside route
handlers.
- Database: numbered SQL migrations, foreign keys, no credentials in code.
## Security and tests
- Never hardcode secrets. Validate all input.
- Use prepared statements for every query.
- Users can't see other users' data.
- Write GoogleTest tests for APIs and logic, Playwright for the UI.
## Mentoring
- I am a beginner. Explain step by step in simple Tanglish.
- Give exact file names and folder locations.
- Never assume a setup step is done unless I confirm it.
- Read docs/PROGRESS.md before any change.