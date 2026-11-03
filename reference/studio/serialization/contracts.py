"""Wire-key catalogue and consumer guards; no scene or algorithm settings change."""
from __future__ import annotations

import copy
import importlib.util
import json
import re
import sys
import tempfile
import unittest
from pathlib import Path

import catalog

sys.path.insert(0, str(catalog.ROOT / "tools/config"))
from audit_numeric_defaults import tokens


def member_serializers(text: str) -> list[dict]:
    parts = tokens(text)
    result = []
    for index, token in enumerate(parts):
        if token.startswith("NLOHMANN_DEFINE_TYPE_") and parts[index + 1] == "(":
            end = parts.index(")", index + 2)
            names = [p for p in parts[index + 2:end] if p != ","]
            result.append(dict(macro=token, type=names[0], fields=names[1:]))
    return result


def source_failures(data: dict, read) -> list[str]:
    """Guard declared references, direct JSON accesses and macro-derived spellings.

    This is a scoped lexer guard, not C++ name resolution. Runtime visitor keys
    remain with the named shared field owners; native enum/value catalogues stay
    outside this field catalogue. Compiler and wire replay contracts complement it.
    """
    failures = []
    uses = {name: set() for name in data["formats"]}
    sources = {p for owner in data["formats"].values() for p in owner["sources"]}
    for source in sorted(sources):
        text = read(source)
        parts = tokens(text)
        braces = []
        for index, token in enumerate(parts):
            if token == "{":
                braces.append(index)
            elif token == "}":
                braces.pop()
            if token.endswith("_fields") and parts[index + 1:index + 2] == ["::"]:
                owner_name = token.removesuffix("_fields")
                key = parts[index + 2]
                owner = data["formats"].get(owner_name)
                if not owner or key not in owner["keys"] or source not in owner["sources"]:
                    failures.append(f"{source}: undeclared owner/key {token}::{key}")
                else:
                    uses[owner_name].add(key)
            if not token.startswith('"'):
                continue
            previous = parts[max(0, index - 8):index]
            direct = (previous[-1:] == ["["] and parts[index + 1:index + 2] == ["]"])
            member = len(previous) >= 3 and previous[-3] == "." and previous[-2] in {
                "at", "contains", "value"} and previous[-1] == "("
            size = previous[-1:] == [","] and "readJsonSize" in previous
            pair = False
            if previous[-1:] == ["{"] and parts[index + 1:index + 2] == [","]:
                opening = braces[-1]
                # {field, {"a", "b"}} contains array VALUES, whereas
                # {field, {{"name", value}}} contains an object FIELD.
                parent_prefix = parts[braces[-2] + 1:opening] if len(braces) > 1 else []
                value_array = (len(parent_prefix) == 2 and parent_prefix[0].startswith('"')
                               and parent_prefix[1] == ",") or (
                    len(parent_prefix) == 4 and parent_prefix[0].endswith("_fields")
                    and parent_prefix[1] == "::" and parent_prefix[3] == ",")
                # Named std::array value tables are already owned by their enums.
                preceding = parts[opening - 1] if opening else ""
                pair = not value_array and preceding in {"{", ",", "=", "return"}
            if direct or member or size or pair:
                failures.append(f"{source}: raw JSON field {token}")
        expected = [row for owner in data["formats"].values()
                    for row in owner.get("member_serializers", {}).get(source, [])]
        if member_serializers(text) != expected:
            failures.append(f"{source}: macro-derived wire fields changed")
    for name, owner in data["formats"].items():
        unused = set(owner["keys"]) - uses[name]
        if unused:
            failures.append(f"{name}: unconsumed keys {sorted(unused)}")
    return failures


