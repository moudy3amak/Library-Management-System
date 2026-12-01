// Library Management System: unified single-file C++ backend & HTTP server.
//
//  * Serves the web pages from the `frontend/` folder.
//  * GET    /api/books?search=...&category=...   -> list / search books (JSON)
//  * POST   /api/books  {title,author,category,isbn} -> add a book
//  * POST   /api/books/<id>/toggle               -> toggle Available / Borrowed
//  * DELETE /api/books/<id>                      -> remove a book
//
// Books are kept in memory (a std::vector). The "Database" teammate can later
// replace `g_books` with real database calls.
//
// Build:  make server        Run:  ./build/server [port]   (default 8080)
// Test:   make test          Run:  ./build/server --test

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")
#endif
using SocketHandle = SOCKET;
constexpr SocketHandle INVALID_SOCK = INVALID_SOCKET;
inline void closeSocket(SocketHandle s) { closesocket(s); }
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <signal.h>
#include <sys/socket.h>
#include <unistd.h>
using SocketHandle = int;
constexpr SocketHandle INVALID_SOCK = -1;
inline void closeSocket(SocketHandle s) { close(s); }
#endif

#include "db_mysql.h"  // ADDED: MySQL database helper header

#include <algorithm>
#include <cassert>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

// Global MySQL connection handle for library_db
MYSQL* g_db = nullptr; // ADDED: global MySQL connection handle for library_db

// ------------------------------------------------------------ book model ----
struct Book {
    int id;
    std::string title;
    std::string author;
    std::string isbn;
    std::string category;
    bool is_available;
};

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

// ---------------------------------------------------------------- data ----
static std::vector<Book> g_books;
static int g_nextId = 1;

static void addBookToList(const std::string& title, const std::string& author,
                          const std::string& isbn, const std::string& category,
                          bool available = true) {
    Book b;
    b.id = g_nextId++;
    b.title = title;
    b.author = author;
    b.isbn = isbn;
    b.category = category;
    b.is_available = available;
    g_books.push_back(b);
}

static void loadSampleBooks();

// Load books from MySQL so data survives restarts. If the table is empty the
// sample books are inserted into the DB first (only once, on first run).
static void loadBooksFromDb() {
    if (!g_db) {
        std::cerr << "No database connection: using in-memory sample books (NOT saved).\n";
        loadSampleBooks();
        return;
    }
    if (!db_init_schema(g_db)) {
        std::cerr << "Could not prepare the books table: using in-memory books (NOT saved).\n";
        loadSampleBooks();
        return;
    }
    std::vector<DbBook> rows;
    db_load_books(g_db, rows);
    if (rows.empty()) {
        struct S { const char *t, *a, *i, *c; bool avail; };
        const S samples[] = {
            {"Clean Code", "Robert Martin", "9780132350884", "Technology", true},
            {"The Hobbit", "J.R.R. Tolkien", "9780547928227", "Fiction", true},
            {"A Brief History of Time", "Stephen Hawking", "9780553380163", "Science", false},
            {"Sapiens", "Yuval Harari", "9780062316097", "History", true},
        };
        for (const S& x : samples) {
            int id = 0;
            if (db_add_book(g_db, x.t, x.a, x.i, x.c, id) && !x.avail) {
                db_update_book_status(g_db, id, "borrowed");
            }
        }
        db_load_books(g_db, rows);
    }
    g_books.clear();
    for (const DbBook& r : rows) {
        Book b;
        b.id = r.id; b.title = r.title; b.author = r.author;
        b.isbn = r.isbn; b.category = r.category; b.is_available = r.is_available;
        g_books.push_back(b);
    }
    std::cout << "Loaded " << g_books.size() << " book(s) from the database.\n";
}

static void loadSampleBooks() {
    addBookToList("Clean Code", "Robert Martin", "9780132350884", "Technology");
    addBookToList("The Hobbit", "J.R.R. Tolkien", "9780547928227", "Fiction");
    addBookToList("A Brief History of Time", "Stephen Hawking", "9780553380163", "Science", false);
    addBookToList("Sapiens", "Yuval Harari", "9780062316097", "History");
}

