# Authentication Sequence Diagram

The sequence below describes the sign-in, session-check, and sign-out flow between the browser and C++ backend.

```mermaid
sequenceDiagram
  actor Member
  participant UI as Login Page / auth.js
  participant API as C++ HTTP Server
  participant Users as User Store
  participant Sessions as Session Store

  Member->>UI: Enter email and password
  UI->>API: POST /api/auth/login (JSON)
  API->>Users: Find normalized email
  API->>API: Verify submitted password hash
  alt Credentials invalid
    API-->>UI: 401 Unauthorized
    UI-->>Member: Display generic login error
  else Credentials valid
    API->>Sessions: Create token linked to user id
    API-->>UI: 200 + token + safe user object
    UI->>UI: Store token and user in localStorage
    UI-->>Member: Redirect to catalogue
  end

  opt Session refresh on page load
    UI->>API: GET /api/auth/me with Bearer token
    API->>Sessions: Validate token and resolve user
    alt Token invalid
      API-->>UI: 401 Unauthorized
      UI->>UI: Clear local session
      UI-->>Member: Redirect to login
    else Token valid
      API-->>UI: 200 + current user
      UI->>UI: Refresh stored user details
    end
  end

  Member->>UI: Select Logout
  UI->>API: POST /api/auth/logout with Bearer token
  API->>Sessions: Remove token
  API-->>UI: 200 Logout successful
  UI->>UI: Clear token and user from localStorage
  UI-->>Member: Redirect to home page
```

## Security expectations

- Never store or transmit a plaintext password after the login request.
- Do not treat a user object in browser storage as proof of authentication; the bearer token must be checked by the backend.
- Protected API routes must reject missing, invalid, or revoked tokens.
- The browser should clear local session data even if the logout request fails, while the server-side token must be revoked when the request reaches the server.
