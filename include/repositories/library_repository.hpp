#pragma once

#include <pqxx/pqxx>

#include <string>
#include <utility>

namespace library {

class LibraryRepository {
public:
    explicit LibraryRepository(std::string connection_string);

    pqxx::result authors() const;
    pqxx::result author(int id) const;
    pqxx::result create_author(const std::string& name, const std::string& country) const;
    pqxx::result update_author(int id, const std::string& name, const std::string& country) const;
    pqxx::result delete_author(int id) const;

    pqxx::result categories() const;
    pqxx::result create_category(const std::string& name) const;
    pqxx::result update_category(int id, const std::string& name) const;
    pqxx::result delete_category(int id) const;

    pqxx::result books() const;
    pqxx::result book(int id) const;
    pqxx::result search_books(const std::string& title) const;
    pqxx::result create_book(
        const std::string& title,
        int author_id,
        int category_id,
        int quantity
    ) const;
    pqxx::result update_book(
        int id,
        const std::string& title,
        int author_id,
        int category_id,
        int quantity
    ) const;
    pqxx::result delete_book(int id) const;

    pqxx::result members() const;
    pqxx::result member(int id) const;
    pqxx::result create_member(
        const std::string& name,
        const std::string& email,
        const std::string& phone
    ) const;
    pqxx::result update_member(
        int id,
        const std::string& name,
        const std::string& email,
        const std::string& phone
    ) const;
    pqxx::result delete_member(int id) const;

    pqxx::result borrowings() const;
    pqxx::result member_borrowings(int member_id) const;
    pqxx::result borrow_book(int book_id, int member_id) const;
    pqxx::result return_book(int borrowing_id) const;
    pqxx::result dashboard_stats() const;

private:
    pqxx::result execute(const std::string& sql) const;

    template <typename... Args>
    pqxx::result execute_params(const std::string& sql, Args&&... args) const {
        pqxx::connection connection(connection_string_);
        pqxx::work transaction(connection);
        auto result = transaction.exec_params(sql, std::forward<Args>(args)...);
        transaction.commit();
        return result;
    }

    std::string connection_string_;
};

} // namespace library
