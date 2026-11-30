let latestRequestId = 0;

document.addEventListener("DOMContentLoaded", () => fetchBooks());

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

    // Check HTTP response status
    if (!res.ok) {
      throw new Error(`HTTP error: ${res.status}`);
    }

    const books = await res.json();
    if (requestId !== latestRequestId) return;

    // Validate API response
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
                <span class="badge">${escapeHtml(b.category)}</span>
                <h3>${escapeHtml(b.title)}</h3>
                <p><strong>Author:</strong> ${escapeHtml(b.author)}</p>
                <p><strong>ISBN:</strong> ${escapeHtml(b.isbn)}</p>
                <span class="status ${b.is_available ? "available" : "borrowed"}">
                    ${b.is_available ? "Available" : "Borrowed"}
                </span>
                <div class="actions">
                    <button class="edit-btn">Edit</button>
                    <button class="delete-btn">Delete</button>
                </div>
            `;

      card
        .querySelector(".edit-btn")
        .addEventListener("click", () => editBook(b));
      card
        .querySelector(".delete-btn")
        .addEventListener("click", () => deleteBook(b));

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

async function deleteBook(book) {
  if (!confirm(`Delete "${book.title}"?`)) return;
  await sendChange(`/api/books/${book.id}`, { method: "DELETE" });
}

async function editBook(book) {
  const updated = {};
  for (const field of ["title", "author", "category", "isbn"]) {
    const value = prompt(`Edit ${field}:`, book[field]);
    if (value === null) return;
    if (!value.trim()) return alert(`${field} cannot be empty.`);
    updated[field] = value.trim();
  }
  await sendChange(`/api/books/${book.id}`, {
    method: "PUT",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(updated),
  });
}

async function sendChange(url, options) {
  try {
    const res = await fetch(url, options);
    if (!res.ok) throw new Error();
    handleSearch();
  } catch {
    alert("Could not save the change.");
  }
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
