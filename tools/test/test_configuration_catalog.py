"""Configuration metadata must describe exact native domain endpoints."""
import importlib.util
import json
import re
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
SPEC = importlib.util.spec_from_file_location('configuration_catalog_generator', ROOT / 'tools/config/generate_navigation_config.py')
GENERATOR = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(GENERATOR)


class ConfigurationCatalogTests(unittest.TestCase):
    def load(self, default=1.0, **bounds):
        schema = {'schemaVersion': 3, 'values': [{'key': 'domain.group.value', 'domain': 'domain',
            'group': 'group', 'name': 'value', 'type': 'float', 'classification': 'setting',
            'default': default, 'unit': 'test', 'description': 'test', **bounds}]}
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'schema.json'
            path.write_text(json.dumps(schema), encoding='utf-8')
            with patch.object(GENERATOR, 'SCHEMA', path):
                return GENERATOR.load_schema()

    def test_open_bound_accepts_inside_default(self):
        self.assertEqual(self.load(exclusiveMaximum=2.0)['values'][0]['default'], 1.0)

    def test_open_bound_rejects_default_at_endpoint(self):
        with self.assertRaisesRegex(ValueError, 'exclusive'):
            self.load(default=2.0, exclusiveMaximum=2.0)

    def test_open_bound_rejects_default_above_endpoint(self):
        with self.assertRaisesRegex(ValueError, 'exclusive'):
            self.load(default=3.0, exclusiveMaximum=2.0)

    def test_open_bound_rejects_nonfinite_and_boolean_metadata(self):
        for bound in [float('inf'), float('-inf'), float('nan'), True]:
            with self.subTest(bound=bound), self.assertRaises(ValueError):
                self.load(exclusiveMaximum=bound)

    def test_open_bound_rejects_nonfinite_or_nonnumeric_default(self):
        for value in [float('inf'), float('-inf'), float('nan'), True, None, '1']:
            with self.subTest(value=value), self.assertRaises(ValueError):
                self.load(default=value, exclusiveMaximum=2.0)

    def test_open_bound_rejects_unrepresentable_metadata(self):
        with self.assertRaises(ValueError):
            self.load(exclusiveMaximum=10 ** 400)

    def test_two_upper_bound_forms_are_ambiguous(self):
        with self.assertRaisesRegex(ValueError, 'maximum'):
            self.load(maximum=2.0, exclusiveMaximum=3.0)

    def test_existing_inclusive_endpoint_is_retained(self):
        self.assertEqual(self.load(default=2.0, maximum=2.0)['values'][0]['default'], 2.0)

    def test_docs_express_inclusivity_without_rounding(self):
        text = GENERATOR.render_docs(self.load(minimum=0.0, exclusiveMaximum=2.0))
        self.assertIn('0.0 <= x < 2.0', text)
        self.assertIn('0.0 .. 2.0', GENERATOR.render_docs(self.load(minimum=0.0, maximum=2.0)))

    def test_open_upper_bound_without_lower_bound_is_readable(self):
        self.assertIn('x < 2.0', GENERATOR.render_docs(self.load(exclusiveMaximum=2.0)))

    def test_native_fixture_is_generated_from_catalog(self):
        schema = GENERATOR.load_schema()
        text = GENERATOR.render_ground_bounds(schema)
        self.assertEqual(text.splitlines()[0], 'field,minimum,maximum,maximum_exclusive')
        self.assertEqual(len(text.splitlines()), 4)
        for item in schema['values']:
            if item['key'] == 'ground.polygonization.maximumVerticesPerPolygon':
                self.assertIn(f"maximumVerticesPerPolygon,{item['minimum']},{item['maximum']},false", text)

    def test_fixture_is_part_of_the_staleness_guard(self):
        self.assertEqual(GENERATOR.OUTPUTS[ROOT / 'modules/rgn-java/src/test/resources/ground_configuration_bounds.csv'], 'ground_bounds')

    def test_lab_wire_catalog_matches_independent_schema_and_reader(self):
        schema = json.loads((ROOT / 'test/lab/scenarios/scenario.schema.json').read_text())
        keys = set()
        def visit(node):
            if isinstance(node, dict):
                keys.update(node.get('properties', {}))
                for value in node.values():
                    visit(value)
            elif isinstance(node, list):
                for value in node:
                    visit(value)
        visit(schema)
        keys.discard('$schema')  # Optional metadata is not read as a scenario value.
        header = (ROOT / 'test/lab/include/rgn/test_lab/io/scenario_keys.h').read_text()
        entries = dict(re.findall(r'inline constexpr char (\w+)\[\] = "([^"]+)";', header))
        self.assertEqual(set(entries.values()), keys)
        self.assertEqual(len(entries), len(keys))
        reader = (ROOT / 'test/lab/src/scenario.cpp').read_text()
        self.assertEqual(set(re.findall(r'scenario_keys::(\w+)', reader)), set(entries))


if __name__ == '__main__':
    unittest.main()
