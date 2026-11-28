#include "httplib.h"
#include "json.hpp"
#include <mysql.h>
#include <sodium.h>

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

using json = nlohmann::json;
using Row = std::vector<std::string>;

// ---------- Database ----------

// Connection thaana close aagum
struct Db {
    MYSQL* conn = nullptr;

    Db() {
        const char* password = std::getenv("DB_PASSWORD");
        if (!password) {
            std::cerr << "DB_PASSWORD not set" << std::endl;
            return;
        }
        conn = mysql_init(nullptr);
        if (conn && !mysql_real_connect(conn, "127.0.0.1", "lifepilot_user", password,
                                        "lifepilot", 3306, nullptr, 0)) {
            std::cerr << "DB connect error: " << mysql_error(conn) << std::endl;
            mysql_close(conn);
            conn = nullptr;
        }
    }
    ~Db() { if (conn) mysql_close(conn); }
    Db(const Db&) = delete;
    Db& operator=(const Db&) = delete;
};

// Prepared statement: ? idathula params safe-a pogum (SQL injection illa).
// Return: 0 = success, illana MySQL error number.
unsigned int run_query(MYSQL* conn, const std::string& sql, const Row& params,
                       std::vector<Row>* rows = nullptr,
                       unsigned long long* new_id = nullptr) {
    MYSQL_STMT* stmt = mysql_stmt_init(conn);
    if (!stmt) return 1;

    auto fail = [&]() {
        unsigned int code = mysql_stmt_errno(stmt);
        std::cerr << "SQL error: " << mysql_stmt_error(stmt) << std::endl;
        mysql_stmt_close(stmt);
        return code ? code : 1u;
    };

    if (mysql_stmt_prepare(stmt, sql.c_str(), static_cast<unsigned long>(sql.size()))) return fail();

    std::vector<MYSQL_BIND> in(params.size());
    std::vector<unsigned long> in_len(params.size());
    for (size_t i = 0; i < params.size(); ++i) {
        std::memset(&in[i], 0, sizeof(MYSQL_BIND));
        in_len[i] = static_cast<unsigned long>(params[i].size());
        in[i].buffer_type = MYSQL_TYPE_STRING;
        in[i].buffer = const_cast<char*>(params[i].data());
        in[i].buffer_length = in_len[i];
        in[i].length = &in_len[i];
    }
    if (!params.empty() && mysql_stmt_bind_param(stmt, in.data())) return fail();
    if (mysql_stmt_execute(stmt)) return fail();
    if (new_id) *new_id = mysql_stmt_insert_id(stmt);

    if (rows) {
        const unsigned int MAX_COLS = 8;
        unsigned int cols = mysql_stmt_field_count(stmt);
        if (cols == 0 || cols > MAX_COLS) return fail();

        MYSQL_BIND out[MAX_COLS];
        char buf[MAX_COLS][1024];
        unsigned long out_len[MAX_COLS] = {0};
        bool is_null[MAX_COLS] = {false};
        std::memset(out, 0, sizeof(out));
        for (unsigned int c = 0; c < cols; ++c) {
            out[c].buffer_type = MYSQL_TYPE_STRING;
            out[c].buffer = buf[c];
            out[c].buffer_length = sizeof(buf[c]);
            out[c].length = &out_len[c];
            out[c].is_null = &is_null[c];
        }
        if (mysql_stmt_bind_result(stmt, out)) return fail();

        int status;
        while ((status = mysql_stmt_fetch(stmt)) == 0) {
            Row row;
            for (unsigned int c = 0; c < cols; ++c) {
                row.push_back(is_null[c] ? std::string() : std::string(buf[c], out_len[c]));
            }
            rows->push_back(row);
        }
        if (status != MYSQL_NO_DATA) return fail();
    }

    mysql_stmt_close(stmt);
    return 0;
}

// ---------- Helpers ----------

