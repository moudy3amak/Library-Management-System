// Sort Books feature
// Sorts the books already loaded by the existing /api/books endpoint.

(function () {
  "use strict";

  function addSortControl() {
    const searchSection = document.querySelector(".search-section");
    const searchBar = searchSection && searchSection.querySelector(".search-bar-container");
    if (!searchSection || !searchBar || document.getElementById("bookSort")) return;

    const wrapper = document.createElement("div");
    wrapper.className = "sort-control";
    wrapper.innerHTML = `
      <label for="bookSort">Sort books:</label>
      <select id="bookSort" aria-label="Sort books">
        <option value="default">Default order</option>
        <option value="title-asc">Title (A–Z)</option>
        <option value="title-desc">Title (Z–A)</option>
        <option value="author-asc">Author (A–Z)</option>
      </select>
    `;
    searchBar.insertAdjacentElement("afterend", wrapper);
    document.getElementById("bookSort").addEventListener("change", sortBookCards);
    addSortStyles();
  }

  function sortBookCards() {
    const grid = document.getElementById("bookGrid");
    const selector = document.getElementById("bookSort");
    if (!grid || !selector) return;

    const cards = Array.from(grid.querySelectorAll(".book-card"));
    const mode = selector.value;

    cards.sort((a, b) => {
      if (mode === "default") {
        return Number(a.dataset.originalOrder) - Number(b.dataset.originalOrder);
      }
      const getValue = (card) => {
        if (mode === "author-asc") {
          const author = Array.from(card.querySelectorAll("p")).find((p) =>
            p.textContent.trim().startsWith("Author:")
          );
          return author ? author.textContent.replace(/^Author:\\s*/i, "").trim() : "";
        }
        return card.querySelector("h3")?.textContent.trim() || "";
      };
      const result = getValue(a).localeCompare(getValue(b), undefined, { sensitivity: "base" });
      return mode === "title-desc" ? -result : result;
    });

    cards.forEach((card) => grid.appendChild(card));
  }

  function addSortStyles() {
    if (document.getElementById("sortBooksStyles")) return;
    const style = document.createElement("style");
    style.id = "sortBooksStyles";
    style.textContent = `
      .sort-control { display:flex; align-items:center; gap:10px; margin-top:14px; flex-wrap:wrap; }
      .sort-control label { color:#2c3e50; font-weight:600; }
      .sort-control select { padding:10px 12px; border:1px solid #ccc; border-radius:6px; background:#fff; font-size:0.95rem; }
      .book-details-overlay { display:none; position:fixed; inset:0; z-index:9999; align-items:center; justify-content:center; padding:20px; background:rgba(0,0,0,.55); }
      .book-details-overlay.is-visible { display:flex; }
      .book-details-panel { position:relative; width:min(100%,480px); max-height:90vh; overflow:auto; padding:28px; border-radius:12px; background:#fff; box-shadow:0 12px 40px rgba(0,0,0,.25); }
      .book-details-panel h2 { margin:0 36px 20px 0; color:#2c3e50; }
      .book-details-close { position:absolute; top:12px; right:14px; border:0; background:transparent; color:#334155; font-size:28px; cursor:pointer; }
      .book-details-list { display:grid; gap:12px; }
      .book-details-list div { display:flex; justify-content:space-between; gap:16px; padding-bottom:10px; border-bottom:1px solid #e5e7eb; }
      .book-details-list dt { color:#64748b; font-weight:600; }
      .book-details-list dd { color:#1f2937; text-align:right; overflow-wrap:anywhere; }
      @media (max-width:600px) { .sort-control { align-items:stretch; flex-direction:column; } .book-details-panel { padding:22px; } }
    `;
    document.head.appendChild(style);
  }

  // Wrap fetchBooks immediately, before app.js's DOMContentLoaded handler runs.
  if (typeof window.fetchBooks === "function") {
    const originalFetchBooks = window.fetchBooks;
    window.fetchBooks = async function (...args) {
      await originalFetchBooks.apply(this, args);
      const cards = Array.from(document.querySelectorAll("#bookGrid .book-card"));
      cards.forEach((card, index) => {
        card.dataset.originalOrder = String(index);
      });
      sortBookCards();
    };
  }

  document.addEventListener("DOMContentLoaded", addSortControl);
})();
