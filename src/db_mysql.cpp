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

bool db_init_schema(MYSQL* conn) {
    if (!db_execute(conn,
            "CREATE TABLE IF NOT EXISTS books ("
            "id INT AUTO_INCREMENT PRIMARY KEY,"
            "title VARCHAR(255) NOT NULL,"
            "author VARCHAR(255) NOT NULL,"
            "isbn VARCHAR(50) UNIQUE,"
            "category VARCHAR(100) NOT NULL DEFAULT 'General',"
            "status VARCHAR(50) NOT NULL DEFAULT 'available',"
            "created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP"
            ") CHARACTER SET utf8mb4")) {
        return false;
    }
    // Older tables may lack columns that the code needs: add whatever is missing.
    struct Col { const char* name; const char* ddl; };
    const Col cols[] = {
        {"category", "ALTER TABLE books ADD COLUMN category VARCHAR(100) NOT NULL DEFAULT 'General'"},
        {"status",   "ALTER TABLE books ADD COLUMN status VARCHAR(50) NOT NULL DEFAULT 'available'"},
         {"reserved_by", "ALTER TABLE books ADD COLUMN reserved_by INT NULL"},
    };
    for (const Col& c : cols) {
        std::string q = std::string("SHOW COLUMNS FROM books LIKE '") + c.name + "'";
        if (mysql_query(conn, q.c_str()) != 0) return false;
        MYSQL_RES* res = mysql_store_result(conn);
        bool has = res && mysql_num_rows(res) > 0;
        if (res) mysql_free_result(res);
        if (!has && !db_execute(conn, c.ddl)) return false;
    }
    return true;
}

bool db_load_books(MYSQL* conn, std::vector<DbBook>& out) {
    out.clear();
    if (!conn) return false;
    if (mysql_query(conn, "SELECT id, title, author, isbn, category, status, reserved_by FROM books ORDER BY id") != 0) {
        std::cerr << "[MySQL] SELECT error: " << mysql_error(conn) << "\n";
        return false;
    }
    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) return false;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != nullptr) {
        DbBook b;
        b.id           = row[0] ? std::atoi(row[0]) : 0;
        b.title        = row[1] ? row[1] : "";
        b.author       = row[2] ? row[2] : "";
        b.isbn         = row[3] ? row[3] : "";
        b.category     = row[4] ? row[4] : "General";
        b.is_available = !(row[5] && std::string(row[5]) == "borrowed");
        b.reserved_by = row[6] ? std::atoi(row[6]) : 0;
        out.push_back(b);
    }
    mysql_free_result(res);
    return true;
}

bool db_add_book(MYSQL* conn,
                 const std::string& title,
                 const std::string& author,
                 const std::string& isbn,
                 const std::string& category,
                 int& new_id) {
    new_id = 0;
    if (!conn) {
        return false;
    }
    std::string esc_title    = escape_sql(conn, title);
    std::string esc_author   = escape_sql(conn, author);
    std::string esc_isbn     = escape_sql(conn, isbn);
    std::string esc_category = escape_sql(conn, category);// ADDED: escape category string for SQL safety

    std::string sql = "INSERT INTO books (title, author, isbn, category) VALUES ('" +
                      esc_title + "', '" + esc_author + "', '" + esc_isbn + "', '" + esc_category + "')";
    if (!db_execute(conn, sql)) return false;
    new_id = static_cast<int>(mysql_insert_id(conn));
    return true;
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

bool db_update_book(MYSQL* conn, int book_id, const std::string& title,
                    const std::string& author, const std::string& isbn,
                    const std::string& category) {
    if (!conn) {
        return false;
    }
    std::string sql = "UPDATE books SET title = '" + escape_sql(conn, title) +
                      "', author = '" + escape_sql(conn, author) +
                      "', isbn = '" + escape_sql(conn, isbn) +
                      "', category = '" + escape_sql(conn, category) +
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

bool db_set_reservation(MYSQL* conn, int book_id, int user_id) {
    if (!conn) {
        return false;
    }
    std::string value = user_id > 0 ? std::to_string(user_id) : "NULL";
    std::string sql = "UPDATE books SET reserved_by = " + value +
        " WHERE id = " + std::to_string(book_id);
    return db_execute(conn, sql);
}

bool db_init_users(MYSQL* conn) {
    return db_execute(conn,
        "CREATE TABLE IF NOT EXISTS users ("
        "id INT AUTO_INCREMENT PRIMARY KEY,"
        "full_name VARCHAR(80) NOT NULL,"
        "email VARCHAR(120) NOT NULL UNIQUE,"
        "password_hash VARCHAR(100) NOT NULL,"
        "role VARCHAR(20) NOT NULL DEFAULT 'Member',"
        "phone VARCHAR(30) NOT NULL DEFAULT '',"
        "bio VARCHAR(300) NOT NULL DEFAULT ''"
        ") CHARACTER SET utf8mb4");
}

bool db_load_users(MYSQL* conn, std::vector<DbUser>& out) {
    out.clear();
    if (!db_execute(conn, "SELECT id, full_name, email, password_hash, role, phone, bio "
                          "FROM users ORDER BY id")) return false;
    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) return false;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != nullptr) {
        DbUser u;
        u.id = std::atoi(row[0]);
        u.full_name = row[1];
        u.email = row[2];
        u.password_hash = row[3];
        u.role = row[4];
        u.phone = row[5];
        u.bio = row[6];
        out.push_back(u);
    }
    mysql_free_result(res);
    return true;
}

bool db_add_user(MYSQL* conn, const DbUser& u, int& new_id) {
    if (!conn) return false;
    std::string sql = "INSERT INTO users (full_name, email, password_hash, role, phone, bio) VALUES ('" +
        escape_sql(conn, u.full_name) + "', '" + escape_sql(conn, u.email) + "', '" +
        escape_sql(conn, u.password_hash) + "', '" + escape_sql(conn, u.role) + "', '" +
        escape_sql(conn, u.phone) + "', '" + escape_sql(conn, u.bio) + "')";
    if (!db_execute(conn, sql)) return false;
    new_id = static_cast<int>(mysql_insert_id(conn));
    return true;
}

bool db_update_user(MYSQL* conn, const DbUser& u) {
    if (!conn) return false;
    std::string sql = "UPDATE users SET full_name = '" + escape_sql(conn, u.full_name) +
        "', email = '" + escape_sql(conn, u.email) +
        "', password_hash = '" + escape_sql(conn, u.password_hash) +
        "', role = '" + escape_sql(conn, u.role) +
        "', phone = '" + escape_sql(conn, u.phone) +
        "', bio = '" + escape_sql(conn, u.bio) +
        "' WHERE id = " + std::to_string(u.id);
    return db_execute(conn, sql);
}

bool db_delete_user(MYSQL* conn, int user_id) {
    return db_execute(conn, "DELETE FROM users WHERE id = " + std::to_string(user_id));
}
