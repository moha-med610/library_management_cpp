# Library Management System

A university project built with C++17, Crow, libpqxx, PostgreSQL, HTML, CSS, and vanilla JavaScript. Docker Compose runs the backend and database locally.

## Run the application

Install and start Docker Desktop on macOS. Verify Docker and Compose are available:

```bash
docker --version
docker compose version
```

From the project root, use the Compose development defaults, or copy `.env.example` to `.env` and change the local credentials before initializing a new database volume. The example values are for local development only. Build and start both services:

```bash
# Optional: cp .env.example .env
docker compose up --build -d
```

Docker builds the C++17 Crow API with libpqxx and starts PostgreSQL. On the first start with a new database volume, PostgreSQL creates `library_management` and loads `database/schema.sql` and `database/seed.sql`. Those initialization scripts do not run again on a database volume that already contains data.

Check that both services are up and the API is ready:

```bash
docker compose ps
curl http://localhost:8080/health
curl http://localhost:8080/api/books
```

Open the frontend at [http://localhost:8080](http://localhost:8080); do not open `frontend/index.html` directly, because browsers block API requests from `file://` pages. It is served by the C++ backend and uses the same REST API; no separate web server or frontend credentials are needed. The dashboard shows catalog and borrowing statistics, supports searching books, recording a borrowing, and marking a borrowing as returned.

Expected health response:

```json
{"phase":"rest_api","status":"ok"}
```

The backend connects to PostgreSQL at startup. Compose passes the database connection string to the backend using `DATABASE_URL`; credentials are not used in the frontend.

Useful service commands:

```bash
docker compose logs -f backend   # Follow backend logs
docker compose logs -f postgres  # Follow database logs
docker compose down              # Stop containers; keep database data
```

The database uses a named Docker volume, so stopping the containers does not remove its data. Compose environment variables initialize a new database; changing them later does not change credentials already stored in an existing database volume.

## Phase 2: Database

On the first start with a new PostgreSQL data volume, Compose creates the `library_management` database and runs `database/schema.sql` followed by `database/seed.sql`. Initialization scripts only run when PostgreSQL initializes an empty data directory. Do not rerun these scripts on a database that already contains the tables or sample data.

If you have an existing **empty** database volume and need to load the schema and sample records manually, run these commands once:

```bash
docker compose exec -T postgres psql -U library_user -d library_management -v ON_ERROR_STOP=1 -f - < database/schema.sql
docker compose exec -T postgres psql -U library_user -d library_management -v ON_ERROR_STOP=1 -f - < database/seed.sql
```

Run the report queries:

```bash
docker compose exec -T postgres psql -U library_user -d library_management -f - < database/queries.sql
```

`database/queries.sql` contains CRUD templates and working examples of joins, searching, aggregates, and borrowing history. The `$1`, `$2` placeholders are for prepared statements in application code; bind them with libpqxx rather than building SQL by concatenating user input.

### Quantity and constraints

`books.quantity` means **copies currently available to borrow**, not total owned. A successful loan will decrement it; a return will increment it. Total copies can be reported as available copies plus active borrowings. The sample data follows this definition.

The schema uses primary keys, foreign keys, non-empty required fields, unique category names and member emails, a non-negative quantity check, and borrowing status/date checks. Foreign keys use `ON UPDATE CASCADE` and `ON DELETE RESTRICT` so referenced records and borrowing history are not silently removed. Indexes support lookups by book relationships and borrowing/member history.

Local development credentials are defined through Compose environment variables; `.env` is ignored by Git. `.env.example` contains development defaults only. Change them for local use before initializing a new database volume. Do not reuse these defaults for a deployed system.

## REST API reference

Base URL: `http://localhost:8080`.

Successful responses have a `data` property, and errors have an `error.message` property. Create requests return HTTP `201`; invalid input returns `400`, missing records return `404`, and conflicts such as duplicate email, deleting a referenced record, or unavailable stock return `409`. Unexpected server or database errors return `500`.

### Authors

| Method | Path | Description |
|---|---|---|
| GET | `/api/authors` | List authors |
| GET | `/api/authors/{id}` | Get one author |
| POST | `/api/authors` | Create an author |
| PUT | `/api/authors/{id}` | Update an author |
| DELETE | `/api/authors/{id}` | Delete an author |

POST and PUT body: `{"name":"Author Name","country":"Country"}`.

### Categories

| Method | Path | Description |
|---|---|---|
| GET | `/api/categories` | List categories |
| POST | `/api/categories` | Create a category |
| PUT | `/api/categories/{id}` | Update a category |
| DELETE | `/api/categories/{id}` | Delete a category |

POST and PUT body: `{"name":"Category Name"}`. Category names must be unique.

### Books

| Method | Path | Description |
|---|---|---|
| GET | `/api/books` | List books with author and category names |
| GET | `/api/books/{id}` | Get one book |
| POST | `/api/books` | Create a book |
| PUT | `/api/books/{id}` | Update a book |
| DELETE | `/api/books/{id}` | Delete a book |
| GET | `/api/books/search?title={text}` | Search titles (case-insensitive substring) |

POST and PUT body: `{"title":"Book Title","author_id":1,"category_id":1,"quantity":3}`. `quantity` is the number of copies currently available and cannot be negative.

### Members

| Method | Path | Description |
|---|---|---|
| GET | `/api/members` | List members |
| GET | `/api/members/{id}` | Get one member |
| POST | `/api/members` | Create a member |
| PUT | `/api/members/{id}` | Update a member |
| DELETE | `/api/members/{id}` | Delete a member |

POST and PUT body: `{"name":"Member Name","email":"member@example.com","phone":"555-0101"}`. Email addresses must be unique.

### Borrowings and dashboard

| Method | Path | Description |
|---|---|---|
| GET | `/api/borrowings` | List borrowing transactions |
| POST | `/api/borrowings` | Borrow an available book |
| PUT | `/api/borrowings/{id}/return` | Return a borrowed book |
| GET | `/api/members/{id}/borrowings` | Get a member's borrowing history |
| GET | `/api/dashboard/stats` | Get catalog, stock, loan, and member totals |

Borrow request body: `{"book_id":1,"member_id":1}`. Return requests do not need a body. The API updates available quantity and borrowing status in a database transaction; returning an already-returned loan is rejected.

### Examples

List and search books, then create an author:

```bash
curl http://localhost:8080/api/books
curl 'http://localhost:8080/api/books/search?title=pride'
curl -X POST http://localhost:8080/api/authors \
  -H 'Content-Type: application/json' \
  -d '{"name":"New Author","country":"Canada"}'
```

Borrow a book using the sample IDs, then return the borrowing using the `id` from the create response:

```bash
curl -X POST http://localhost:8080/api/borrowings \
  -H 'Content-Type: application/json' \
  -d '{"book_id":1,"member_id":1}'
# Replace 4 with the "id" returned by the POST request.
curl -X PUT http://localhost:8080/api/borrowings/4/return
```

Example success response:

```json
{
  "data": {
    "id": 4,
    "book_id": 1,
    "member_id": 1,
    "book_title": "Pride and Prejudice",
    "member_name": "Alex Morgan",
    "borrow_date": "YYYY-MM-DD",
    "return_date": null,
    "status": "borrowed"
  }
}
```

Example error response:

```json
{"error":{"message":"No copies of this book are currently available"}}
```

The repository opens a separate PostgreSQL connection per operation. Borrow and return lock the relevant database rows inside transactions, preventing simultaneous requests from loaning the same final copy or returning a loan twice.

## Database access

Open a PostgreSQL shell:

```bash
docker compose exec postgres psql -U library_user -d library_management
```

Run the SQL examples and reports:

```bash
docker compose exec -T postgres psql -U library_user -d library_management -f - < database/queries.sql
```

`database/queries.sql` includes CRUD query templates, joins, searching, aggregates, and borrowing history. Its `$1`, `$2` placeholders are for prepared statements in application code; bind values with libpqxx instead of concatenating user input.
