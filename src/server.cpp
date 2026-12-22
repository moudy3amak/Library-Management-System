// Library Management System: C++ HTTP backend with MySQL book persistence.
//
//  * Serves the web pages from the `frontend/` folder.
//  * GET    /api/books?search=...&category=...   -> list / search books (JSON)
//  * POST   /api/books  {title,author,category,isbn} -> add a book
//  * POST   /api/books/<id>/toggle               -> toggle Available / Borrowed
//  * DELETE /api/books/<id>                      -> remove a book
//  * POST   /api/auth/register                    -> register a user
//  * GET    /api/users/<id>/profile               -> get a user profile
//  * PUT    /api/users/<id>/profile               -> update a user profile
//
// Book records are loaded from and saved to MySQL; the vector is the in-memory
// working copy used by the HTTP handlers.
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
#include <array>
#include <cassert>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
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
    int reserved_by = 0;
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
        b.reserved_by = r.reserved_by;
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

// ------------------------------------------------------------ user model ----
struct User {
    int id;
    std::string full_name;
    std::string email;
    std::string password_hash;
    std::string role;
    std::string phone;
    std::string bio;
};

static std::vector<User> g_users;
static int g_nextUserId = 1;

// ---------------------------------------------------------- sessions ----
struct Session {
    std::string token;
    int user_id;
};

static std::vector<Session> g_sessions;

static std::string generateSessionToken() {
    static constexpr char chars[] = "0123456789abcdef";

    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::uniform_int_distribution<std::uint64_t> dist;

    std::string token;

    for (int i = 0; i < 4; ++i) {
        std::uint64_t value = dist(gen);

        for (int j = 0; j < 16; ++j) {
            token += chars[(value >> (j * 4)) & 0x0f];
        }
    }

    return token;
}

static void createSession(const std::string& token, int userId) {
    g_sessions.push_back({token, userId});
}

static Session* findSessionByToken(const std::string& token) {
    for (Session& session : g_sessions) {
        if (session.token == token) {
            return &session;
        }
    }
    return nullptr;
}

static bool removeSessionByToken(const std::string& token) {
    auto it = std::remove_if(
        g_sessions.begin(),
        g_sessions.end(),
        [&token](const Session& session) {
            return session.token == token;
        }
    );

    if (it == g_sessions.end()) {
        return false;
    }

    g_sessions.erase(it, g_sessions.end());
    return true;
}

static std::string getBearerToken(const std::string& authorizationHeader) {
    const std::string prefix = "Bearer ";

    if (authorizationHeader.rfind(prefix, 0) != 0) {
        return "";
    }

    return trim(authorizationHeader.substr(prefix.size()));
}
static std::uint32_t sha256RightRotate(std::uint32_t value, unsigned int shift) {
    return (value >> shift) | (value << (32u - shift));
}

