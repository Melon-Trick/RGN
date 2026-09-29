# PLAN-001: physical model intent certification

Isolated diagnostic, Windows ARM64, shared native-dev archives; not a replacement for the common development campaign.

Before: applying the kinematic controller update inside a physical driver can reject an executable model observation; bypassing that update alone admitted observed jerk 209.869 against limit64 (`before-real-bounds.log`).

After: shared private controller intent/progression and velocity shaping; the kinematic executor keeps its existing certificate, while the model executor certifies actual observed speed, acceleration and jerk and actual support. The fitter uses a soft predicted overspeed objective and a necessary discrete radial continuation check, not the kinematic four-ball sufficient condition. All model evaluations, including a refused fit and actual-model anticipation, are counted.

`studio.log`: ladder-loading-dock and parkour-islands both directions, reserved full-body actions, mid-action reservation recovery and actual arrival. Each continuous model step is checked using double norms against the original profile limits, without tolerance. Action-host motion is excluded from these continuous-actuator measurements. Peaks: speed<=3m/s, acceleration<=6.322m/s², jerk<=64m/s³. Parkour completes three actions in19.3833/18.5833seconds.

`native.log`: existing driven-motion vehicle and SixDof forecast/replay both directions, strict physical bounds, quota/refusal/parking/rollback and an uncontrollable acceleration model explicitly rejected with work counted. Standalone velocity-only fitter retains its former cost and sampling policy.

Sources: native/tests/driven_motion_tests.cpp and tools/editor/tests/composed_dynamics_tests.cpp. Common validation, external Recast replay and C/Java parity remain pending at this checkpoint; root records those results separately.