void send_json(httplib::Response& res, int status, const json& body) {
    res.status = status;
    res.set_content(body.dump(), "application/json");
}

void send_error(httplib::Response& res, int status, const std::string& message) {
    send_json(res, status, json{{"error", message}});
}

// Body-la irundhu string field edukkum
bool read_field(const json& body, const char* key, std::string& value) {
    if (!body.is_object() || !body.contains(key) || !body[key].is_string()) return false;
    value = body[key].get<std::string>();
    return !value.empty();
}

std::string to_hex(const unsigned char* data, size_t size) {
    std::vector<char> hex(size * 2 + 1);
    sodium_bin2hex(hex.data(), hex.size(), data, size);
    return std::string(hex.data());
}

// Database-la token illa, adhoda SHA-256 hash mattum
std::string hash_token(const std::string& token) {
    unsigned char out[crypto_hash_sha256_BYTES];
    crypto_hash_sha256(out, reinterpret_cast<const unsigned char*>(token.data()), token.size());
    return to_hex(out, sizeof(out));
}

std::string read_session_cookie(const httplib::Request& req) {
    const std::string cookies = "; " + req.get_header_value("Cookie");
    const std::string key = "; session=";
    size_t start = cookies.find(key);
    if (start == std::string::npos) return "";
    start += key.size();
    size_t end = cookies.find(';', start);
    if (end == std::string::npos) end = cookies.size();
    std::string token = cookies.substr(start, end - start);
    return token.size() == 64 ? token : "";
}

// Type panna password, save panna hash-oda match aaguthaa
bool verify_password(const std::string& hash, const std::string& password) {
    if (hash.size() >= crypto_pwhash_STRBYTES) return false;
    char stored[crypto_pwhash_STRBYTES] = {0};
    std::memcpy(stored, hash.data(), hash.size());
    return crypto_pwhash_str_verify(stored, password.c_str(), password.size()) == 0;
}

// ---------- Register ----------

void handle_register(const httplib::Request& req, httplib::Response& res) {
    json body = json::parse(req.body, nullptr, false);
    std::string name, email, password;
    if (!read_field(body, "name", name) || !read_field(body, "email", email) ||
        !read_field(body, "password", password)) {
        return send_error(res, 400, "Name, email and password are required");
    }
    if (name.size() > 100) return send_error(res, 400, "Name is too long");
    if (email.size() > 100 || email.find('@') == std::string::npos)
        return send_error(res, 400, "Invalid email");
    if (password.size() < 8 || password.size() > 128)
        return send_error(res, 400, "Password must be 8 to 128 characters");

    // Argon2id hash. Fail aana save panna koodadhu.
    char hash[crypto_pwhash_STRBYTES];
    if (crypto_pwhash_str(hash, password.c_str(), password.size(),
                          crypto_pwhash_OPSLIMIT_INTERACTIVE,
                          crypto_pwhash_MEMLIMIT_INTERACTIVE) != 0) {
        return send_error(res, 500, "Could not secure password");
    }

    Db db;
    if (!db.conn) return send_error(res, 500, "Database connection failed");

    unsigned long long user_id = 0;
    unsigned int error = run_query(db.conn,
        "INSERT INTO users (name, email, password) VALUES (?, ?, ?)",
        {name, email, std::string(hash)}, nullptr, &user_id);

    if (error == 1062) return send_error(res, 400, "Email already registered");
    if (error) return send_error(res, 500, "Registration failed");

    send_json(res, 201, json{{"status", "ok"}, {"user_id", user_id}});
}

// ---------- Login ----------

