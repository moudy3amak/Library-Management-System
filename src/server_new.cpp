// Library Management System - Windows C++ HTTP backend
// Compatible with MinGW GCC 6.3 using C++11.
// Build from the project root:
// g++ -std=c++11 src/server_new.cpp -o library_server.exe -lws2_32
// Run:
// .\library_server.exe
//
// Data is stored in memory while the server is running.
// Restarting the server clears books added during that run.

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#pragma comment(lib, "Ws2_32.lib")

struct Book {
    int id;
    std::string title;
    std::string author;
    std::string category;
    std::string isbn;
    bool isAvailable;
};

static std::vector<Book> books;
static int nextBookId = 1;

std::string toLowerCopy(const std::string& value) {
    std::string result = value;
    std::transform(result.begin(), result.end(), result.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

std::string trim(const std::string& value) {
    std::size_t first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    std::size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::string jsonEscape(const std::string& value) {
    std::ostringstream out;
    for (std::size_t i = 0; i < value.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(value[i]);
        switch (c) {
        case '"': out << "\\\""; break;
        case '\\': out << "\\\\"; break;
        case '\b': out << "\\b"; break;
        case '\f': out << "\\f"; break;
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        default:
            if (c < 0x20) {
                const char hex[] = "0123456789abcdef";
                out << "\\u00" << hex[(c >> 4) & 0x0f] << hex[c & 0x0f];
            }
            else {
                out << static_cast<char>(c);
            }
        }
    }
    return out.str();
}

std::string jsonGetString(const std::string& json, const std::string& key) {
    const std::string needle = "\"" + key + "\"";
    std::size_t pos = json.find(needle);
    if (pos == std::string::npos) return "";

    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos) return "";
    ++pos;

    while (pos < json.size() &&
        std::isspace(static_cast<unsigned char>(json[pos]))) {
        ++pos;
    }

    if (pos >= json.size() || json[pos] != '"') return "";
    ++pos;

    std::string result;
    while (pos < json.size()) {
        char c = json[pos++];
        if (c == '"') break;

        if (c == '\\' && pos < json.size()) {
            char escaped = json[pos++];
            switch (escaped) {
            case '"': result += '"'; break;
            case '\\': result += '\\'; break;
            case '/': result += '/'; break;
            case 'b': result += '\b'; break;
            case 'f': result += '\f'; break;
            case 'n': result += '\n'; break;
            case 'r': result += '\r'; break;
            case 't': result += '\t'; break;
            case 'u':
                // Preserve unsupported Unicode escape sequences safely.
                if (pos + 4 <= json.size()) {
                    result += "\\u";
                    result.append(json, pos, 4);
                    pos += 4;
                }
                break;
            default: result += escaped; break;
            }
        }
        else {
            result += c;
        }
    }
    return result;
}

std::string urlDecode(const std::string& value) {
    std::string result;
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '+') {
            result += ' ';
        }
        else if (value[i] == '%' && i + 2 < value.size()) {
            std::string hex = value.substr(i + 1, 2);
            char* end = NULL;
            long number = strtol(hex.c_str(), &end, 16);
            if (end != NULL && *end == '\0') {
                result += static_cast<char>(number);
                i += 2;
            }
            else {
                result += value[i];
            }
        }
        else {
            result += value[i];
        }
    }
    return result;
}

std::map<std::string, std::string> parseQuery(const std::string& query) {
    std::map<std::string, std::string> values;
    std::size_t start = 0;

    while (start < query.size()) {
        std::size_t amp = query.find('&', start);
        std::string pair = query.substr(
            start, amp == std::string::npos ? std::string::npos : amp - start);

        std::size_t equal = pair.find('=');
        if (equal == std::string::npos) {
            values[urlDecode(pair)] = "";
        }
        else {
            values[urlDecode(pair.substr(0, equal))] =
                urlDecode(pair.substr(equal + 1));
        }

        if (amp == std::string::npos) break;
        start = amp + 1;
    }
    return values;
}

bool containsIgnoreCase(const std::string& text, const std::string& search) {
    if (search.empty()) return true;
    return toLowerCopy(text).find(toLowerCopy(search)) != std::string::npos;
}

