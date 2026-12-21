# Sequence Diagrams — Library Management System (Phase 2)

Owned by **Member 2**. These diagrams are written in Mermaid (`sequenceDiagram`) so they render natively on GitHub and in VS Code / Markdown viewers.

## 1. User Registration Flow

```mermaid
sequenceDiagram
    actor Visitor
    participant UI as Register Page (register.html / app.js)
    participant API as C++ HTTP Server (server.cpp)
    participant Auth as Validation & SHA-256 Helper
    participant Store as g_users (In-Memory Store)

    Visitor->>UI: Fill full_name, email, password, confirmPassword, phone, bio
    UI->>UI: Validate required fields, password >= 6, passwords match
    alt Client validation fails
        UI-->>Visitor: Show inline error message
    else Client validation passes
        UI->>API: POST /api/auth/register (JSON)
        API->>Auth: registerUser(full_name, email, password, phone, bio)
        Auth->>Auth: Trim fields, lowercase email, validate format & lengths
        alt Invalid input
            Auth-->>API: 400 Bad Request + error message
            API-->>UI: 400 {"error": "..."}
            UI-->>Visitor: Display error message
        else Input valid
            Auth->>Store: Check if email already exists (case-insensitive)
            alt Email already registered
                Store-->>Auth: Duplicate found
                Auth-->>API: 409 Conflict + error message
                API-->>UI: 409 {"error": "An account with this email already exists."}
                UI-->>Visitor: Display duplicate email error
            else Email available
                Auth->>Auth: Generate salt & compute SHA-256 hash
                Auth->>Store: Append User (role="Member", id=g_nextUserId++)
                Store-->>Auth: Created User
                Auth-->>API: 201 Created + User (without password_hash)
                API-->>UI: 201 {"message": "...", "user": {...}}
                UI->>UI: Save non-sensitive user to localStorage (lms_current_user)
                UI-->>Visitor: Show success message with User ID
            end
        end
    end
```

## 2. Edit Profile Flow

```mermaid
sequenceDiagram
    actor Member
    participant UI as Profile Page (profile.html / app.js)
    participant API as C++ HTTP Server (server.cpp)
    participant Profile as updateUserProfile()
    participant Store as g_users (In-Memory Store)

    Member->>UI: Open profile.html (or click Load with Account ID)
    UI->>API: GET /api/users/{id}/profile
    API->>Store: findUserById(id)
    alt User not found
        Store-->>API: nullptr
        API-->>UI: 404 {"error": "User not found."}
        UI-->>Member: Show error message
    else User found
        Store-->>API: User record
        API-->>UI: 200 {"user": {id, full_name, email, role, phone, bio}}
        UI-->>Member: Populate form & show read-only role badge
    end

    Member->>UI: Edit details (and optional current/new password) and submit
    UI->>UI: Validate required fields & password confirmation
    UI->>API: PUT /api/users/{id}/profile (JSON)
    API->>Profile: updateUserProfile(id, fields, current_password, new_password)
    Profile->>Store: findUserById(id)
    alt User not found
        API-->>UI: 404 {"error": "User not found."}
    else Email used by another user
        API-->>UI: 409 {"error": "Another account is already using this email."}
    else New password requested with wrong current password
        Profile->>Profile: verifyPassword(current_password, stored_hash)
        API-->>UI: 401 {"error": "Current password is incorrect."}
    else Validation error
        API-->>UI: 400 {"error": "..."}
    else All checks pass
        Profile->>Profile: Re-hash password if changed; preserve role
        Profile->>Store: Update user fields in place
        API-->>UI: 200 {"message": "Profile updated successfully.", "user": {...}}
        UI->>UI: Update localStorage & clear password fields
        UI-->>Member: Display success message
    end
```

## 3. Search & Filter Books Flow

```mermaid
sequenceDiagram
    actor User
    participant UI as View Books (view_books.html / app.js)
    participant API as C++ HTTP Server (server.cpp)
    participant Search as searchBooks()
    participant Store as g_books (In-Memory Store)

    User->>UI: Type search query or select category
    UI->>API: GET /api/books?search={query}&category={category}
    API->>Search: Filter g_books by title/author/isbn and category
    Search->>Store: Iterate Book records (case-insensitive)
    Store-->>Search: Matching Book list
    Search-->>API: Filtered std::vector<Book>
    API-->>UI: 200 JSON array of books
    alt Books found
        UI-->>User: Render book cards with status and action buttons
    else No matches
        UI-->>User: Show "No books found." message
    end
```

## 4. Add, Borrow/Return, and Delete Book Flows

```mermaid
sequenceDiagram
    actor Librarian
    participant UI as Frontend (add-book.html / view_books.html)
    participant API as C++ HTTP Server (server.cpp)
    participant Store as g_books (In-Memory Store)

    Note over Librarian,Store: Add Book
    Librarian->>UI: Fill title, author, category, isbn and submit
    UI->>API: POST /api/books (JSON)
    alt Missing required field
        API-->>UI: 400 {"error": "All fields (title, author, category, isbn) are required."}
    else Valid book
        API->>Store: Append Book (is_available=true, id=g_nextId++)
        API-->>UI: 201 {"message": "Book added successfully.", "book": {...}}
    end

    Note over Librarian,Store: Borrow / Return Toggle
    Librarian->>UI: Click Borrow or Return button
    UI->>API: POST /api/books/{id}/toggle
    API->>Store: Toggle b.is_available
    alt Book found
        API-->>UI: 200 {"message": "Book status updated.", "book": {...}}
        UI->>API: GET /api/books (refresh list)
    else Not found
        API-->>UI: 404 {"error": "Book not found."}
    end

    Note over Librarian,Store: Delete Book
    Librarian->>UI: Click Delete and confirm
    UI->>API: DELETE /api/books/{id}
    API->>Store: Erase matching Book
    alt Book found
        API-->>UI: 200 {"message": "Book deleted successfully."}
        UI->>API: GET /api/books (refresh list)
    else Not found
        API-->>UI: 404 {"error": "Book not found."}
    end
```

## 5. Planned Phase 2 Integration Points

```mermaid
sequenceDiagram
    participant M1 as Member 1 (Login/Logout)
    participant M2 as Member 2 (Register/Profile)
    participant M3 as Member 3 (Users/Roles)
    participant M4 as Member 4 (Reservations)
    participant M5 as Member 5 (Sort/Details)
    participant API as server.cpp

    M2->>API: Shared User struct + hashPassword() + verifyPassword()
    M1->>API: Reuse verifyPassword() for POST /api/auth/login & session logout
    M3->>API: Read/update User.role without exposing password_hash
    M4->>API: Link Book.id and User.id for Reserve / Cancel Reservation
    M5->>API: Extend GET /api/books with sort param & GET /api/books/{id}
```