void handle_login(const httplib::Request& req, httplib::Response& res) {
    json body = json::parse(req.body, nullptr, false);
    std::string email, password;
    if (!read_field(body, "email", email) || !read_field(body, "password", password))
        return send_error(res, 400, "Email and password are required");

    Db db;
    if (!db.conn) return send_error(res, 500, "Database connection failed");

    std::vector<Row> rows;
    if (run_query(db.conn, "SELECT user_id, password FROM users WHERE email = ?", {email}, &rows))
        return send_error(res, 500, "Database error");

    if (rows.empty() || !verify_password(rows[0][1], password))
        return send_error(res, 401, "Invalid credentials");

    unsigned char random[32];
    randombytes_buf(random, sizeof(random));
    const std::string token = to_hex(random, sizeof(random));

    if (run_query(db.conn,
            "INSERT INTO sessions (token_hash, user_id, expires_at) "
            "VALUES (?, ?, DATE_ADD(NOW(), INTERVAL 1 DAY))",
            {hash_token(token), rows[0][0]})) {
        return send_error(res, 500, "Could not create session");
    }

    res.set_header("Set-Cookie",
        "session=" + token + "; HttpOnly; SameSite=Strict; Path=/; Max-Age=86400");
    send_json(res, 200, json{{"status", "ok"}, {"user_id", std::stoi(rows[0][0])}});
}

// ---------- Me ----------

void handle_me(const httplib::Request& req, httplib::Response& res) {
    const std::string token = read_session_cookie(req);
    if (token.empty()) return send_error(res, 401, "Not logged in");

    Db db;
    if (!db.conn) return send_error(res, 500, "Database connection failed");

    std::vector<Row> rows;
    if (run_query(db.conn,
            "SELECT u.user_id, u.name, u.email FROM users u "
            "JOIN sessions s ON u.user_id = s.user_id "
            "WHERE s.token_hash = ? AND s.expires_at > NOW()",
            {hash_token(token)}, &rows)) {
        return send_error(res, 500, "Database error");
    }
    if (rows.empty()) return send_error(res, 401, "Not logged in");

    send_json(res, 200, json{{"user_id", std::stoi(rows[0][0])},
                             {"name", rows[0][1]},
                             {"email", rows[0][2]}});
}

// ---------- Logout ----------

void handle_logout(const httplib::Request& req, httplib::Response& res) {
    const std::string token = read_session_cookie(req);
    if (!token.empty()) {
        Db db;
        if (!db.conn) return send_error(res, 500, "Database connection failed");
        if (run_query(db.conn, "DELETE FROM sessions WHERE token_hash = ?", {hash_token(token)}))
            return send_error(res, 500, "Logout failed");
    }
    res.set_header("Set-Cookie", "session=; HttpOnly; SameSite=Strict; Path=/; Max-Age=0");
    send_json(res, 200, json{{"status", "ok"}});
}

// ---------- Tasks ----------

// Login aana user id. Login illaina response set panni false.
bool require_user(MYSQL* conn, const httplib::Request& req, httplib::Response& res,
                  std::string& user_id) {
    const std::string token = read_session_cookie(req);
    if (token.empty()) {
        send_error(res, 401, "Not logged in");
        return false;
    }
    std::vector<Row> rows;
    if (run_query(conn,
            "SELECT user_id FROM sessions WHERE token_hash = ? AND expires_at > NOW()",
            {hash_token(token)}, &rows)) {
        send_error(res, 500, "Database error");
        return false;
    }
    if (rows.empty()) {
        send_error(res, 401, "Not logged in");
        return false;
    }
    user_id = rows[0][0];
    return true;
}

// Munnadi, pinnadi irukka space-a eduthudum
std::string trim(const std::string& s) {
    const char* spaces = " \t\r\n";
    size_t start = s.find_first_not_of(spaces);
    if (start == std::string::npos) return "";
    return s.substr(start, s.find_last_not_of(spaces) - start + 1);
}

// Tamil letters-kum correct-a count aaga (UTF-8)
size_t char_count(const std::string& s) {
    size_t count = 0;
    for (unsigned char c : s) {
        if ((c & 0xC0) != 0x80) ++count;
    }
    return count;
}

