# Use Case Diagram — Library Management System

**Phase:** 2  
**Purpose:** Overview of the user-facing and librarian/admin functions planned for the Library Management System.

The diagram uses Mermaid and renders directly on GitHub.

```mermaid
flowchart LR
    Guest[/"Guest"/]
    Member[/"Registered Member"/]
    Librarian[/"Librarian"/]
    Admin[/"Administrator"/]

    subgraph LMS["Library Management System"]
      UC1([Sign Up])
      UC2([Sign In])
      UC3([Sign Out])
      UC4([Browse Books])
      UC5([Search Books])
      UC6([Filter Books])
      UC7([Sort Books])
      UC8([View Book Details])
      UC9([Reserve Book])
      UC10([Cancel Reservation])
      UC11([View Profile])
      UC12([Edit Profile])
      UC13([Manage Books])
      UC14([Add Book])
      UC15([Edit Book])
      UC16([Delete Book])
      UC17([Borrow / Return Book])
      UC18([Manage Users])
      UC19([Assign / Update Roles])
    end

    Guest --> UC1
    Guest --> UC2
    Guest --> UC4
    Guest --> UC5
    Guest --> UC6
    Guest --> UC7
    Guest --> UC8

    Member --> UC2
    Member --> UC3
    Member --> UC4
    Member --> UC5
    Member --> UC6
    Member --> UC7
    Member --> UC8
    Member --> UC9
    Member --> UC10
    Member --> UC11
    Member --> UC12

    Librarian --> UC2
    Librarian --> UC3
    Librarian --> UC4
    Librarian --> UC5
    Librarian --> UC8
    Librarian --> UC13
    Librarian --> UC14
    Librarian --> UC15
    Librarian --> UC16
    Librarian --> UC17

    Admin --> UC2
    Admin --> UC3
    Admin --> UC18
    Admin --> UC19

    UC13 -. includes .-> UC14
    UC13 -. includes .-> UC15
    UC13 -. includes .-> UC16
```

## Actor descriptions

| Actor | Responsibilities |
|---|---|
| Guest | Browse, search, filter, sort, and view book details; create an account or sign in. |
| Registered Member | Sign in/out, manage their profile, and use reservation features. |
| Librarian | Manage the catalogue and handle book availability / borrowing operations. |
| Administrator | Manage user accounts and assign or update user roles. |

## Scope note

This is the target Phase 2 use-case view. Reservation, user-role administration, and any feature not yet implemented in the current backend are shown as planned use cases; their presence in this diagram does not mean the API is already complete.