std::string booksToJson(const std::string& search, const std::string& category) {
    std::ostringstream json;
    json << "[";

    bool first = true;
    for (std::size_t i = 0; i < books.size(); ++i) {
        const Book& book = books[i];

        bool matchesSearch =
            containsIgnoreCase(book.title, search) ||
            containsIgnoreCase(book.author, search) ||
            containsIgnoreCase(book.isbn, search);

        bool allCategories =
            category.empty() ||
            toLowerCopy(category) == "all" ||
            toLowerCopy(category) == "all categories";

        bool matchesCategory =
            allCategories || toLowerCopy(book.category) == toLowerCopy(category);

        if (!matchesSearch || !matchesCategory) continue;

        if (!first) json << ",";
        first = false;

        json << "{"
            << "\"id\":" << book.id << ","
            << "\"title\":\"" << jsonEscape(book.title) << "\","
            << "\"author\":\"" << jsonEscape(book.author) << "\","
            << "\"category\":\"" << jsonEscape(book.category) << "\","
            << "\"isbn\":\"" << jsonEscape(book.isbn) << "\","
            << "\"is_available\":" << (book.isAvailable ? "true" : "false")
            << "}";
    }

    json << "]";
    return json.str();
}

bool sendAll(SOCKET client, const std::string& data) {
    std::size_t sent = 0;
    while (sent < data.size()) {
        int result = send(client, data.c_str() + sent,
            static_cast<int>(data.size() - sent), 0);
        if (result == SOCKET_ERROR || result == 0) return false;
        sent += static_cast<std::size_t>(result);
    }
    return true;
}

void sendResponse(SOCKET client, int statusCode, const std::string& statusText,
    const std::string& contentType, const std::string& body) {
    std::ostringstream response;
    response << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n"
        << "Content-Type: " << contentType << "\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Access-Control-Allow-Origin: *\r\n"
        << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
        << "Access-Control-Allow-Headers: Content-Type\r\n"
        << "Connection: close\r\n"
        << "\r\n"
        << body;
    sendAll(client, response.str());
}

std::string getHeaderValue(const std::string& headers, const std::string& wanted) {
    std::istringstream input(headers);
    std::string line;
    const std::string wantedLower = toLowerCopy(wanted);

    while (std::getline(input, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') {
            line.erase(line.size() - 1);
        }
        std::size_t colon = line.find(':');
        if (colon == std::string::npos) continue;

        if (toLowerCopy(trim(line.substr(0, colon))) == wantedLower) {
            return trim(line.substr(colon + 1));
        }
    }
    return "";
}

bool readHttpRequest(SOCKET client, std::string& request) {
    request.clear();
    char buffer[4096];
    std::size_t headerEnd = std::string::npos;
    std::size_t expectedBodySize = 0;

    while (headerEnd == std::string::npos) {
        int received = recv(client, buffer, sizeof(buffer), 0);
        if (received <= 0) return false;
        request.append(buffer, received);

        if (request.size() > 1024 * 1024) return false;
        headerEnd = request.find("\r\n\r\n");
    }

    std::string headers = request.substr(0, headerEnd);
    std::string lengthText = getHeaderValue(headers, "Content-Length");
    if (!lengthText.empty()) {
        expectedBodySize = static_cast<std::size_t>(strtoul(lengthText.c_str(), NULL, 10));
    }

    std::size_t bodyStart = headerEnd + 4;
    while (request.size() - bodyStart < expectedBodySize) {
        int received = recv(client, buffer, sizeof(buffer), 0);
        if (received <= 0) return false;
        request.append(buffer, received);
        if (request.size() > 2 * 1024 * 1024) return false;
    }

    return true;
}

std::string contentTypeFor(const std::string& path) {
    std::string lower = toLowerCopy(path);
    if (lower.size() >= 5 && lower.substr(lower.size() - 5) == ".html")
        return "text/html; charset=utf-8";
    if (lower.size() >= 4 && lower.substr(lower.size() - 4) == ".css")
        return "text/css; charset=utf-8";
    if (lower.size() >= 3 && lower.substr(lower.size() - 3) == ".js")
        return "application/javascript; charset=utf-8";
    if (lower.size() >= 5 && lower.substr(lower.size() - 5) == ".json")
        return "application/json; charset=utf-8";
    return "text/plain; charset=utf-8";
}

