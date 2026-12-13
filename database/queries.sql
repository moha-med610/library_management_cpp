-- In application code, bind each $n value through libpqxx; never concatenate user input.
-- These parameterized examples are templates and are not run by executing this file.

-- INSERT
-- INSERT INTO authors (name, country) VALUES ($1, $2) RETURNING id;

-- SELECT one record
-- SELECT id, name, country FROM authors WHERE id = $1;

-- SELECT with INNER JOIN
SELECT books.id, books.title, authors.name AS author, categories.name AS category,
       books.quantity AS available_copies
FROM books
INNER JOIN authors ON authors.id = books.author_id
INNER JOIN categories ON categories.id = books.category_id
ORDER BY books.title;

-- LEFT JOIN: include members who have not borrowed anything
SELECT members.id, members.name, borrowings.id AS borrowing_id,
       books.title, borrowings.borrow_date, borrowings.return_date, borrowings.status
FROM members
LEFT JOIN borrowings ON borrowings.member_id = members.id
LEFT JOIN books ON books.id = borrowings.book_id
ORDER BY members.name, borrowings.borrow_date DESC;

-- Filtering and searching (use a parameter, not string concatenation in application code)
-- SELECT id, title, quantity FROM books WHERE title ILIKE '%' || $1 || '%';
-- SELECT id, title, quantity FROM books WHERE quantity > 0 ORDER BY title;

-- UPDATE
-- UPDATE books SET title = $1 WHERE id = $2 RETURNING id, title;

-- DELETE (foreign keys prevent deleting referenced records)
-- DELETE FROM categories WHERE id = $1 RETURNING id;

-- Aggregate functions and GROUP BY: borrowings by book, most-borrowed first
SELECT books.id, books.title, COUNT(borrowings.id) AS times_borrowed,
       SUM(CASE WHEN borrowings.status = 'borrowed' THEN 1 ELSE 0 END) AS active_borrowings,
       AVG(CASE WHEN borrowings.return_date IS NOT NULL
                THEN borrowings.return_date - borrowings.borrow_date END) AS average_days_borrowed
FROM books
LEFT JOIN borrowings ON borrowings.book_id = books.id
GROUP BY books.id, books.title
ORDER BY times_borrowed DESC, books.title;

-- Dashboard-style aggregate report
SELECT
    (SELECT COUNT(*) FROM books) AS catalog_titles,
    (SELECT COALESCE(SUM(quantity), 0) FROM books) AS available_copies,
    (SELECT COUNT(*) FROM borrowings WHERE status = 'borrowed') AS active_borrowings,
    (SELECT COALESCE(SUM(quantity), 0) FROM books)
        + (SELECT COUNT(*) FROM borrowings WHERE status = 'borrowed') AS total_copies,
    (SELECT COUNT(*) FROM members) AS registered_members;

-- Borrowing history for one member
-- SELECT books.title, borrowings.borrow_date, borrowings.return_date, borrowings.status
-- FROM borrowings
-- JOIN books ON books.id = borrowings.book_id
-- WHERE borrowings.member_id = $1
-- ORDER BY borrowings.borrow_date DESC;
