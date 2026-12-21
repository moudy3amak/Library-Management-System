// Sort Books feature
// Sorts the books already loaded by the existing /api/books endpoint.
// This is a frontend-only operation: it does not change or write database data.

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

    if (mode === "default") {
      cards.sort((a, b) => Number(a.dataset.originalOrder) - Number(b.dataset.originalOrder));
    } else {
      cards.sort((a, b) => {
        const aText = mode.startsWith("author")
          ? (a.querySelector("p strong")?.parentElement.textContent || "").replace(/^Author:\s*/i, "").trim()
          : (a.querySelector("h3")?.textContent || "").trim();
        const bText = mode.startsWith("author")
          ? (b.querySelector("p strong")?.parentElement.textContent || "").replace(/^Author:\s*/i, "").trim()
          : (b.querySelector("h3")?.textContent || "").trim();
        const result = aText.localeCompare(bText, undefined, { sensitivity: "base" });
        return mode === "title-desc" ? -result : result;
      });
    }

    cards.forEach((card) => grid.appendChild(card));
  }

  function rememberOriginalOrder() {
    const cards = document.querySelectorAll("#bookGrid .book-card");
    cards.forEach((card, index) => {
      if (card.dataset.originalOrder === undefined) {
        card.dataset.originalOrder = String(index);
      }
    });
  }

  function addSortStyles() {
    if (document.getElementById("sortBooksStyles")) return;
    const style = document.createElement("style");
    style.id = "sortBooksStyles";
    style.textContent = `
      .sort-control { display:flex; align-items:center; gap:10px; margin-top:14px; flex-wrap:wrap; }
      .sort-control label { color:#2c3e50; font-weight:600; }
      .sort-control select { padding:10px 12px; border:1px solid #ccc; border-radius:6px; background:#fff; font-size:0.95rem; }
      @media (max-width:600px) { .sort-control { align-items:stretch; flex-direction:column; } }
    `;
    document.head.appendChild(style);
  }

  document.addEventListener("DOMContentLoaded", () => {
    addSortControl();

    // Observe the initial load as well as later search/filter refreshes.
    const grid = document.getElementById("bookGrid");
    if (grid) {
      const observer = new MutationObserver(() => rememberOriginalOrder());
      observer.observe(grid, { childList: true });
    }

    // Wrap the existing loader so sorting is reapplied after every search/filter.
    if (typeof window.fetchBooks === "function") {
      const originalFetchBooks = window.fetchBooks;
      window.fetchBooks = async function (...args) {
        await originalFetchBooks.apply(this, args);
        rememberOriginalOrder();
        sortBookCards();
      };
    }
  });
})();
