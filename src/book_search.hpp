#ifndef BOOK_SEARCH_HPP
#define BOOK_SEARCH_HPP

#include <string>
#include <vector>

struct Book {
    int id;
    std::string title;
    std::string author;
    std::string isbn;
    std::string category;
    bool is_available;
};

std::vector<Book> searchBooks(
    const std::vector<Book>& books,
    const std::string& query,
    const std::string& category
);

#endif
