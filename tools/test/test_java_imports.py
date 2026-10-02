"""Inline qualification must not bypass Java import conventions."""
import importlib.util
from pathlib import Path
import unittest

SPEC = importlib.util.spec_from_file_location(
    "java_imports", Path(__file__).resolve().parents[1] / "lint/check_java_imports.py")
IMPORTS = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(IMPORTS)


class JavaImportTests(unittest.TestCase):
    def test_method_signature_body_and_annotation_rejected(self):
        for text in ("java.util.List<String> values() {}", "var x = java.util.List.of();",
                     "@org.example.Marker class Example {}"):
            self.assertTrue(IMPORTS.violations("Example.java", text))

    def test_imports_and_nested_type_names_allowed(self):
        source = "package org.example; import java.util.List;\n" \
                 "import static java.util.Collections.emptyList;\n" \
                 "class Example { List<String> values; NativeAbi.StructureHeader header; }"
        self.assertEqual(IMPORTS.violations("Example.java", source), [])

    def test_split_qualification_cannot_bypass_guard(self):
        self.assertTrue(IMPORTS.violations("Example.java", "java /* comment */ . util\n . List values;"))

    def test_javadoc_type_links_require_imports(self):
        self.assertTrue(IMPORTS.violations("Example.java", "/** {@link java.util.List} */"))

    def test_literals_and_ordinary_comments_are_data(self):
        source = 'String name = "org.example.Type // comment"; // java.util.List\n' \
                 '/* java.util.List */ char quote = \'"\';\n' \
                 'String block = """\njava.util.List /* data */\n""";'
        self.assertEqual(IMPORTS.violations("Example.java", source), [])

    def test_module_descriptor_service_identities_allowed(self):
        self.assertEqual(IMPORTS.violations("module-info.java",
                         "module org.example { uses org.example.Service; }"), [])

    def test_diagnostic_retains_source_line(self):
        failures = IMPORTS.violations("Example.java", 'String x = "line\\n";\n/*\ncomment\n*/\njava.util.List x;')
        self.assertEqual(len(failures), 1)
        self.assertTrue(failures[0].startswith("Example.java:5:"), failures)


if __name__ == "__main__":
    unittest.main()
