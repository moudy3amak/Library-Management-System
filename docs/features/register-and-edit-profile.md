# Phase 2 Features: Register & Edit Profile (Member 2)

This document describes the two software features implemented by Member 2 for Phase 2 of the Library Management System.

## 1. Register (`feature/register`)

Allows new visitors to create a Library Member account through the web interface or directly via the JSON API.

### Backend (`src/server.cpp`)
- **Model:** `User` struct (`id`, `full_name`, `email`, `password_hash`, `role`, `phone`, `bio`).
- **Password Security:** Passwords are never stored or returned in plaintext. Each password is hashed using a per-user random salt and SHA-256 (`<salt>$<sha256_hex>`). The `verifyPassword()` helper is available for Member 1's Login feature.
- **Validation Rules:**
  - `full_name`, `email`, and `password` are required.
  - `full_name` must be 2–80 characters after trimming.
  - `email` must match a valid format (`local@domain.tld`, no whitespace, max 120 characters) and is normalized to lowercase.
  - `password` must be 6–128 characters.
  - `phone` (optional) max 30 characters; `bio` (optional) max 300 characters.
  - Duplicate emails (case-insensitive) are rejected with HTTP `409 Conflict`.
- **Default Role:** Every newly registered user receives the `"Member"` role.
- **Serialization:** `userToJson()` omits `password_hash` from all API responses.

### API Endpoint
- `POST /api/auth/register`
  - Request body:
    ```json
    {
      "full_name": "Sara Ali",
      "email": "sara@example.com",
      "password": "secret123",
      "phone": "+20-100-555-0101",
      "bio": "CS student"
    }
    ```
  - Responses:
    - `201 Created` — `{ "message": "Account registered successfully.", "user": { "id", "full_name", "email", "role", "phone", "bio" } }`
    - `400 Bad Request` — Missing or invalid input fields.
    - `409 Conflict` — Email already registered.

### Frontend (`frontend/register.html`, `frontend/app.js`)
- Accessible from the shared navigation bar (`Register`).
- Validates required fields, minimum password length, and password confirmation before sending the request.
- Stores the returned non-sensitive user object in `localStorage` under `lms_current_user` so other pages (such as Edit Profile) can reference the newly registered account until Login/Logout sessions are added by Member 1.

### Seeded Demo Account
- One sample account is preloaded on startup for testing:
  - Email: `alice@library.local`
  - Password: `library123`
  - Role: `Member`
  - ID: `1`

### Unit Tests (`./build/server --test`)
- NIST FIPS 180-4 SHA-256 test vector (`"abc"`).
- Password hashing and verification (correct, wrong, and malformed hash).
- Email validation edge cases.
- Registration success, trimming/lowercasing, validation errors (`400`), duplicate email (`409`), and ensuring `userToJson()` does not leak `password_hash`.

---

## 2. Edit Profile (`feature/edit-profile`)

Allows registered users to view and update their profile information (`full_name`, `email`, `phone`, `bio`) and optionally change their password.

### Backend (`src/server.cpp`)
- **Helpers:** `findUserById()` and `updateUserProfile()`.
- **Validation & Security Rules:**
  - `full_name` and `email` are required and validated with the same rules as Register.
  - Email uniqueness is enforced across all *other* accounts (`409 Conflict` if another user already owns the email). Keeping the user's own email is allowed.
  - Users cannot modify their `role` through the profile endpoint (role management stays owned by Member 3).
  - Optional password change: if `new_password` is provided, `current_password` must be supplied and verified via `verifyPassword()` (`401 Unauthorized` if incorrect), and `new_password` must be 6–128 characters.

### API Endpoints
- `GET /api/users/<id>/profile`
  - `200 OK` — `{ "user": { "id", "full_name", "email", "role", "phone", "bio" } }`
  - `400 Bad Request` — Invalid user ID.
  - `404 Not Found` — User does not exist.
- `PUT /api/users/<id>/profile` (also supports `PATCH`)
  - Request body:
    ```json
    {
      "full_name": "Sara M. Ali",
      "email": "sara@example.com",
      "phone": "01099998888",
      "bio": "Updated bio",
      "current_password": "",
      "new_password": ""
    }
    ```
  - Responses:
    - `200 OK` — `{ "message": "Profile updated successfully.", "user": { ... } }`
    - `400 Bad Request` — Validation error or missing current password.
    - `401 Unauthorized` — Incorrect current password.
    - `404 Not Found` — User not found.
    - `409 Conflict` — Email already used by another account.

### Frontend (`frontend/profile.html`, `frontend/app.js`)
- Accessible from the shared navigation bar (`Profile`).
- Automatically loads the user stored in `localStorage` (`lms_current_user`), defaulting to the seeded demo account (`ID: 1`).
- Displays the account ID and read-only role badge.
- Allows switching to another account ID for testing until Login/Logout sessions are integrated by Member 1.

### Unit Tests (`./build/server --test`)
- Missing user returns `404`.
- Empty name and invalid email return `400`.
- Email belonging to another user returns `409`.
- Keeping the same email succeeds and preserves `role`.
- Password change requires current password (`400`), rejects wrong current password (`401`), enforces minimum new password length (`400`), and updates the hash cleanly on success (`200`).
