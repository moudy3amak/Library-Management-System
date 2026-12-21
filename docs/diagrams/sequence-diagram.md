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
