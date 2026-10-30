"""Formatting must preserve the audit; numeric/type/operator changes must not."""
import importlib.util
from pathlib import Path
import tempfile
import unittest

SPEC = importlib.util.spec_from_file_location(
    "numeric_default_audit", Path(__file__).resolve().parents[1] / "config/audit_numeric_defaults.py")
AUDIT = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(AUDIT)


class NumericDefaultAuditTests(unittest.TestCase):
    def scan(self, text):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            api = root / "modules/rgn-engine/include/rgn"
            api.mkdir(parents=True)
            (api / "fixture.h").write_text(text, encoding="utf8")
            return AUDIT.candidates(root)

    def test_macro_continuations_preserve_complete_initializer(self):
        single = "#define RGN_RADIUS_INIT {sizeof(uint32_t), 0, {3.0F, 4.0F}}\n"
        wrapped = "#define RGN_RADIUS_INIT \\\n  {sizeof(uint32_t), 0, \\\n    {3.0F, 4.0F}}\n"
        self.assertEqual(self.scan(single), self.scan(wrapped))
        self.assertEqual(len(self.scan(wrapped)), 1)

    def test_multiline_enum(self):
        self.assertEqual(self.scan("enum { MAXIMUM_SIZE = 3, MINIMUM_SIZE = 1 };"),
                         self.scan("enum {\n MAXIMUM_SIZE = 3,\n MINIMUM_SIZE = 1\n};"))

    def test_typedef_enum(self):
        self.assertEqual(self.scan("typedef enum Bounds { MAXIMUM_SIZE = 3 } Bounds;"),
                         self.scan("typedef enum Bounds {\n MAXIMUM_SIZE = 3\n} Bounds;"))

    def test_wrapped_member(self):
        self.assertEqual(self.scan("float maximumSpeed{3.0F};"),
                         self.scan("float maximumSpeed{\n3.0F\n};"))

    def test_class_continuation_does_not_swallow_members(self):
        rows = self.scan("class Pipeline final\n : public Base {\npublic:\n"
                         "float maximumSpeed{3.0F};\n};")
        self.assertEqual(rows, self.scan("float maximumSpeed{3.0F};"))

    def test_numeric_literal_change_is_detected(self):
        self.assertNotEqual(self.scan("float maximumSpeed{3.0F};"),
                            self.scan("float maximumSpeed{4.0F};"))

    def test_literal_suffix_change_is_detected(self):
        self.assertNotEqual(self.scan("auto maximumSpeed{3.0F};"),
                            self.scan("auto maximumSpeed{3.0};"))

    def test_operator_change_is_detected(self):
        self.assertNotEqual(self.scan("float maximumSpeed{3.0F + 4.0F};"),
                            self.scan("float maximumSpeed{3.0F - 4.0F};"))

    def test_distinct_operator_tokens_stay_distinct(self):
        self.assertNotEqual(AUDIT.tokens("a + +b"), AUDIT.tokens("a++b"))

    def test_digits_in_identifiers_are_not_defaults(self):
        self.assertEqual(self.scan("float maximumSpeed{limit32};"), [])

    def test_generated_defaults_stay_excluded(self):
        self.assertEqual(self.scan("float maximumSpeed{configuration :: defaults :: speed32};"), [])

    def test_comments_do_not_change_tokens(self):
        self.assertEqual(self.scan("float maximumSpeed{3.0F};"),
                         self.scan("/* size 9 */float maximumSpeed{/* 4 */3.0F}; // 5"))

    def test_comment_like_string_and_literal_spacing_are_preserved(self):
        text = 'const char* maximumLabel{"3 // { 4"};'
        self.assertNotEqual(self.scan(text), self.scan(text.replace("3 // { 4", "3//{4")))

    def test_raw_string_braces_are_not_syntax(self):
        text = 'const char* maximumLabel{R"tag({ // 3 })tag"};'
        self.assertEqual(len(self.scan(text)), 1)

    def test_unterminated_value_is_refused(self):
        with self.assertRaises(ValueError):
            self.scan("float maximumSpeed{\n3.0F")

    def test_added_and_removed_defaults_are_detected(self):
        original = self.scan("float maximumSpeed{3.0F};")
        self.assertNotEqual(original, self.scan(""))
        self.assertNotEqual(original, self.scan("float maximumSpeed{3.0F};\nfloat radius{.5F};"))


if __name__ == "__main__":
    unittest.main()
