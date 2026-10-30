# Scene ownership

`Document` owns editable scene data and its revision. It composes actor
definitions, object geometry and view options; their contracts live with their
respective features. No runner, physics backend or graphics context is required
to link `rgn_editor_scene`.

- `editing/scene_edit.h`: drag commands and ray/plane interaction.
- `terrain/terrain_brush.h`: admitted terrain operations; strategies and shared
  deformation live under `src/scene/terrain/brush`. The brush target is independent
  of the document so other scene tools can reuse it.
- `scene_io.h`: file import/export. `scene_json.h` provides scene JSON values for
  report export; private codecs compose named decoding phases on an unpublished
  document. A failure destroys that candidate before publication.
- `src/scene/editing/scene_history.cpp`: object mutations and undo/redo.

Jobs and the runner are consumers. Geometry primitives belong to `geometry`,
actor programs to `actors/behavior`; neither depends on this aggregate.
`check_studio_boundaries.py` checks these include relationships transitively.
Use `development.py --scope editor-packages` after moving internal contracts:
it compiles all configured Studio consumers and runs the selected component tests.
