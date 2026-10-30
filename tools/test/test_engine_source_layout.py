"""Versioned source roots must not weaken retained workload or command checks."""

from pathlib import Path
import tempfile
import unittest

from regression.cmake import engine_source, protected_files
from regression.policy import command


class EngineSourceLayout(unittest.TestCase):
    def test_each_revision_resolves_its_own_source_owner(self):
        for relative in ("native", "modules/rgn-engine"):
            with self.subTest(relative=relative), tempfile.TemporaryDirectory() as directory:
                root = Path(directory)
                owner = root / relative
                owner.mkdir(parents=True)
                self.assertEqual(engine_source(root), owner)

    def test_missing_and_ambiguous_owners_refuse(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            with self.assertRaisesRegex(ValueError, "one Engine source owner"):
                engine_source(root)
            (root / "native").mkdir()
            (root / "modules/rgn-engine").mkdir(parents=True)
            with self.assertRaisesRegex(ValueError, "one Engine source owner"):
                engine_source(root)

    def test_relocated_workloads_keep_identity_and_content_checks(self):
        with tempfile.TemporaryDirectory() as directory:
            sources = {version: Path(directory) / version for version in ("reference", "candidate")}
            for version, relative in (("reference", "native"), ("candidate", "modules/rgn-engine")):
                path = sources[version] / relative / "benchmarks/input.cpp"
                path.parent.mkdir(parents=True)
                path.write_text("int unchanged() { return 1; }\n", encoding="utf-8")
            result = protected_files(sources, ["native/benchmarks/*.cpp"])
            self.assertEqual(list(result["sha256"]), ["native/benchmarks/input.cpp"])
            target = sources["candidate"] / "modules/rgn-engine/benchmarks/input.cpp"
            target.write_text("int changed() { return 2; }\n", encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "workload changed"):
                protected_files(sources, ["native/benchmarks/*.cpp"])
            target.unlink()
            with self.assertRaisesRegex(ValueError, "Empty protected"):
                protected_files(sources, ["native/benchmarks/*.cpp"])

    def test_non_native_baselines_and_placeholder_guards_remain_independent(self):
        with tempfile.TemporaryDirectory() as directory:
            sources = {version: Path(directory) / version for version in ("reference", "candidate")}
            for root in sources.values():
                root.mkdir()
                (root / "baseline.txt").write_text("same\n", encoding="utf-8")
            self.assertEqual(protected_files(sources, ["*.txt"])["added"], [])
        context = {"reference_engine_source": "/reference/native", "candidate_engine_source": "/candidate/modules/rgn-engine"}
        self.assertEqual(command(["{reference_engine_source}/include", "{candidate_engine_source}/include"], context),
                         ["/reference/native/include", "/candidate/modules/rgn-engine/include"])
        with self.assertRaisesRegex(ValueError, "Unknown or unsupported"):
            command(["{unowned_source}"], context)


if __name__ == "__main__":
    unittest.main()