// YYYY-MM-DD format
bool valid_date(const std::string& d) {
    if (d.size() != 10) return false;
    for (size_t i = 0; i < d.size(); ++i) {
        if (i == 4 || i == 7) {
            if (d[i] != '-') return false;
        } else if (d[i] < '0' || d[i] > '9') {
            return false;
        }
    }
    return true;
}

// Task name, date check pannum
bool read_task(const json& body, httplib::Response& res, std::string& name, std::string& date) {
    if (!read_field(body, "task_name", name) || !read_field(body, "task_date", date)) {
        send_error(res, 400, "Task name and date are required");
        return false;
    }
    name = trim(name);
    if (name.empty() || char_count(name) > 150) {
        send_error(res, 400, "Task name must be 1 to 150 characters");
        return false;
    }
    if (!valid_date(date)) {
        send_error(res, 400, "Invalid date");
        return false;
    }
    return true;
}

// Indha task indha user-odadha?
bool owns_task(MYSQL* conn, httplib::Response& res, const std::string& task_id,
               const std::string& user_id) {
    std::vector<Row> rows;
    if (run_query(conn, "SELECT task_id FROM tasks WHERE task_id = ? AND user_id = ?",
                  {task_id, user_id}, &rows)) {
        send_error(res, 500, "Database error");
        return false;
    }
    if (rows.empty()) {
        send_error(res, 404, "Task not found");
        return false;
    }
    return true;
}

void handle_list_tasks(const httplib::Request& req, httplib::Response& res) {
    Db db;
    if (!db.conn) return send_error(res, 500, "Database connection failed");
    std::string user_id;
    if (!require_user(db.conn, req, res, user_id)) return;

    std::vector<Row> rows;
    if (run_query(db.conn,
            "SELECT task_id, task_name, task_date, status FROM tasks "
            "WHERE user_id = ? ORDER BY task_date DESC, task_id DESC",
            {user_id}, &rows)) {
        return send_error(res, 500, "Database error");
    }

    json list = json::array();
    for (const Row& row : rows) {
        list.push_back(json{{"task_id", std::stoi(row[0])},
                            {"task_name", row[1]},
                            {"task_date", row[2]},
                            {"status", row[3]}});
    }
    send_json(res, 200, json{{"tasks", list}});
}

void handle_create_task(const httplib::Request& req, httplib::Response& res) {
    Db db;
    if (!db.conn) return send_error(res, 500, "Database connection failed");
    std::string user_id;
    if (!require_user(db.conn, req, res, user_id)) return;

    json body = json::parse(req.body, nullptr, false);
    std::string name, date;
    if (!read_task(body, res, name, date)) return;

    unsigned long long task_id = 0;
    unsigned int error = run_query(db.conn,
        "INSERT INTO tasks (user_id, task_name, task_date, status) VALUES (?, ?, ?, 'Pending')",
        {user_id, name, date}, nullptr, &task_id);
    if (error == 1292) return send_error(res, 400, "Invalid date");
    if (error) return send_error(res, 500, "Could not save task");

    send_json(res, 201, json{{"status", "ok"}, {"task_id", task_id}});
}

void handle_update_task(const httplib::Request& req, httplib::Response& res) {
    Db db;
    if (!db.conn) return send_error(res, 500, "Database connection failed");
    std::string user_id;
    if (!require_user(db.conn, req, res, user_id)) return;
    const std::string task_id = req.matches[1].str();
    if (!owns_task(db.conn, res, task_id, user_id)) return;

    json body = json::parse(req.body, nullptr, false);
    std::string name, date, status;
    if (!read_task(body, res, name, date)) return;
    if (!read_field(body, "status", status) || (status != "Pending" && status != "Completed"))
        return send_error(res, 400, "Status must be Pending or Completed");

    unsigned int error = run_query(db.conn,
        "UPDATE tasks SET task_name = ?, task_date = ?, status = ? "
        "WHERE task_id = ? AND user_id = ?",
        {name, date, status, task_id, user_id});
    if (error == 1292) return send_error(res, 400, "Invalid date");
    if (error) return send_error(res, 500, "Could not update task");

    send_json(res, 200, json{{"status", "ok"}});
}