static std::string sha256Hex(const std::string& input) {
    static constexpr std::array<std::uint32_t, 64> K = {
        0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
        0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
        0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
        0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
        0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
        0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
        0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
        0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
        0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
        0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
        0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
        0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
        0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
        0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
        0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
        0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
    };

    std::uint32_t h[8] = {
        0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
        0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u
    };

    std::vector<std::uint8_t> data(input.begin(), input.end());
    const std::uint64_t bitLen = static_cast<std::uint64_t>(data.size()) * 8u;
    data.push_back(0x80u);
    while ((data.size() % 64u) != 56u) {
        data.push_back(0x00u);
    }
    for (int i = 7; i >= 0; --i) {
        data.push_back(static_cast<std::uint8_t>((bitLen >> (i * 8)) & 0xffu));
    }

    for (std::size_t chunk = 0; chunk < data.size(); chunk += 64u) {
        std::uint32_t w[64] = {};
        for (int i = 0; i < 16; ++i) {
            const std::size_t idx = chunk + static_cast<std::size_t>(i) * 4u;
            w[i] = (static_cast<std::uint32_t>(data[idx]) << 24u) |
                   (static_cast<std::uint32_t>(data[idx + 1]) << 16u) |
                   (static_cast<std::uint32_t>(data[idx + 2]) << 8u) |
                   (static_cast<std::uint32_t>(data[idx + 3]));
        }
        for (int i = 16; i < 64; ++i) {
            const std::uint32_t s0 = sha256RightRotate(w[i - 15], 7u) ^
                                     sha256RightRotate(w[i - 15], 18u) ^
                                     (w[i - 15] >> 3u);
            const std::uint32_t s1 = sha256RightRotate(w[i - 2], 17u) ^
                                     sha256RightRotate(w[i - 2], 19u) ^
                                     (w[i - 2] >> 10u);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }

        std::uint32_t a = h[0], b = h[1], c = h[2], d = h[3];
        std::uint32_t e = h[4], f = h[5], g = h[6], hh = h[7];

        for (int i = 0; i < 64; ++i) {
            const std::uint32_t S1 = sha256RightRotate(e, 6u) ^
                                     sha256RightRotate(e, 11u) ^
                                     sha256RightRotate(e, 25u);
            const std::uint32_t ch = (e & f) ^ ((~e) & g);
            const std::uint32_t temp1 = hh + S1 + ch + K[i] + w[i];
            const std::uint32_t S0 = sha256RightRotate(a, 2u) ^
                                     sha256RightRotate(a, 13u) ^
                                     sha256RightRotate(a, 22u);
            const std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            const std::uint32_t temp2 = S0 + maj;

            hh = g;
            g = f;
            f = e;
            e = d + temp1;
            d = c;
            c = b;
            b = a;
            a = temp1 + temp2;
        }

        h[0] += a; h[1] += b; h[2] += c; h[3] += d;
        h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }

    static constexpr char hexDigits[] = "0123456789abcdef";
    std::string digest;
    digest.reserve(64);
    for (int i = 0; i < 8; ++i) {
        for (int shift = 28; shift >= 0; shift -= 4) {
            digest += hexDigits[(h[i] >> shift) & 0x0fu];
        }
    }
    return digest;
}

static std::string generateSalt() {
    static constexpr char hexDigits[] = "0123456789abcdef";
    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::uniform_int_distribution<std::uint64_t> dist;
    const std::uint64_t part = dist(gen);
    std::string salt;
    salt.reserve(16);
    for (int shift = 60; shift >= 0; shift -= 4) {
        salt += hexDigits[(part >> shift) & 0x0fu];
    }
    return salt;
}

static std::string hashPassword(const std::string& password, const std::string& salt = "") {
    const std::string activeSalt = salt.empty() ? generateSalt() : salt;
    return activeSalt + "$" + sha256Hex(activeSalt + ":" + password);
}

static bool verifyPassword(const std::string& password, const std::string& storedHash) {
    const std::size_t sep = storedHash.find('$');
    if (sep == std::string::npos) return false;
    const std::string salt = storedHash.substr(0, sep);
    const std::string expected = storedHash.substr(sep + 1);
    const std::string actual = sha256Hex(salt + ":" + password);
    if (actual.size() != expected.size()) return false;
    unsigned char diff = 0;
    for (std::size_t i = 0; i < actual.size(); ++i) {
        diff |= static_cast<unsigned char>(actual[i] ^ expected[i]);
    }
    return diff == 0;
}

static bool isValidEmail(const std::string& email) {
    if (email.empty() || email.size() > 120) return false;
    for (unsigned char c : email) {
        if (std::isspace(c)) return false;
    }
    const std::size_t at = email.find('@');
    if (at == std::string::npos || at == 0 || at != email.rfind('@')) return false;
    const std::string domain = email.substr(at + 1);
    if (domain.size() < 3) return false;
    const std::size_t dot = domain.find('.');
    if (dot == std::string::npos || dot == 0 || domain.back() == '.') return false;
    if (domain.find("..") != std::string::npos) return false;
    return true;
}

static bool isValidPassword(const std::string& password) {
    return password.size() >= 6 && password.size() <= 128;
}

