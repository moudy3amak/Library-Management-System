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
