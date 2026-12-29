"""在独立工作目录中运行已编译的学生管理程序。"""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


class PersistenceTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.cwd = Path(folder.name)
        self.text = self.cwd / "student.txt"
        self.binary = self.cwd / "students.data"

    def session(self, commands, *, success=True):
        result = subprocess.run(
            [self.exe], cwd=self.cwd, input=commands.encode("ascii"),
            capture_output=True, timeout=10,
        )
        self.assertEqual(result.returncode == 0, success, result.stderr)
        return result.stdout

    def test_quit_in_empty_directory(self):
        self.session("0\n")
        self.assertFalse(self.text.exists())
        self.assertFalse(self.binary.exists())

    def test_quit_or_eof_preserves_both_files(self):
        self.text.write_bytes(b"1001 Liu 86 90 93\n")
        self.binary.write_bytes(b"keep original bytes")
        for commands in ("0\n", "", "3\n0\n", "8 404\n0\n", "1 1002 Chen", "7 Liu 95"):
            with self.subTest(commands=commands):
                self.session(commands)
                self.assertEqual(self.text.read_bytes(), b"1001 Liu 86 90 93\n")
                self.assertEqual(self.binary.read_bytes(), b"keep original bytes")

    def test_reload_append_and_update(self):
        self.session("1 1001 Liu 86 90 93\n0\n")
        self.assertGreater(self.binary.stat().st_size, 0)
        self.session("4\n4\n1 1002 Chen 88 91 92\n4\n3\n0\n")
        self.assertEqual([r.split()[0] for r in self.text.read_bytes().splitlines()],
                         [b"1002", b"1001"])
        output = self.session("6 1002\n7 Liu 90 92 94\n8 Chen\n0\n")
        self.assertIn(b"1002\tChen", output)
        self.assertEqual(self.text.read_text().split(), ["1001", "Liu", "90.0", "92.0", "94.0"])

    def test_add_without_manual_load(self):
        self.text.write_bytes(b"1001 Liu 86 90 93\n1002 Chen 88 91 92\n")
        self.session("1 1003 Lin 80 81 82\n0\n")
        self.assertEqual([r.split()[0] for r in self.text.read_bytes().splitlines()],
                         [b"1003", b"1001", b"1002"])

    def test_delete_last_student(self):
        self.session("1 1001 Liu 86 90 93\n0\n")
        self.session("8 1001\n0\n")
        self.assertEqual(self.text.read_bytes(), b"")
        self.assertEqual(self.binary.read_bytes(), b"")

    def test_incomplete_file_is_not_overwritten(self):
        original = b"1001 Liu 86 90 93\n1002 Chen 88\n"
        self.text.write_bytes(original)
        self.session("1 1003 Lin 80 81 82\n0\n", success=False)
        self.assertEqual(self.text.read_bytes(), original)
        self.assertFalse(self.binary.exists())

    def test_binary_only_is_preserved(self):
        self.binary.write_bytes(b"only copy")
        self.session("1 1003 Lin 80 81 82\n0\n", success=False)
        self.assertEqual(self.binary.read_bytes(), b"only copy")
        self.assertFalse(self.text.exists())


if __name__ == "__main__":
    PersistenceTest.exe = str(Path(sys.argv.pop(1)).resolve(strict=True))
    unittest.main()
