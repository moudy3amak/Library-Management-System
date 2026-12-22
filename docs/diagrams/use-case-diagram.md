# Use Case Diagram — Library Management System

This diagram describes the target Phase 2 system. It includes the current book, account, reservation, and administration workflows. Planned or partially verified functionality is identified in the SRS.

```mermaid
flowchart LR
  Guest[/"Guest"/]
  Member[/"Registered Member"/]
  Librarian[/"Librarian"/]
  Admin[/"Administrator"/]

  subgraph LMS["Library Management System"]
    Register([Register])
    Login([Sign In])
    Logout([Sign Out])
    Browse([Browse Books])
    Search([Search Books])
    Filter([Filter Books])
    Sort([Sort Books])
    Details([View Book Details])
    Reserve([Reserve Book])
    Cancel([Cancel Reservation])
    Borrow([Borrow / Return Book])
    Profile([View Profile])
    EditProfile([Edit Own Profile])
    Add([Add Book])
    Edit([Edit Book])
    Delete([Delete Book])
    Users([View / Manage Users])
    Roles([Assign User Role])
  end

  Guest --> Register
  Guest --> Login
  Guest --> Browse
  Guest --> Search
  Guest --> Filter
  Guest --> Sort
  Guest --> Details

  Member --> Login
  Member --> Logout
  Member --> Browse
  Member --> Search
  Member --> Filter
  Member --> Sort
  Member --> Details
  Member --> Reserve
  Member --> Cancel
  Member --> Borrow
  Member --> Profile
  Member --> EditProfile

  Librarian --> Login
  Librarian --> Logout
  Librarian --> Browse
  Librarian --> Search
  Librarian --> Details
  Librarian --> Add
  Librarian --> Edit
  Librarian --> Delete
  Librarian --> Borrow

  Admin --> Login
  Admin --> Logout
  Admin --> Users
  Admin --> Roles
```

## Actor responsibilities

| Actor | Main responsibilities |
|---|---|
| Guest | Browse and search the public catalogue, inspect details, register, and sign in. |
| Registered Member | Sign in/out, manage their own profile, reserve/cancel reservations, and borrow/return eligible books. |
| Librarian | Maintain catalogue records and support borrowing/return operations. |
| Administrator | Manage users and assign supported roles. |

## Notes

- The server must enforce authentication and authorization; hiding a button in the frontend is not sufficient.
- The diagram describes system scope. Use the SRS and live implementation when deciding what can be demonstrated.
