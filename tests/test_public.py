"""Synthetic examples only. Run with python -m unittest discover -s tests."""

import unittest
from unittest.mock import patch

from scripts import check_public as guard


class PublicCheck(unittest.TestCase):
    def test_examples(self):
        for value, label in [
            ("name@" + "example.org", "personal email"),
            ("https://github.com/" + "ozand/example-private", "unreviewed sibling link"),
            ("C:" + "/Users/" + "example/profile", "local path"),
            ("/home/" + "example/file", "local path"),
            (":".join(["aa"] * 6), "device address"),
            ("ghp_" + "a" * 36, "credential"),
            ("password=" + "demo-only", "credential"),
            ("-----BEGIN " + "PRIVATE KEY-----", "private key"),
        ]:
            with self.subTest(label=label):
                self.assertIn(label, guard.inspect_text(value))
        for path in ["backup/notes.txt", "flash.bin", ".env", "test/key.pem"]:
            self.assertRegex(path, guard.PRIVATE_FILE)

    def test_public_values(self):
        for address in ["123+user@users.noreply.github.com", "noreply@github.com",
                        "123+bot[bot]@users.noreply.github.com"]:
            self.assertTrue(guard.NOREPLY.fullmatch(address))
            self.assertFalse(list(guard.inspect_text(address)))
        for text in ["https://github.com/ozand/bicyclegarage-controller/issues/24",
                     "$HOME/.local/share", "scripts/backup.py"]:
            self.assertFalse(list(guard.inspect_text(text)))
            self.assertNotRegex(text, guard.PRIVATE_FILE)

    def test_metadata_and_staged_backup_are_redacted(self):
        mail = b"example@" + b"example.org"
        replies = [b"false\n", b"deadbeef\n" + mail + b"\n" + b"noreply@github.com\nmessage\0",
                   b"", b"100644 abcdef 0\tbackups/example.bin\0"]
        with patch.object(guard, "git", side_effect=replies):
            messages = list(guard.check())
        self.assertEqual(len(messages), 2)
        self.assertNotIn(mail.decode(), str(messages))
        self.assertNotIn("example.bin", str(messages))

    def test_only_exact_notice_is_exempt(self):
        path, oid = next(iter(guard.NOTICES.items()))
        for candidate, expected in [(oid, 0), ("abcdef", 1)]:
            row = f"100644 {candidate} 0\t{path}\0"
            replies = [b"false\n", b"", row.encode(), b"credit@" + b"example.org"]
            with patch.object(guard, "git", side_effect=replies):
                self.assertEqual(len(list(guard.check())), expected)