void handle_delete_task(const httplib::Request& req, httplib::Response& res) {
    Db db;
    if (!db.conn) return send_error(res, 500, "Database connection failed");
    std::string user_id;
    if (!require_user(db.conn, req, res, user_id)) return;
    const std::string task_id = req.matches[1].str();
    if (!owns_task(db.conn, res, task_id, user_id)) return;

    if (run_query(db.conn, "DELETE FROM tasks WHERE task_id = ? AND user_id = ?",
                  {task_id, user_id}))
        return send_error(res, 500, "Could not delete task");

    send_json(res, 200, json{{"status", "ok"}});
}

// ---------- Daily Tracking ----------

// Number, min-max kulla irukka nu check
bool read_number(const json& body, const char* key, double min, double max, double& value) {
    if (!body.is_object() || !body.contains(key) || !body[key].is_number()) return false;
    value = body[key].get<double>();
    return value >= min && value <= max;
}

bool read_whole(const json& body, const char* key, int min, int max, int& value) {
    double number = 0;
    if (!read_number(body, key, min, max, number) || !body[key].is_number_integer()) return false;
    value = static_cast<int>(number);
    return true;
}

// GET /api/tracking?date=YYYY-MM-DD  -> water goal + andha date varaikkum 7 naal
void handle_get_tracking(const httplib::Request& req, httplib::Response& res) {
    Db db;
    if (!db.conn) return send_error(res, 500, "Database connection failed");
    std::string user_id;
    if (!require_user(db.conn, req, res, user_id)) return;

    const std::string date = req.get_param_value("date");
    if (!valid_date(date)) return send_error(res, 400, "Invalid date");

    std::vector<Row> goal;
    if (run_query(db.conn,
                  "SELECT COALESCE(daily_water_goal, 8), daily_sleep_goal, daily_study_goal, "
                  "weekly_workout_goal FROM users WHERE user_id = ?",
                  {user_id}, &goal) || goal.empty())
        return send_error(res, 500, "Database error");

    std::vector<Row> rows;
    if (run_query(db.conn,
            "SELECT tracking_date, COALESCE(water_glasses, 0), COALESCE(sleep_hours, 0), "
            "COALESCE(study_hours, 0), COALESCE(workout_done, 0) FROM daily_tracking "
            "WHERE user_id = ? AND tracking_date BETWEEN DATE_SUB(?, INTERVAL 6 DAY) AND ? "
            "ORDER BY tracking_date DESC",
            {user_id, date, date}, &rows))
        return send_error(res, 500, "Database error");

    json history = json::array();
    for (const Row& row : rows) {
        history.push_back(json{{"date", row[0]},
                               {"water_glasses", std::stoi(row[1])},
                               {"sleep_hours", std::stod(row[2])},
                               {"study_hours", std::stod(row[3])},
                               {"workout_done", row[4] != "0"}});
    }
    send_json(res, 200, json{{"water_goal", std::stoi(goal[0][0])},
                             {"sleep_goal", std::stod(goal[0][1])},
                             {"study_goal", std::stod(goal[0][2])},
                             {"workout_goal", std::stoi(goal[0][3])},
                             {"history", history}});
}

