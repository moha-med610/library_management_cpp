INSERT INTO authors (name, country) VALUES
    ('Jane Austen', 'United Kingdom'),
    ('Gabriel Garcia Marquez', 'Colombia'),
    ('Chinua Achebe', 'Nigeria');

INSERT INTO categories (name) VALUES
    ('Classic Fiction'),
    ('Literary Fiction'),
    ('African Literature');

INSERT INTO books (title, author_id, category_id, quantity)
SELECT 'Pride and Prejudice', authors.id, categories.id, 3
FROM authors, categories
WHERE authors.name = 'Jane Austen'
  AND categories.name = 'Classic Fiction';

INSERT INTO books (title, author_id, category_id, quantity)
SELECT 'One Hundred Years of Solitude', authors.id, categories.id, 2
FROM authors, categories
WHERE authors.name = 'Gabriel Garcia Marquez'
  AND categories.name = 'Literary Fiction';

INSERT INTO books (title, author_id, category_id, quantity)
SELECT 'Things Fall Apart', authors.id, categories.id, 2
FROM authors, categories
WHERE authors.name = 'Chinua Achebe'
  AND categories.name = 'African Literature';

INSERT INTO members (name, email, phone) VALUES
    ('Alex Morgan', 'alex.morgan@example.com', '555-0101'),
    ('Sam Taylor', 'sam.taylor@example.com', '555-0102');

INSERT INTO borrowings (book_id, member_id, borrow_date)
SELECT books.id, members.id, CURRENT_DATE - 7
FROM books, members
WHERE books.title = 'Pride and Prejudice'
  AND members.email = 'alex.morgan@example.com';

INSERT INTO borrowings (book_id, member_id, borrow_date)
SELECT books.id, members.id, CURRENT_DATE - 14
FROM books, members
WHERE books.title = 'Things Fall Apart'
  AND members.email = 'sam.taylor@example.com';

INSERT INTO borrowings (book_id, member_id, borrow_date, return_date, status)
SELECT books.id, members.id, CURRENT_DATE - 30, CURRENT_DATE - 23, 'returned'
FROM books, members
WHERE books.title = 'Pride and Prejudice'
  AND members.email = 'sam.taylor@example.com';
