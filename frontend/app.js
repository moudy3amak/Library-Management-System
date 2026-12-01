document.addEventListener("DOMContentLoaded", () => {
  initAddBookForm();
  if (document.getElementById("bookGrid")) {
    fetchBooks();
  }
});

// ---- Add Book page ----
function initAddBookForm() {
  const form = document.getElementById("addBookForm");
  const message = document.getElementById("formMessage");
  const button = document.getElementById("addBookButton");

  if (!form || !message || !button) return;

  form.addEventListener("submit", async (event) => {
    event.preventDefault();

    const book = {
      title: document.getElementById("title").value.trim(),
      author: document.getElementById("author").value.trim(),
      category: document.getElementById("category").value.trim(),
      isbn: document.getElementById("isbn").value.trim(),
    };

    if (Object.values(book).some((value) => !value)) {
      showMessage("Please fill in all fields.", "error");
      return;
    }

    button.disabled = true;
    button.textContent = "Adding...";
    showMessage("Sending book details...", "info");

    try {
      const response = await fetch("/api/books", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(book),
      });

      const result = await response.json().catch(() => ({}));

      if (!response.ok) {
        throw new Error(
          result.message ||
            result.error ||
            (response.status === 404
              ? "The Add Book API is not available on the server yet."
              : "The book could not be added. Please try again."),
        );
      }

      form.reset();
      showMessage(result.message || "Book added successfully.", "success");
    } catch (error) {
      showMessage(error.message || "Could not connect to the server.", "error");
    } finally {
      button.disabled = false;
      button.textContent = "Add Book";
    }
  });

  function showMessage(text, type) {
    message.textContent = text;
    message.className = "form-message " + type;
  }
}

// ---- View & Search Books page ----
let latestRequestId = 0;

async function fetchBooks(query = "", category = "") {
  const requestId = ++latestRequestId;
  const grid = document.getElementById("bookGrid");
  const loading = document.getElementById("loading");
  const noResults = document.getElementById("noResults");

  if (!grid || !loading || !noResults) {
    console.error("Search Book HTML elements were not found.");
    return;
  }

  grid.innerHTML = "";
  loading.style.display = "block";
  noResults.style.display = "none";

  try {
    const url = `/api/books?search=${encodeURIComponent(query)}&category=${encodeURIComponent(category)}`;
    const res = await fetch(url);

    if (!res.ok) {
      throw new Error(`HTTP error: ${res.status}`);
    }

    const books = await res.json();
    if (requestId !== latestRequestId) return;

    if (!Array.isArray(books)) {
      throw new Error("Invalid API response: expected an array of books.");
    }

    loading.style.display = "none";

    if (books.length === 0) {
      noResults.style.display = "block";
      return;
    }

    books.forEach((b) => {
      const card = document.createElement("div");
      card.className = "book-card";

      card.innerHTML = `
                <div>
                    <span class="badge">${escapeHtml(b.category)}</span>
                    <h3>${escapeHtml(b.title)}</h3>
                    <p><strong>Author:</strong> ${escapeHtml(b.author)}</p>
                    <p><strong>ISBN:</strong> ${escapeHtml(b.isbn)}</p>
                </div>
                <div>
                    <span class="status ${b.is_available ? "available" : "borrowed"}">
                        ${b.is_available ? "Available" : "Borrowed"}
                    </span>
                    <div class="card-actions">
                        <button type="button" class="action-btn toggle-btn" data-id="${Number(b.id)}">
                            ${b.is_available ? "Borrow" : "Return"}
                        </button>
                        <button type="button" class="action-btn edit-btn">
                            Edit
                        </button>
                        <button type="button" class="action-btn delete-btn" data-id="${Number(b.id)}">
                            Delete
                        </button>
                    </div>
                </div>
            `;

      card
        .querySelector(".toggle-btn")
        .addEventListener("click", () => toggleBookStatus(b.id));
      card
        .querySelector(".edit-btn")
        .addEventListener("click", () => editBook(b));
      card
        .querySelector(".delete-btn")
        .addEventListener("click", () => deleteBook(b.id));

      grid.appendChild(card);
    });
  } catch (error) {
    if (requestId !== latestRequestId) return;
    console.error("Search Book error:", error);

    loading.style.display = "none";
    noResults.style.display = "none";
    grid.innerHTML =
      '<p class="error">Unable to load books. Please try again later.</p>';
  }
}

async function toggleBookStatus(bookId) {
  try {
    const res = await fetch(`/api/books/${encodeURIComponent(bookId)}/toggle`, {
      method: "POST",
    });
    if (!res.ok) {
      throw new Error(`HTTP error: ${res.status}`);
    }
    handleSearch();
  } catch (error) {
    console.error("Toggle status error:", error);
    alert("Could not update book status. Please try again.");
  }
}

async function editBook(book) {
  const updated = {};
  for (const field of ["title", "author", "category", "isbn"]) {
    const value = prompt(`Edit ${field}:`, book[field]);
    if (value === null) return;
    if (!value.trim()) {
      alert(`${field} cannot be empty.`);
      return;
    }
    updated[field] = value.trim();
  }

  try {
    const res = await fetch(`/api/books/${encodeURIComponent(book.id)}`, {
      method: "PUT",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(updated),
    });
    if (!res.ok) {
      throw new Error(`HTTP error: ${res.status}`);
    }
    handleSearch();
  } catch (error) {
    console.error("Edit book error:", error);
    alert("Could not edit book. Please try again.");
  }
}

async function deleteBook(bookId) {
  if (!confirm("Delete this book?")) return;

  try {
    const res = await fetch(`/api/books/${encodeURIComponent(bookId)}`, {
      method: "DELETE",
    });
    if (!res.ok) {
      throw new Error(`HTTP error: ${res.status}`);
    }
    handleSearch();
  } catch (error) {
    console.error("Delete book error:", error);
    alert("Could not delete book. Please try again.");
  }
}

function handleSearch() {
  const searchInput = document.getElementById("searchInput");
  const categoryFilter = document.getElementById("categoryFilter");

  if (!searchInput || !categoryFilter) {
    console.error("Search input or category filter was not found.");
    return;
  }

  const query = searchInput.value.trim();
  const category = categoryFilter.value;

  fetchBooks(query, category);
}

function escapeHtml(text) {
  if (text === null || text === undefined) {
    return "";
  }

  return String(text).replace(
    /[&<>"']/g,
    (character) =>
      ({
        "&": "&amp;",
        "<": "&lt;",
        ">": "&gt;",
        '"': "&quot;",
        "'": "&#039;",
      })[character],
  );
}
