document.addEventListener("DOMContentLoaded", () => {
  initAddBookForm();
  initRegisterForm();
  initProfilePage();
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
      const response = await authFetch("/api/books", {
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

// ---- Register page ----
function initRegisterForm() {
  const form = document.getElementById("registerForm");
  const message = document.getElementById("registerMessage");
  const button = document.getElementById("registerButton");

  if (!form || !message || !button) return;

  form.addEventListener("submit", async (event) => {
    event.preventDefault();

    const full_name = document.getElementById("fullName").value.trim();
    const email = document.getElementById("email").value.trim();
    const password = document.getElementById("password").value;
    const confirmPassword = document.getElementById("confirmPassword").value;
    const phone = document.getElementById("phone").value.trim();
    const bio = document.getElementById("bio").value.trim();

    if (!full_name || !email || !password || !confirmPassword) {
      showRegisterMessage("Please fill in all required fields.", "error");
      return;
    }

    if (password.length < 6) {
      showRegisterMessage("Password must be at least 6 characters long.", "error");
      return;
    }

    if (password !== confirmPassword) {
      showRegisterMessage("Passwords do not match.", "error");
      return;
    }

    button.disabled = true;
    button.textContent = "Registering...";
    showRegisterMessage("Creating your account...", "info");

    try {
      const response = await fetch("/api/auth/register", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ full_name, email, password, phone, bio }),
      });

      const result = await response.json().catch(() => ({}));

      if (!response.ok) {
        throw new Error(
          result.error || result.message || "Registration failed. Please try again.",
        );
      }

      form.reset();
      showRegisterMessage(
        `${result.message || "Account registered successfully."} (User ID: ${result.user ? result.user.id : "-"}) — You can now log in.`,
        "success",
      );
    } catch (error) {
      showRegisterMessage(error.message || "Could not connect to the server.", "error");
    } finally {
      button.disabled = false;
      button.textContent = "Register";
    }
  });

  function showRegisterMessage(text, type) {
    message.textContent = text;
    message.className = "form-message " + type;
  }
}

// ---- Edit Profile page ----
function initProfilePage() {
  const form = document.getElementById("profileForm");
  const userIdInput = document.getElementById("profileUserId");
  const loadButton = document.getElementById("loadProfileButton");
  const saveButton = document.getElementById("saveProfileButton");
  const message = document.getElementById("profileMessage");
  const meta = document.getElementById("profileMeta");
  const metaId = document.getElementById("metaUserId");
  const metaRole = document.getElementById("metaUserRole");

  if (!form || !userIdInput || !loadButton || !saveButton || !message) return;

  let activeUserId = 1;
  try {
    const saved = JSON.parse(localStorage.getItem("lms_current_user") || "null");
    if (saved && Number.isInteger(saved.id) && saved.id > 0) {
      activeUserId = saved.id;
    }
  } catch {
    activeUserId = 1;
  }
  userIdInput.value = String(activeUserId);

  async function loadProfile(id) {
    showProfileMessage("Loading profile...", "info");
    try {
      const response = await authFetch(`/api/users/${encodeURIComponent(id)}/profile`);
      const result = await response.json().catch(() => ({}));
      if (!response.ok || !result.user) {
        if (meta) meta.style.display = "none";
        throw new Error(result.error || "Could not load user profile.");
      }

      const u = result.user;
      activeUserId = u.id;
      document.getElementById("profileFullName").value = u.full_name || "";
      document.getElementById("profileEmail").value = u.email || "";
      document.getElementById("profilePhone").value = u.phone || "";
      document.getElementById("profileBio").value = u.bio || "";
      document.getElementById("currentPassword").value = "";
      document.getElementById("newPassword").value = "";
      document.getElementById("confirmNewPassword").value = "";

      if (meta && metaId && metaRole) {
        metaId.textContent = String(u.id);
        metaRole.textContent = u.role || "Member";
        meta.style.display = "flex";
      }

      localStorage.setItem("lms_current_user", JSON.stringify(u));
      showProfileMessage("", "");
    } catch (error) {
      showProfileMessage(error.message || "Could not load profile.", "error");
    }
  }

  loadButton.addEventListener("click", () => {
    const parsedId = Number(userIdInput.value);
    if (!Number.isInteger(parsedId) || parsedId <= 0) {
      showProfileMessage("Please enter a valid positive account ID.", "error");
      return;
    }
    loadProfile(parsedId);
  });

  form.addEventListener("submit", async (event) => {
    event.preventDefault();

    const full_name = document.getElementById("profileFullName").value.trim();
    const email = document.getElementById("profileEmail").value.trim();
    const phone = document.getElementById("profilePhone").value.trim();
    const bio = document.getElementById("profileBio").value.trim();
    const current_password = document.getElementById("currentPassword").value;
    const new_password = document.getElementById("newPassword").value;
    const confirmNewPassword = document.getElementById("confirmNewPassword").value;

    if (!full_name || !email) {
      showProfileMessage("Full name and email are required.", "error");
      return;
    }

    if (new_password || confirmNewPassword || current_password) {
      if (!current_password) {
        showProfileMessage("Enter your current password to change it.", "error");
        return;
      }
      if (new_password.length < 6) {
        showProfileMessage("New password must be at least 6 characters long.", "error");
        return;
      }
      if (new_password !== confirmNewPassword) {
        showProfileMessage("New passwords do not match.", "error");
        return;
      }
    }

    saveButton.disabled = true;
    saveButton.textContent = "Saving...";
    showProfileMessage("Updating profile...", "info");

    try {
      const response = await authFetch(`/api/users/${encodeURIComponent(activeUserId)}/profile`, {
        method: "PUT",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({
          full_name,
          email,
          phone,
          bio,
          current_password,
          new_password,
        }),
      });

      const result = await response.json().catch(() => ({}));
      if (!response.ok) {
        throw new Error(result.error || result.message || "Could not update profile.");
      }

      if (result.user) {
        localStorage.setItem("lms_current_user", JSON.stringify(result.user));
      }

      document.getElementById("currentPassword").value = "";
      document.getElementById("newPassword").value = "";
      document.getElementById("confirmNewPassword").value = "";
      showProfileMessage(result.message || "Profile updated successfully.", "success");
    } catch (error) {
      showProfileMessage(error.message || "Could not connect to the server.", "error");
    } finally {
      saveButton.disabled = false;
      saveButton.textContent = "Save Changes";
    }
  });

  function showProfileMessage(text, type) {
    message.textContent = text;
    message.className = type ? "form-message " + type : "form-message";
  }

  loadProfile(activeUserId);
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
      const currentUserId = getCurrentUserId();
      const isReserved = Boolean(b.is_reserved);
      const reservedByMe = isReserved && currentUserId === Number(b.reserved_by);
      const statusClass = isReserved ? "reserved" : b.is_available ? "available" : "borrowed";
      const statusText = isReserved ? "Reserved" : b.is_available ? "Available" : "Borrowed";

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
                    <span class="status ${statusClass}">
                        ${statusText}
                    </span>
                    <div class="card-actions">
                        <button type="button" class="action-btn toggle-btn" data-id="${Number(b.id)}" ${isReserved && !reservedByMe ? "disabled" : ""}>
                            ${b.is_available ? "Borrow" : "Return"}
                        </button>
                        ${b.is_available && !isReserved ? '<button type="button" class="action-btn reserve-btn">Reserve</button>' : ""}
                        ${reservedByMe ? '<button type="button" class="action-btn cancel-reserve-btn">Cancel Reservation</button>' : ""}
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

      const reserveBtn = card.querySelector(".reserve-btn");
      if (reserveBtn) {
        reserveBtn.addEventListener("click", () => reserveBook(b.id));
      }
      const cancelBtn = card.querySelector(".cancel-reserve-btn");
      if (cancelBtn) {
        cancelBtn.addEventListener("click", () => cancelReservation(b.id));
      }

      if (!isStaff()) {
        card.querySelectorAll(".edit-btn, .delete-btn").forEach((btn) => btn.remove());
      }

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
    const userId = getCurrentUserId();
    const res = await authFetch(`/api/books/${encodeURIComponent(bookId)}/toggle`, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ user_id: userId ? String(userId) : "" }),
    });
    if (!res.ok) {
      const result = await res.json().catch(() => ({}));
      throw new Error(result.error || `HTTP error: ${res.status}`);
    }
    handleSearch();
  } catch (error) {
    console.error("Toggle status error:", error);
    alert(error.message || "Could not update book status. Please try again.");
  }
}


