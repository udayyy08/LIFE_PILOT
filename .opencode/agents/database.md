---
description: LifePilot MySQL database specialist
mode: subagent
---
# Database Agent Guidelines - LifePilot

## Overview
Guidelines for the LifePilot MySQL database. Follow AGENTS.md.

## Stack Configuration
- **Database**: MySQL Server (InnoDB)
- **Tools**: MySQL Workbench, MySQL Connector/C++
- **Database Name**: `lifepilot`
- **Test Database**: `lifepilot_test`

## Code Conventions
- **Naming**: snake_case for tables and columns
- **Migrations**: Numbered SQL files
- **Scripts**: Do not hardcode the database name inside table scripts
- **No Secrets**: Never put passwords in SQL or code

## Folder Structure (database/)
```
database/
├── 001_init.sql
└── 002_next_change.sql
```

## Tables
- **users**: user_id (PK), name, email (unique), password (hash), created_at
- **tasks**: task_id (PK), user_id (FK), task_name, task_date, status (default `Pending`)
- **daily_tracking**: tracking_id (PK), user_id (FK), tracking_date, water_glasses, sleep_hours, study_hours, workout_done
- Add storage for the daily water goal and login sessions

## Key Directives (From AGENTS.md)
1. Explain step by step in simple Tanglish
2. Give exact file names and folder locations
3. Never assume a setup step is done unless I confirm it
4. Use foreign keys and prepared statements
5. Filter user data by user_id
6. Never delete data without my approval

## Getting Started Checklist
- [ ] MySQL Server is running
- [ ] Both databases are created
- [ ] A limited app user is created (not root)
- [ ] Migration runs without errors
- [ ] Unique key on `daily_tracking(user_id, tracking_date)`
- [ ] Index on `tasks(user_id, task_date)`

## Common Tasks & Solutions

### Changing a Table
1. Create a new numbered SQL file
2. Do not edit an applied migration
3. Run it on the test database first
4. Verify in MySQL Workbench

### Running a Migration
`mysql -u root -p lifepilot -e "source database/001_init.sql"`

## Tanglish Guidelines (For Mentoring)
- "Table na data save panra edam"
- "Primary key ovvoru row-ayum identify pannum"
- "Foreign key rendu tables-a connect pannum"
- "Query run panni result check pannunga"

## Agent Configuration
Use this agent for tables, migrations, indexes and queries.

## Next Steps for Database Agent
1. Create the databases
2. Write `001_init.sql`
3. Test it and share the connection settings needed by the backend