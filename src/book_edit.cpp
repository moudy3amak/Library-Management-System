#include "book_edit.hpp"

static bool isBlank(const std::string& text) {
    return text.find_first_not_of(" \t\r\n") == std::string::npos;
}

EditResult updateBook(std::vector<Book>& books, int id,
                      const std::string& title, const std::string& author,
                      const std::string& category, const std::string& isbn) {
    if (isBlank(title) || isBlank(author) || isBlank(category) || isBlank(isbn)) {
        return EditResult::InvalidInput;
    }

    for (Book& book : books) {   // & lets us change the real book, not a copy
        if (book.id == id) {
            book.title = title;
            book.author = author;
            book.category = category;
            book.isbn = isbn;
            return EditResult::Success;
        }
    }
    return EditResult::NotFound;
}

bool deleteBook(std::vector<Book>& books, int id) {
    for (auto it = books.begin(); it != books.end(); ++it) {
        if (it->id == id) {
            books.erase(it);
            return true;
        }
    }
    return false;
}