static int registerUser(std::vector<User>& users, int& nextId,
                        const std::string& rawName, const std::string& rawEmail,
                        const std::string& password, const std::string& rawPhone,
                        const std::string& rawBio, User& outUser, std::string& outError) {
    const std::string fullName = trim(rawName);
    const std::string email = toLowerCase(trim(rawEmail));
    const std::string phone = trim(rawPhone);
    const std::string bio = trim(rawBio);

    if (fullName.empty() || email.empty() || password.empty()) {
        outError = "Full name, email, and password are required.";
        return 400;
    }
    if (fullName.size() < 2 || fullName.size() > 80) {
        outError = "Full name must be between 2 and 80 characters.";
        return 400;
    }
    if (!isValidEmail(email)) {
        outError = "Please enter a valid email address.";
        return 400;
    }
    if (!isValidPassword(password)) {
        outError = "Password must be at least 6 characters long.";
        return 400;
    }
    if (phone.size() > 30) {
        outError = "Phone number must be 30 characters or fewer.";
        return 400;
    }
    if (bio.size() > 300) {
        outError = "Bio must be 300 characters or fewer.";
        return 400;
    }

    for (const User& existing : users) {
        if (toLowerCase(existing.email) == email) {
            outError = "An account with this email already exists.";
            return 409;
        }
    }

    User u;
    u.id = nextId++;
    u.full_name = fullName;
    u.email = email;
    u.password_hash = hashPassword(password);
    u.role = "Member";
    u.phone = phone;
    u.bio = bio;
    users.push_back(u);
    outUser = u;
    return 201;
}

static void loadSampleUsers() {
    User dummy;
    std::string err;
    registerUser(g_users, g_nextUserId, "Alice Reader", "alice@library.local",
                 "library123", "+20-100-555-0101",
                 "Avid sci-fi and software engineering reader.", dummy, err);
}

static User* findUserById(std::vector<User>& users, int id) {
    for (User& u : users) {
        if (u.id == id) return &u;
    }
    return nullptr;
}

static int updateUserProfile(std::vector<User>& users, int id,
                             const std::string& rawName, const std::string& rawEmail,
                             const std::string& rawPhone, const std::string& rawBio,
                             const std::string& currentPassword,
                             const std::string& newPassword,
                             User& outUser, std::string& outError) {
    User* target = findUserById(users, id);
    if (!target) {
        outError = "User not found.";
        return 404;
    }

    const std::string fullName = trim(rawName);
    const std::string email = toLowerCase(trim(rawEmail));
    const std::string phone = trim(rawPhone);
    const std::string bio = trim(rawBio);

    if (fullName.empty() || email.empty()) {
        outError = "Full name and email are required.";
        return 400;
    }
    if (fullName.size() < 2 || fullName.size() > 80) {
        outError = "Full name must be between 2 and 80 characters.";
        return 400;
    }
    if (!isValidEmail(email)) {
        outError = "Please enter a valid email address.";
        return 400;
    }
    if (phone.size() > 30) {
        outError = "Phone number must be 30 characters or fewer.";
        return 400;
    }
    if (bio.size() > 300) {
        outError = "Bio must be 300 characters or fewer.";
        return 400;
    }

    for (const User& existing : users) {
        if (existing.id != id && toLowerCase(existing.email) == email) {
            outError = "Another account is already using this email.";
            return 409;
        }
    }

    if (!newPassword.empty()) {
        if (currentPassword.empty()) {
            outError = "Current password is required to set a new password.";
            return 400;
        }
        if (!verifyPassword(currentPassword, target->password_hash)) {
            outError = "Current password is incorrect.";
            return 401;
        }
        if (!isValidPassword(newPassword)) {
            outError = "New password must be at least 6 characters long.";
            return 400;
        }
        target->password_hash = hashPassword(newPassword);
    }

    target->full_name = fullName;
    target->email = email;
    target->phone = phone;
    target->bio = bio;
    outUser = *target;
    return 200;
}

// ------------------------------------------------------ user storage ----
static DbUser toDbUser(const User& u) {
    return {u.id, u.full_name, u.email, u.password_hash, u.role, u.phone, u.bio};
}

