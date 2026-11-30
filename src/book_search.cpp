
#include "book_search.hpp"

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

static std::string toLowerCase(std::string text) {
    std::transform(
        text.begin(),
        text.end(),
        text.begin(),
        [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        }
    );

    return text;
}

std::vector<Book> searchBooks(
    const std::vector<Book>& books,
    const std::string& query,
    const std::string& category
) {
    std::vector<Book> results;

    const std::string searchQuery = toLowerCase(query);
    const std::string selectedCategory = toLowerCase(category);

    for (const Book& book : books) {
        const std::string title = toLowerCase(book.title);
        const std::string author = toLowerCase(book.author);
        const std::string isbn = toLowerCase(book.isbn);
        const std::string bookCategory = toLowerCase(book.category);

        const bool matchesQuery =
            searchQuery.empty() ||
            title.find(searchQuery) != std::string::npos ||
            author.find(searchQuery) != std::string::npos ||
            isbn.find(searchQuery) != std::string::npos;

        const bool matchesCategory =
            selectedCategory.empty() ||
            bookCategory == selectedCategory;

        if (matchesQuery && matchesCategory) {
            results.push_back(book);
        }
    }

    return results;
}
