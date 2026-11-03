"""Scope composition must retain coverage and execute shared validation only once."""

from contextlib import redirect_stdout
import io
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

import development
from development_scopes import compose_scopes, format_catalog, scope_catalog


class ScopeCompositionTests(unittest.TestCase):
    def setUp(self):
        self.policy = development.load_policy(development.POLICY)

    def test_intent_progress_selects_only_its_native_contract(self):
        _, selected = compose_scopes(self.policy, ["intent-progress"], [])
        self.assertEqual(selected, {"targets": ["rgn.intent-progress"],
                                    "tests": ["intent-progress"], "java": False, "python": False})

    def test_driven_preparation_covers_direct_header_consumers_once(self):
        _, selected = compose_scopes(self.policy, ["driven-preparation"], [])
        self.assertEqual(selected["targets"], [
            "rgn.driven-motion", "rgn.driven-motion-api", "rgn.engine-driven",
            "rgn.navigation-service", "rgn.movement-controller", "rgn.lab-physics-branch",
            "rgn.lab-ground-body-contracts", "rgn.lab-shared-scene",
        ])
        self.assertEqual(selected["tests"], [
            "driven-motion", "driven-motion-api", "engine-driven", "navigation-service",
            "movement-controller", "lab-physics-branch", "lab-ground-body-sphere",
            "lab-ground-body-slender", "lab-ground-body-wide", "lab-ground-body-mass-drag",
            "lab-ground-body-oblique-gravity", *["lab-shared-scene-" + str(i) for i in range(5)],
        ])
        self.assertFalse(selected["java"])
        self.assertFalse(selected["python"])
        _, combined = compose_scopes(self.policy, ["driven-preparation", "driven-intent-selection",
                                                   "lab-shared-scene", "lab-ground-body"], [])
        self.assertEqual(combined, selected)

    def test_nominal_support_public_keeps_only_its_public_consumers(self):
        _, selected = compose_scopes(self.policy, ["nominal-support-public"], [])
        self.assertEqual(selected, {
            "targets": ["rgn.avoidance-nominal-support-api", "rgn.prepared-avoidance-api", "rgn_c"],
            "tests": ["avoidance-nominal-support-api", "prepared-avoidance-api", "java-api-parity", "java-import-style"],
            "java": False, "python": False,
        })

    def test_moving_formation_api_keeps_only_its_transport(self):
        _, selected = compose_scopes(self.policy, ["moving-formation-api"], [])
        self.assertEqual(selected, {"targets": ["rgn.moving-formation-api", "rgn.moving-formation-progress-api"], "tests": ["moving-formation-api", "moving-formation-progress-api"], "java": False, "python": False})

    def test_service_destination_keeps_only_completion_owners(self):
        _, selected = compose_scopes(self.policy, ["service-destination"], [])
        self.assertEqual(selected["targets"], ["rgn.navigation-service", "rgn.movement-controller", "rgn.engine-driven", "rgn.engine-driven-interruption", "rgn.lab-physics-branch"])
        self.assertEqual(selected["tests"], ["navigation-service", "movement-controller", "engine-driven", "engine-driven-interruption", "lab-physics-branch"])
        self.assertFalse(selected["java"])
        self.assertFalse(selected["python"])
        _, combined = compose_scopes(self.policy, ["service-destination", "lab-physics-branch"], [])
        self.assertEqual(combined, selected)

    def test_lab_branch_scope_is_private_and_component_only(self):
        _, selected = compose_scopes(self.policy, ["lab-physics-branch"], [])
        self.assertEqual(selected, {"targets": ["rgn.lab-physics-branch"], "tests": ["lab-physics-branch"], "java": False, "python": False})

    def test_physical_cohort_selects_only_its_five_categories(self):
        names = ["lab-physical-cohort-" + str(i) for i in range(5)]
        _, selected = compose_scopes(self.policy, ["lab-physical-cohort"], [])
        self.assertEqual(selected, {"targets": ["rgn.lab-physics-branch"], "tests": names,
                                    "java": False, "python": False})
        _, combined = compose_scopes(self.policy, ["lab-physical-cohort", "lab-physics-branch"], [])
        self.assertEqual(combined["targets"], ["rgn.lab-physics-branch"])
        self.assertEqual(combined["tests"], names + ["lab-physics-branch"])
        self.assertFalse(combined["java"])
        self.assertFalse(combined["python"])

    def test_shared_scene_scope_keeps_coupled_contacts_component_only(self):
        names = ["lab-shared-scene-" + str(i) for i in range(5)]
        _, selected = compose_scopes(self.policy, ["lab-shared-scene"], [])
        self.assertEqual(selected, {"targets": ["rgn.lab-shared-scene"], "tests": names,
                                    "java": False, "python": False})
        _, repeated = compose_scopes(self.policy, ["lab-shared-scene", "lab-shared-scene"], [])
        self.assertEqual(repeated, selected)
        _, combined = compose_scopes(self.policy, ["lab-shared-scene", "lab-physics-branch"], [])
        self.assertEqual(combined["targets"], ["rgn.lab-shared-scene", "rgn.lab-physics-branch"])
        self.assertEqual(combined["tests"], names + ["lab-physics-branch"])
        self.assertFalse(combined["java"])
        self.assertFalse(combined["python"])

    def test_ground_body_scope_is_five_private_physical_categories(self):
        _, selected = compose_scopes(self.policy, ["lab-ground-body"], [])
        self.assertEqual(selected, {"targets": ["rgn.lab-ground-body-contracts"], "tests": ["lab-ground-body-sphere", "lab-ground-body-slender", "lab-ground-body-wide", "lab-ground-body-mass-drag", "lab-ground-body-oblique-gravity"], "java": False, "python": False})

    def test_terminal_profile_scope_keeps_only_original_physical_refusals(self):
        _, selected = compose_scopes(self.policy, ["lab-terminal-profile"], [])
        self.assertEqual(selected, {"targets": ["rgn.lab-physics-branch"], "tests": ["lab-terminal-linear", "lab-terminal-natural"], "java": False, "python": False})
        _, combined = compose_scopes(self.policy, ["lab-terminal-profile", "lab-physics-branch"], [])
        self.assertEqual(combined["targets"], ["rgn.lab-physics-branch"])
        self.assertEqual(combined["tests"], ["lab-terminal-linear", "lab-terminal-natural", "lab-physics-branch"])

    def test_driven_intent_scope_keeps_only_direct_consumers(self):
        _, selected = compose_scopes(self.policy, ["driven-intent-selection"], [])
        self.assertEqual(selected["targets"], ["rgn.driven-motion", "rgn.driven-motion-api", "rgn.movement-controller", "rgn.lab-physics-branch"])
        self.assertEqual(selected["tests"], ["driven-motion", "driven-motion-api", "movement-controller", "lab-physics-branch"])
        self.assertFalse(selected["java"])
        self.assertFalse(selected["python"])

    def test_service_completion_scope_keeps_only_direct_owners(self):
        _, selected = compose_scopes(self.policy, ["service-completion"], [])
        names = ["driven-motion", "driven-motion-api", "engine-driven",
                 "engine-driven-interruption", "engine-composite-traffic",
                 "engine-moving-formation", "engine-setup", "lab-physics-branch"]
        self.assertEqual(selected["targets"], ["rgn." + name for name in names])
        self.assertEqual(selected["tests"], names)
        self.assertFalse(selected["java"])
        self.assertFalse(selected["python"])

    def test_motion_driver_evaluation_keeps_only_model_and_driven_contracts(self):
        _, model = compose_scopes(self.policy, ["motion-model-api"], [])
        self.assertEqual(model, {"targets": ["rgn.motion-model-api"], "tests": ["motion-model-api"], "java": False, "python": False})
        _, selected = compose_scopes(self.policy, ["motion-driver-evaluation"], [])
        self.assertEqual(selected, {"targets": ["rgn.motion-model-api", "rgn.driven-motion"], "tests": ["motion-model-api", "driven-motion"], "java": False, "python": False})

    def test_studio_driven_receipt_selects_direct_consumers_only(self):
        _, journey = compose_scopes(self.policy, ["studio-driven-receipt-journeys"], [])
        self.assertEqual(journey, {"targets": ["rgn.editor-composed-dynamics-tests"], "tests": ["editor-composed-dynamics"], "java": False, "python": False})
        _, selected = compose_scopes(self.policy, ["studio-driven-receipt"], [])
        self.assertEqual(selected["targets"], ["rgn.editor-dynamics-tests", "rgn.editor-composed-dynamics-tests", "rgn.editor-actor-motion-tests", "rgn.editor-actor-frame-tests", "rgn.editor-actor-admission-tests", "rgn.editor-frame-recording-tests"])
        self.assertEqual(selected["tests"], ["editor-dynamics", "editor-composed-dynamics", "editor-actor-motion", "editor-actor-frame", "editor-actor-admission", "editor-frame-recording", "editor-serialization-keys"])
        self.assertFalse(selected["java"])
        self.assertFalse(selected["python"])

    def test_java_driven_receipt_keeps_gradle_main_separate(self):
        _, selected = compose_scopes(self.policy, ["java-driven-receipt"], [])
        self.assertEqual(selected["targets"], ["rgn.java-abi-layout"])
        self.assertEqual(selected["tests"], ["java-abi-layout", "java-import-style", "java-api-parity"])
        self.assertFalse(selected["java"])
        self.assertFalse(selected["python"])

    def test_driven_receipt_abi_selects_only_transport_and_layout(self):
        _, selected = compose_scopes(self.policy, ["driven-receipt-abi"], [])
        self.assertEqual(selected["targets"], ["rgn.driven-motion-api", "rgn.java-abi-layout", "rgn.c-api-signatures"])
        self.assertEqual(selected["tests"], ["driven-motion-api", "java-abi-layout", "c-api-signatures", "c-api-v1-7-layout", "c-api-exports"])
        self.assertFalse(selected["java"])
        self.assertFalse(selected["python"])

    def test_single_scopes_preserve_every_existing_selection(self):
        before = json.dumps(self.policy, sort_keys=True)
        for name, expected in self.policy["scopes"].items():
            with self.subTest(scope=name):
                names, result = compose_scopes(self.policy, [name], [])
                self.assertEqual(names, [name])
                self.assertEqual(result, expected)
        self.assertEqual(json.dumps(self.policy, sort_keys=True), before)

    def test_native_java_union_retains_contracts_in_requested_order(self):
        requested = ["stationary-cohort-publication", "bindings", "stationary-cohort-publication"]
        names, result = compose_scopes(self.policy, requested, ["native/src/change.cpp"])
        self.assertEqual(names, requested[:2])
        for key in ("targets", "tests"):
            expected = list(dict.fromkeys(entry for name in names for entry in self.policy["scopes"][name][key]))
            self.assertEqual(result[key], expected)
            self.assertEqual(len(result[key]), len(set(result[key])))
        self.assertTrue(result["java"])
        self.assertFalse(result["python"])

    def test_full_selection_cannot_be_narrowed_by_composition(self):
        for names in (["bindings", "full", "docs"], ["full", "tools"], ["full", "full"]):
            _, result = compose_scopes(self.policy, names, [])
            self.assertEqual(result, self.policy["scopes"]["full"])

    def test_tools_and_java_keep_both_validation_stages(self):
        _, result = compose_scopes(self.policy, ["tools", "bindings"], [])
        self.assertTrue(result["java"])
        self.assertTrue(result["python"])
        self.assertEqual(result["tests"], self.policy["scopes"]["bindings"]["tests"])

    def test_auto_preserves_conservative_selection_and_rejects_mixing(self):
        for paths, expected in (([], "full"), (["native/src/a.cpp"], "full"),
                                (["README.md"], "docs"), (["modules/rgn-java/A.java"], "bindings")):
            for requested in (None, ["auto"], ["auto", "auto"]):
                names, result = compose_scopes(self.policy, requested, paths)
                self.assertEqual(names, [expected])
                self.assertEqual(result, self.policy["scopes"][expected])
        for requested in (["auto", "bindings"], ["missing"], ["docs", "missing"]):
            with self.assertRaises(ValueError):
                compose_scopes(self.policy, requested, [])

    def test_catalog_discovers_owners_by_name_target_or_contract(self):
        catalog = scope_catalog(self.policy)
        self.assertEqual(list(catalog), sorted(self.policy["scopes"]))
        for query, name in (("STATIONARY-COHORT-PUBLICATION", "stationary-cohort-publication"),
                            ("rgn_c", "bindings"), ("java-import-style", "bindings")):
            self.assertIn(name, scope_catalog(self.policy, query))
        self.assertEqual(scope_catalog(self.policy, "no-such-scope"), {})
        self.assertIn("full | all | all | yes | yes", format_catalog(catalog))

    def test_inventory_needs_neither_valid_git_base_nor_build(self):
        result = subprocess.run(
            [sys.executable, str(Path(development.__file__)), "--list-scopes", "bindings",
             "--base", "no-such-revision", "--build", "no-such-build"],
            text=True, capture_output=True, check=False)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("bindings |", result.stdout)

    def test_cli_executes_one_combined_graph_and_retains_selection(self):
        with tempfile.TemporaryDirectory() as directory:
            argv = ["development.py", "--scope", "bindings", "--scope", "bindings",
                    "--scope", "tools", "--output", directory]
            with patch.object(sys, "argv", argv), patch.dict(development.os.environ), redirect_stdout(io.StringIO()), \
                    patch.object(development, "changed_files", return_value=[]), \
                    patch.object(development, "native_steps") as native, \
                    patch.object(development, "java_steps") as java, \
                    patch.object(development, "resolve_tool", return_value="cmake"), \
                    patch.object(development.Report, "run", return_value="test-head") as run:
                self.assertEqual(development.main(), 0)
            native.assert_called_once()
            java.assert_called_once()
            self.assertEqual([call.args[0] for call in run.call_args_list], ["diff", "revision", "python"])
            reports = list(Path(directory).rglob("regression.json"))
            self.assertEqual(len(reports), 1)
            report = json.loads(reports[0].read_text(encoding="utf-8"))
            self.assertEqual(report["scope"], "bindings+tools")
            self.assertEqual(report["scopes"], ["bindings", "tools"])
            self.assertEqual(report["selection"]["tests"], self.policy["scopes"]["bindings"]["tests"])
            self.assertFalse(report["performance_gate"])
            self.assertTrue(report["passed"])

    def test_failed_native_stage_never_starts_java(self):
        with tempfile.TemporaryDirectory() as directory:
            argv = ["development.py", "--scope", "bindings", "--scope", "docs", "--output", directory]
            with patch.object(sys, "argv", argv), patch.dict(development.os.environ), redirect_stdout(io.StringIO()), \
                    patch.object(development, "changed_files", return_value=[]), \
                    patch.object(development, "native_steps", side_effect=RuntimeError("fixture refusal")), \
                    patch.object(development, "java_steps") as java, \
                    patch.object(development.Report, "run", return_value="test-head"):
                self.assertEqual(development.main(), 1)
            java.assert_not_called()


if __name__ == "__main__":
    unittest.main()