bool readFile(const std::string& path, std::string& content) {
    std::ifstream file(path.c_str(), std::ios::in | std::ios::binary);
    if (!file) return false;

    std::ostringstream buffer;
    buffer << file.rdbuf();
    content = buffer.str();
    return true;
}

bool resolveStaticFile(const std::string& urlPath, std::string& diskPath) {
    // Pages used by the new frontend.
    if (urlPath == "/view_books.html" || urlPath == "/frontend/view_books.html") {
        diskPath = "frontend/view_books.html";
        return true;
    }
    if (urlPath == "/app.js" || urlPath == "/frontend/app.js") {
        diskPath = "frontend/app.js";
        return true;
    }
    if (urlPath == "/sort-books.js" || urlPath == "/frontend/sort-books.js") {
        diskPath = "frontend/sort-books.js";
        return true;
    }
    if (urlPath == "/book-details.js" || urlPath == "/frontend/book-details.js") {
        diskPath = "frontend/book-details.js";
        return true;
    }

    // Explicit route list: no arbitrary filesystem paths are accepted.
    if (urlPath == "/" || urlPath == "/index.html" ||
        urlPath == "/frontend/index.html" ||
        urlPath == "/public/index.html") {
        diskPath = "frontend/index.html";
    }
    else if (urlPath == "/add-book.html" ||
        urlPath == "/frontend/add-book.html" ||
        urlPath == "/public/add_book.html" ||
        urlPath == "/public/add-book.html") {
        diskPath = "frontend/add-book.html";
    }
    else if (urlPath == "/style.css" ||
        urlPath == "/frontend/style.css") {
        diskPath = "frontend/style.css";
    }
    else if (urlPath == "/css/style.css" ||
        urlPath == "/frontend/css/style.css" ||
        urlPath == "/public/css/style.css") {
        diskPath = "frontend/css/style.css";
    }
    else if (urlPath == "/view_books.html" ||
        urlPath == "/public/view_books.html") {
        diskPath = "public/view_books.html";
    }
    else if (urlPath == "/public/style.css") {
        diskPath = "public/style.css";
    }
    else if (urlPath == "/public/script.js") {
        // The existing team file is named "javascript" (without .js).
        diskPath = "public/javascript";
    }
    else if (urlPath == "/javascript.js" ||
        urlPath == "/public/javascript.js") {
        diskPath = "public/javascript.js";
    }
    else {
        return false;
    }
    return true;
}

