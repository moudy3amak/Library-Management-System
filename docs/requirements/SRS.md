# Software Requirements Specification (SRS)
## Library Management System — Phase 2

**Version:** 1.0  
**Status:** Working specification based on the repository's current implementation as of 22 December 2026.

## 1. Purpose and scope

The system provides a browser-based interface for managing a library catalogue and member accounts. The application consists of an HTML/CSS/JavaScript frontend, a C++17 HTTP/JSON backend, and MySQL persistence for book records.

This SRS separates implemented behavior from requirements that remain incomplete. A feature appearing in this document is not automatically proof that it is implemented or deployed.

## 2. Stakeholders and user classes

- **Guest:** An unauthenticated visitor who can view the public catalogue and register or sign in.
- **Member:** An authenticated library user who can manage their own profile, reserve books, cancel their own reservations, and borrow/return books subject to availability rules.
- **Librarian:** A staff account that can maintain catalogue records and process book operations.
- **Administrator:** A privileged account that can manage user accounts and assign supported roles.

## 3. Operating environment and constraints

- Browser frontend: HTML5, CSS3, JavaScript.
- Backend: C++17 HTTP server using POSIX sockets or Winsock.
- Database: MySQL-compatible database for catalogue and supported user data.
- Build: GNU Make and a C++17 compiler.
- Local deployment: Docker Compose is the recommended setup.
- User/session state and persistence must be verified against the active database configuration before production use.

## 4. Functional requirements

| ID | Requirement | Current status |
|---|---|---|
| FR-01 | The system shall display the library home page and catalogue. | Implemented |
| FR-02 | Users shall search books by title, author, or ISBN and filter by category. | Implemented |
| FR-03 | Users shall sort the displayed catalogue by supported title/author orders. | Implemented |
| FR-04 | Users shall open a details view for a selected book. | Implemented |
| FR-05 | Authorized staff shall add, edit, and delete catalogue records. | Backend routes and role checks present; verify UI and tests |
| FR-06 | Users shall register with name, email, and password. | Implemented |
| FR-07 | Registered users shall sign in with email and password. | API and login page present; verify end-to-end behavior |
| FR-08 | An authenticated user shall sign out and invalidate the current session. | API and browser action present; verify end-to-end behavior |
| FR-09 | An authenticated user shall view and update their own profile. | Implemented with authentication checks |
| FR-10 | Members shall reserve an available book. | Implemented |
| FR-11 | A member shall cancel only their own reservation. | Implemented |
| FR-12 | Administrators shall list users, change supported roles, and delete other users. | Backend and admin UI present; verify role-based tests |
| FR-13 | The system shall return appropriate HTTP status codes for invalid input, unauthorized requests, conflicts, and missing records. | Partially covered by handlers/tests; expand integration tests |

## 5. Non-functional requirements

- **NFR-01 Usability:** Forms and catalogue controls shall provide clear labels and success/error feedback.
- **NFR-02 Security:** Passwords shall never be returned in API responses or stored as plaintext.
- **NFR-03 Authentication:** Protected operations shall require a valid bearer session token; users shall not access another member's profile.
- **NFR-04 Authorization:** Administrative and staff operations shall enforce role checks on the server, not only in the browser.
- **NFR-05 Reliability:** Database connection failures shall be visible and shall not silently be treated as successful persistence.
- **NFR-06 Maintainability:** Feature work shall use focused branches, meaningful commits, pull requests, and automated checks.
- **NFR-07 Portability:** The project shall support the documented Docker Compose workflow and a local C++17 build.
- **NFR-08 Deployment:** The production application shall be accessible through a public HTTPS URL.

## 6. Main data entities

- **Book:** id, title, author, ISBN, category, availability, and optional reserved-by user id.
- **User:** id, full name, email, password hash, role, phone, and bio.
- **Session:** bearer token linked to a user id.
- **Database configuration:** host, port, database, username, and password supplied through environment variables.

## 7. External interfaces

- Browser to backend: HTTP requests with JSON bodies and JSON responses.
- Authenticated requests: `Authorization: Bearer <token>`.
- Backend to database: MySQL client protocol on the configured database connection.
- Static frontend: served by the C++ HTTP server.

## 8. Acceptance criteria

1. A valid member can register and sign in.
2. Invalid credentials are rejected without revealing whether the email exists.
3. A successful sign-in returns a session token and non-sensitive user details.
4. A valid sign-out invalidates the token; reusing it is rejected.
5. Protected profile/admin/book operations reject missing or invalid tokens.
6. Members cannot update another member's profile or perform administrator-only operations.
7. Catalogue search, filtering, sorting, details, and supported book actions work as documented.
8. Automated build and tests pass in GitHub Actions.
9. The production deployment is reachable through a documented public HTTPS URL.

## 9. Known limitations and open decisions

- A public production URL and hosting provider have not been recorded in this repository; deployment is still a release requirement.
- Automated deployment requires a configured hosting service and the repository secret `DEPLOY_WEBHOOK_URL`.
- The team must confirm the final role/permission matrix and demonstrate it during the discussion.
- Security hardening (slow password hashing, cryptographically secure session tokens, expiry/revocation policy, HTTPS, and persistent session storage) should be reviewed before real-world use.
- The current automated tests are backend helper/unit tests; add HTTP-level integration tests for route behavior and authorization.

## 10. Traceability

- Use cases: [Use Case Diagram](../diagrams/use-case-diagram.md)
- Login/logout interaction: [Authentication Sequence Diagram](../diagrams/auth-sequence-diagram.md)
- Class model: [Class Diagram](../diagrams/class-diagram.md)
- System deployment: [Architecture Diagram](../diagrams/architecture.md)
- Deployment instructions: [Deployment Guide](../deployment.md)
