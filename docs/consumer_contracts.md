# Consumer contract review

The desktop editor and headless runner share Document, Runner, motion/action
models, query capabilities, inspection snapshots and report generation. Domain
adapters supply geometry; rendering consumes typed primitives and corridor spans.
The UI marks adapted algorithms and disables unavailable ones. Native providers
reject unsupported effective policies. Ground and Volume are executable editor
domains; Surface and custom host domains remain explicit refusals in this tool.
They remain available through the SDK where supported.

Scenes now serialize all six QueryPathPolicy groups, including heuristic/weight,
trajectory limits, hierarchy and kinematic constraints. Missing legacy fields use
native defaults. The API parity guard compares these codecs to public native fields;
it fails when a field is omitted. Query controls and custom callbacks are session
resources: save/import explicitly refuses them instead of silently losing them.
Host smoothing strategies have the same explicit serialization refusal.

Reports retain a replayable scene plus each actor's `effective_query` after body
clearance, route preferences and agent speed/acceleration overrides. Null means
no query was submitted. A saved numeric trajectory policy is not the authority for
an agent's physical limits: the runner deliberately derives those limits from its
body/profile, and the report exposes this difference. Reports also expose actual
algorithm capabilities, inspection availability/truncation, curve and corridor
metadata, action guides, model states and geometrical failures.

Standalone SDK services such as tactical ranking, raycasts and autonomous
navigator queues do not create extra editor modes. The editor already owns its
scenario/behavior orchestration and consumes the shared algorithms beneath it.
The autonomous navigator follows discrete Volume paths; MotionPlan fitting and
action execution use the Engine/runner workflow. UI controls expose the selected
workflow; advanced native value policies remain scene/API configuration.

Persistence/report parity does not certify arbitrary host callbacks, physics,
world memory admission, or unsupported editor domains. Those limitations remain
in their existing tickets. [Validation](../test/benchmarks/reports/consumer-policies-20260921/README.md).
