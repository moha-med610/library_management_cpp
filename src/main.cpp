#include "repositories/library_repository.hpp"
#include "routes/api_routes.hpp"

#include <crow.h>
#include <pqxx/pqxx>

#include <cstdlib>
#include <iostream>
#include <string>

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

    library::register_api_routes(app, repository);

    app.port(8080).multithreaded().run();
    return 0;
}