// Saves a new user and takes the database id. Does nothing without MySQL.
static bool saveNewUser(User& u) {
    if (!g_db) return true;
    int newId = 0;
    if (!db_add_user(g_db, toDbUser(u), newId)) return false;
    u.id = newId;
    return true;
}

static void loadUsersFromDb() {
    std::vector<DbUser> rows;
    if (!g_db || !db_init_users(g_db) || !db_load_users(g_db, rows)) {
        std::cerr << "Users are kept in memory only (NOT saved).\n";
        loadSampleUsers();
        return;
    }
    if (rows.empty()) {
        loadSampleUsers();
        for (User& u : g_users) saveNewUser(u);
        return;
    }
    for (const DbUser& r : rows) {
        g_users.push_back({r.id, r.full_name, r.email, r.password_hash, r.role, r.phone, r.bio});
    }
}

// Creates the first admin from ADMIN_EMAIL / ADMIN_PASSWORD if there is none.
static void ensureAdmin() {
    for (const User& u : g_users) {
        if (u.role == "Admin") return;
    }
    const char* email = std::getenv("ADMIN_EMAIL");
    const char* password = std::getenv("ADMIN_PASSWORD");
    if (!email || !*email || !password || !*password) {
        std::cerr << "No admin yet: set ADMIN_EMAIL and ADMIN_PASSWORD.\n";
        return;
    }
    User created;
    std::string error;
    if (registerUser(g_users, g_nextUserId, "Library Admin", email, password,
                     "", "", created, error) != 201) {
        std::cerr << "Could not create the admin: " << error << "\n";
        return;
    }
    g_users.back().role = "Admin";
    if (!saveNewUser(g_users.back())) g_users.pop_back();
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
        << "\"is_available\":" << (b.is_available ? "true" : "false") << ","
        << "\"reserved_by\":" << b.reserved_by << ","
        << "\"is_reserved\":" << (b.reserved_by != 0 ? "true" : "false")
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

static std::string userToJson(const User& u) {
    std::ostringstream oss;
    oss << "{"
        << "\"id\":" << u.id << ","
        << "\"full_name\":\"" << jsonEscape(u.full_name) << "\","
        << "\"email\":\"" << jsonEscape(u.email) << "\","
        << "\"role\":\"" << jsonEscape(u.role) << "\","
        << "\"phone\":\"" << jsonEscape(u.phone) << "\","
        << "\"bio\":\"" << jsonEscape(u.bio) << "\""
        << "}";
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

// Returns the logged-in user, or sends a 401 and returns nullptr.
static User* requireUser(SocketHandle client, const std::string& authorizationHeader) {
    Session* session = findSessionByToken(getBearerToken(authorizationHeader));
    User* user = session ? findUserById(g_users, session->user_id) : nullptr;
    if (!user) sendJsonError(client, 401, "Unauthorized", "Please log in.");
    return user;
}

static bool requireStaff(SocketHandle client, const std::string& authorizationHeader) {
    User* me = requireUser(client, authorizationHeader);
    if (!me) return false;
    if (me->role != "Admin" && me->role != "Librarian") {
        sendJsonError(client, 403, "Forbidden", "Only librarians and admins can manage books.");
        return false;
    }
    return true;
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
std::string authorizationHeader;
std::string headerLine;

while (std::getline(headerStream, headerLine)) {
    if (!headerLine.empty() && headerLine.back() == '\r') {
        headerLine.pop_back();
    }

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
    } else if (name == "authorization") {
        authorizationHeader = val;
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

   
    
if (path == "/api/auth/login") {
  if (method != "POST") {
      sendJsonError(client, 405, "Method Not Allowed",
          "Use POST to log in.");
      return;
  }
    std::string email = toLowerCase(trim(jsonGetString(body, "email")));
std::string password = jsonGetString(body, "password");

    std::transform(email.begin(), email.end(), email.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    auto userIt = std::find_if(g_users.begin(), g_users.end(),
        [&](const User& user) {
            std::string userEmail = user.email;
            std::transform(userEmail.begin(), userEmail.end(), userEmail.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return userEmail == email;
        });

    if (userIt == g_users.end() ||
        !verifyPassword(password, userIt->password_hash)) {
        sendJsonError(client, 401, "Unauthorized",
              "Invalid email or password.");
        return;
    }

    std::string token = generateSessionToken();
    createSession(token, userIt->id);

    std::string response =
        "{\"message\":\"Login successful\","
        "\"token\":\"" + jsonEscape(token) + "\","
        "\"user\":" + userToJson(*userIt) + "}";

    sendResponse(client, 200, "OK",
             "application/json; charset=utf-8", response);
    return;
}

    
    
    
    if (path == "/api/auth/me") {
        User* me = requireUser(client, authorizationHeader);
        if (!me) return;
        sendResponse(client, 200, "OK", "application/json; charset=utf-8",
                     "{\"user\":" + userToJson(*me) + "}");
        return;
    }

    // ---- API routes ----
    if (path == "/api/auth/register") {
        if (method != "POST") {
            sendJsonError(client, 405, "Method Not Allowed",
                          "Use POST to register.");
            return;
        }
        const std::string fullName = jsonGetString(body, "full_name");
        const std::string email = jsonGetString(body, "email");
        const std::string password = jsonGetString(body, "password");
        const std::string phone = jsonGetString(body, "phone");
        const std::string bio = jsonGetString(body, "bio");

        User created;
        std::string error;
        const int status = registerUser(g_users, g_nextUserId, fullName, email,
                                        password, phone, bio, created, error);
        if (status != 201) {
            const std::string statusText = (status == 409) ? "Conflict" : "Bad Request";
            sendJsonError(client, status, statusText, error);
            return;
        }
        if (!saveNewUser(g_users.back())) {
            g_users.pop_back();
            sendJsonError(client, 500, "Internal Server Error", "Could not save the account.");
            return;
        }
        created = g_users.back();
        sendResponse(client, 201, "Created", "application/json; charset=utf-8",
                     "{\"message\":\"Account registered successfully.\",\"user\":" +
                         userToJson(created) + "}");
        return;
    }

    // ---- Admin: user management ----
    const std::string adminUsers = "/api/admin/users";
    if (path == adminUsers || path.rfind(adminUsers + "/", 0) == 0) {
        User* me = requireUser(client, authorizationHeader);
        if (!me) return;
        if (me->role != "Admin") {
            sendJsonError(client, 403, "Forbidden", "Admins only.");
            return;
        }

        if (path == adminUsers && method == "GET") {
            std::string list;
            for (const User& u : g_users) {
                if (!list.empty()) list += ",";
                list += userToJson(u);
            }
            sendResponse(client, 200, "OK", "application/json; charset=utf-8",
                         "{\"users\":[" + list + "]}");
            return;
        }

        std::string rest = path.size() > adminUsers.size() ? path.substr(adminUsers.size() + 1) : "";
        const std::string roleSuffix = "/role";
        const bool isRole = rest.size() > roleSuffix.size() &&
            rest.compare(rest.size() - roleSuffix.size(), roleSuffix.size(), roleSuffix) == 0;
        if (isRole) rest.erase(rest.size() - roleSuffix.size());

        int id = 0;
        User* target = parsePositiveInt(rest, id) ? findUserById(g_users, id) : nullptr;
        if (!target) {
            sendJsonError(client, 404, "Not Found", "User not found.");
            return;
        }
        // Blocking self-changes means there is always at least one admin.
        if (target->id == me->id) {
            sendJsonError(client, 409, "Conflict", "You cannot change your own role or delete yourself.");
            return;
        }

        if (isRole && method == "PUT") {
            const std::string role = jsonGetString(body, "role");
            if (role != "Admin" && role != "Librarian" && role != "Member") {
                sendJsonError(client, 400, "Bad Request", "Role must be Admin, Librarian, or Member.");
                return;
            }
            User changed = *target;
            changed.role = role;
            if (g_db && !db_update_user(g_db, toDbUser(changed))) {
                sendJsonError(client, 500, "Internal Server Error", "Could not save the role.");
                return;
            }
            target->role = role;
            sendResponse(client, 200, "OK", "application/json; charset=utf-8",
                         "{\"user\":" + userToJson(*target) + "}");
            return;
        }

        if (!isRole && method == "DELETE") {
            if (g_db && !db_delete_user(g_db, id)) {
                sendJsonError(client, 500, "Internal Server Error", "Could not delete the user.");
                return;
            }
            for (Book& b : g_books) {
                if (b.reserved_by != id) continue;
                b.reserved_by = 0;
                if (g_db) db_set_reservation(g_db, b.id, 0);
            }
            g_sessions.erase(std::remove_if(g_sessions.begin(), g_sessions.end(),
                [id](const Session& s) { return s.user_id == id; }), g_sessions.end());
            g_users.erase(g_users.begin() + (target - g_users.data()));
            sendResponse(client, 200, "OK", "application/json; charset=utf-8",
                         "{\"message\":\"User deleted.\"}");
            return;
        }

        sendJsonError(client, 405, "Method Not Allowed", "Unsupported user operation.");
        return;
    }

    const std::string usersPrefix = "/api/users/";
    if (path.rfind(usersPrefix, 0) == 0) {
        const std::string rest = path.substr(usersPrefix.size());
        const std::string profileSuffix = "/profile";
        if (rest.size() > profileSuffix.size() &&
            rest.compare(rest.size() - profileSuffix.size(), profileSuffix.size(), profileSuffix) == 0) {
            int userId = 0;
            if (!parsePositiveInt(rest.substr(0, rest.size() - profileSuffix.size()), userId)) {
                sendJsonError(client, 400, "Bad Request", "Invalid user ID.");
                return;
            }

            User* me = requireUser(client, authorizationHeader);
            if (!me) return;
            if (me->id != userId) {
                sendJsonError(client, 403, "Forbidden", "You can only access your own profile.");
                return;
            }

            if (method == "GET") {
                User* found = findUserById(g_users, userId);
                if (!found) {
                    sendJsonError(client, 404, "Not Found", "User not found.");
                    return;
                }
                sendResponse(client, 200, "OK", "application/json; charset=utf-8",
                             "{\"user\":" + userToJson(*found) + "}");
                return;
            }

            if (method == "PUT" || method == "PATCH") {
                const std::string fullName = jsonGetString(body, "full_name");
                const std::string email = jsonGetString(body, "email");
                const std::string phone = jsonGetString(body, "phone");
                const std::string bio = jsonGetString(body, "bio");
                const std::string currentPassword = jsonGetString(body, "current_password");
                const std::string newPassword = jsonGetString(body, "new_password");

                User updated;
                std::string error;
                const int status = updateUserProfile(g_users, userId, fullName, email,
                                                     phone, bio, currentPassword, newPassword,
                                                     updated, error);
                if (status != 200) {
                    std::string statusText = "Bad Request";
                    if (status == 401) statusText = "Unauthorized";
                    else if (status == 404) statusText = "Not Found";
                    else if (status == 409) statusText = "Conflict";
                    sendJsonError(client, status, statusText, error);
                    return;
                }
                if (g_db && !db_update_user(g_db, toDbUser(updated))) {
                    sendJsonError(client, 500, "Internal Server Error", "Could not save the profile.");
                    return;
                }

                sendResponse(client, 200, "OK", "application/json; charset=utf-8",
                             "{\"message\":\"Profile updated successfully.\",\"user\":" +
                                 userToJson(updated) + "}");
                return;
            }

            sendJsonError(client, 405, "Method Not Allowed", "Use GET, PUT, or PATCH for profile.");
            return;
        }
    }


    if (path == "/api/auth/logout") {
    if (method != "POST") {
        sendJsonError(client, 405, "Method Not Allowed",
                      "Use POST to log out.");
        return;
    }

    std::string token = getBearerToken(authorizationHeader);

    if (token.empty() || !removeSessionByToken(token)) {
        sendJsonError(client, 401, "Unauthorized",
                      "Invalid or expired session.");
        return;
    }

    sendResponse(client, 200, "OK",
                 "application/json; charset=utf-8",
                 "{\"message\":\"Logout successful.\"}");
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
            if (!requireStaff(client, authorizationHeader)) return;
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

        const std::string reserveSuffix = "/reserve";
        if (rest.size() > reserveSuffix.size() &&
            rest.compare(rest.size() - reserveSuffix.size(), reserveSuffix.size(), reserveSuffix) == 0) {
            if (method != "POST") {
                sendJsonError(client, 405, "Method Not Allowed", "Use POST.");
                return;
            }
            int id = 0;
            if (!parsePositiveInt(rest.substr(0, rest.size() - reserveSuffix.size()), id)) {
                sendJsonError(client, 400, "Bad Request", "Invalid book ID.");
                return;
            }
            User* me = requireUser(client, authorizationHeader);
            if (!me) return;
            const int userId = me->id;
            for (Book& b : g_books) {
                if (b.id != id) continue;
                if (!b.is_available) {
                    sendJsonError(client, 409, "Conflict", "Only available books can be reserved.");
                    return;
                }
                if (b.reserved_by != 0) {
                    sendJsonError(client, 409, "Conflict", "This book is already reserved.");
                    return;
                }
                if (g_db && !db_set_reservation(g_db, b.id, userId)) {
                    sendJsonError(client, 500, "Internal Server Error", "Could not save the reservation.");
                    return;
                }
                b.reserved_by = userId;
                sendResponse(client, 200, "OK", "application/json; charset=utf-8",
                    "{\"message\":\"Book reserved.\",\"book\":" + bookToJson(b) + "}");
                return;
            }
            sendJsonError(client, 404, "Not Found", "Book not found.");
            return;
        }


        const std::string cancelSuffix = "/cancel-reservation";
        if (rest.size() > cancelSuffix.size() &&
            rest.compare(rest.size() - cancelSuffix.size(), cancelSuffix.size(), cancelSuffix) == 0) {
            if (method != "POST") {
                sendJsonError(client, 405, "Method Not Allowed", "Use POST.");
                return;
            }
            int id = 0;
            if (!parsePositiveInt(rest.substr(0, rest.size() - cancelSuffix.size()), id)) {
                sendJsonError(client, 400, "Bad Request", "Invalid book ID.");
                return;
            }
            User* me = requireUser(client, authorizationHeader);
            if (!me) return;
            const int userId = me->id;
            for (Book& b : g_books) {
                if (b.id != id) continue;
                if (b.reserved_by == 0) {
                    sendJsonError(client, 409, "Conflict", "This book is not reserved.");
                    return;
                }
                if (b.reserved_by != userId) {
                    sendJsonError(client, 403, "Forbidden", "Only the user who reserved the book can cancel it.");
                    return;
                }
                if (g_db && !db_set_reservation(g_db, b.id, 0)) {
                    sendJsonError(client, 500, "Internal Server Error", "Could not cancel the reservation.");
                    return;
                }
                b.reserved_by = 0;
                sendResponse(client, 200, "OK", "application/json; charset=utf-8",
                    "{\"message\":\"Reservation cancelled.\",\"book\":" + bookToJson(b) + "}");
                return;
            }
            sendJsonError(client, 404, "Not Found", "Book not found.");
            return;
        }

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
            User* me = requireUser(client, authorizationHeader);
            if (!me) return;
            for (Book& b : g_books) {
                if (b.id == id) {
                    if (b.is_available && b.reserved_by != 0) {
                        if (me->id != b.reserved_by) {
                            sendJsonError(client, 409, "Conflict",
                                "This book is reserved by another user.");
                            return;
                        }
                        b.reserved_by = 0;
                        db_set_reservation(g_db, b.id, 0);
                    }
                    b.is_available = !b.is_available;
                    db_update_book_status(g_db, b.id, b.is_available ? "available" : "borrowed");
                    sendResponse(client, 200, "OK", "application/json; charset=utf-8",
                        "{\"message\":\"Book status updated.\",\"book\":" +
                        bookToJson(b) + "}");
                    return;
                }
            }
            sendJsonError(client, 404, "Not Found", "Book not found.");
            return;
        }

        if (method == "PUT") {
            if (!requireStaff(client, authorizationHeader)) return;
            int id = 0;
            if (!parsePositiveInt(rest, id)) {
                sendJsonError(client, 400, "Bad Request", "Invalid book ID.");
                return;
            }
            const std::string title = trim(jsonGetString(body, "title"));
            const std::string author = trim(jsonGetString(body, "author"));
            const std::string category = trim(jsonGetString(body, "category"));
            const std::string isbn = trim(jsonGetString(body, "isbn"));

            if (title.empty() || author.empty() || category.empty() || isbn.empty()) {
                sendJsonError(client, 400, "Bad Request",
                              "All fields (title, author, category, isbn) are required.");
                return;
            }
            for (Book& b : g_books) {
                if (b.id == id) {
                    if (g_db && !db_update_book(g_db, id, title, author, isbn, category)) {
                        sendJsonError(client, 500, "Internal Server Error",
                                      "Could not update the book in MySQL.");
                        return;
                    }
                    b.title = title;
                    b.author = author;
                    b.category = category;
                    b.isbn = isbn;
                    sendResponse(client, 200, "OK", "application/json; charset=utf-8",
                                 "{\"message\":\"Book updated successfully.\"}");
                    return;
                }
            }
            sendJsonError(client, 404, "Not Found", "Book not found.");
            return;
        }

        if (method == "DELETE") {
            if (!requireStaff(client, authorizationHeader)) return;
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

    // ---- users and authentication ----
    std::vector<User> users;
    int nextId = 1;
    User u;
    std::string err;

    assert(registerUser(users, nextId, "Test User", "Test@Mail.com", "secret1", "", "", u, err) == 201);
    assert(u.role == "Member" && u.email == "test@mail.com");
    assert(u.password_hash.find("secret1") == std::string::npos);
    assert(verifyPassword("secret1", u.password_hash));
    assert(!verifyPassword("wrong", u.password_hash));

    assert(registerUser(users, nextId, "Other", "test@mail.com", "secret1", "", "", u, err) == 409);
    assert(registerUser(users, nextId, "Other", "bad-email", "secret1", "", "", u, err) == 400);
    assert(registerUser(users, nextId, "Other", "a@mail.com", "123", "", "", u, err) == 400);
    assert(registerUser(users, nextId, "", "a@mail.com", "secret1", "", "", u, err) == 400);

    assert(updateUserProfile(users, 1, "New Name", "test@mail.com", "", "", "wrong", "secret2", u, err) == 401);
    assert(updateUserProfile(users, 1, "New Name", "test@mail.com", "", "", "secret1", "secret2", u, err) == 200);
    assert(verifyPassword("secret2", users[0].password_hash));
    assert(updateUserProfile(users, 99, "Nobody", "n@mail.com", "", "", "", "", u, err) == 404);

    createSession("abc", 1);
    assert(findSessionByToken("abc") != nullptr);
    assert(removeSessionByToken("abc"));
    assert(findSessionByToken("abc") == nullptr);
    assert(getBearerToken("Bearer xyz") == "xyz");
    assert(getBearerToken("xyz").empty());

    std::cout << "All backend tests passed.\n";
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) == "--test") {
        return runTests();
    }

    g_db = db_connect();
    if (!g_db) {
        const char* required = std::getenv("MYSQL_REQUIRED");
        if (required && std::string(required) == "1") {
            std::cerr << "MySQL is required but the connection failed. Check MYSQL_HOST, MYSQL_USER, MYSQL_PASS, MYSQL_DB, and MYSQL_PORT.\n";
            return 1;
        }
        std::cerr << "Warning: MySQL connection failed; using temporary in-memory sample books.\n";
    } else {
        std::cout << "Connected to MySQL database.\n";
    }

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
    loadUsersFromDb();
    ensureAdmin();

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
