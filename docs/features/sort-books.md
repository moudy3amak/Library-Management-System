# Sort Books — Phase 2 Feature (Member 5)

## Purpose

Sort the books currently displayed on the View Books page without changing the stored book records.

## Location in the project

- `frontend/view_books.html` loads `sort-books.js`.
- `frontend/sort-books.js` creates the sort control and sorts the rendered book cards.
- `frontend/app.js` remains responsible for loading, searching, and filtering the books.

## Available sorting options

- **Default order** — restores the order in which the currently displayed cards were originally loaded.
- **Title (A–Z)** — sorts book titles alphabetically.
- **Title (Z–A)** — sorts book titles in reverse alphabetical order.
- **Author (A–Z)** — sorts books alphabetically by author.

Text comparisons use `localeCompare` with case-insensitive comparison.

## How it works

1. When the View Books page loads, the script adds a sort dropdown below the search and category controls.
2. Each book card receives an `originalOrder` value when it first appears in the grid.
3. When the user selects a sort option, the script reads the visible book cards, compares their title or author text, and reorders the existing card elements in the page.
4. The script observes changes to the book grid so newly loaded or filtered results receive their original order.
5. Sorting is a frontend-only operation. It does not send an update request to the backend or modify book data.

## How to test

1. Start the backend and open `/view_books.html`.
2. Make sure more than one book is displayed.
3. Select **Title (A–Z)** and check that titles are in alphabetical order.
4. Select **Title (Z–A)** and check that titles are in reverse alphabetical order.
5. Select **Author (A–Z)** and check the author order.
6. Select **Default order** and check that the original result order returns.
7. Search for a term or choose a category, then confirm sorting still works on the filtered results.

## Current status

The Sort Books feature is implemented in `main` and was checked in the local project workflow. This document describes the current implementation; repeat the test steps after future changes to the book grid or loading logic.
