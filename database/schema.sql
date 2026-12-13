CREATE TABLE authors (
    id SERIAL PRIMARY KEY,
    name VARCHAR(150) NOT NULL CHECK (length(trim(name)) > 0),
    country VARCHAR(100) NOT NULL CHECK (length(trim(country)) > 0)
);

CREATE TABLE categories (
    id SERIAL PRIMARY KEY,
    name VARCHAR(100) NOT NULL UNIQUE CHECK (length(trim(name)) > 0)
);

CREATE TABLE books (
    id SERIAL PRIMARY KEY,
    title VARCHAR(255) NOT NULL CHECK (length(trim(title)) > 0),
    author_id INTEGER NOT NULL,
    category_id INTEGER NOT NULL,
    quantity INTEGER NOT NULL DEFAULT 0 CHECK (quantity >= 0),
    CONSTRAINT books_author_fk
        FOREIGN KEY (author_id) REFERENCES authors(id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT books_category_fk
        FOREIGN KEY (category_id) REFERENCES categories(id)
        ON UPDATE CASCADE ON DELETE RESTRICT
);

CREATE TABLE members (
    id SERIAL PRIMARY KEY,
    name VARCHAR(150) NOT NULL CHECK (length(trim(name)) > 0),
    email VARCHAR(254) NOT NULL UNIQUE CHECK (length(trim(email)) > 0),
    phone VARCHAR(30) NOT NULL CHECK (length(trim(phone)) > 0)
);

CREATE TABLE borrowings (
    id SERIAL PRIMARY KEY,
    book_id INTEGER NOT NULL,
    member_id INTEGER NOT NULL,
    borrow_date DATE NOT NULL DEFAULT CURRENT_DATE,
    return_date DATE,
    status VARCHAR(20) NOT NULL DEFAULT 'borrowed'
        CHECK (status IN ('borrowed', 'returned')),
    CONSTRAINT borrowings_book_fk
        FOREIGN KEY (book_id) REFERENCES books(id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT borrowings_member_fk
        FOREIGN KEY (member_id) REFERENCES members(id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT borrowings_return_state_check CHECK (
        (status = 'borrowed' AND return_date IS NULL)
        OR (status = 'returned' AND return_date IS NOT NULL AND return_date >= borrow_date)
    )
);

CREATE INDEX books_author_id_idx ON books(author_id);
CREATE INDEX books_category_id_idx ON books(category_id);
CREATE INDEX borrowings_book_id_idx ON borrowings(book_id);
CREATE INDEX borrowings_member_id_idx ON borrowings(member_id);
CREATE INDEX borrowings_status_idx ON borrowings(status);
CREATE INDEX borrowings_borrow_date_idx ON borrowings(borrow_date);