void handleClient(SOCKET client) {
    std::string request;
    if (!readHttpRequest(client, request)) {
        sendResponse(client, 400, "Bad Request", "application/json; charset=utf-8",
            "{\"error\":\"Could not read HTTP request\"}");
        return;
    }

    std::size_t lineEnd = request.find("\r\n");
    if (lineEnd == std::string::npos) {
        sendResponse(client, 400, "Bad Request", "text/plain", "Bad Request");
        return;
    }

    std::istringstream firstLine(request.substr(0, lineEnd));
    std::string method, target, httpVersion;
    firstLine >> method >> target >> httpVersion;

    std::size_t headerEnd = request.find("\r\n\r\n");
    std::string body;
    if (headerEnd != std::string::npos) {
        body = request.substr(headerEnd + 4);
    }

    if (method == "OPTIONS") {
        sendResponse(client, 204, "No Content", "text/plain; charset=utf-8", "");
        return;
    }

    std::size_t question = target.find('?');
    std::string path = target.substr(0, question);
    std::map<std::string, std::string> query;
    if (question != std::string::npos) {
        query = parseQuery(target.substr(question + 1));
    }

    if (path == "/api/health") {
        sendResponse(client, 200, "OK", "application/json; charset=utf-8",
            "{\"status\":\"ok\",\"message\":\"Library backend is running\"}");
        return;
    }

    if (path == "/api/books" && method == "GET") {
        std::string search = query.count("search") ? query["search"] : "";
        std::string category = query.count("category") ? query["category"] : "";
        sendResponse(client, 200, "OK", "application/json; charset=utf-8",
            booksToJson(search, category));
        return;
    }

    if (path == "/api/books" && method == "POST") {
        Book book;
        book.title = trim(jsonGetString(body, "title"));
        book.author = trim(jsonGetString(body, "author"));
        book.category = trim(jsonGetString(body, "category"));
        book.isbn = trim(jsonGetString(body, "isbn"));
        book.isAvailable = true;

        if (book.title.empty() || book.author.empty() ||
            book.category.empty() || book.isbn.empty()) {
            sendResponse(client, 400, "Bad Request",
                "application/json; charset=utf-8",
                "{\"success\":false,\"message\":\"Please fill in all book fields.\"}");
            return;
        }

        for (std::size_t i = 0; i < books.size(); ++i) {
            if (books[i].isbn == book.isbn) {
                sendResponse(client, 409, "Conflict",
                    "application/json; charset=utf-8",
                    "{\"success\":false,\"message\":\"A book with this ISBN already exists.\"}");
                return;
            }
        }

        book.id = nextBookId++;
        books.push_back(book);

        sendResponse(client, 201, "Created",
            "application/json; charset=utf-8",
            "{\"success\":true,\"message\":\"Book added successfully.\"}");
        return;
    }

    // Routes for one book:  /api/books/{id}  and  /api/books/{id}/toggle
    const std::string prefix = "/api/books/";
    if (path.find(prefix) == 0) {
        std::string idText = path.substr(prefix.size());
        const std::size_t slash = idText.find('/');
        std::string action;
        if (slash != std::string::npos) {
            action = idText.substr(slash + 1);
            idText = idText.substr(0, slash);
        }

        int index = -1;   // position of the book in the list
        for (std::size_t i = 0; i < books.size(); ++i) {
            std::ostringstream id;
            id << books[i].id;
            if (id.str() == idText) index = static_cast<int>(i);
        }
        if (index < 0) {
            sendResponse(client, 404, "Not Found", "application/json; charset=utf-8",
                "{\"message\":\"Book not found.\"}");
            return;
        }

        if (method == "PUT" && action.empty()) {          // edit
            Book updated = books[index];
            updated.title = trim(jsonGetString(body, "title"));
            updated.author = trim(jsonGetString(body, "author"));
            updated.category = trim(jsonGetString(body, "category"));
            updated.isbn = trim(jsonGetString(body, "isbn"));

            if (updated.title.empty() || updated.author.empty() ||
                updated.category.empty() || updated.isbn.empty()) {
                sendResponse(client, 400, "Bad Request", "application/json; charset=utf-8",
                    "{\"message\":\"Please fill in all book fields.\"}");
                return;
            }
            for (std::size_t i = 0; i < books.size(); ++i) {
                if (books[i].id != updated.id && books[i].isbn == updated.isbn) {
                    sendResponse(client, 409, "Conflict", "application/json; charset=utf-8",
                        "{\"message\":\"A book with this ISBN already exists.\"}");
                    return;
                }
            }
            books[index] = updated;
            sendResponse(client, 200, "OK", "application/json; charset=utf-8",
                "{\"message\":\"Book updated successfully.\"}");
            return;
        }

        if (method == "DELETE" && action.empty()) {       // delete
            books.erase(books.begin() + index);
            sendResponse(client, 200, "OK", "application/json; charset=utf-8",
                "{\"message\":\"Book deleted successfully.\"}");
            return;
        }

        if (method == "POST" && action == "toggle") {     // borrow / return
            books[index].isAvailable = !books[index].isAvailable;
            sendResponse(client, 200, "OK", "application/json; charset=utf-8",
                "{\"message\":\"Book status updated.\"}");
            return;
        }
    }

    if (path.find("/api/") == 0) {
        sendResponse(client, 404, "Not Found",
            "application/json; charset=utf-8",
            "{\"error\":\"API route not found\"}");
        return;
    }

    std::string diskPath;
    std::string fileContent;
    if (method == "GET" && resolveStaticFile(path, diskPath) &&
        readFile(diskPath, fileContent)) {

        // app.js already submits the Add Book form, so send the page unchanged.
        if (diskPath == "frontend/add-book.html") {
            sendResponse(client, 200, "OK", contentTypeFor(diskPath), fileContent);
            return;
        }

        // The Add Book page is served from more than one URL. Keep the
        // original team HTML unchanged and attach the API submit behavior here.
        if (path == "/add-book.html" ||
            path == "/public/add_book.html" ||
            path == "/public/add-book.html") {

            // When the page is opened through /public/, use the frontend CSS.
            if (path == "/public/add_book.html" ||
                path == "/public/add-book.html") {
                const std::string oldLink = "href=\"style.css\"";
                const std::string newLink = "href=\"/style.css\"";
                std::size_t linkPosition = fileContent.find(oldLink);
                if (linkPosition != std::string::npos) {
                    fileContent.replace(linkPosition, oldLink.size(), newLink);
                }
            }

            const std::string script =
                "<script>"
                "document.addEventListener('DOMContentLoaded',function(){"
                "var form=document.querySelector('form');"
                "if(!form)return;"
                "var message=document.getElementById('backendMessage');"
                "if(!message){message=document.createElement('p');"
                "message.id='backendMessage';form.appendChild(message);}"
                "form.addEventListener('submit',async function(event){"
                "event.preventDefault();"
                "var book={"
                "title:document.getElementById('title').value.trim(),"
                "author:document.getElementById('author').value.trim(),"
                "category:document.getElementById('category').value.trim(),"
                "isbn:document.getElementById('isbn').value.trim()"
                "};"
                "if(!book.title||!book.author||!book.category||!book.isbn){"
                "message.textContent='Please fill in all fields.';return;}"
                "message.textContent='Adding book...';"
                "try{"
                "var response=await fetch('/api/books',{method:'POST',"
                "headers:{'Content-Type':'application/json'},"
                "body:JSON.stringify(book)});"
                "var result=await response.json();"
                "if(!response.ok)throw new Error(result.message||result.error||'Could not add book.');"
                "form.reset();message.textContent='Book added successfully. Open View Books to see it.';"
                "}catch(error){message.textContent=error.message||'Could not connect to the server.';}"
                "});"
                "});"
                "</script>";

            std::size_t bodyEnd = fileContent.rfind("</body>");
            if (bodyEnd != std::string::npos) {
                fileContent.insert(bodyEnd, script);
            }
            else {
                fileContent += script;
            }
        }

        std::string responseType = contentTypeFor(diskPath);
        if (path == "/public/script.js") {
            responseType = "application/javascript; charset=utf-8";
        }

        sendResponse(client, 200, "OK", responseType, fileContent);
        return;
    }

    sendResponse(client, 404, "Not Found", "text/plain; charset=utf-8",
        "404 - Page not found");
}

