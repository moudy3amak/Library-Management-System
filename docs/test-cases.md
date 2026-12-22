# Test Cases

Run unit tests with `make test` (Docker runs them during every build).
Run API tests with `python tests/test_api.py` while the server is running.

## Unit tests (`runTests` in `src/server.cpp`)

| ID | Test case | Expected |
|----|-----------|----------|
| UT-01 | Search by title, author, ISBN, category | Only matching books |
| UT-02 | Register a valid user | 201, role Member, password hashed |
| UT-03 | Register with duplicate, invalid, or missing data | 409 or 400 |
| UT-04 | Change password with wrong / correct current password | 401 / 200 |
| UT-05 | Update a user that does not exist | 404 |
| UT-06 | Create and remove a session, read a bearer token | Behaves as expected |

## API tests (`tests/test_api.py`)

| ID | Test case | Expected |
|----|-----------|----------|
| API-01 | Register the same email twice | 409 |
| API-02 | Log in with a wrong password | 401 |
| API-03 | Use a token after logout | 401 |
| API-04 | Read a profile: logged out / another user / own | 401 / 403 / 200 |
| API-05 | Member manages books or users | 403 |
| API-06 | Librarian adds and deletes a book, then lists users | 201, 200, 403 |
| API-07 | Set an invalid role; admin deletes own account | 400, 409 |
| API-08 | Reserve and cancel as owner and as another user | Only the owner can cancel |
| API-09 | Borrow then return a book | Unavailable, then available |

## Manual tests

| ID | Steps | Expected |
|----|-------|----------|
| M-01 | Register, restart the server, log in | Account still exists |
| M-02 | Open View Books as a Member | No Add, Edit, or Delete |
| M-03 | Log in as admin and open Users | Roles can be changed |
