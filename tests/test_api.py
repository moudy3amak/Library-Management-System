"""API tests. Start the server first, then run:  python tests/test_api.py

Uses ADMIN_EMAIL / ADMIN_PASSWORD from the environment or .env.
Test users and books are deleted afterwards.
"""
import json
import os
import unittest
import urllib.error
import urllib.request
import uuid

if os.path.exists(".env"):
    with open(".env", encoding="utf-8") as env_file:
        for line in env_file:
            if "=" in line and not line.startswith("#"):
                key, value = line.strip().split("=", 1)
                os.environ.setdefault(key, value)

BASE_URL = os.environ.get("BASE_URL", "http://localhost:" + os.environ.get("PORT", "8080"))


def call(method, path, body=None, token=None):
    data = json.dumps(body).encode() if body is not None else None
    headers = {"Authorization": "Bearer " + token} if token else {}
    request = urllib.request.Request(BASE_URL + path, data=data, headers=headers, method=method)
    try:
        with urllib.request.urlopen(request, timeout=10) as response:
            return response.status, json.loads(response.read())
    except urllib.error.HTTPError as error:
        return error.code, json.loads(error.read())


def login(email, password):
    status, result = call("POST", "/api/auth/login", {"email": email, "password": password})
    if status != 200:
        raise AssertionError(f"Login failed for {email}: {result}")
    return result["token"]


class ApiTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.admin = login(os.environ["ADMIN_EMAIL"], os.environ["ADMIN_PASSWORD"])

    def new_user(self):
        email = f"test-{uuid.uuid4().hex[:10]}@example.com"
        status, result = call("POST", "/api/auth/register",
                              {"full_name": "Test User", "email": email, "password": "secret123"})
        self.assertEqual(status, 201)
        user = result["user"]
        self.addCleanup(call, "DELETE", f"/api/admin/users/{user['id']}", token=self.admin)
        return user, login(email, "secret123")

    def book_data(self):
        return {"title": "Test Book", "author": "Tester", "category": "Fiction",
                "isbn": "T-" + uuid.uuid4().hex[:12]}

    def new_book(self):
        status, result = call("POST", "/api/books", self.book_data(), self.admin)
        self.assertEqual(status, 201)
        book_id = result["book"]["id"]
        self.addCleanup(call, "DELETE", f"/api/books/{book_id}", token=self.admin)
        return book_id

    def test_register_duplicate_email(self):
        user, _ = self.new_user()
        status, _ = call("POST", "/api/auth/register",
                         {"full_name": "Copy", "email": user["email"], "password": "secret123"})
        self.assertEqual(status, 409)

    def test_wrong_password(self):
        user, _ = self.new_user()
        status, _ = call("POST", "/api/auth/login", {"email": user["email"], "password": "wrong"})
        self.assertEqual(status, 401)

    def test_logout_ends_session(self):
        _, token = self.new_user()
        self.assertEqual(call("POST", "/api/auth/logout", token=token)[0], 200)
        self.assertEqual(call("GET", "/api/auth/me", token=token)[0], 401)

    def test_profile_access(self):
        first, first_token = self.new_user()
        _, second_token = self.new_user()
        path = f"/api/users/{first['id']}/profile"
        self.assertEqual(call("GET", path)[0], 401)
        self.assertEqual(call("GET", path, token=second_token)[0], 403)
        self.assertEqual(call("GET", path, token=first_token)[0], 200)

    def test_member_cannot_manage_books_or_users(self):
        _, token = self.new_user()
        book_id = self.new_book()
        data = self.book_data()
        self.assertEqual(call("POST", "/api/books", data, token)[0], 403)
        self.assertEqual(call("PUT", f"/api/books/{book_id}", data, token)[0], 403)
        self.assertEqual(call("DELETE", f"/api/books/{book_id}", token=token)[0], 403)
        self.assertEqual(call("GET", "/api/admin/users", token=token)[0], 403)

    def test_librarian_role(self):
        user, token = self.new_user()
        status, _ = call("PUT", f"/api/admin/users/{user['id']}/role", {"role": "Librarian"}, self.admin)
        self.assertEqual(status, 200)
        status, result = call("POST", "/api/books", self.book_data(), token)
        self.assertEqual(status, 201)
        self.assertEqual(call("DELETE", f"/api/books/{result['book']['id']}", token=token)[0], 200)
        self.assertEqual(call("GET", "/api/admin/users", token=token)[0], 403)

    def test_invalid_role_and_self_delete(self):
        user, _ = self.new_user()
        status, _ = call("PUT", f"/api/admin/users/{user['id']}/role", {"role": "King"}, self.admin)
        self.assertEqual(status, 400)
        me = call("GET", "/api/auth/me", token=self.admin)[1]["user"]
        self.assertEqual(call("DELETE", f"/api/admin/users/{me['id']}", token=self.admin)[0], 409)

    def test_reservation_rules(self):
        _, owner = self.new_user()
        _, other = self.new_user()
        path = f"/api/books/{self.new_book()}"
        self.assertEqual(call("POST", path + "/reserve")[0], 401)
        self.assertEqual(call("POST", path + "/reserve", token=owner)[0], 200)
        self.assertEqual(call("POST", path + "/reserve", token=other)[0], 409)
        self.assertEqual(call("POST", path + "/toggle", token=other)[0], 409)
        self.assertEqual(call("POST", path + "/cancel-reservation", token=other)[0], 403)
        self.assertEqual(call("POST", path + "/cancel-reservation", token=owner)[0], 200)

    def test_borrow_and_return(self):
        _, token = self.new_user()
        path = f"/api/books/{self.new_book()}/toggle"
        self.assertFalse(call("POST", path, token=token)[1]["book"]["is_available"])
        self.assertTrue(call("POST", path, token=token)[1]["book"]["is_available"])


if __name__ == "__main__":
    unittest.main(verbosity=2)