int main() {
    WSADATA wsaData;
    int startupResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (startupResult != 0) {
        std::cerr << "WSAStartup failed. Error: " << startupResult << std::endl;
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (serverSocket == INVALID_SOCKET) {
        std::cerr << "Could not create server socket. Error: "
            << WSAGetLastError() << std::endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress;
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (bind(serverSocket, reinterpret_cast<sockaddr*>(&serverAddress),
        sizeof(serverAddress)) == SOCKET_ERROR) {
        std::cerr << "Could not bind to port 8080. It may already be in use."
            << " Error: " << WSAGetLastError() << std::endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "Could not start listening. Error: "
            << WSAGetLastError() << std::endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    std::cout << "Library backend is running." << std::endl;
    std::cout << "Open http://127.0.0.1:8080/ in your browser." << std::endl;
    std::cout << "Add Book page: http://127.0.0.1:8080/add-book.html" << std::endl;
    std::cout << "View Books page: http://127.0.0.1:8080/public/view_books.html"
        << std::endl;
    std::cout << "Press Ctrl+C in this terminal to stop the server."
        << std::endl;

    while (true) {
        SOCKET clientSocket = accept(serverSocket, NULL, NULL);
        if (clientSocket == INVALID_SOCKET) {
            std::cerr << "Accept failed. Error: " << WSAGetLastError()
                << std::endl;
            continue;
        }

        handleClient(clientSocket);
        shutdown(clientSocket, SD_SEND);
        closesocket(clientSocket);
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}
