#ifndef DB_MYSQL_H
#define DB_MYSQL_H

#include <mysql.h>
#include <string>
#include <vector>

struct DbConfig {
    std::string host = "127.0.0.1";
    std::string user = "library_app";
    std::string password = "";
    std::string database = "library_db";
    unsigned int port = 3306;
};

MYSQL* db_connect(const DbConfig& config = DbConfig());
void db_disconnect(MYSQL* conn);
bool db_execute(MYSQL* conn, const std::string& sql);
std::string db_get_books_json(MYSQL* conn);
// A row of the `books` table.
struct DbBook {
    int id = 0;
    std::string title;
    std::string author;
    std::string isbn;
    std::string category;
    bool is_available = true;
    int reserved_by = 0;
};

// Creates the books table (and the category column if an older table lacks it).
bool db_init_schema(MYSQL* conn);
// Loads every book from the database, ordered by id.
bool db_load_books(MYSQL* conn, std::vector<DbBook>& out);
// Inserts a book. On success returns true and stores the new AUTO_INCREMENT id in new_id.
bool db_add_book(MYSQL* conn,
                 const std::string& title,
                 const std::string& author,
                 const std::string& isbn,
                 const std::string& category,
                 int& new_id);
bool db_update_book_status(MYSQL* conn, int book_id, const std::string& status);
bool db_update_book(MYSQL* conn, int book_id, const std::string& title,
                    const std::string& author, const std::string& isbn,
                    const std::string& category);
bool db_delete_book(MYSQL* conn, int book_id);


bool db_set_reservation(MYSQL* conn, int book_id, int user_id);


// A row of the `users` table.
struct DbUser {
    int id = 0;
    std::string full_name, email, password_hash, role, phone, bio;
};

bool db_init_users(MYSQL* conn);
bool db_load_users(MYSQL* conn, std::vector<DbUser>& out);
bool db_add_user(MYSQL* conn, const DbUser& user, int& new_id);
bool db_update_user(MYSQL* conn, const DbUser& user);
bool db_delete_user(MYSQL* conn, int user_id);

#endif // DB_MYSQL_H