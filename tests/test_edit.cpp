#include <cassert>
#include <iostream>

#include "../src/book_edit.hpp"

int main() {
    std::vector<Book> books = {
        {1, "Clean Code", "Robert Martin", "9780132350884", "Technology", true},
        {2, "The Hobbit", "J.R.R. Tolkien", "9780547928227", "Fiction", false},
    };

    // Edit an existing book
    assert(updateBook(books, 2, "New Title", "New Author", "History", "123") == EditResult::Success);
    assert(books[1].title == "New Title");
    assert(books[1].author == "New Author");
    assert(books[1].category == "History");
    assert(books[1].isbn == "123");
    assert(books[1].is_available == false);   // unchanged
    assert(books[0].title == "Clean Code");   // other book unchanged

    // Bad input and unknown id
    assert(updateBook(books, 1, "   ", "A", "B", "C") == EditResult::InvalidInput);
    assert(books[0].title == "Clean Code");
    assert(updateBook(books, 99, "T", "A", "B", "C") == EditResult::NotFound);

    // Delete
    assert(deleteBook(books, 1));
    assert(books.size() == 1);
    assert(books[0].id == 2);
    assert(!deleteBook(books, 1));

    std::cout << "All edit and delete tests passed.\n";
    return 0;
}