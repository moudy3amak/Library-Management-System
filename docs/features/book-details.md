# Book Details — Phase 2 Feature (Member 5)

## Purpose

Allow a user to view additional information about a book from the View Books page without navigating away from the collection.

## Location in the project

- `frontend/view_books.html` loads `book-details.js`.
- `frontend/book-details.js` adds a **Details** button to each rendered book card and creates the details dialog.
- `frontend/style.css` contains the styles for the centered overlay and details panel.
- `frontend/app.js` loads the book data and creates the book cards.

## Information displayed

The details dialog displays:

- Book title
- Author
- Category
- ISBN
- Availability status
- Book ID

If a value is missing, the dialog displays **Not provided**.

## How it works

1. After the View Books page loads, the script looks for the book grid.
2. It adds a **Details** button to each book card that has the expected card-actions area and title.
3. When a user selects **Details**, the script reads the book information from that card.
4. The script fills the details panel and displays it as a centered overlay.
5. The dialog can be closed using the close button, clicking the dark area outside the panel, or pressing the Escape key.
6. A MutationObserver watches the book grid and adds a Details button to cards that appear after searching or filtering.

## How to test

1. Start the backend and open `/view_books.html`.
2. Make sure at least one book is displayed.
3. Confirm that each book card has a **Details** button.
4. Select **Details** and check that the panel appears centered over the page.
5. Check the displayed title, author, category, ISBN, availability, and ID against the selected book.
6. Close the panel using the close button.
7. Open it again and close it by clicking outside the panel.
8. Open it again and press Escape.
9. Search or filter the collection and confirm that newly displayed cards also have a Details button.

## Current status

The Book Details feature is implemented in `main`. The centered overlay styling and script are included in the current frontend. This document describes the current implementation; repeat the test steps after future changes to the book card markup.