// PUT /api/tracking  -> oru naalaiku oru record (irundhaa update)
void handle_save_tracking(const httplib::Request& req, httplib::Response& res) {
    Db db;
    if (!db.conn) return send_error(res, 500, "Database connection failed");
    std::string user_id;
    if (!require_user(db.conn, req, res, user_id)) return;

    json body = json::parse(req.body, nullptr, false);
    std::string date;
    if (!read_field(body, "date", date) || !valid_date(date))
        return send_error(res, 400, "Invalid date");

    int water = 0;
    double sleep = 0, study = 0;
    if (!read_whole(body, "water_glasses", 0, 100, water))
        return send_error(res, 400, "Water must be a whole number from 0 to 100");
    if (!read_number(body, "sleep_hours", 0, 24, sleep))
        return send_error(res, 400, "Sleep hours must be 0 to 24");
    if (!read_number(body, "study_hours", 0, 24, study))
        return send_error(res, 400, "Study hours must be 0 to 24");
    if (!body.contains("workout_done") || !body["workout_done"].is_boolean())
        return send_error(res, 400, "Workout must be true or false");

    const std::string w = std::to_string(water);
    const std::string sl = std::to_string(sleep);
    const std::string st = std::to_string(study);
    const std::string done = body["workout_done"].get<bool>() ? "1" : "0";

    unsigned int error = run_query(db.conn,
        "INSERT INTO daily_tracking "
        "(user_id, tracking_date, water_glasses, sleep_hours, study_hours, workout_done) "
        "VALUES (?, ?, ?, ?, ?, ?) "
        "ON DUPLICATE KEY UPDATE water_glasses = ?, sleep_hours = ?, "
        "study_hours = ?, workout_done = ?",
        {user_id, date, w, sl, st, done, w, sl, st, done});
    if (error == 1292) return send_error(res, 400, "Invalid date");
    if (error) return send_error(res, 500, "Could not save tracking");

    send_json(res, 200, json{{"status", "ok"}});
}

// PUT /api/goals
void handle_save_goals(const httplib::Request& req, httplib::Response& res) {
    Db db;
    if (!db.conn) return send_error(res, 500, "Database connection failed");
    std::string user_id;
    if (!require_user(db.conn, req, res, user_id)) return;

    json body = json::parse(req.body, nullptr, false);
    int water = 0, workout = 0;
    double sleep = 0, study = 0;
    if (!read_whole(body, "water_goal", 1, 50, water))
        return send_error(res, 400, "Water goal must be 1 to 50");
    if (!read_number(body, "sleep_goal", 1, 24, sleep))
        return send_error(res, 400, "Sleep goal must be 1 to 24");
    if (!read_number(body, "study_goal", 0.5, 24, study))
        return send_error(res, 400, "Study goal must be 0.5 to 24");
    if (!read_whole(body, "workout_goal", 1, 7, workout))
        return send_error(res, 400, "Workout goal must be 1 to 7 days");

    if (run_query(db.conn,
            "UPDATE users SET daily_water_goal = ?, daily_sleep_goal = ?, "
            "daily_study_goal = ?, weekly_workout_goal = ? WHERE user_id = ?",
            {std::to_string(water), std::to_string(sleep), std::to_string(study),
             std::to_string(workout), user_id}))
        return send_error(res, 500, "Could not save goals");

    send_json(res, 200, json{{"status", "ok"}});
}

// ---------- Profile ----------

// GET /api/profile
void handle_get_profile(const httplib::Request& req, httplib::Response& res) {
    Db db;
    if (!db.conn) return send_error(res, 500, "Database connection failed");
    std::string user_id;
    if (!require_user(db.conn, req, res, user_id)) return;

    std::vector<Row> rows;
    if (run_query(db.conn,
            "SELECT name, email, DATE(created_at) FROM users WHERE user_id = ?",
            {user_id}, &rows) || rows.empty())
        return send_error(res, 500, "Database error");

    send_json(res, 200, json{{"name", rows[0][0]},
                             {"email", rows[0][1]},
                             {"joined", rows[0][2]}});
}

// PUT /api/profile  (name mattum)
void handle_save_profile(const httplib::Request& req, httplib::Response& res) {
    Db db;
    if (!db.conn) return send_error(res, 500, "Database connection failed");
    std::string user_id;
    if (!require_user(db.conn, req, res, user_id)) return;

    json body = json::parse(req.body, nullptr, false);
    std::string name;
    if (!read_field(body, "name", name)) return send_error(res, 400, "Name is required");
    name = trim(name);
    if (name.empty() || char_count(name) > 100)
        return send_error(res, 400, "Name must be 1 to 100 characters");

    if (run_query(db.conn, "UPDATE users SET name = ? WHERE user_id = ?", {name, user_id}))
        return send_error(res, 500, "Could not save name");

    send_json(res, 200, json{{"status", "ok"}});
}

