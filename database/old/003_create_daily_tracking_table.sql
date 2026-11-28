 CREATE TABLE daily_tracking (
    tracking_id INT AUTO_INCREMENT PRIMARY KEY,
    user_id INT NOT NULL,
    tracking_date DATE NOT NULL,
    water_glasses INT NOT NULL DEFAULT 0,
    sleep_hours DECIMAL(4,1) NOT NULL DEFAULT 0,
    study_hours DECIMAL(4,1) NOT NULL DEFAULT 0,
    workout_done BOOLEAN NOT NULL DEFAULT FALSE,
    FOREIGN KEY (user_id) REFERENCES users(user_id) ON DELETE CASCADE,
    UNIQUE KEY uq_user_date (user_id, tracking_date),
    CHECK (water_glasses >= 0),
    CHECK (sleep_hours BETWEEN 0 AND 24),
    CHECK (study_hours BETWEEN 0 AND 24)
);