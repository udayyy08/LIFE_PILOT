ALTER TABLE users
    ADD COLUMN daily_water_goal INT NOT NULL DEFAULT 8;

CREATE TABLE sessions (
    token_hash CHAR(64) PRIMARY KEY,
    user_id INT NOT NULL,
    expires_at DATETIME NOT NULL,
    FOREIGN KEY (user_id) REFERENCES users(user_id) ON DELETE CASCADE
);

ALTER TABLE daily_tracking
    ADD UNIQUE KEY uq_user_date (user_id, tracking_date);

ALTER TABLE tasks
    ADD INDEX idx_tasks_user_date (user_id, task_date);