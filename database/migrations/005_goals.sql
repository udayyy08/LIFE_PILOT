-- 005: sleep, study, workout goals
ALTER TABLE users
    ADD COLUMN daily_sleep_goal DECIMAL(4,1) NOT NULL DEFAULT 8,
    ADD COLUMN daily_study_goal DECIMAL(4,1) NOT NULL DEFAULT 2,
    ADD COLUMN weekly_workout_goal INT NOT NULL DEFAULT 3;
