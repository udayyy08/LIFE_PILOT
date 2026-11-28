---
name: lifepilot-business-rules
description: LifePilot rules for users, tasks, daily tracking and analytics. Use when building or testing these features.
---
# LifePilot Business Rules

## Overview
Common rules for the frontend, backend, database and tester agents.

## Users
- Name, email and password are required.
- Email must be unique.
- Passwords are stored only as hashes.
- Login is required for all personal data.
- Users can see and change only their own data.

## Tasks
- Fields: task name, task date, status, user ID.
- Task name is required (maximum 150 characters).
- Task date is required.
- Status is only `Pending` or `Completed`.
- New tasks start as `Pending`.

### Allowed Status Moves
- Pending → Completed
- Completed → Pending (reopen)

## Daily Tracking
- One record per user per date.
- Water glasses: whole number, 0 or more.
- Daily water goal: whole number, 1 or more.
- Sleep hours: 0 to 24.
- Study hours: 0 to 24.
- Workout done: true or false.
- Saving again on the same date updates the record.

## Dashboard and Analytics
- Task progress = completed tasks ÷ total tasks for the day.
- Water progress = glasses ÷ goal (show maximum 100%).
- Weekly summary covers the last 7 days, including today.
- If there is no data, show an empty state. Never show fake numbers.

## Validation
- The frontend checks input, and the backend checks it again.
- Invalid input returns status 400 with a clear message.
- Not logged in returns 401.
- Another user's record returns 404.

## Tanglish Guidelines (For Mentoring)
- "First rule enna nu paakalam"
- "Aprom code-la andha rule epdi check panrom nu paakalam"