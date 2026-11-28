# LifePilot Project Progress

## DONE
- Project folder: C:\LIFE PILOT
- Compiler: MinGW g++ 16.2.0, CMake, build folder build-mingw
- Backend auth: register, login, logout with libsodium Argon2id password hashing
- MySQL 8.0 connected using the MySQL C API (mysql.h and libmysql), not Connector/C++
- App database user: lifepilot_user (password only in the DB_PASSWORD environment variable)
- Tables: users, tasks, daily_tracking, sessions
- users has user_id, name, email, password, created_at, daily_water_goal
- tasks has task_id, user_id, name, date, status
- Migrations: 001_baseline.sql and 004_add_features.sql are applied. Old SQL files are in database/old. Do not run them.
- Frontend files: index.html, assets/app.js, assets/style.css
- Backend src/main.cpp was rewritten: libsodium Argon2id, MySQL prepared statements, "session" cookie, sessions.token_hash and expires_at
- Frontend index.html, assets/app.js, assets/style.css were replaced
- Run with: run.ps1. Build folder: build-mingw only

## NOT DONE
- tasks, trackers, goals, profile, charts, tests

## RULES
- Do not rewrite working auth code.
- Do not change the database or build other folders. Ask before editing.
- Never claim untested work as passed.