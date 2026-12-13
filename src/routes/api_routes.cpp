#include "routes/api_routes.hpp"

#include <cctype>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

namespace library {
namespace {

using Json = crow::json::wvalue;

class ApiError : public std::runtime_error {
public:
    ApiError(int status, std::string message)
        : std::runtime_error(std::move(message)), status_(status) {}

    int status() const noexcept {
        return status_;
    }

private:
    int status_;
};

crow::response json_response(int status, Json body) {
    crow::response response(status, body.dump());
    response.set_header("Content-Type", "application/json");
    return response;
}

crow::response error_response(int status, const std::string& message) {
    Json body;
    body["error"]["message"] = message;
    return json_response(status, std::move(body));
}

template <typename Handler>
crow::response handle_api(Handler&& handler, int success_status = 200) {
    try {
        Json body;
        body["data"] = handler();
        return json_response(success_status, std::move(body));
    } catch (const ApiError& error) {
        return error_response(error.status(), error.what());
    } catch (const std::out_of_range& error) {
        return error_response(404, error.what());
    } catch (const std::domain_error& error) {
        return error_response(409, error.what());
    } catch (const pqxx::sql_error& error) {
        std::cerr << "Database query failed: " << error.what() << '\n';
        const std::string state = error.sqlstate();
        if (state == "23505" || state == "23503") {
            return error_response(409, "The request conflicts with existing library data");
        }
        if (state == "23514" || state == "23502" || state == "22P02" || state == "22001") {
            return error_response(400, "The request contains invalid data");
        }
        return error_response(500, "A database error occurred");
    } catch (const std::exception& error) {
        std::cerr << "API request failed: " << error.what() << '\n';
        return error_response(500, "An internal server error occurred");
    }
}

Json author_json(const pqxx::row& row) {
    Json value;
    value["id"] = row["id"].as<int>();
    value["name"] = row["name"].as<std::string>();
    value["country"] = row["country"].as<std::string>();
    return value;
}

Json category_json(const pqxx::row& row) {
    Json value;
    value["id"] = row["id"].as<int>();
    value["name"] = row["name"].as<std::string>();
    return value;
}

Json book_json(const pqxx::row& row) {
    Json value;
    value["id"] = row["id"].as<int>();
    value["title"] = row["title"].as<std::string>();
    value["author_id"] = row["author_id"].as<int>();
    value["category_id"] = row["category_id"].as<int>();
    value["quantity"] = row["quantity"].as<int>();
    value["author_name"] = row["author_name"].as<std::string>();
    value["category_name"] = row["category_name"].as<std::string>();
    return value;
}

Json member_json(const pqxx::row& row) {
    Json value;
    value["id"] = row["id"].as<int>();
    value["name"] = row["name"].as<std::string>();
    value["email"] = row["email"].as<std::string>();
    value["phone"] = row["phone"].as<std::string>();
    return value;
}

Json borrowing_json(const pqxx::row& row) {
    Json value;
    value["id"] = row["id"].as<int>();
    value["book_id"] = row["book_id"].as<int>();
    value["member_id"] = row["member_id"].as<int>();
    value["book_title"] = row["book_title"].as<std::string>();
    value["member_name"] = row["member_name"].as<std::string>();
    value["borrow_date"] = row["borrow_date"].as<std::string>();
    value["return_date"] = row["return_date"].is_null()
        ? Json(nullptr)
        : Json(row["return_date"].as<std::string>());
    value["status"] = row["status"].as<std::string>();
    return value;
}

template <typename Mapper>
Json rows_json(const pqxx::result& rows, Mapper mapper) {
    Json::list items;
    items.reserve(rows.size());
    for (const auto& row : rows) {
        items.emplace_back(mapper(row));
    }
    return Json(items);
}

template <typename Mapper>
Json one_json(const pqxx::result& rows, Mapper mapper) {
    if (rows.empty()) {
        throw ApiError(404, "The requested record was not found");
    }
    return mapper(rows[0]);
}

Json deleted_json(const pqxx::result& rows) {
    if (rows.empty()) {
        throw ApiError(404, "The requested record was not found");
    }
    Json result;
    result["id"] = rows[0]["id"].as<int>();
    result["deleted"] = true;
    return result;
}

std::string trim(const std::string& value) {
    auto first = value.begin();
    while (first != value.end() && std::isspace(static_cast<unsigned char>(*first))) {
        ++first;
    }
    auto last = value.end();
    while (last != first && std::isspace(static_cast<unsigned char>(*(last - 1)))) {
        --last;
    }
    return std::string(first, last);
}

crow::json::rvalue parse_object(const crow::request& request) {
    auto body = crow::json::load(request.body);
    if (!body || body.t() != crow::json::type::Object) {
        throw ApiError(400, "Request body must be a valid JSON object");
    }
    return body;
}

std::string required_string(
    const crow::json::rvalue& body,
    const std::string& field,
    std::size_t maximum_length
) {
    if (!body.has(field) || body[field].t() != crow::json::type::String) {
        throw ApiError(400, "'" + field + "' must be a string");
    }
    const std::string value = trim(static_cast<std::string>(body[field]));
    if (value.empty() || value.size() > maximum_length) {
        throw ApiError(400, "'" + field + "' is empty or too long");
    }
    return value;
}

int required_integer(
    const crow::json::rvalue& body,
    const std::string& field,
    int minimum
) {
    if (!body.has(field) || body[field].t() != crow::json::type::Number) {
        throw ApiError(400, "'" + field + "' must be an integer");
    }
    try {
        const auto value = body[field].i();
        if (value < minimum || value > std::numeric_limits<int>::max()) {
            throw ApiError(400, "'" + field + "' is outside the allowed range");
        }
        return static_cast<int>(value);
    } catch (const ApiError&) {
        throw;
    } catch (const std::exception&) {
        throw ApiError(400, "'" + field + "' must be an integer");
    }
}

int valid_id(int id) {
    if (id <= 0) {
        throw ApiError(400, "ID must be a positive integer");
    }
    return id;
}

void validate_email(const std::string& email) {
    if (email.find('@') == std::string::npos
        || email.find_first_of(" \t\r\n") != std::string::npos) {
        throw ApiError(400, "'email' must be a valid email address");
    }
}

} // namespace

void register_api_routes(crow::SimpleApp& app, const LibraryRepository& repository) {
    CROW_ROUTE(app, "/api/authors").methods(crow::HTTPMethod::GET)
    ([&repository] {
        return handle_api([&repository] {
            return rows_json(repository.authors(), author_json);
        });
    });

    CROW_ROUTE(app, "/api/authors/<int>").methods(crow::HTTPMethod::GET)
    ([&repository](int id) {
        return handle_api([&repository, id] {
            return one_json(repository.author(valid_id(id)), author_json);
        });
    });

    CROW_ROUTE(app, "/api/authors").methods(crow::HTTPMethod::POST)
    ([&repository](const crow::request& request) {
        return handle_api([&repository, &request] {
            const auto body = parse_object(request);
            const auto name = required_string(body, "name", 150);
            const auto country = required_string(body, "country", 100);
            return one_json(repository.create_author(name, country), author_json);
        }, 201);
    });

    CROW_ROUTE(app, "/api/authors/<int>").methods(crow::HTTPMethod::PUT)
    ([&repository](const crow::request& request, int id) {
        return handle_api([&repository, &request, id] {
            const auto body = parse_object(request);
            const auto name = required_string(body, "name", 150);
            const auto country = required_string(body, "country", 100);
            return one_json(repository.update_author(valid_id(id), name, country), author_json);
        });
    });

    CROW_ROUTE(app, "/api/authors/<int>").methods(crow::HTTPMethod::DELETE)
    ([&repository](int id) {
        return handle_api([&repository, id] {
            return deleted_json(repository.delete_author(valid_id(id)));
        });
    });

    CROW_ROUTE(app, "/api/categories").methods(crow::HTTPMethod::GET)
    ([&repository] {
        return handle_api([&repository] {
            return rows_json(repository.categories(), category_json);
        });
    });

    CROW_ROUTE(app, "/api/categories").methods(crow::HTTPMethod::POST)
    ([&repository](const crow::request& request) {
        return handle_api([&repository, &request] {
            const auto body = parse_object(request);
            return one_json(
                repository.create_category(required_string(body, "name", 100)),
                category_json
            );
        }, 201);
    });

    CROW_ROUTE(app, "/api/categories/<int>").methods(crow::HTTPMethod::PUT)
    ([&repository](const crow::request& request, int id) {
        return handle_api([&repository, &request, id] {
            const auto body = parse_object(request);
            return one_json(
                repository.update_category(
                    valid_id(id),
                    required_string(body, "name", 100)
                ),
                category_json
            );
        });
    });

    CROW_ROUTE(app, "/api/categories/<int>").methods(crow::HTTPMethod::DELETE)
    ([&repository](int id) {
        return handle_api([&repository, id] {
            return deleted_json(repository.delete_category(valid_id(id)));
        });
    });

    CROW_ROUTE(app, "/api/books").methods(crow::HTTPMethod::GET)
    ([&repository] {
        return handle_api([&repository] {
            return rows_json(repository.books(), book_json);
        });
    });

    CROW_ROUTE(app, "/api/books/search").methods(crow::HTTPMethod::GET)
    ([&repository](const crow::request& request) {
        return handle_api([&repository, &request] {
            const char* title = request.url_params.get("title");
            if (title == nullptr || trim(title).empty()) {
                throw ApiError(400, "Query parameter 'title' is required");
            }
            return rows_json(repository.search_books(title), book_json);
        });
    });

    CROW_ROUTE(app, "/api/books/<int>").methods(crow::HTTPMethod::GET)
    ([&repository](int id) {
        return handle_api([&repository, id] {
            return one_json(repository.book(valid_id(id)), book_json);
        });
    });

    CROW_ROUTE(app, "/api/books").methods(crow::HTTPMethod::POST)
    ([&repository](const crow::request& request) {
        return handle_api([&repository, &request] {
            const auto body = parse_object(request);
            return one_json(
                repository.create_book(
                    required_string(body, "title", 255),
                    required_integer(body, "author_id", 1),
                    required_integer(body, "category_id", 1),
                    required_integer(body, "quantity", 0)
                ),
                book_json
            );
        }, 201);
    });

    CROW_ROUTE(app, "/api/books/<int>").methods(crow::HTTPMethod::PUT)
    ([&repository](const crow::request& request, int id) {
        return handle_api([&repository, &request, id] {
            const auto body = parse_object(request);
            return one_json(
                repository.update_book(
                    valid_id(id),
                    required_string(body, "title", 255),
                    required_integer(body, "author_id", 1),
                    required_integer(body, "category_id", 1),
                    required_integer(body, "quantity", 0)
                ),
                book_json
            );
        });
    });

    CROW_ROUTE(app, "/api/books/<int>").methods(crow::HTTPMethod::DELETE)
    ([&repository](int id) {
        return handle_api([&repository, id] {
            return deleted_json(repository.delete_book(valid_id(id)));
        });
    });

    CROW_ROUTE(app, "/api/members").methods(crow::HTTPMethod::GET)
    ([&repository] {
        return handle_api([&repository] {
            return rows_json(repository.members(), member_json);
        });
    });

    CROW_ROUTE(app, "/api/members/<int>").methods(crow::HTTPMethod::GET)
    ([&repository](int id) {
        return handle_api([&repository, id] {
            return one_json(repository.member(valid_id(id)), member_json);
        });
    });

    CROW_ROUTE(app, "/api/members").methods(crow::HTTPMethod::POST)
    ([&repository](const crow::request& request) {
        return handle_api([&repository, &request] {
            const auto body = parse_object(request);
            const auto name = required_string(body, "name", 150);
            const auto email = required_string(body, "email", 254);
            validate_email(email);
            const auto phone = required_string(body, "phone", 30);
            return one_json(repository.create_member(name, email, phone), member_json);
        }, 201);
    });

    CROW_ROUTE(app, "/api/members/<int>").methods(crow::HTTPMethod::PUT)
    ([&repository](const crow::request& request, int id) {
        return handle_api([&repository, &request, id] {
            const auto body = parse_object(request);
            const auto name = required_string(body, "name", 150);
            const auto email = required_string(body, "email", 254);
            validate_email(email);
            const auto phone = required_string(body, "phone", 30);
            return one_json(
                repository.update_member(valid_id(id), name, email, phone),
                member_json
            );
        });
    });

    CROW_ROUTE(app, "/api/members/<int>").methods(crow::HTTPMethod::DELETE)
    ([&repository](int id) {
        return handle_api([&repository, id] {
            return deleted_json(repository.delete_member(valid_id(id)));
        });
    });

    CROW_ROUTE(app, "/api/borrowings").methods(crow::HTTPMethod::GET)
    ([&repository] {
        return handle_api([&repository] {
            return rows_json(repository.borrowings(), borrowing_json);
        });
    });

    CROW_ROUTE(app, "/api/borrowings").methods(crow::HTTPMethod::POST)
    ([&repository](const crow::request& request) {
        return handle_api([&repository, &request] {
            const auto body = parse_object(request);
            const int book_id = required_integer(body, "book_id", 1);
            const int member_id = required_integer(body, "member_id", 1);
            return one_json(
                repository.borrow_book(book_id, member_id),
                borrowing_json
            );
        }, 201);
    });

    CROW_ROUTE(app, "/api/borrowings/<int>/return").methods(crow::HTTPMethod::PUT)
    ([&repository](int id) {
        return handle_api([&repository, id] {
            return one_json(
                repository.return_book(valid_id(id)),
                borrowing_json
            );
        });
    });

    CROW_ROUTE(app, "/api/members/<int>/borrowings").methods(crow::HTTPMethod::GET)
    ([&repository](int id) {
        return handle_api([&repository, id] {
            const int member_id = valid_id(id);
            if (repository.member(member_id).empty()) {
                throw ApiError(404, "Member was not found");
            }
            return rows_json(repository.member_borrowings(member_id), borrowing_json);
        });
    });

    CROW_ROUTE(app, "/api/dashboard/stats").methods(crow::HTTPMethod::GET)
    ([&repository] {
        return handle_api([&repository] {
            const auto rows = repository.dashboard_stats();
            Json stats;
            stats["catalog_titles"] = rows[0]["catalog_titles"].as<int>();
            stats["total_copies"] = rows[0]["total_copies"].as<int>();
            stats["available_copies"] = rows[0]["available_copies"].as<int>();
            stats["borrowed_books"] = rows[0]["borrowed_books"].as<int>();
            stats["total_members"] = rows[0]["total_members"].as<int>();
            return stats;
        });
    });
}

} // namespace library
