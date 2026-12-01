#include "db_mysql.h"

#include <cstdlib>
#include <iostream>

namespace {

std::string env_or_default(const char* name, const std::string& fallback) {
    const char* val = std::getenv(name);
    return (val && *val) ? std::string(val) : fallback;
}

std::string escape_sql(MYSQL* conn, const std::string& input) {
    std::string escaped(input.size() * 2 + 1, '\0');
    unsigned long len = mysql_real_escape_string(
        conn, escaped.data(), input.c_str(), static_cast<unsigned long>(input.size()));
    escaped.resize(len);
    return escaped;
}

std::string escape_json(const std::string& input) {
    std::string out;
    out.reserve(input.size());
    for (char c : input) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:   out += c;       break;
        }
    }
    return out;
}

} // namespace

MYSQL* db_connect(const DbConfig& config) {
    DbConfig cfg = config;
    cfg.host     = env_or_default("MYSQL_HOST", cfg.host);
    cfg.user     = env_or_default("MYSQL_USER", cfg.user);
    cfg.password = env_or_default("MYSQL_PASS", cfg.password);
    cfg.database = env_or_default("MYSQL_DB", cfg.database);

    const char* port_env = std::getenv("MYSQL_PORT");
    if (port_env && *port_env) {
        cfg.port = static_cast<unsigned int>(std::strtoul(port_env, nullptr, 10));
    }

    MYSQL* conn = mysql_init(nullptr);
    if (!conn) {
        std::cerr << "[MySQL] mysql_init() failed\n";
        return nullptr;
    }

    if (!mysql_real_connect(conn,
                            cfg.host.c_str(),
                            cfg.user.c_str(),
                            cfg.password.c_str(),
                            cfg.database.c_str(),
                            cfg.port,
                            nullptr,
                            0)) {
        std::cerr << "[MySQL] Connection failed: " << mysql_error(conn) << "\n";
        mysql_close(conn);
        return nullptr;
    }

    mysql_set_character_set(conn, "utf8mb4");
    return conn;
}

void db_disconnect(MYSQL* conn) {
    if (conn) {
        mysql_close(conn);
    }
}

bool db_execute(MYSQL* conn, const std::string& sql) {
    if (!conn) {
        std::cerr << "[MySQL] Invalid connection handle\n";
        return false;
    }
    if (mysql_query(conn, sql.c_str()) != 0) {
        std::cerr << "[MySQL] Query error: " << mysql_error(conn) << "\n";
        return false;
    }
    return true;
}

std::string db_get_books_json(MYSQL* conn) {
    if (!conn) {
        return "[]";
    }
    if (mysql_query(conn, "SELECT id, title, author, isbn, category, status FROM books ORDER BY id DESC") != 0) {// CHANGED: added category column to SELECT query
        std::cerr << "[MySQL] SELECT error: " << mysql_error(conn) << "\n";
        return "[]";
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        std::cerr << "[MySQL] mysql_store_result() failed: " << mysql_error(conn) << "\n";
        return "[]";
    }

    std::string json = "[";
    MYSQL_ROW row;
    bool first = true;

    while ((row = mysql_fetch_row(res)) != nullptr) {
        if (!first) {
            json += ",";
        }
        first = false;

        std::string id       = row[0] ? row[0] : "0";
        std::string title    = row[1] ? row[1] : "";
        std::string author   = row[2] ? row[2] : "";
        std::string isbn     = row[3] ? row[3] : "";
        std::string category = row[4] ? row[4] : "General";// ADDED: read category column from query result
        std::string status   = row[5] ? row[5] : "available";// CHANGED: shifted status index from row[4] to row[5]
        json += "{\"id\":" + id +
                ",\"title\":\"" + escape_json(title) + "\"" +
                ",\"author\":\"" + escape_json(author) + "\"" +
                ",\"isbn\":\"" + escape_json(isbn) + "\"" +
                ",\"category\":\"" + escape_json(category) + "\"" + // ADDED: include category in returned JSON
                ",\"status\":\"" + escape_json(status) + "\"}";
    }

    json += "]";
    mysql_free_result(res);
    return json;
}

bool db_add_book(MYSQL* conn,
                 const std::string& title,
                 const std::string& author,
                 const std::string& isbn,
                 const std::string& category) {// ADDED: category parameter
    if (!conn) {
        return false;
    }
    std::string esc_title    = escape_sql(conn, title);
    std::string esc_author   = escape_sql(conn, author);
    std::string esc_isbn     = escape_sql(conn, isbn);
    std::string esc_category = escape_sql(conn, category);// ADDED: escape category string for SQL safety

    std::string sql = "INSERT INTO books (title, author, isbn, category) VALUES ('" +
                      esc_title + "', '" + esc_author + "', '" + esc_isbn + "', '" + esc_category + "')";
    return db_execute(conn, sql);
}

bool db_update_book_status(MYSQL* conn, int book_id, const std::string& status) {
    if (!conn) {
        return false;
    }
    std::string esc_status = escape_sql(conn, status);
    std::string sql = "UPDATE books SET status = '" + esc_status +
                      "' WHERE id = " + std::to_string(book_id);
    return db_execute(conn, sql);
}

bool db_delete_book(MYSQL* conn, int book_id) {
    if (!conn) {
        return false;
    }
    std::string sql = "DELETE FROM books WHERE id = " + std::to_string(book_id);
    return db_execute(conn, sql);
}