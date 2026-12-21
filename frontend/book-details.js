// Book Details feature
// Displays each book's information in a centered, accessible overlay.

(function () {
  "use strict";

  function showBookDetails(book) {
    let overlay = document.getElementById("bookDetailsOverlay");
    if (!overlay) {
      overlay = document.createElement("div");
      overlay.id = "bookDetailsOverlay";
      overlay.className = "book-details-overlay";
      overlay.setAttribute("role", "dialog");
      overlay.setAttribute("aria-modal", "true");
      overlay.setAttribute("aria-labelledby", "bookDetailsTitle");
      overlay.innerHTML = `
        <section class="book-details-panel">
          <button type="button" class="book-details-close" aria-label="Close details">×</button>
          <h2 id="bookDetailsTitle">Book Details</h2>
          <dl class="book-details-list">
            <div><dt>Author</dt><dd id="detailAuthor"></dd></div>
            <div><dt>Category</dt><dd id="detailCategory"></dd></div>
            <div><dt>ISBN</dt><dd id="detailIsbn"></dd></div>
            <div><dt>Status</dt><dd id="detailStatus"></dd></div>
            <div><dt>Book ID</dt><dd id="detailId"></dd></div>
          </dl>
        </section>
      `;
      document.body.appendChild(overlay);

      overlay.querySelector(".book-details-close").addEventListener("click", closeDetails);
      overlay.addEventListener("click", (event) => {
        if (event.target === overlay) closeDetails();
      });
      document.addEventListener("keydown", (event) => {
        if (event.key === "Escape" && overlay.classList.contains("is-visible")) closeDetails();
      });
    }

    const safeText = (value) =>
      value === null || value === undefined || value === "" ? "Not provided" : String(value);

    overlay.querySelector("#bookDetailsTitle").textContent = safeText(book.title);
    overlay.querySelector("#detailAuthor").textContent = safeText(book.author);
    overlay.querySelector("#detailCategory").textContent = safeText(book.category);
    overlay.querySelector("#detailIsbn").textContent = safeText(book.isbn);
    overlay.querySelector("#detailStatus").textContent = book.is_available ? "Available" : "Borrowed";
    overlay.querySelector("#detailId").textContent = safeText(book.id);
    overlay.classList.add("is-visible");
    overlay.querySelector(".book-details-close").focus();
  }

  function closeDetails() {
    const overlay = document.getElementById("bookDetailsOverlay");
    if (overlay) overlay.classList.remove("is-visible");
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
        const authorLine = Array.from(card.querySelectorAll("p")).find((p) =>
          p.textContent.trim().startsWith("Author:")
        );
        const status = card.querySelector(".status");
        const idButton = card.querySelector("[data-id]");
        const isbnLine = Array.from(card.querySelectorAll("p")).find((p) =>
          p.textContent.trim().startsWith("ISBN:")
        );

        showBookDetails({
          title: title.textContent.trim(),
          author: authorLine ? authorLine.textContent.replace(/^Author:\\s*/i, "").trim() : "",
          category: card.querySelector(".badge")?.textContent.trim() || "",
          isbn: isbnLine ? isbnLine.textContent.replace(/^ISBN:\\s*/i, "").trim() : "",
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
