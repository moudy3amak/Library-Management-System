// Admin page: list users, change roles, delete accounts.
async function userRequest(url, options) {
  const response = await authFetch(url, options);
  const result = await response.json().catch(() => ({}));
  if (!response.ok) throw new Error(result.error || "Request failed.");
  return result;
}

function showUsersMessage(error) {
  const message = document.getElementById("usersMessage");
  message.textContent = error.message;
  message.className = "form-message error";
}

function userCard(user) {
  const card = document.createElement("div");
  card.className = "book-card";

  const name = document.createElement("h3");
  name.textContent = user.full_name;
  const email = document.createElement("p");
  email.textContent = user.email;
  card.append(name, email);

  if (user.id === getUser()?.id) {
    const you = document.createElement("p");
    you.textContent = `${user.role} (you)`;
    card.append(you);
    return card;
  }

  const select = document.createElement("select");
  for (const role of ["Member", "Librarian", "Admin"]) {
    select.add(new Option(role, role, false, role === user.role));
  }
  select.addEventListener("change", async () => {
    try {
      await userRequest(`/api/admin/users/${user.id}/role`, {
        method: "PUT",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ role: select.value }),
      });
    } catch (error) {
      showUsersMessage(error);
    }
    loadUsers();
  });

  const remove = document.createElement("button");
  remove.className = "action-btn delete-btn";
  remove.textContent = "Delete";
  remove.addEventListener("click", async () => {
    if (!confirm(`Delete ${user.full_name}?`)) return;
    try {
      await userRequest(`/api/admin/users/${user.id}`, { method: "DELETE" });
    } catch (error) {
      showUsersMessage(error);
    }
    loadUsers();
  });

  const actions = document.createElement("div");
  actions.className = "card-actions";
  actions.append(select, remove);
  card.append(actions);
  return card;
}

async function loadUsers() {
  try {
    const { users } = await userRequest("/api/admin/users");
    document.getElementById("userGrid").replaceChildren(...users.map(userCard));
  } catch (error) {
    showUsersMessage(error);
  }
}

document.addEventListener("DOMContentLoaded", loadUsers);
