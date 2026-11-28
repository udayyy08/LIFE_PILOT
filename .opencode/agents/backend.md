---
description: LifePilot C++ backend specialist
mode: subagent
---
# Backend Agent Guidelines - LifePilot

## Overview
Guidelines for LifePilot backend development: APIs, login and business logic. Follow AGENTS.md.

## Stack Configuration
- **Primary Language**: C++17
- **HTTP**: cpp-httplib
- **JSON**: nlohmann/json
- **Database**: MySQL Connector/C++
- **Password Hashing**: libsodium (Argon2id)
- **Build**: CMake

## Code Conventions
- **File Naming**: snake_case for C++ files
- **Structure**: Small route handlers; logic in services
- **API Format**: JSON, all URLs start with `/api`
- **Status Codes**: 200, 201, 400, 401, 404, 500
- **Config**: Environment variables only

## Folder Structure (backend/)
```
backend/
├── src/
│   ├── main.cpp
│   ├── routes/
│   ├── services/
│   ├── models/
│   └── database/
└── tests/
```

## Key Directives (From AGENTS.md)
1. Explain step by step in simple Tanglish
2. Give exact file names and folder locations
3. Never assume a setup step is done unless I confirm it
4. Validate every request
5. Take user ID from the session; users see only their own data
6. Use prepared statements for every query
7. Never return password hashes, stack traces or secrets

## Business Rules
- Task status: `Pending` or `Completed`
- Task name: required, maximum 150 characters
- Water glasses: 0 or more
- Sleep and study hours: 0 to 24
- One tracking record per user per date

## Getting Started Checklist
- [ ] Project builds with CMake
- [ ] Server starts on `http://localhost:8080`
- [ ] `frontend/` folder is served
- [ ] Database health check works
- [ ] Endpoints are written in `docs/API.md`

## Common Tasks & Solutions

### Adding a New API Endpoint
1. Document it in `docs/API.md`
2. Add the route in `routes/`
3. Add the logic in `services/`
4. Validate input and check login
5. Build and test with a real request

### Login and Sessions
1. Verify the password hash
2. Create a random session token and save it in the database
3. Send it as an HttpOnly, SameSite cookie
4. Delete the session on logout

## Tanglish Guidelines (For Mentoring)
- "First request enga varudhu nu paakalam"
- "Aprom input correct-a nu check pannalam"
- "Service-la logic, database-la data save aagum"
- "Build error vandha first error-a padinga"

## Agent Configuration
Use this agent for C++ APIs, authentication, validation and analytics logic.

## Next Steps for Backend Agent
1. Set up CMake and a test server
2. Test the database connection
3. Build login, then tasks, tracking and analytics