// --------------------------------------------------------------- helpers ----
static std::string trim(const std::string& s) {
    std::size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    std::size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

static std::string urlDecode(const std::string& s) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '+') {
            out += ' ';
        } else if (s[i] == '%' && i + 2 < s.size() &&
                   std::isxdigit(static_cast<unsigned char>(s[i + 1])) &&
                   std::isxdigit(static_cast<unsigned char>(s[i + 2]))) {
            out += static_cast<char>(std::stoi(s.substr(i + 1, 2), nullptr, 16));
            i += 2;
        } else {
            out += s[i];
        }
    }
    return out;
}

// "a=1&b=two" -> { a:"1", b:"two" }
static std::map<std::string, std::string> parseQuery(const std::string& q) {
    std::map<std::string, std::string> result;
    std::stringstream ss(q);
    std::string pair;
    while (std::getline(ss, pair, '&')) {
        std::size_t eq = pair.find('=');
        if (eq == std::string::npos) {
            result[urlDecode(pair)] = "";
        } else {
            result[urlDecode(pair.substr(0, eq))] = urlDecode(pair.substr(eq + 1));
        }
    }
    return result;
}

// Reads the text value of "key" from a flat JSON object like {"title":"Hi"}.
static std::string jsonGetString(const std::string& json, const std::string& key) {
    const std::string needle = "\"" + key + "\"";
    std::size_t pos = 0;
    while ((pos = json.find(needle, pos)) != std::string::npos) {
        std::size_t afterKey = pos + needle.size();
        while (afterKey < json.size() && std::isspace(static_cast<unsigned char>(json[afterKey]))) {
            ++afterKey;
        }
        if (afterKey >= json.size() || json[afterKey] != ':') {
            pos = afterKey;
            continue;
        }

        std::size_t valStart = afterKey + 1;
        while (valStart < json.size() && std::isspace(static_cast<unsigned char>(json[valStart]))) {
            ++valStart;
        }
        if (valStart >= json.size() || json[valStart] != '"') {
            return "";
        }

        std::string out;
        for (std::size_t i = valStart + 1; i < json.size(); ++i) {
            char c = json[i];
            if (c == '\\' && i + 1 < json.size()) {
                char next = json[++i];
                switch (next) {
                    case '"':  out += '"'; break;
                    case '\\': out += '\\'; break;
                    case '/':  out += '/'; break;
                    case 'b':  out += '\b'; break;
                    case 'f':  out += '\f'; break;
                    case 'n':  out += '\n'; break;
                    case 'r':  out += '\r'; break;
                    case 't':  out += '\t'; break;
                    default:   out += next; break;
                }
            } else if (c == '"') {
                return out;
            } else {
                out += c;
            }
        }
        return "";
    }
    return "";
}

static std::string jsonEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (unsigned char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[7];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += static_cast<char>(c);
                }
                break;
        }
    }
    return out;
}

static std::string bookToJson(const Book& b) {
    std::ostringstream oss;
    oss << "{"
        << "\"id\":" << b.id << ","
        << "\"title\":\"" << jsonEscape(b.title) << "\","
        << "\"author\":\"" << jsonEscape(b.author) << "\","
        << "\"isbn\":\"" << jsonEscape(b.isbn) << "\","
        << "\"category\":\"" << jsonEscape(b.category) << "\","
        << "\"is_available\":" << (b.is_available ? "true" : "false")
        << "}";
    return oss.str();
}

static std::string booksToJson(const std::vector<Book>& books) {
    std::ostringstream oss;
    oss << "[";
    for (std::size_t i = 0; i < books.size(); ++i) {
        if (i > 0) oss << ",";
        oss << bookToJson(books[i]);
    }
    oss << "]";
    return oss.str();
}

static std::string getMimeType(const std::string& path) {
    auto endsWith = [&](const std::string& ext) {
        return path.size() >= ext.size() &&
               toLowerCase(path.substr(path.size() - ext.size())) == ext;
    };
    if (endsWith(".html") || endsWith(".htm")) return "text/html; charset=utf-8";
    if (endsWith(".css")) return "text/css; charset=utf-8";
    if (endsWith(".js")) return "application/javascript; charset=utf-8";
    if (endsWith(".json")) return "application/json; charset=utf-8";
    if (endsWith(".svg")) return "image/svg+xml";
    if (endsWith(".png")) return "image/png";
    if (endsWith(".jpg") || endsWith(".jpeg")) return "image/jpeg";
    if (endsWith(".ico")) return "image/x-icon";
    return "application/octet-stream";
}

