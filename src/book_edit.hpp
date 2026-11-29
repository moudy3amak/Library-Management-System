#ifndef BOOK_EDIT_HPP
#define BOOK_EDIT_HPP

#include <string>
#include <vector>

#include "book_search.hpp"

enum class EditResult { Success, NotFound, InvalidInput };

EditResult updateBook(std::vector<Book>& books, int id,
                      const std::string& title, const std::string& author,
                      const std::string& category, const std::string& isbn);

bool deleteBook(std::vector<Book>& books, int id);

#endif