function getCurrentUserId() {
  try {
    const user = JSON.parse(localStorage.getItem("lms_current_user") || "null");
    return user && user.id ? Number(user.id) : null;
  } catch (error) {
    return null;
  }
}


async function reserveBook(bookId) {
  const userId = getCurrentUserId();
  if (!userId) {
    alert("Please log in or register first to reserve a book.");
    return;
  }
  try {
    const res = await authFetch(`/api/books/${encodeURIComponent(bookId)}/reserve`, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ user_id: String(userId) }),
    });
    const result = await res.json().catch(() => ({}));
    if (!res.ok) {
      throw new Error(result.error || `HTTP error: ${res.status}`);
    }
    handleSearch();
  } catch (error) {
    console.error("Reserve book error:", error);
    alert(error.message || "Could not reserve the book. Please try again.");
  }
}


async function cancelReservation(bookId) {
  const userId = getCurrentUserId();
  if (!userId) {
    alert("Please log in first to cancel a reservation.");
    return;
  }
  try {
    const res = await authFetch(`/api/books/${encodeURIComponent(bookId)}/cancel-reservation`, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ user_id: String(userId) }),
    });
    const result = await res.json().catch(() => ({}));
    if (!res.ok) {
      throw new Error(result.error || `HTTP error: ${res.status}`);
    }
    handleSearch();
  } catch (error) {
    console.error("Cancel reservation error:", error);
    alert(error.message || "Could not cancel the reservation. Please try again.");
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
    const res = await authFetch(`/api/books/${encodeURIComponent(book.id)}`, {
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
    const res = await authFetch(`/api/books/${encodeURIComponent(bookId)}`, {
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