static bool readFileBytes(const std::string& filepath, std::string& content) {
    std::ifstream file(filepath, std::ios::in | std::ios::binary);
    if (!file.is_open()) return false;
    std::ostringstream oss;
    oss << file.rdbuf();
    content = oss.str();
    return true;
}

static bool parsePositiveInt(const std::string& s, int& out) {
    if (s.empty()) return false;
    for (unsigned char c : s) {
        if (!std::isdigit(c)) return false;
    }
    try {
        out = std::stoi(s);
        return out > 0;
    } catch (...) {
        return false;
    }
}

// ------------------------------------------------------------------ HTTP ----
static void sendResponse(SocketHandle client, int statusCode, const std::string& statusText,
                         const std::string& contentType, const std::string& body,
                         const std::string& extraHeaders = "") {
    std::ostringstream res;
    res << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n"
        << "Content-Type: " << contentType << "\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Connection: close\r\n"
        << extraHeaders
        << "\r\n"
        << body;

    const std::string raw = res.str();
    std::size_t totalSent = 0;
    while (totalSent < raw.size()) {
        int sent = send(client, raw.data() + totalSent,
                        static_cast<int>(raw.size() - totalSent), 0);
        if (sent <= 0) break;
        totalSent += static_cast<std::size_t>(sent);
    }
}

static void sendJsonError(SocketHandle client, int statusCode, const std::string& statusText,
                          const std::string& message) {
    sendResponse(client, statusCode, statusText, "application/json; charset=utf-8",
                 "{\"error\":\"" + jsonEscape(message) + "\"}");
}

static bool isSafePath(const std::string& path) {
    if (path.find("..") != std::string::npos) return false;
    if (path.find('\\') != std::string::npos) return false;
    if (path.find('\0') != std::string::npos) return false;
    return true;
}

