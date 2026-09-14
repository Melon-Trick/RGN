"""Compile real temporary inputs, including macro bodies and a malformed header."""

import os
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from clang import cindex
import audit_cpp_parse_coverage as audit


class CompilerCoverageTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cindex.Config.set_library_file(os.environ.get('LIBCLANG_LIBRARY', '/usr/lib/llvm-18/lib/libclang.so.1'))

    def test_header_and_macro_bodies_are_recorded(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'sample.h').write_text('#define VALUE 7\ninline int value(int n = VALUE) { return n; }\n')
            with patch.object(audit, 'ROOT', root):
                result = audit.inspect('sample.h', [])
            self.assertFalse(result['errors'])
            self.assertEqual([b['name'] for b in result['bodies']], ['value'])
            self.assertGreater(result['bodies'][0]['tokens'], 2)

    def test_unknown_type_and_broken_c_are_errors(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for name, text in [('broken.h', 'MissingType query();'), ('broken.c', 'int value() { return ???; }')]:
                (root / name).write_text(text)
                with patch.object(audit, 'ROOT', root):
                    result = audit.inspect(name, [])
                self.assertTrue(result['errors'], name)

    def test_system_include_from_compile_database(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            dependency = root / 'external headers'
            dependency.mkdir()
            (dependency / 'third_party.h').write_text('struct External { int value; };\n')
            (root / 'adapter.h').write_text('#include <third_party.h>\ninline int value(External e) { return e.value; }\n')
            includes = audit.include_arguments([{'arguments': ['clang++', '-isystem', str(dependency)]}])
            with patch.object(audit, 'ROOT', root):
                result = audit.inspect('adapter.h', includes)
            self.assertFalse(result['errors'])
            self.assertEqual([b['name'] for b in result['bodies']], ['value'])


if __name__ == '__main__':
    unittest.main()
