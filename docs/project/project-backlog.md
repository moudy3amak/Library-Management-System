# Phase 2 Project Backlog

**Repository:** Library Management System  
**Last reviewed:** 22 December 2026  
**Owner:** Project team — assign each item to the responsible member in GitHub Issues/Projects.

This is a living backlog. Update status only after the work is implemented, reviewed, and demonstrated.

| ID | Backlog item | Priority | Status / acceptance evidence |
|---|---|---|---|
| PB-01 | Sign In and Sign Out | High | Implemented in backend/frontend; validate end-to-end and keep the feature PR up to date. |
| PB-02 | Register and Edit Profile | High | Implemented; verify authenticated profile access and persistence behavior. |
| PB-03 | User Management and Roles | High | Backend/admin UI present; verify Admin/Librarian/Member permissions and tests. |
| PB-04 | Book Reservation and Cancel Reservation | High | Implemented; test duplicate reservation, unavailable books, and ownership. |
| PB-05 | Sort Books and Book Details | Medium | Implemented; regression-test after UI changes. |
| PB-06 | Build and automated backend tests in GitHub Actions | High | Workflow added in this branch; confirm a green run after PR merge. |
| PB-07 | Authentication HTTP integration tests | High | Open — cover login success/failure, logout/replay, /me, and protected routes. |
| PB-08 | Broaden backend tests | High | Open — cover book CRUD, reservation conflicts, role checks, and database failures. |
| PB-09 | Complete and review UML documentation | High | Use Case, Sequence, Class, and Architecture docs linked; review against actual implementation. |
| PB-10 | Maintain SRS and API documentation | High | SRS added; review with the whole team and update when requirements change. |
| PB-11 | Record actual Scrum meeting notes | Medium | Template added; team must enter real dates, attendees, decisions, blockers, and actions. |
| PB-12 | Configure public hosting and automated deployment | Critical | Open — choose provider, configure DB/environment variables and deploy hook, then add live HTTPS URL. |
| PB-13 | Production security review | High | Open — password hashing, CSPRNG tokens, expiry, HTTPS, secret management, and persistent sessions. |
| PB-14 | Discussion preparation | High | Open — each member prepares a demo and explains their own commits, branch, PR, tests, and design choices. |

## Definition of Done

A backlog item is complete only when:
1. Its code/documentation is committed on a dedicated feature branch.
2. The commit history clearly shows the work; do not combine several members' work into one bulk commit.
3. A pull request targets `main`, includes a summary and test evidence, and is reviewed.
4. Relevant automated/manual tests pass.
5. Documentation and diagrams match the merged behavior.
6. The responsible member can demonstrate and explain the work.