// PUT /api/password  (pazhaya password sariyaa irundhaa mattum)
void handle_change_password(const httplib::Request& req, httplib::Response& res) {
    Db db;
    if (!db.conn) return send_error(res, 500, "Database connection failed");
    std::string user_id;
    if (!require_user(db.conn, req, res, user_id)) return;

    json body = json::parse(req.body, nullptr, false);
    std::string current, next;
    if (!read_field(body, "current_password", current) ||
        !read_field(body, "new_password", next))
        return send_error(res, 400, "Both passwords are required");
    if (next.size() < 8 || next.size() > 128)
        return send_error(res, 400, "New password must be 8 to 128 characters");

    std::vector<Row> rows;
    if (run_query(db.conn, "SELECT password FROM users WHERE user_id = ?", {user_id}, &rows) ||
        rows.empty())
        return send_error(res, 500, "Database error");
    // 401 illa 400: user innum login-la dhaan irukkaanga
    if (!verify_password(rows[0][0], current))
        return send_error(res, 400, "Current password is wrong");

    char hash[crypto_pwhash_STRBYTES];
    if (crypto_pwhash_str(hash, next.c_str(), next.size(),
                          crypto_pwhash_OPSLIMIT_INTERACTIVE,
                          crypto_pwhash_MEMLIMIT_INTERACTIVE) != 0)
        return send_error(res, 500, "Could not secure password");

    // Matha devices-la irukka login-a close pannum
    if (run_query(db.conn, "DELETE FROM sessions WHERE user_id = ? AND token_hash <> ?",
                  {user_id, hash_token(read_session_cookie(req))}))
        return send_error(res, 500, "Could not change password");
    if (run_query(db.conn, "UPDATE users SET password = ? WHERE user_id = ?",
                  {std::string(hash), user_id}))
        return send_error(res, 500, "Could not change password");

    send_json(res, 200, json{{"status", "ok"}});
}

// ---------- Main ----------

int main() {
    if (sodium_init() < 0 || mysql_library_init(0, nullptr, nullptr)) {
        std::cerr << "Library start failed" << std::endl;
        return 1;
    }

    httplib::Server server;

    server.Get("/api/health", [](const httplib::Request&, httplib::Response& res) {
        send_json(res, 200, json{{"status", "ok"}});
    });
    server.Get("/api/health/db", [](const httplib::Request&, httplib::Response& res) {
        Db db;
        send_json(res, db.conn ? 200 : 500, json{{"database", db.conn ? "ok" : "error"}});
    });

    server.Post("/api/register", handle_register);
    server.Post("/api/login", handle_login);
    server.Post("/api/logout", handle_logout);
    server.Get("/api/me", handle_me);

    server.Get("/api/tracking", handle_get_tracking);
    server.Put("/api/tracking", handle_save_tracking);
    server.Put("/api/goals", handle_save_goals);
    server.Get("/api/profile", handle_get_profile);
    server.Put("/api/profile", handle_save_profile);
    server.Put("/api/password", handle_change_password);

    server.Get("/api/tasks", handle_list_tasks);
    server.Post("/api/tasks", handle_create_task);
    server.Put(R"(/api/tasks/(\d+))", handle_update_task);
    server.Delete(R"(/api/tasks/(\d+))", handle_delete_task);

    if (!server.set_mount_point("/", "./frontend"))
        std::cout << "Warning: frontend folder not found" << std::endl;

    std::cout << "LifePilot running: http://localhost:8080" << std::endl;
    bool started = server.listen("127.0.0.1", 8080);
    mysql_library_end();
    return started ? 0 : 1;
}
