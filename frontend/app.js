const elements = {
  notice: document.querySelector("#notice"),
  booksTable: document.querySelector("#books-table"),
  booksEmpty: document.querySelector("#books-empty"),
  loansTable: document.querySelector("#loans-table"),
  loansEmpty: document.querySelector("#loans-empty"),
  bookSearch: document.querySelector("#book-search"),
  bookSelect: document.querySelector("#borrow-book"),
  memberSelect: document.querySelector("#borrow-member"),
  borrowForm: document.querySelector("#borrow-form"),
};

let books = [];
let members = [];
let borrowings = [];

async function api(path, options = {}) {
  const response = await fetch(path, {
    ...options,
    headers: {
      ...(options.body ? { "Content-Type": "application/json" } : {}),
      ...options.headers,
    },
  });
  const payload = await response.json();
  if (!response.ok) {
    throw new Error(payload.error?.message || `Request failed (${response.status})`);
  }
  return payload.data;
}

function showNotice(message, success = false) {
  elements.notice.textContent = message;
  elements.notice.classList.toggle("success", success);
  elements.notice.hidden = false;
}

function showLocalFileNotice() {
  const link = document.createElement("a");
  link.href = "http://localhost:8080";
  link.textContent = "Open the library app";
  elements.notice.replaceChildren(
    document.createTextNode("This page was opened as a local file. Use "),
    link,
    document.createTextNode(" so it can connect to the backend."),
  );
  elements.notice.classList.remove("success");
  elements.notice.hidden = false;
}

function clearNotice() {
  elements.notice.hidden = true;
  elements.notice.textContent = "";
  elements.notice.classList.remove("success");
}

function setText(selector, value) {
  document.querySelector(selector).textContent = value;
}

function addCell(row, content, className = "") {
  const cell = document.createElement("td");
  if (className) cell.className = className;
  if (content instanceof Node) cell.append(content);
  else cell.textContent = content;
  row.append(cell);
  return cell;
}

function bookCell(book) {
  const wrapper = document.createElement("div");
  wrapper.className = "book-cell";
  const cover = document.createElement("span");
  const initial = book.title.trim().charAt(0).toUpperCase() || "?";
  cover.className = `book-cover cover-${book.id % 4}`;
  cover.textContent = initial;
  const details = document.createElement("span");
  const title = document.createElement("span");
  title.className = "book-title";
  title.textContent = book.title;
  const author = document.createElement("span");
  author.className = "book-author";
  author.textContent = book.author_name;
  details.append(title, document.createElement("br"), author);
  wrapper.append(cover, details);
  return wrapper;
}

function renderBooks() {
  const query = elements.bookSearch.value.trim().toLocaleLowerCase();
  const filtered = books.filter((book) =>
    [book.title, book.author_name, book.category_name]
      .some((value) => value.toLocaleLowerCase().includes(query)),
  );
  elements.booksTable.replaceChildren();
  elements.booksEmpty.hidden = filtered.length !== 0;
  setText("#book-count", `${filtered.length} ${filtered.length === 1 ? "book" : "books"}`);

  for (const book of filtered) {
    const row = document.createElement("tr");
    addCell(row, bookCell(book));
    addCell(row, book.category_name);
    const stock = document.createElement("span");
    stock.className = `stock${book.quantity === 0 ? " out" : ""}`;
    const dot = document.createElement("span");
    dot.className = "stock-dot";
    stock.append(dot, document.createTextNode(`${book.quantity} ${book.quantity === 1 ? "copy" : "copies"}`));
    addCell(row, stock);
    elements.booksTable.append(row);
  }
}

function fillSelect(select, placeholder, entries, labelFor) {
  select.replaceChildren(new Option(placeholder, ""));
  for (const entry of entries) {
    select.add(new Option(labelFor(entry), entry.id));
  }
  select.disabled = entries.length === 0;
}

function renderLoans() {
  elements.loansTable.replaceChildren();
  elements.loansEmpty.hidden = borrowings.length !== 0;
  setText("#loan-count", `${borrowings.length} ${borrowings.length === 1 ? "record" : "records"}`);

  for (const borrowing of borrowings) {
    const row = document.createElement("tr");
    addCell(row, borrowing.book_title);
    addCell(row, borrowing.member_name);
    addCell(row, borrowing.borrow_date);
    const badge = document.createElement("span");
    badge.className = `status-badge${borrowing.status === "returned" ? " returned" : ""}`;
    badge.textContent = borrowing.status;
    addCell(row, badge);
    const actionCell = addCell(row, "");
    if (borrowing.status === "borrowed") {
      const button = document.createElement("button");
      button.className = "return-button";
      button.type = "button";
      button.textContent = "Mark returned";
      button.addEventListener("click", () => returnBook(borrowing.id, button));
      actionCell.append(button);
    }
    elements.loansTable.append(row);
  }
}

function renderStats(stats) {
  setText("#stat-titles", stats.catalog_titles);
  setText("#stat-available", stats.available_copies);
  setText("#stat-borrowed", stats.borrowed_books);
  setText("#stat-members", stats.total_members);
}

async function refreshDashboard() {
  clearNotice();
  if (window.location.protocol === "file:") {
    showLocalFileNotice();
    return;
  }

  try {
    const [stats, nextBooks, nextMembers, nextBorrowings] = await Promise.all([
      api("/api/dashboard/stats"),
      api("/api/books"),
      api("/api/members"),
      api("/api/borrowings"),
    ]);
    books = nextBooks;
    members = nextMembers;
    borrowings = nextBorrowings;
    renderStats(stats);
    renderBooks();
    renderLoans();
    fillSelect(
      elements.bookSelect,
      "Select an available book",
      books.filter((book) => book.quantity > 0),
      (book) => `${book.title} — ${book.quantity} available`,
    );
    fillSelect(elements.memberSelect, "Select a member", members, (member) => member.name);
  } catch (error) {
    showNotice(`Could not load the library: ${error.message}`);
  }
}

async function submitBorrowing(event) {
  event.preventDefault();
  clearNotice();
  const submitButton = elements.borrowForm.querySelector("button[type=submit]");
  submitButton.disabled = true;
  try {
    await api("/api/borrowings", {
      method: "POST",
      body: JSON.stringify({
        book_id: Number(elements.bookSelect.value),
        member_id: Number(elements.memberSelect.value),
      }),
    });
    elements.borrowForm.reset();
    await refreshDashboard();
    showNotice("Borrowing recorded successfully.", true);
  } catch (error) {
    showNotice(`Could not record borrowing: ${error.message}`);
  } finally {
    submitButton.disabled = false;
  }
}

async function returnBook(id, button) {
  clearNotice();
  button.disabled = true;
  try {
    await api(`/api/borrowings/${id}/return`, { method: "PUT" });
    await refreshDashboard();
    showNotice("Book marked as returned.", true);
  } catch (error) {
    showNotice(`Could not return this book: ${error.message}`);
    button.disabled = false;
  }
}

document.querySelector("#today-label").textContent = new Intl.DateTimeFormat(undefined, {
  weekday: "short",
  month: "short",
  day: "numeric",
  year: "numeric",
}).format(new Date());
elements.bookSearch.addEventListener("input", renderBooks);
elements.borrowForm.addEventListener("submit", submitBorrowing);
document.querySelector("#refresh-button").addEventListener("click", refreshDashboard);
document.addEventListener("keydown", (event) => {
  if ((event.metaKey || event.ctrlKey) && event.key.toLowerCase() === "k") {
    event.preventDefault();
    elements.bookSearch.focus();
  }
});

refreshDashboard();