class CatalogContracts(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = catalog.load_catalog()
        cls.sources = {p: (catalog.ROOT / p).read_text(encoding="utf-8")
                       for v in cls.data["formats"].values() for p in v["sources"]}

    def load_variant(self, data):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "keys.json"
            path.write_text(json.dumps(data), encoding="utf-8")
            return catalog.load_catalog(path)

    def test_generated_outputs_are_current(self):
        self.assertEqual(catalog.synchronize(self.data, catalog.ROOT, True), [])

    def test_stale_and_missing_generated_outputs_are_refused(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            self.assertTrue(catalog.synchronize(self.data, root, True))
            catalog.synchronize(self.data, root, False)
            target = root / catalog.PYTHON_OUTPUT
            target.write_text(target.read_text(encoding="utf-8").replace('"arrival_s"', '"arrival"'),
                              encoding="utf-8")
            self.assertEqual(catalog.synchronize(self.data, root, True), [catalog.PYTHON_OUTPUT])

    def test_duplicate_fields_are_refused(self):
        data = copy.deepcopy(self.data)
        data["formats"]["formation"]["keys"].append("enabled")
        with self.assertRaises(ValueError):
            self.load_variant(data)

    def test_retired_generated_header_cannot_remain_unnoticed(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            catalog.synchronize(self.data, root, False)
            stale = root / catalog.CPP_DIRECTORY / "retired.h"
            stale.write_text("// obsolete\n", encoding="utf-8")
            self.assertEqual(catalog.synchronize(self.data, root, True),
                             [stale.relative_to(root).as_posix()])

    def test_unsafe_field_symbols_are_refused(self):
        for symbol in ["class", "not-a-symbol", "__reserved"]:
            data = copy.deepcopy(self.data)
            data["formats"]["formation"]["keys"] = [symbol]
            with self.subTest(symbol=symbol), self.assertRaises(ValueError):
                self.load_variant(data)

    def test_sources_stay_with_studio_owner(self):
        data = copy.deepcopy(self.data)
        data["formats"]["formation"]["sources"] = ["modules/rgn-engine/src/engine.cpp"]
        with self.assertRaises(ValueError):
            self.load_variant(data)

    def test_all_consumers_and_derived_fields_match(self):
        self.assertEqual(source_failures(self.data, self.sources.__getitem__), [])

    def test_raw_reader_key_is_refused(self):
        source = "modules/rgn-studio/src/serialization/formation_json.h"
        changed = dict(self.sources)
        changed[source] = changed[source].replace('json.contains(formation_fields::guide)',
                                                  'json.contains("guide")')
        self.assertTrue(any("raw JSON field" in f for f in source_failures(self.data, changed.__getitem__)))

    def test_raw_writer_key_is_refused(self):
        source = "modules/rgn-studio/src/serialization/formation_json.h"
        changed = dict(self.sources)
        changed[source] = changed[source].replace("{formation_fields::enabled,", '{"enabled",')
        self.assertTrue(any("raw JSON field" in f for f in source_failures(self.data, changed.__getitem__)))

    def test_member_rename_cannot_silently_change_wire_fields(self):
        source = "modules/rgn-studio/src/serialization/formation_json.h"
        changed = dict(self.sources)
        changed[source] = changed[source].replace("maximumAssignments)", "assignmentsLimit)")
        self.assertTrue(any("macro-derived" in f for f in source_failures(self.data, changed.__getitem__)))

    def test_undeclared_key_reference_is_refused(self):
        source = "modules/rgn-studio/src/serialization/formation_json.h"
        changed = dict(self.sources)
        changed[source] = changed[source].replace("formation_fields::slots", "formation_fields::slotz")
        self.assertTrue(any("undeclared" in f for f in source_failures(self.data, changed.__getitem__)))

    def test_report_python_names_keep_historical_spelling(self):
        path = catalog.ROOT / catalog.PYTHON_OUTPUT
        spec = importlib.util.spec_from_file_location("report_keys_contract", path)
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        self.assertEqual(module.ReportFields.arrival_s, "arrival_s")
        self.assertEqual(module.ReportFields.terminal_observed, "terminal_observed")
        self.assertEqual(module.ReportFields.report_schema, "report_schema")


if __name__ == "__main__":
    unittest.main()
