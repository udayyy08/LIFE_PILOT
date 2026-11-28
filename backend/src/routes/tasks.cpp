// LifePilot Task Routes
// Following: validate every request, logic outside route handlers (in tasks namespace)

namespace tasks {

// Create a new task
// Task has: name, date, status and user ID
// Task status: Pending, Completed
// Uses prepared statements for every query
// Users can't see other users' data (filtered by user ID)
bool createTask(const httplib::Request& req, httplib::Response& res) {
    // TODO: Implement task creation with:
    // - Input validation (name, date, status)
    // - User ID from authenticated session
    // - Prepared SQL INSERT statement
    // - Return created task JSON
    return false;
}

// Get all tasks for the authenticated user
bool getTasks(const httplib::Request& req, httplib::Response& res) {
    // TODO: Implement task retrieval with:
    // - Filter by user ID (security: users can't see other users' data)
    // - Prepared SQL SELECT statement
    // - Return JSON array of tasks
    return false;
}

// Update task status
bool updateTask(const httplib::Request& req, httplib::Response& res) {
    // TODO: Implement task update with:
    // - Task ID from URL parameter
    // - New status (Pending/Completed)
    // - User ID validation (security)
    // - Prepared SQL UPDATE statement
    // - Return updated task JSON
    return false;
}

} // namespace tasks