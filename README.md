# LifePilot - Smart Personal Life Management System

A web app to plan daily tasks and track water, sleep, study and workouts, with streaks and weekly analytics.

**Frontend:** HTML, CSS, JavaScript | **Backend:** C++17 | **Database:** MySQL 8

## Screenshots

### Dashboard
![Dashboard](docs/screenshots/dashboard.png)

| Login | Create account |
|---|---|
| ![Login](docs/screenshots/login.png) | ![Create account](docs/screenshots/register.png) |

| Tasks | Daily tracking |
|---|---|
| ![Tasks](docs/screenshots/tasks.png) | ![Daily tracking](docs/screenshots/daily-track.png) |

| Analytics | Goals |
|---|---|
| ![Analytics](docs/screenshots/analytics.png) | ![Goals](docs/screenshots/goals.png) |

### Profile
![Profile](docs/screenshots/profile.png)

## Features

- Register, login, logout
- Daily tasks: add, edit, delete, complete
- Task streak: current streak, best streak and last 7 days
- Water, sleep, study and workout tracking with 7-day history
- Personal goals for water, sleep, study and workouts
- Dashboard with overall progress for today
- Weekly analytics charts
- Profile: change name and password
- Dark and light theme, responsive layout for mobile

## Tech stack

| Part | Used |
|---|---|
| Frontend | HTML5, CSS3, plain JavaScript |
| Backend | C++17, [cpp-httplib](https://github.com/yhirose/cpp-httplib), [nlohmann/json](https://github.com/nlohmann/json) |
| Database | MySQL 8.0 (MySQL C API) |
| Security | [libsodium](https://libsodium.org) (Argon2id) |
| Build | CMake, MinGW g++ |

## Security

- Passwords are stored as Argon2id hashes
- All database queries with user input use prepared statements
- Session token in an `HttpOnly`, `SameSite=Strict` cookie; only its SHA-256 hash is stored
- Each user can read and change only their own data
- Input is validated on the server
- The app connects with a limited database user; the password comes from the `DB_PASSWORD` environment variable

An automated script ([tests/security/security-test.ps1](tests/security/security-test.ps1)) runs 35 checks covering authentication, user data isolation and input validation. Start the server, then run:

```powershell
powershell -ExecutionPolicy Bypass -File .\tests\security\security-test.ps1
```

The script creates dummy accounts, so run it only on a local development database.

## Setup (Windows)

### 1. Requirements

CMake, MinGW-w64 g++ and MySQL Server 8.0 (default install path).

### 2. Libraries

These are not included in the repository:

- `json.hpp` (nlohmann/json 3.12.0) in `backend/third_party/nlohmann/`
- libsodium MinGW build, extracted so that `backend/third_party/libsodium/libsodium-win64/` exists

### 3. Database

In the MySQL client, as an admin user:

```sql
CREATE DATABASE lifepilot;
CREATE USER 'lifepilot_user'@'localhost' IDENTIFIED BY 'choose-your-password';
GRANT SELECT, INSERT, UPDATE, DELETE ON lifepilot.* TO 'lifepilot_user'@'localhost';
USE lifepilot;
SOURCE database/migrations/001_baseline.sql
SOURCE database/migrations/004_add_features.sql
SOURCE database/migrations/005_goals.sql
```

Start the MySQL client from the project folder so the file paths work.

### 4. Run

```powershell
powershell -ExecutionPolicy Bypass -File .\run.ps1
```

Enter the app database password, then open <http://localhost:8080/login.html>.

## API

| Method | Endpoint | Purpose |
|---|---|---|
| POST | `/api/register`, `/api/login`, `/api/logout` | Authentication |
| GET | `/api/me` | Current user |
| GET, POST | `/api/tasks` | List and create tasks |
| PUT, DELETE | `/api/tasks/{id}` | Update and delete a task |
| GET, PUT | `/api/tracking` | Daily tracking and 7-day history |
| PUT | `/api/goals` | Save goals |
| GET, PUT | `/api/profile` | View profile, change name |
| PUT | `/api/password` | Change password |
| GET | `/api/health`, `/api/health/db` | Health checks |

## Project structure

```
backend/src/main.cpp    C++ server and API
frontend/               Web pages, styles and scripts
database/migrations/    SQL files, run in number order
tests/security/         Security test script
run.ps1                 Build and run
```

## Future improvements

- Limit repeated login attempts
- HTTPS and `Secure` cookie for deployment
- Cleanup of expired sessions
- Split the backend into separate files and add unit tests
- Monthly analytics and online hosting
