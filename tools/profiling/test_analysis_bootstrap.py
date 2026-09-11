"""Exercise bootstrap selection without installing packages or accessing the network."""

import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest


@unittest.skipUnless(sys.platform == "linux", "run the Bash bootstrap tests on Linux/WSL")
class BootstrapSelectionTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        source = Path(__file__).resolve().parent
        for name in ("bootstrap_analysis_tools.sh", "analysis-tools.lock"):
            shutil.copyfile(source / name, self.root / name)
        self.names = [line.split("|", 1)[0] for line in
                      (self.root / "analysis-tools.lock").read_text().splitlines()
                      if line and not line.startswith("#")]
        self.bin = self.root / "bin"
        self.bin.mkdir()
        self.log = self.root / "commands.jsonl"
        git = self.bin / "git"
        git.write_text(f"#!{sys.executable}\n" + '''
import json
import os
from pathlib import Path
import sys
args = sys.argv[1:]
with Path(os.environ["BOOTSTRAP_TEST_LOG"]).open("a") as log:
    log.write(json.dumps(args) + "\\n")
if args[0] == "clone":
    (Path(args[-1]) / ".git").mkdir(parents=True)
elif args[0] == "-C":
    state = Path(args[1]) / ".git" / "revision"
    if args[2] == "checkout":
        state.write_text(args[-1])
    elif args[2] == "rev-parse":
        print(state.read_text())
    elif args[2] != "fetch":
        raise SystemExit("Unexpected git command")
else:
    raise SystemExit("Unexpected git command")
''')
        git.chmod(0o755)
        self.environment = dict(os.environ, PATH=f"{self.bin}:{os.environ['PATH']}",
                                BOOTSTRAP_TEST_LOG=str(self.log))

    def run_bootstrap(self, *arguments):
        return subprocess.run(["bash", str(self.root / "bootstrap_analysis_tools.sh"), *arguments],
                              env=self.environment, capture_output=True, text=True, timeout=30)

    def cloned(self):
        if not self.log.exists():
            return []
        commands = [json.loads(line) for line in self.log.read_text().splitlines()]
        return [Path(command[-1]).name for command in commands if command[0] == "clone"]

    def test_default_fetches_only_runner_dependency(self):
        result = self.run_bootstrap()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(self.cloned(), ["FlameGraph"])

    def test_explicit_selection_is_deduplicated(self):
        result = self.run_bootstrap("--tool", "Bloaty", "--tool", "heaptrack", "--tool", "Bloaty")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertCountEqual(self.cloned(), ["heaptrack", "Bloaty"])

    def test_all_uses_every_pinned_tool(self):
        result = self.run_bootstrap("--all")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(self.cloned(), self.names)

    def test_list_has_no_side_effects(self):
        result = self.run_bootstrap("--list")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.splitlines(), self.names)
        self.assertFalse((self.root / ".cache").exists())
        self.assertFalse(self.log.exists())

    def test_windows_lock_line_endings_preserve_pinned_revision(self):
        lock = self.root / "analysis-tools.lock"
        lock.write_bytes(lock.read_text().replace("\n", "\r\n").encode())
        result = self.run_bootstrap()
        self.assertEqual(result.returncode, 0, result.stderr)
        commands = [json.loads(line) for line in self.log.read_text().splitlines()]
        revisions = [command[-1] for command in commands if command[:1] == ["-C"]
                     and command[2] == "checkout"]
        self.assertEqual(len(revisions), 1)
        self.assertRegex(revisions[0], r"^[0-9a-f]{40}$")

    def test_invalid_selection_fails_before_any_fetch(self):
        for arguments in (("--tool", "FlameGraph", "--tool", "missing"),
                          ("--all", "--tool", "FlameGraph"), ("--tool",)):
            with self.subTest(arguments=arguments):
                result = self.run_bootstrap(*arguments)
                self.assertEqual(result.returncode, 2, result.stderr)
                self.assertFalse((self.root / ".cache").exists())
                self.assertFalse(self.log.exists())


if __name__ == "__main__":
    unittest.main()
