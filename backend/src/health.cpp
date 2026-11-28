// Minimal C++ health check server using cpp-httplib
// GET /api/health returns {"status":"ok}
// Serves frontend folder on port 8080

#include "httplib.h"
#include <string>

int main() {
    httplib::Server svr;

    // Health check endpoint
    svr.Get("/api/health", [](const httplib::Request& req, httplib::Response& res) {
        res.set_content("{\"status\":\"ok\"}", "application/json");
    });

    // Serve frontend files from the frontend/ directory
    svr.set_base_dir("./frontend", "/");

    std::cout << "LifePilot Health Server running on http://localhost:8080" << std::endl;
    svr.listen("0.0.0.0", 8080);

    return 0;
}