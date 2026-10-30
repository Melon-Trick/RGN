"""Invoke only the dependency-free Gradle publication-owner contracts."""

import os
from pathlib import Path
import re
import subprocess
import unittest


class PublicationStorage(unittest.TestCase):
    def test_owned_repository_transactions(self):
        root = Path(__file__).resolve().parents[2]
        wrapper = root / ("gradlew.bat" if os.name == "nt" else "gradlew")
        result = subprocess.run(
            [str(wrapper), "--console=plain", ":buildSrc:publicationContractTest"],
            cwd=root, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=False,
        )
        output = result.stdout.decode("utf-8", errors="replace").replace("\r\n", "\n")
        print(output)
        self.assertEqual(result.returncode, 0, output)
        counts = re.findall(r"^publication_contract_checks=(\d+)$", output, re.MULTILINE)
        self.assertEqual(len(counts), 1, output)
        self.assertGreater(int(counts[0]), 0)


if __name__ == "__main__":
    unittest.main()
