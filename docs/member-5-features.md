# Member 5 — Feature Documentation

## Scope

This document describes the two book-browsing features assigned to Member 5:

1. Sort Books
2. Book Details

Both features operate on the book records already loaded by the existing View Books page. They do not introduce a new database table, change the database schema, or add a backend endpoint.

## 1. Sort Books

### Purpose
Allow a user to organize the visible book cards to make the collection easier to browse.

### User interface
A **Sort books** selector is displayed below the existing search and category controls.

### Available options
- Default order
- Title (A–Z)
- Title (Z–A)
- Author (A–Z)

### Expected behavior
- Selecting an option rearranges the currently displayed book cards.
- Sorting works with the books returned after a search or category filter.
- Selecting Default order restores the order returned by the current API response.
- Sorting changes only the display order; it does not edit book records or write to the database.

### Test cases
| ID | Test | Expected result |
|---|---|---|
| SB-01 | Open View Books | Sort selector is visible. |
| SB-02 | Select Title (A–Z) | Cards appear alphabetically by title. |
| SB-03 | Select Title (Z–A) | Cards appear in reverse title order. |
| SB-04 | Select Author (A–Z) | Cards appear alphabetically by author. |
| SB-05 | Search for a book, then sort | Only matching results are sorted. |
| SB-06 | Choose a category, then sort | Only books in that category are sorted. |
| SB-07 | Select Default order | Original API result order is restored. |

## 2. Book Details

### Purpose
Allow a user to inspect the information for one selected book without leaving the View Books page.

### User interface
Each book card has a **Details** button. Selecting it opens a dialog.

### Information displayed
- Book title
- Author
- Category
- ISBN
- Availability status (Available or Borrowed)
- Book ID

### Expected behavior
- The dialog displays information for the selected card only.
- The close button closes the dialog.
- Clicking the dialog backdrop closes it.
- Details buttons are added to cards after the initial load and after search/category results are refreshed.
- This feature reads the values already displayed for the book; it does not modify the book record.

### Test cases
| ID | Test | Expected result |
|---|---|---|
| BD-01 | Open View Books | Each displayed book card has a Details button. |
| BD-02 | Select Details on a book | A dialog opens with that book's information. |
| BD-03 | Compare two different books | Each dialog shows the corresponding book's own values. |
| BD-04 | Select the close button | The dialog closes. |
| BD-05 | Click the dialog backdrop | The dialog closes. |
| BD-06 | Search or filter the collection | Newly displayed cards also have Details buttons. |
| BD-07 | Open details for an available/borrowed book | The correct availability status is displayed. |

## 3. Regression checks

After implementing both features, verify that the existing functions still work:
- Search by title, author, or ISBN.
- Filter by category.
- Borrow / Return.
- Edit a book.
- Delete a book.

## 4. Implementation notes

- The features use the existing `GET /api/books` response and existing book fields.
- No MySQL installation is required to develop these two frontend features.
- No new C++ API route is introduced.
- The features should be tested in the running project before the pull requests are merged.

## 5. Evidence to add after live testing

Add screenshots showing:
1. The Sort books selector and sorted results.
2. A Book Details dialog with sample book information.
3. Existing search/filter still working with the new controls.

Do not mark a test case as passed until it has been run in the project.
