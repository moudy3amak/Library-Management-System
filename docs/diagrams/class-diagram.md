# Class Diagram — Library Management System

The backend is written in C++17 mostly with `struct`s and free functions rather than full classes. The diagram draws each struct as a class and each group of related functions as a class with a stereotype (`«server.cpp»`, `«functions»`, `«db_mysql»`). The diagram is written in Mermaid, so it renders on GitHub and in VS Code. A rendered image is in `images/class-diagram.png`.

```mermaid
classDiagram
    direction LR

    class HttpServer {
        <<server.cpp>>
        -vector~Book~ g_books
        -vector~User~ g_users
        -vector~Session~ g_sessions
        +handleClient(client)
        +sendResponse()
        +sendJsonError()
        +isSafePath()
        +bookToJson()
        +userToJson()
    }

    class AuthHelpers {
        <<functions>>
        +registerUser()
        +updateUserProfile()
        +hashPassword()
        +verifyPassword()
        +createSession()
        +findSessionByToken()
        +removeSessionByToken()
    }

    class DatabaseModule {
        <<db_mysql>>
        +db_connect()
        +db_disconnect()
        +db_init_schema()
        +db_load_books()
        +db_add_book()
        +db_update_book()
        +db_update_book_status()
        +db_delete_book()
        +db_set_reservation()
    }

    class Book {
        <<struct>>
        +int id
        +string title
        +string author
        +string isbn
        +string category
        +bool is_available
        +int reserved_by
    }

    class User {
        <<struct>>
        +int id
        +string full_name
        +string email
        +string password_hash
        +string role
        +string phone
        +string bio
    }

    class Session {
        <<struct>>
        +string token
        +int user_id
    }

    class DbBook {
        <<struct>>
        +int id
        +string title
        +string author
        +string isbn
        +string category
        +bool is_available
        +int reserved_by
    }

    class DbConfig {
        <<struct>>
        +string host
        +string user
        +string password
        +string database
        +uint port
    }

    HttpServer "1" o-- "0..*" Book : g_books
    HttpServer "1" o-- "0..*" User : g_users
    HttpServer "1" o-- "0..*" Session : g_sessions
    Session "0..*" --> "1" User : user_id
    Book "0..*" --> "0..1" User : reserved_by
    HttpServer ..> AuthHelpers : uses
    HttpServer ..> DatabaseModule : loads and saves books
    DatabaseModule ..> DbConfig : connects with
    DatabaseModule ..> DbBook : returns rows
    DbBook ..> Book : copied into
```

![Class diagram](images/class-diagram.png)

## Classes

| Class | Source | Purpose |
|---|---|---|
| `Book` | `src/server.cpp` | One book in memory. `reserved_by` is the id of the user who reserved it (0 = not reserved). |
| `User` | `src/server.cpp` | A registered account. The password is stored as a salted hash, never as plain text. |
| `Session` | `src/server.cpp` | A login token linked to a user id. |
| `DbBook` | `src/db_mysql.h` | One row of the `books` table, copied into `Book` when the server starts. |
| `DbConfig` | `src/db_mysql.h` | Database connection settings (host, user, password, database, port). |
| `HttpServer` | `src/server.cpp` | Owns the in-memory lists `g_books`, `g_users` and `g_sessions`, and handles every request in `handleClient()`. |
| `AuthHelpers` | `src/server.cpp` | Registration, profile update, password hashing and session handling. |
| `DatabaseModule` | `src/db_mysql.cpp` | All MySQL operations: connect, create the schema, load, add, update, delete and reserve books. |

## Relationships

- `HttpServer` holds many `Book`, `User` and `Session` objects (aggregation).
- Each `Session` belongs to exactly one `User` through `user_id`.
- A `Book` can be reserved by at most one `User` through `reserved_by`.
- `DatabaseModule` connects using a `DbConfig`, returns `DbBook` rows, and `HttpServer` copies them into `Book` objects at startup.