static void handleClient(SocketHandle client) {
    std::string request;
    char buffer[4096];
    std::size_t headerEnd = std::string::npos;

    while ((headerEnd = request.find("\r\n\r\n")) == std::string::npos) {
        int n = recv(client, buffer, sizeof(buffer), 0);
        if (n <= 0) return;
        request.append(buffer, static_cast<std::size_t>(n));
        if (request.size() > 65536) {
            sendJsonError(client, 431, "Request Header Fields Too Large", "Headers too large.");
            return;
        }
    }

    const std::string headerBlock = request.substr(0, headerEnd);
    std::string body = request.substr(headerEnd + 4);

    std::istringstream headerStream(headerBlock);
    std::string requestLine;
    if (!std::getline(headerStream, requestLine)) return;
    if (!requestLine.empty() && requestLine.back() == '\r') requestLine.pop_back();

    std::istringstream lineStream(requestLine);
    std::string method, target, version;
    lineStream >> method >> target >> version;
    if (method.empty() || target.empty()) {
        sendJsonError(client, 400, "Bad Request", "Malformed HTTP request.");
        return;
    }

    std::size_t contentLength = 0;
    std::string headerLine;
    while (std::getline(headerStream, headerLine)) {
        if (!headerLine.empty() && headerLine.back() == '\r') headerLine.pop_back();
        std::size_t colon = headerLine.find(':');
        if (colon == std::string::npos) continue;
        std::string name = toLowerCase(trim(headerLine.substr(0, colon)));
        std::string val = trim(headerLine.substr(colon + 1));
        if (name == "content-length") {
            try {
                contentLength = static_cast<std::size_t>(std::stoul(val));
            } catch (...) {
                contentLength = 0;
            }
        }
    }

    if (contentLength > 1048576) {
        sendJsonError(client, 413, "Payload Too Large", "Request body too large.");
        return;
    }

    while (body.size() < contentLength) {
        int n = recv(client, buffer, sizeof(buffer), 0);
        if (n <= 0) break;
        body.append(buffer, static_cast<std::size_t>(n));
    }
    if (body.size() > contentLength) {
        body.resize(contentLength);
    }

    std::string path = target;
    std::string queryString;
    std::size_t qpos = target.find('?');
    if (qpos != std::string::npos) {
        path = target.substr(0, qpos);
        queryString = target.substr(qpos + 1);
    }

    if (!isSafePath(path)) {
        sendJsonError(client, 403, "Forbidden", "Invalid path.");
        return;
    }

    // ---- API routes ----
    if (path == "/api/books") {
        if (method == "GET") {
            auto params = parseQuery(queryString);
            const std::string query = params.count("search") ? params["search"] : "";
            const std::string category = params.count("category") ? params["category"] : "";
            std::vector<Book> results = searchBooks(g_books, query, category);
            sendResponse(client, 200, "OK", "application/json; charset=utf-8", booksToJson(results));
            return;
        }
        if (method == "POST") {
            const std::string title = trim(jsonGetString(body, "title"));
            const std::string author = trim(jsonGetString(body, "author"));
            const std::string category = trim(jsonGetString(body, "category"));
            const std::string isbn = trim(jsonGetString(body, "isbn"));

            if (title.empty() || author.empty() || category.empty() || isbn.empty()) {
                sendJsonError(client, 400, "Bad Request",
                              "All fields (title, author, category, isbn) are required.");
                return;
            }

            if (g_db) {
                int newId = 0;
                if (!db_add_book(g_db, title, author, isbn, category, newId)) {
                    sendJsonError(client, 500, "Internal Server Error",
                                  "Could not save the book (duplicate ISBN or database error).");
                    return;
                }
                Book b;
                b.id = newId; b.title = title; b.author = author;
                b.isbn = isbn; b.category = category; b.is_available = true;
                g_books.push_back(b);
            } else {
                addBookToList(title, author, isbn, category, true);
            }
            const Book& added = g_books.back();
            sendResponse(client, 201, "Created", "application/json; charset=utf-8",
                         "{\"message\":\"Book added successfully.\",\"book\":" +
                             bookToJson(added) + "}");
            return;
        }
        sendJsonError(client, 405, "Method Not Allowed", "Unsupported method for /api/books.");
        return;
    }

    const std::string apiPrefix = "/api/books/";
    if (path.rfind(apiPrefix, 0) == 0) {
        std::string rest = path.substr(apiPrefix.size());
        const std::string toggleSuffix = "/toggle";

        if (rest.size() > toggleSuffix.size() &&
            rest.compare(rest.size() - toggleSuffix.size(), toggleSuffix.size(), toggleSuffix) == 0) {
            if (method != "POST" && method != "PATCH") {
                sendJsonError(client, 405, "Method Not Allowed", "Use POST or PATCH to toggle status.");
                return;
            }
            int id = 0;
            if (!parsePositiveInt(rest.substr(0, rest.size() - toggleSuffix.size()), id)) {
                sendJsonError(client, 400, "Bad Request", "Invalid book ID.");
                return;
            }
            for (Book& b : g_books) {
                if (b.id == id) {
                    b.is_available = !b.is_available;
                    db_update_book_status(g_db, b.id, b.is_available ? "available" : "borrowed"); // ADDED: update status in MySQL library_db
                    sendResponse(client, 200, "OK", "application/json; charset=utf-8",
                                 "{\"message\":\"Book status updated.\",\"book\":" +
                                     bookToJson(b) + "}");
                    return;
                }
            }
            sendJsonError(client, 404, "Not Found", "Book not found.");
            return;
        }

        if (method == "DELETE") {
            int id = 0;
            if (!parsePositiveInt(rest, id)) {
                sendJsonError(client, 400, "Bad Request", "Invalid book ID.");
                return;
            }
            for (auto it = g_books.begin(); it != g_books.end(); ++it) {
                if (it->id == id) {
                    db_delete_book(g_db, it->id); // ADDED: remove book from MySQL library_db
                    g_books.erase(it);
                    sendResponse(client, 200, "OK", "application/json; charset=utf-8",
                                 "{\"message\":\"Book deleted successfully.\"}");
                    return;
                }
            }
            sendJsonError(client, 404, "Not Found", "Book not found.");
            return;
        }

        sendJsonError(client, 404, "Not Found", "Unknown API endpoint.");
        return;
    }

    // ---- Page & static asset routes (all served from frontend/) ----
    if (method != "GET") {
        sendJsonError(client, 405, "Method Not Allowed", "Only GET is supported for pages.");
        return;
    }

    std::string diskPath;
    if (path == "/") {
        diskPath = "frontend/index.html";
    } else if (path.rfind("/frontend/", 0) == 0) {
        diskPath = path.substr(1);
    } else {
        diskPath = "frontend" + path;
    }

    std::string content;
    if (!readFileBytes(diskPath, content)) {
        sendResponse(client, 404, "Not Found", "text/plain; charset=utf-8", "404 Not Found");
        return;
    }

    sendResponse(client, 200, "OK", getMimeType(diskPath), content);
}

