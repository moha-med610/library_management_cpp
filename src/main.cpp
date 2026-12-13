#include "repositories/library_repository.hpp"
#include "routes/api_routes.hpp"

#include <crow.h>
#include <pqxx/pqxx>

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {

crow::response frontend_file(const std::string& filename, const std::string& content_type) {
    std::ifstream file(std::string(LIBRARY_FRONTEND_DIR) + "/" + filename, std::ios::binary);
    if (!file) {
        return crow::response(404);
    }

    std::ostringstream contents;
    contents << file.rdbuf();
    crow::response response(200, contents.str());
    response.set_header("Content-Type", content_type);
    return response;
}

} // namespace

int main() {
    const char* database_url = std::getenv("DATABASE_URL");
    if (database_url == nullptr || *database_url == '\0') {
        std::cerr << "DATABASE_URL is not set\n";
        return 1;
    }

    const std::string connection_string(database_url);
    try {
        pqxx::connection connection(connection_string);
        std::cout << "PostgreSQL connection successful\n";
    } catch (const std::exception& error) {
        std::cerr << "PostgreSQL connection failed: " << error.what() << '\n';
        return 1;
    }

    library::LibraryRepository repository(connection_string);
    crow::SimpleApp app;

    CROW_ROUTE(app, "/health")
    ([] {
        crow::json::wvalue body;
        body["status"] = "ok";
        body["phase"] = "rest_api";
        return crow::response(200, body.dump());
    });

    CROW_ROUTE(app, "/")
    ([] {
        return frontend_file("index.html", "text/html; charset=utf-8");
    });

    CROW_ROUTE(app, "/styles.css")
    ([] {
        return frontend_file("styles.css", "text/css; charset=utf-8");
    });

    CROW_ROUTE(app, "/app.js")
    ([] {
        return frontend_file("app.js", "application/javascript; charset=utf-8");
    });

    library::register_api_routes(app, repository);

    app.port(8080).multithreaded().run();
    return 0;
}
