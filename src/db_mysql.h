#ifndef DB_MYSQL_H
#define DB_MYSQL_H

#include <mysql.h>
#include <string>

struct DbConfig {
    std::string host = "127.0.0.1";
    std::string user = "root";
    std::string password = "";
    std::string database = "Llibrary_db";
    unsigned int port = 3306;
};

MYSQL* db_connect(const DbConfig& config = DbConfig());
void db_disconnect(MYSQL* conn);
bool db_execute(MYSQL* conn, const std::string& sql);
std::string db_get_books_json(MYSQL* conn);
bool db_add_book(MYSQL* conn,
                 const std::string& title,
                 const std::string& author,
                 const std::string& isbn = "",
                 const std::string& category = "General");// ADDED: category parameter for book categorization
bool db_update_book_status(MYSQL* conn, int book_id, const std::string& status);
bool db_delete_book(MYSQL* conn, int book_id);

#endif // DB_MYSQL_H