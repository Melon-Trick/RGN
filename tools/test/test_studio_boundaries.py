"""Negative fixtures for the extracted Studio dependency boundaries."""

from collections import Counter
from contextlib import contextmanager
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from check_studio_boundaries import _snapshot_resolver, violations


@contextmanager
def resolution_observations():
    calls = Counter()
    resolve, lstat = Path.resolve, Path.lstat

    def counted_resolve(path, *args, **kwargs):
        calls[path] += 1
        return resolve(path, *args, **kwargs)

    def counted_lstat(path, *args, **kwargs):
        calls[path] += 1
        return lstat(path, *args, **kwargs)

    with patch.object(Path, "resolve", counted_resolve), \
            patch.object(Path, "lstat", counted_lstat):
        yield calls


class StudioBoundaryTests(unittest.TestCase):
    @staticmethod
    def populate(root, sources):
        for path, text in sources.items():
            file = root / path
            file.parent.mkdir(parents=True, exist_ok=True)
            file.write_text(text, encoding="utf-8")

    def check(self, sources):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            self.populate(root, sources)
            return violations(root)

    def test_repeated_includes_bound_filesystem_resolution_work(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory).resolve()
            target = root / "include/rgn_editor/view/options.h"
            sources = {"include/rgn_editor/view/options.h": "#pragma once\n"}
            for index in range(4):
                sources[f"src/view/source{index}.cpp"] = (
                    "#include <rgn_editor/view/options.h>\n" * 3)
            self.populate(root, sources)
            with resolution_observations() as calls:
                self.assertEqual(violations(root), [])
            self.assertEqual(calls[target], 1,
                             "one snapshot must not repeatedly resolve the same owned header")

    def test_resolution_cache_belongs_to_one_audit(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory).resolve()
            target = root / "include/rgn_editor/view/options.h"
            self.populate(root, {
                "include/rgn_editor/view/options.h": "#pragma once\n",
                "src/view/options.cpp": "#include <rgn_editor/view/options.h>\n",
            })
            with resolution_observations() as calls:
                self.assertEqual(violations(root), [])
                self.assertEqual(violations(root), [])
            self.assertEqual(calls[target], 2,
                             "each independent audit must refresh its filesystem observations")

    def test_retargeted_symlink_is_not_cached_across_audits(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            self.populate(root, {
                "include/rgn_editor/view/safe.h": "#pragma once\n",
                "include/rgn_editor/application.h": "#pragma once\n",
                "src/view/options.cpp": '#include "alias.h"\n',
            })
            alias = root / "src/view/alias.h"
            try:
                alias.symlink_to(root / "include/rgn_editor/view/safe.h")
            except OSError as error:
                self.skipTest(f"symbolic links unavailable: {error}")
            self.assertEqual(violations(root), [])
            alias.unlink()
            alias.symlink_to(root / "include/rgn_editor/application.h")
            errors = violations(root)
            self.assertTrue(any("orchestrator include/rgn_editor/application.h" in error
                                for error in errors), errors)

    def test_parent_traversal_follows_directory_symlink_first(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            self.populate(root, {
                "include/rgn_editor/scene/document.h": "#pragma once\n",
                "src/view/document.h": "#pragma once\n",
                "src/view/options.cpp": '#include "bridge/../document.h"\n',
            })
            target = root / "include/rgn_editor/scene/nested"
            target.mkdir()
            try:
                (root / "src/view/bridge").symlink_to(target, target_is_directory=True)
            except OSError as error:
                self.skipTest(f"directory symbolic links unavailable: {error}")
            errors = violations(root)
            self.assertTrue(any("orchestrator include/rgn_editor/scene/document.h" in error
                                for error in errors), errors)

    def test_missing_parent_normalization_stays_conservative(self):
        errors = self.check({
            "include/rgn_editor/application.h": "#pragma once\n",
            "src/view/options.cpp":
                '#include "missing/../../../include/rgn_editor/application.h"\n',
        })
        self.assertTrue(any("orchestrator include/rgn_editor/application.h" in error
                            for error in errors), errors)

    def test_snapshot_resolution_matches_native_paths_and_errors(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "directory/nested").mkdir(parents=True)
            (root / "normal.h").write_text("", encoding="utf-8")
            cases = [root / "normal.h", root / "missing/../normal.h",
                     root / "normal.h/../normal.h", root / "invalid\0name.h",
                     Path("missing/../relative.h"),
                     root.joinpath(*(["m"] * 1200), "leaf.h")]
            try:
                (root / "alias.h").symlink_to(root / "normal.h")
                (root / "bridge").symlink_to(root / "directory/nested",
                                              target_is_directory=True)
                (root / "dangling.h").symlink_to(root / "missing/../normal.h")
                (root / "cycle-a").symlink_to(root / "cycle-b")
                (root / "cycle-b").symlink_to(root / "cycle-a")
            except OSError:
                pass  # The separate symlink tests report unavailable host capability.
            else:
                cases += [root / "alias.h", root / "bridge/../normal.h",
                          root / "dangling.h", root / "cycle-a"]

            def outcome(resolve, path):
                try:
                    return "path", resolve(path)
                except (OSError, RuntimeError, ValueError) as error:
                    return "error", type(error)

            canonical = _snapshot_resolver()
            for path in cases:
                with self.subTest(path=str(path)):
                    self.assertEqual(outcome(canonical, path), outcome(Path.resolve, path))

    def test_selection_cannot_read_backend_input_transitively(self):
        for include in ("imgui.h", "sokol_gfx.h", "ImGuizmo.h"):
            with self.subTest(include=include):
                errors = self.check({
                    "src/viewport/selection/controller.cpp": '#include "helper.h"\n',
                    "src/viewport/selection/helper.h": f'#include <{include}>\n',
                })
                self.assertTrue(any(e.startswith("selection:") for e in errors), errors)

    def test_selection_cannot_reintroduce_application_or_runner(self):
        for owner in ("application.h", "runner.h"):
            errors = self.check({
                "src/viewport/selection/controller.cpp": f'#include <rgn_editor/{owner}>\n',
                f"include/rgn_editor/{owner}": "#pragma once\n",
            })
            self.assertTrue(any(e.startswith("selection:") for e in errors), errors)

    def test_empty_inventory_cannot_pass(self):
        self.assertTrue(self.check({}))

    def test_view_contract_is_independent(self):
        self.assertEqual(self.check({
            "include/rgn_editor/view/options.h": "#include <array>\n",
            "src/view/options.cpp": "#include <rgn_editor/view/options.h>\n",
        }), [])

    def test_relative_and_transitive_includes_cannot_bypass_boundary(self):
        for spelling in ("../scene/document.h", "rgn_editor/scene/document.h"):
            with self.subTest(spelling=spelling):
                errors = self.check({
                    "include/rgn_editor/scene/document.h": "#pragma once\n",
                    "include/rgn_editor/actors/definition.h": f'#include "{spelling}"\n',
                    "include/rgn_editor/timeline/history.h": '#include <rgn_editor/actors/definition.h>\n',
                })
                self.assertTrue(any(e.startswith("actors:") for e in errors), errors)
                self.assertTrue(any(e.startswith("timeline:") for e in errors), errors)

    def test_bare_sibling_include_is_resolved(self):
        errors = self.check({
            "src/view/options.cpp": '#include "adapter.h"\n',
            "src/view/adapter.h": '#include <rgn_editor/application.h>\n',
            "include/rgn_editor/application.h": "#pragma once\n",
        })
        self.assertTrue(any("orchestrator" in e for e in errors), errors)

    def test_unknown_owned_include_is_not_a_system_library(self):
        self.assertTrue(self.check({
            "src/view/options.cpp": '#include <rgn_editor/missing.h>\n',
        }))

    def test_native_backend_cannot_enter_view_values(self):
        self.assertTrue(self.check({
            "src/view/options.cpp": '#include <rgn/navigation/navigation.h>\n',
        }))

    def test_configuration_panel_is_not_a_view_value(self):
        panel = "include/rgn_editor/panels/reservation_cbs_controls.h"
        sources = {
            panel: '#include <rgn/motion/control/navigation_reservation_cbs_settings.h>\n',
            "src/panels/reservation_cbs_controls.cpp":
                '#include <rgn_editor/panels/reservation_cbs_controls.h>\n#include <imgui.h>\n',
            "src/runner_panel.cpp": '#include <rgn_editor/panels/reservation_cbs_controls.h>\n',
        }
        self.assertEqual(self.check(sources), [])
        sources["src/view/options.cpp"] = '#include <rgn_editor/panels/reservation_cbs_controls.h>\n'
        errors = self.check(sources)
        self.assertTrue(any(e.startswith("view:") and "another feature" in e for e in errors), errors)
        self.assertTrue(any(e.startswith("view:") and "navigation_reservation_cbs_settings.h" in e
                            for e in errors), errors)

    def test_arrival_policy_owns_values_and_native_contracts_only(self):
        policy = "include/rgn_editor/coordination/arrival/placement.h"
        native = '#include <rgn/planning/coordination/navigation_arrival_layout.h>\n'
        self.assertEqual(self.check({policy: native}), [])
        for dependency in ("imgui.h", "Jolt/Jolt.h", "rgn_editor/actors/definition.h"):
            sources = {policy: native + f'#include <{dependency}>\n'}
            if dependency.startswith("rgn_editor/"):
                sources["include/" + dependency] = "#pragma once\n"
            errors = self.check(sources)
            self.assertTrue(any(e.startswith("arrival-policy:") for e in errors), errors)

    def test_cohort_pipeline_composes_scene_and_feature_contracts(self):
        self.assertEqual(self.check({
            "src/coordination/cohorts/cohort_publication.cpp":
                '#include <rgn_editor/scene/document.h>\n'
                '#include <rgn_editor/coordination/arrival/placement.h>\n'
                '#include <rgn_editor/coordination/reservations/actor_continuation.h>\n',
            "include/rgn_editor/scene/document.h": "#pragma once\n",
            "include/rgn_editor/coordination/arrival/placement.h": "#pragma once\n",
            "include/rgn_editor/coordination/reservations/actor_continuation.h": "#pragma once\n",
        }), [])

    def test_cohort_pipeline_cannot_depend_on_consumers(self):
        for consumer in ("runner.h", "application.h"):
            errors = self.check({
                "src/coordination/cohorts/cohort_publication.cpp":
                    f'#include <rgn_editor/{consumer}>\n',
                "include/rgn_editor/" + consumer: "#pragma once\n",
            })
            self.assertTrue(any(e.startswith("cohort-pipeline:") for e in errors), errors)

    def test_cohort_pipeline_cannot_import_backend_transitively(self):
        errors = self.check({
            "src/coordination/cohorts/cohort_publication.cpp":
                '#include <rgn_editor/scene/document.h>\n',
            "include/rgn_editor/scene/document.h": '#include <Jolt/Jolt.h>\n',
        })
        self.assertTrue(any(e.startswith("cohort-pipeline:") for e in errors), errors)

    def test_arrival_policy_cannot_depend_on_cohort_pipeline(self):
        errors = self.check({
            "include/rgn_editor/coordination/arrival/placement.h":
                '#include <rgn_editor/coordination/cohorts/cohort_publication.h>\n',
            "include/rgn_editor/coordination/cohorts/cohort_publication.h": "#pragma once\n",
        })
        self.assertTrue(any(e.startswith("arrival-policy:") for e in errors), errors)

    def test_actor_values_may_use_native_contracts(self):
        self.assertEqual(self.check({
            "include/rgn_editor/actors/definition.h": '#include <rgn/motion/agent/agent_profile.h>\n',
        }), [])

    def test_reserved_execution_depends_on_actor_and_native_contracts(self):
        self.assertEqual(self.check({
            "src/coordination/reservations/actor_continuation.cpp":
                '#include <rgn_editor/actors/runtime/actor_state.h>\n',
            "include/rgn_editor/actors/runtime/actor_state.h":
                '#include <rgn/motion/control/reserved_movement_continuation.h>\n',
        }), [])

    def test_reserved_execution_rejects_transitive_orchestrators_and_backends(self):
        source = "src/coordination/reservations/actor_continuation.cpp"
        helper = "include/rgn_editor/actors/runtime/actor_state.h"
        for dependency in ("rgn_editor/runner.h", "rgn_editor/scene/document.h",
                           "Jolt/Jolt.h", "imgui.h"):
            sources = {source: '#include <rgn_editor/actors/runtime/actor_state.h>\n',
                       helper: f'#include <{dependency}>\n'}
            if dependency.startswith("rgn_editor/"):
                sources["include/" + dependency] = "#pragma once\n"
            errors = self.check(sources)
            self.assertTrue(any(e.startswith("reserved-execution:") for e in errors), errors)

    def test_report_values_cannot_import_the_runner(self):
        errors = self.check({
            "include/rgn_editor/reporting/run_report.h": '#include <rgn_editor/runner.h>\n',
            "include/rgn_editor/runner.h": "#pragma once\n",
        })
        self.assertTrue(any(e.startswith("report-values:") for e in errors), errors)

    def test_actor_runtime_consumes_contracts_without_a_concrete_backend(self):
        for include in ("Jolt/Jolt.h", "imgui.h", "sokol_gfx.h"):
            with self.subTest(include=include):
                errors = self.check({
                    "src/actors/runtime/publication.cpp": f'#include <{include}>\n',
                })
                self.assertTrue(any(e.startswith("actors:") for e in errors), errors)

    def test_runner_cannot_own_the_concrete_avoidance_solver(self):
        errors = self.check({
            "include/rgn_editor/runner.h": "std::unique_ptr<LocalAvoidanceSystem> solver;\n",
        })
        self.assertTrue(any(e.startswith("runner:") for e in errors), errors)
        self.assertEqual(self.check({
            "src/avoidance/orca_runtime.cpp": "LocalAvoidanceSystem solver;\n",
        }), [])

    def test_navigation_builder_cannot_import_document_or_runner(self):
        for owner in ("scene/document.h", "runner.h"):
            with self.subTest(owner=owner):
                errors = self.check({
                    "src/navigation/build/native.cpp": f'#include <rgn_editor/{owner}>\n',
                    "include/rgn_editor/" + owner: "#pragma once\n",
                })
                self.assertTrue(any(e.startswith("navigation-build:") for e in errors), errors)

    def test_render_recipes_cannot_import_owner_or_backend(self):
        for include in ("rgn_editor/application.h", "rgn_editor/runner.h", "imgui.h", "sokol_gfx.h"):
            with self.subTest(include=include):
                fixture = {"src/rendering/terrain.cpp": f'#include <{include}>\n'}
                if include.startswith("rgn_editor/"):
                    fixture["include/" + include] = "#pragma once\n"
                errors = self.check(fixture)
                self.assertTrue(any(e.startswith("rendering:") for e in errors), errors)

    def test_viewport_uses_the_renderer_port(self):
        errors = self.check({"src/viewport/window.cpp": '#include <util/sokol_gl.h>\n'})
        self.assertTrue(any(e.startswith("viewport:") for e in errors), errors)

    def test_graphics_backend_cannot_own_simulation(self):
        errors = self.check({
            "src/viewport/sokol/renderer.cpp": '#include <rgn_editor/runner.h>\n',
            "include/rgn_editor/runner.h": "#pragma once\n",
        })
        self.assertTrue(any(e.startswith("viewport-backend:") for e in errors), errors)

    def test_camera_has_no_window_dependency(self):
        errors = self.check({"src/presentation/camera.cpp": '#include <imgui.h>\n'})
        self.assertTrue(any(e.startswith("camera:") for e in errors), errors)

    def test_task_lifetime_has_no_domain_dependency(self):
        errors = self.check({
            "include/rgn_editor/framework/tasks/task.h": '#include <rgn_editor/jobs/preparation.h>\n',
            "include/rgn_editor/jobs/preparation.h": "#pragma once\n",
        })
        self.assertTrue(any(e.startswith("tasks:") for e in errors), errors)

    def test_jobs_cannot_publish_into_application(self):
        errors = self.check({
            "src/jobs/prepare.cpp": '#include <rgn_editor/application.h>\n',
            "include/rgn_editor/application.h": "#pragma once\n",
        })
        self.assertTrue(any(e.startswith("jobs:") for e in errors), errors)

    def test_file_transport_cannot_import_scene_contracts(self):
        errors = self.check({
            "include/rgn_editor/framework/io/json_file.h": '#include <rgn_editor/scene/scene_json.h>\n',
            "include/rgn_editor/scene/scene_json.h": "#pragma once\n",
        })
        self.assertTrue(any(e.startswith("file-transport:") for e in errors), errors)

    def test_scene_can_own_a_document_without_importing_simulation(self):
        self.assertEqual(self.check({
            "src/scene/load.cpp": '#include <rgn_editor/scene/document.h>\n',
            "include/rgn_editor/scene/document.h": "#pragma once\n",
        }), [])
        errors = self.check({
            "src/scene/load.cpp": '#include <rgn_editor/scene/document.h>\n',
            "include/rgn_editor/scene/document.h": '#include <rgn_editor/runner.h>\n',
            "include/rgn_editor/runner.h": "#pragma once\n",
        })
        self.assertTrue(any(e.startswith("scene:") for e in errors), errors)

    def test_geometry_cannot_depend_on_its_actor_consumer(self):
        errors = self.check({
            "src/geometry/primitive.cpp": '#include <rgn_editor/actors/body.h>\n',
            "include/rgn_editor/actors/body.h": "#pragma once\n",
        })
        self.assertTrue(any(e.startswith("geometry:") for e in errors), errors)

    def test_terrain_brush_cannot_import_document(self):
        errors = self.check({
            "src/scene/terrain/brush/smooth.cpp": '#include <rgn_editor/scene/document.h>\n',
            "include/rgn_editor/scene/document.h": "#pragma once\n",
        })
        self.assertTrue(any(e.startswith("terrain-brush:") for e in errors), errors)


if __name__ == "__main__":
    unittest.main()
