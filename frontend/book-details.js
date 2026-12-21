// Book Details feature
// Adds a Details action to each rendered book card and displays the
// fields already returned by GET /api/books. No database changes are needed.

(function () {
  "use strict";

  function showBookDetails(book) {
    let dialog = document.getElementById("bookDetailsDialog");
    if (!dialog) {
      dialog = document.createElement("dialog");
      dialog.id = "bookDetailsDialog";
      dialog.className = "book-details-dialog";
      dialog.innerHTML = `
        <div class="book-details-panel">
          <button type="button" class="book-details-close" aria-label="Close details">×</button>
          <h2 id="bookDetailsTitle">Book Details</h2>
          <dl class="book-details-list">
            <div><dt>Author</dt><dd id="detailAuthor"></dd></div>
            <div><dt>Category</dt><dd id="detailCategory"></dd></div>
            <div><dt>ISBN</dt><dd id="detailIsbn"></dd></div>
            <div><dt>Status</dt><dd id="detailStatus"></dd></div>
            <div><dt>Book ID</dt><dd id="detailId"></dd></div>
          </dl>
        </div>
      `;
      document.body.appendChild(dialog);
      dialog.querySelector(".book-details-close").addEventListener("click", () => dialog.close());
      dialog.addEventListener("click", (event) => {
        if (event.target === dialog) dialog.close();
      });
    }

    const safeText = (value) => value === null || value === undefined || value === "" ? "Not provided" : String(value);
    dialog.querySelector("#bookDetailsTitle").textContent = safeText(book.title);
    dialog.querySelector("#detailAuthor").textContent = safeText(book.author);
    dialog.querySelector("#detailCategory").textContent = safeText(book.category);
    dialog.querySelector("#detailIsbn").textContent = safeText(book.isbn);
    dialog.querySelector("#detailStatus").textContent = book.is_available ? "Available" : "Borrowed";
    dialog.querySelector("#detailId").textContent = safeText(book.id);

    if (typeof dialog.showModal === "function") dialog.showModal();
    else dialog.setAttribute("open", "");
  }

  function addDetailsButtons() {
    const grid = document.getElementById("bookGrid");
    if (!grid) return;

    grid.querySelectorAll(".book-card").forEach((card) => {
      if (card.querySelector(".details-btn")) return;

      const actions = card.querySelector(".card-actions");
      const title = card.querySelector("h3");
      if (!actions || !title) return;

      const button = document.createElement("button");
      button.type = "button";
      button.className = "action-btn details-btn";
      button.textContent = "Details";
      button.addEventListener("click", () => {
        // Read the values from the rendered card and its status badge.
        // Text is assigned with textContent to avoid interpreting HTML.
        const authorLine = Array.from(card.querySelectorAll("p")).find((p) => p.textContent.trim().startsWith("Author:"));
        const status = card.querySelector(".status");
        const idButton = card.querySelector("[data-id]");
        showBookDetails({
          title: title.textContent.trim(),
          author: authorLine ? authorLine.textContent.replace(/^Author:\s*/i, "").trim() : "",
          category: card.querySelector(".badge")?.textContent.trim() || "",
          isbn: Array.from(card.querySelectorAll("p")).find((p) => p.textContent.trim().startsWith("ISBN:"))?.textContent.replace(/^ISBN:\s*/i, "").trim() || "",
          is_available: status ? status.textContent.trim().toLowerCase() === "available" : false,
          id: idButton ? idButton.dataset.id : ""
        });
      });
      actions.appendChild(button);
    });
  }

  document.addEventListener("DOMContentLoaded", () => {
    const grid = document.getElementById("bookGrid");
    if (!grid) return;

    addDetailsButtons();
    const observer = new MutationObserver(addDetailsButtons);
    observer.observe(grid, { childList: true, subtree: true });
  });
})();
