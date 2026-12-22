// Login session helpers, shared by every page.
function getUser() {
  try {
    return JSON.parse(localStorage.getItem("lms_current_user") || "null");
  } catch {
    return null;
  }
}

function getToken() {
  return localStorage.getItem("lms_token");
}

function clearSession() {
  localStorage.removeItem("lms_token");
  localStorage.removeItem("lms_current_user");
}

// fetch() that also sends the session token.
function authFetch(url, options = {}) {
  const headers = { ...options.headers };
  if (getToken()) headers.Authorization = `Bearer ${getToken()}`;
  return fetch(url, { ...options, headers });
}

function isStaff() {
  return Boolean(getToken()) && ["Admin", "Librarian"].includes(getUser()?.role);
}

function addNavLink(text, href, onClick) {
  const link = document.createElement("a");
  link.textContent = text;
  link.href = href;
  if (onClick) link.addEventListener("click", onClick);
  document.querySelector(".navbar nav").appendChild(link);
}

function initNav() {
  if (!isStaff()) {
    document.querySelectorAll('a[href="add-book.html"]').forEach((a) => a.remove());
  }
  if (!getToken()) {
    addNavLink("Login", "login.html");
    return;
  }
  document.querySelector('.navbar nav a[href="register.html"]')?.remove();
  if (getUser()?.role === "Admin") addNavLink("Users", "users.html");
  addNavLink(`Logout (${getUser()?.full_name || "me"})`, "#", async (event) => {
    event.preventDefault();
    await authFetch("/api/auth/logout", { method: "POST" }).catch(() => {});
    clearSession();
    location.href = "index.html";
  });
}

function initLoginForm() {
  const form = document.getElementById("loginForm");
  if (!form) return;
  const message = document.getElementById("loginMessage");

  form.addEventListener("submit", async (event) => {
    event.preventDefault();
    try {
      const response = await fetch("/api/auth/login", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({
          email: document.getElementById("loginEmail").value.trim(),
          password: document.getElementById("loginPassword").value,
        }),
      });
      const result = await response.json();
      if (!response.ok) throw new Error(result.error || "Login failed.");
      localStorage.setItem("lms_token", result.token);
      localStorage.setItem("lms_current_user", JSON.stringify(result.user));
      location.href = "view_books.html";
    } catch (error) {
      message.textContent = error.message;
      message.className = "form-message error";
    }
  });
}

// Refreshes the stored user, and logs out if the server no longer knows the token.
async function refreshSession() {
  if (!getToken()) return;
  const response = await authFetch("/api/auth/me");
  if (response.status === 401) {
    clearSession();
    location.href = "login.html";
  } else if (response.ok) {
    const { user } = await response.json();
    localStorage.setItem("lms_current_user", JSON.stringify(user));
  }
}

document.addEventListener("DOMContentLoaded", () => {
  refreshSession();
  initNav();
  initLoginForm();
});