// ----------------------------------------------------------------- tests ----
static int runTests() {
    std::vector<Book> books = {
        {1, "Clean Code", "Robert Martin", "9780132350884", "Technology", true},
        {2, "The Hobbit", "J.R.R. Tolkien", "9780547928227", "Fiction", true},
        {3, "A Brief History of Time", "Stephen Hawking", "9780553380163", "Science", false},
        {4, "Sapiens", "Yuval Harari", "9780062316097", "History", true}
    };

    assert(searchBooks(books, "", "").size() == 4);

    auto titleMatch = searchBooks(books, "clean", "");
    assert(titleMatch.size() == 1 && titleMatch[0].id == 1);

    auto authorMatch = searchBooks(books, "TOLKIEN", "");
    assert(authorMatch.size() == 1 && authorMatch[0].id == 2);

    auto isbnMatch = searchBooks(books, "9780553", "");
    assert(isbnMatch.size() == 1 && isbnMatch[0].id == 3);

    auto categoryMatch = searchBooks(books, "", "history");
    assert(categoryMatch.size() == 1 && categoryMatch[0].id == 4);

    assert(searchBooks(books, "Clean", "Technology").size() == 1);
    assert(searchBooks(books, "Clean", "Fiction").empty());
    assert(searchBooks(books, "nonexistent", "").empty());

    assert(jsonGetString("{\"title\":\"Clean \\\"Code\\\"\"}", "title") == "Clean \"Code\"");

    std::cout << "All backend tests passed.\n";
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) == "--test") {
        return runTests();
    }

    g_db = db_connect(); // ADDED: connect to MySQL library_db on startup
    if (!g_db) { // ADDED: warn if DB connection fails without crashing server
        std::cerr << "Warning: Could not connect to MySQL database library_db.\n";// ADDED
    } else {// ADDED
        std::cout << "Connected to MySQL database: library_db\n";// ADDED
    }// ADDED

    int port = 8080;
    if (argc > 1) {
        int parsed = std::atoi(argv[1]);
        if (parsed > 0 && parsed <= 65535) {
            port = parsed;
        }
    }

#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed.\n";
        db_disconnect(g_db); // ADDED: close MySQL connection on early exit
        return 1;
    }
#else
    signal(SIGPIPE, SIG_IGN);
#endif

    loadBooksFromDb();

    SocketHandle serverSock = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSock == INVALID_SOCK) {
        std::cerr << "Failed to create socket.\n";
#ifdef _WIN32
        WSACleanup();
#endif
        db_disconnect(g_db);
        return 1;
    }

    int opt = 1;
    setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR,
               reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(static_cast<unsigned short>(port));

    if (bind(serverSock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        std::cerr << "Failed to bind to port " << port << ".\n";
        closeSocket(serverSock);
#ifdef _WIN32
        WSACleanup();
#endif
        db_disconnect(g_db);
        return 1;
    }

    if (listen(serverSock, 16) != 0) {
        std::cerr << "Failed to listen on port " << port << ".\n";
        closeSocket(serverSock);
#ifdef _WIN32
        WSACleanup();
#endif
        db_disconnect(g_db);
        return 1;
    }

    std::cout << "Library Management System server running on http://localhost:" << port << "\n";

    while (true) {
        SocketHandle client = accept(serverSock, nullptr, nullptr);
        if (client == INVALID_SOCK) continue;
        handleClient(client);
        closeSocket(client);
    }

    closeSocket(serverSock);
#ifdef _WIN32
    WSACleanup();
#endif
    db_disconnect(g_db); // ADDED: close MySQL connection on normal shutdown
    return 0;
}