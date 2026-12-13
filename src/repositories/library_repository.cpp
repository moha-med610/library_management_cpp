#include "repositories/library_repository.hpp"

#include <stdexcept>
#include <utility>

namespace library {
namespace {

constexpr const char* book_select =
    "SELECT b.id, b.title, b.author_id, b.category_id, b.quantity, "
    "a.name AS author_name, c.name AS category_name "
    "FROM books b "
    "JOIN authors a ON a.id = b.author_id "
    "JOIN categories c ON c.id = b.category_id ";

constexpr const char* borrowing_select =
    "SELECT br.id, br.book_id, br.member_id, br.borrow_date, br.return_date, br.status, "
    "b.title AS book_title, m.name AS member_name "
    "FROM borrowings br "
    "JOIN books b ON b.id = br.book_id "
    "JOIN members m ON m.id = br.member_id ";

} // namespace

LibraryRepository::LibraryRepository(std::string connection_string)
    : connection_string_(std::move(connection_string)) {}

pqxx::result LibraryRepository::execute(const std::string& sql) const {
    pqxx::connection connection(connection_string_);
    pqxx::work transaction(connection);
    auto result = transaction.exec(sql);
    transaction.commit();
    return result;
}

pqxx::result LibraryRepository::authors() const {
    return execute("SELECT id, name, country FROM authors ORDER BY name");
}

pqxx::result LibraryRepository::author(int id) const {
    return execute_params("SELECT id, name, country FROM authors WHERE id = $1", id);
}

pqxx::result LibraryRepository::create_author(
    const std::string& name,
    const std::string& country
) const {
    return execute_params(
        "INSERT INTO authors (name, country) VALUES ($1, $2) "
        "RETURNING id, name, country",
        name,
        country
    );
}

pqxx::result LibraryRepository::update_author(
    int id,
    const std::string& name,
    const std::string& country
) const {
    return execute_params(
        "UPDATE authors SET name = $1, country = $2 WHERE id = $3 "
        "RETURNING id, name, country",
        name,
        country,
        id
    );
}

pqxx::result LibraryRepository::delete_author(int id) const {
    return execute_params("DELETE FROM authors WHERE id = $1 RETURNING id", id);
}

pqxx::result LibraryRepository::categories() const {
    return execute("SELECT id, name FROM categories ORDER BY name");
}

pqxx::result LibraryRepository::create_category(const std::string& name) const {
    return execute_params(
        "INSERT INTO categories (name) VALUES ($1) RETURNING id, name",
        name
    );
}

pqxx::result LibraryRepository::update_category(int id, const std::string& name) const {
    return execute_params(
        "UPDATE categories SET name = $1 WHERE id = $2 RETURNING id, name",
        name,
        id
    );
}

pqxx::result LibraryRepository::delete_category(int id) const {
    return execute_params("DELETE FROM categories WHERE id = $1 RETURNING id", id);
}

pqxx::result LibraryRepository::books() const {
    return execute(std::string(book_select) + "ORDER BY b.title");
}

pqxx::result LibraryRepository::book(int id) const {
    return execute_params(std::string(book_select) + "WHERE b.id = $1", id);
}

pqxx::result LibraryRepository::search_books(const std::string& title) const {
    return execute_params(
        std::string(book_select) + "WHERE b.title ILIKE '%' || $1 || '%' ORDER BY b.title",
        title
    );
}

pqxx::result LibraryRepository::create_book(
    const std::string& title,
    int author_id,
    int category_id,
    int quantity
) const {
    auto inserted = execute_params(
        "INSERT INTO books (title, author_id, category_id, quantity) "
        "VALUES ($1, $2, $3, $4) RETURNING id",
        title,
        author_id,
        category_id,
        quantity
    );
    return book(inserted[0]["id"].as<int>());
}

pqxx::result LibraryRepository::update_book(
    int id,
    const std::string& title,
    int author_id,
    int category_id,
    int quantity
) const {
    auto updated = execute_params(
        "UPDATE books SET title = $1, author_id = $2, category_id = $3, quantity = $4 "
        "WHERE id = $5 RETURNING id",
        title,
        author_id,
        category_id,
        quantity,
        id
    );
    if (updated.empty()) {
        return updated;
    }
    return book(updated[0]["id"].as<int>());
}

pqxx::result LibraryRepository::delete_book(int id) const {
    return execute_params("DELETE FROM books WHERE id = $1 RETURNING id", id);
}

pqxx::result LibraryRepository::members() const {
    return execute("SELECT id, name, email, phone FROM members ORDER BY name");
}

pqxx::result LibraryRepository::member(int id) const {
    return execute_params(
        "SELECT id, name, email, phone FROM members WHERE id = $1",
        id
    );
}

pqxx::result LibraryRepository::create_member(
    const std::string& name,
    const std::string& email,
    const std::string& phone
) const {
    return execute_params(
        "INSERT INTO members (name, email, phone) VALUES ($1, $2, $3) "
        "RETURNING id, name, email, phone",
        name,
        email,
        phone
    );
}

pqxx::result LibraryRepository::update_member(
    int id,
    const std::string& name,
    const std::string& email,
    const std::string& phone
) const {
    return execute_params(
        "UPDATE members SET name = $1, email = $2, phone = $3 WHERE id = $4 "
        "RETURNING id, name, email, phone",
        name,
        email,
        phone,
        id
    );
}

pqxx::result LibraryRepository::delete_member(int id) const {
    return execute_params("DELETE FROM members WHERE id = $1 RETURNING id", id);
}

pqxx::result LibraryRepository::borrowings() const {
    return execute(std::string(borrowing_select) + "ORDER BY br.borrow_date DESC, br.id DESC");
}

pqxx::result LibraryRepository::member_borrowings(int member_id) const {
    return execute_params(
        std::string(borrowing_select)
            + "WHERE br.member_id = $1 ORDER BY br.borrow_date DESC, br.id DESC",
        member_id
    );
}

pqxx::result LibraryRepository::borrow_book(int book_id, int member_id) const {
    pqxx::connection connection(connection_string_);
    pqxx::work transaction(connection);

    const auto book_row = transaction.exec_params(
        "SELECT quantity FROM books WHERE id = $1 FOR UPDATE",
        book_id
    );
    if (book_row.empty()) {
        throw std::out_of_range("Book was not found");
    }
    if (book_row[0]["quantity"].as<int>() <= 0) {
        throw std::domain_error("No copies of this book are currently available");
    }

    const auto member_row = transaction.exec_params(
        "SELECT id FROM members WHERE id = $1",
        member_id
    );
    if (member_row.empty()) {
        throw std::out_of_range("Member was not found");
    }

    transaction.exec_params("UPDATE books SET quantity = quantity - 1 WHERE id = $1", book_id);
    const auto inserted = transaction.exec_params(
        "INSERT INTO borrowings (book_id, member_id) VALUES ($1, $2) RETURNING id",
        book_id,
        member_id
    );
    const int borrowing_id = inserted[0]["id"].as<int>();

    const auto result = transaction.exec_params(
        std::string(borrowing_select) + "WHERE br.id = $1",
        borrowing_id
    );
    transaction.commit();
    return result;
}

pqxx::result LibraryRepository::return_book(int borrowing_id) const {
    pqxx::connection connection(connection_string_);
    pqxx::work transaction(connection);

    const auto borrowing = transaction.exec_params(
        "SELECT book_id, status FROM borrowings WHERE id = $1 FOR UPDATE",
        borrowing_id
    );
    if (borrowing.empty()) {
        throw std::out_of_range("Borrowing was not found");
    }
    if (borrowing[0]["status"].as<std::string>() != "borrowed") {
        throw std::domain_error("This borrowing has already been returned");
    }

    const int book_id = borrowing[0]["book_id"].as<int>();
    transaction.exec_params(
        "UPDATE borrowings SET status = 'returned', return_date = CURRENT_DATE WHERE id = $1",
        borrowing_id
    );
    transaction.exec_params("UPDATE books SET quantity = quantity + 1 WHERE id = $1", book_id);

    const auto result = transaction.exec_params(
        std::string(borrowing_select) + "WHERE br.id = $1",
        borrowing_id
    );
    transaction.commit();
    return result;
}

pqxx::result LibraryRepository::dashboard_stats() const {
    return execute(
        "SELECT "
        "(SELECT COUNT(*) FROM books) AS catalog_titles, "
        "(SELECT COALESCE(SUM(quantity), 0) FROM books) AS available_copies, "
        "(SELECT COUNT(*) FROM borrowings WHERE status = 'borrowed') AS borrowed_books, "
        "(SELECT COALESCE(SUM(quantity), 0) FROM books) + "
        "(SELECT COUNT(*) FROM borrowings WHERE status = 'borrowed') AS total_copies, "
        "(SELECT COUNT(*) FROM members) AS total_members"
    );
}

} // namespace library
