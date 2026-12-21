# Model reach and generated proposals

## Explicit distance baseline

The Ground provider first checks the 3D distance between supplied states against the generation radius. Only the surviving proposals reach the movement model. The model enforces its own spatial or gravity-plane metric and the physical world verifies support and clearance. The following focused cases use a native Ground mesh, an anchors-only sampler, a declared cubic movement with one duration and a box body.

| Case | Expected observation |
|---|---|
| 2.09 displacement, model and generation radius 2.3 | One proposal prepares successfully |
| Same model, generation radius 2.0 | Zero proposals. Direct physical preparation of the same request succeeds. |
| Excessive initial speed | Proposed, refused for velocity |
| Invalid destination support | Proposed, refused for support |
| Obstacle between the endpoints | Proposed, refused for collision |
| 2.09 horizontal displacement and 1.5 elevation | A 3D radius of 3 preserves a proposal whose 3D length exceeds 2.3. Gravity-plane prediction accepts it. This case makes no landing claim. |

All six checks passed under the movement graph `rank-ground` category on Windows x64 Release and Linux x64 Debug under WSL. The second case is an intentional control. Applications that explicitly restrict generation should keep that behavior. A model-derived setting must preserve viable states under the declared metric. This experiment covers a finite set of supplied states, with no completeness claim about continuous space, missing anchors or Voyager.

The `profile-ground-reach 2200` pilot recreates the catalogue and generated source once per case on the same mesh. Nine Windows Release processes discarded 200 warmups each. The 18,000 measured sweeps took 19.2 µs median and 34.5 µs p95. Each sweep consumed 201 work credits, used 72 tracked upstream allocations with a peak of 1,064 bytes, and left zero tracked bytes live. Mesh construction, fixture owners, untracked allocations and output are excluded. This isolates proposal generation and preparation before any admission, command or displacement.

The [Linux Debug baseline](autonomy-reach-explicit.svg) used 18,000 sweeps, perf user CPU at 399 Hz with frame pointers and a 32 MiB cap. Before folding, anonymous C++ namespace prefixes were rendered as `local::` so the stack parser retained the test function. Keep stacks rooted at `checkGroundReach`. The capture contained 1,207 samples and 909 distinct retained stacks. Shares use period weights and inclusive columns overlap.

| Frame | Inclusive | Exclusive |
|---|---:|---:|
| Catalogue build | 29.3% | 1.2% |
| Movement preparation | 27.8% | 0.6% |
| Ground source build | 24.5% | 0.0% |
| Cubic bounds | 13.1% | 1.1% |
| Body world validation | 8.4% | 0.0% |

Rebuilding catalogues in this pilot intentionally exercises setup. Production callers should share the immutable catalogue. These shares do not predict the cost distribution of a large streamed world.

## Model-derived reach

The selected declaration now supplies the discovery distance on request. The six cases above passed again with automatic reach for the five unrestricted cases. The negative control retains the original explicit limit. The profile suite also checked spatial re-resolution from 2.3 to 3.1, immutable inherited entries, an explicit cap of 2, refusal to widen it through a request, and opaque replacement with and without a cap. Each platform passed 25 targeted CTest cases covering generated graphs, destination ranking, catalogue, selection, configuration capture and profiles.

Windows x64 Release used 13 alternating process pairs of `profile-ground-reach 2200` and `profile-model-reach 2200`, discarding the first 200 sweeps per process. Each mode retained 26,000 observations.

| Mode | Median / p95 per sweep | Credits | Tracked allocations | Peak / final bytes |
|---|---:|---:|---:|---:|
| Explicit | 19.2 / 37.4 µs | 201 | 72 | 1,072 / 0 |
| From model | 19.0 / 36.2 µs | 201 | 72 | 1,072 / 0 |

The median difference of paired medians was zero. Both modes retain the reach policy and peak eight bytes above the original binary on this fixture. This is a correctness change. The two-anchor fixture cannot measure the worst case of a dense gravity-plane query.

The [automatic trace](autonomy-reach-automatic.svg) repeated the [baseline procedure](autonomy-reach-explicit.svg), collecting 1,110 samples and 813 retained folded stacks. Catalogue build accounted for 29.5% inclusive and 1.3% exclusive, preparation 27.9% and 0.7%, Ground source build 22.6% and 0.1%, and body validation 9.0% and 0.1%. No spatial index acceleration is claimed for a projected range.

## Dense Ground and sparse Volume

The destination tests ran on Windows x64 Release and Linux x64 Debug under WSL. Both produced the same counts with a 256-state Ground fixture. Each of 128 locations carries two velocity and host-state variants. Each movement has two durations. The test compares every emitted target, terminal state and duration in order with an independent loop over the anchors.

| Declared metric | Proposals from the first state | Expansion credits | Source resident bytes |
|---|---:|---:|---:|
| Spatial | 186 | 427 | 21,520 |
| Gravity plane | 510 | 829 | 21,520 |

Both queries returned to their initial tracked residency. Removing one state slot refused construction. Removing one work credit refused complete enumeration. Changing the sampler revision invalidated the source before any new proposal. These are counts of candidates. A projected metric alone does not bound elevation, so its conservative 3D filter can spend substantially more work. This case does not claim that all 510 transitions pass prediction.

The Volume fixture uses a real sparse subdivision with unequal leaf sizes. The initial anchor produced both terminal velocity and host-state variants with both durations. A three-proposal limit returned `stateLimit`. Missing initial coverage returned `missingData`. The two cases remain distinguishable from a fully expanded disconnected graph. All variants in these checks were supplied by the host.

## Java selection and Ground parity

JNI revision 133 carries the reach policy for catalogue entries and profile or request patches. Java delegates distance resolution to the native catalogue. On each platform the focused JDK 25 run used `-Xcheck:jni` for five public catalogue groups, five native catalogue groups, the Ground consumer group and four recording regression groups. Both libraries retained 488 declared exports.

The Java Ground test reuses one imported mesh, a sampler returning no extra states and the same two supported anchors as the C++ test. Automatic reach and an explicit radius of 2.3 each produce one physically validated phase over 2.09 units. An explicit radius of 2 produces no path and no physical validation call. Separate tests check the resolved spatial and projected distances, policy transport across a captured selection and refusal of an opaque model without an explicit radius. This proves these outcomes across the two adapters. Their mesh construction and host body validators differ.

The Windows x64 Release setup pilot creates, inspects and closes one catalogue entry with two durations. JDK 25 uses the same absolute JNI library path and `-Xbatch -XX:TieredStopAtLevel=1`. Nine alternating process pairs discard 300 of 2,300 iterations each, yielding 18,000 observations per mode. It excludes construction of the Java input records and output, and does not open a journey.

| Generation | Median / p95 | Mean thread CPU | Median Java allocation | Native catalogue peak / resident | Work |
|---|---:|---:|---:|---:|---:|
| Explicit | 70.0 / 137.1 µs | 85.1 µs | 1,664 bytes | 784 / 760 bytes | 20 |
| Automatic | 66.5 / 128.1 µs | 77.3 µs | 1,664 bytes | 784 / 760 bytes | 20 |

The median paired change was +0.55 µs, positive in five of nine pairs. A preliminary pass during background compilation produced +1.3 µs with substantially higher overall times. The final pass ran after linking. Pair-to-pair variation dominates the difference. The native counts cover catalogue payload, excluding conversion memory, control objects and JVM allocations.

The [original explicit JNI path](autonomy-reach-java-explicit.svg) and [model-derived JNI path](autonomy-reach-java-automatic.svg) use JDK 25 under Linux x64 Debug, 60,000 iterations each with `-Xbatch -XX:TieredStopAtLevel=1 -XX:+PreserveFramePointer`, perf user CPU at 399 Hz with a 32 MiB cap and the pinned folding tools. Retain the first RGN JNI entry and descendants. The captures contained 4,014 and 3,440 samples, yielding 2,206 and 2,004 retained folded rows. Percentages use period weights.

| Frame | Before inclusive / exclusive | After inclusive / exclusive |
|---|---:|---:|
| Catalogue creation entry | 65.3% / 0.1% | 69.4% / 0.1% |
| Native catalogue capture | 49.6% / 0.1% | 52.7% / 0.1% |
| Input conversion | 31.9% / 0.1% | 33.8% / 0.2% |
| Native catalogue build | 11.9% / 0.7% | 13.6% / 0.6% |
| Read entry | 26.0% / 0.1% | 22.6% / 0.1% |
| JNI FindClass wrapper | 15.9% / 0.2% | 14.9% / 0.2% |

Inclusive shares overlap. The original implementation reported 776 / 752 native peak / resident bytes and 1,656 Java thread allocation bytes in this pilot. Retaining the policy added eight bytes in each of those measurements. The same-binary comparison above isolates the mode choice. Setup timings say nothing about the latency of a full journey.

## Design rationale

The existing on-demand source can apply a conservative spatial filter before spending work on full-body validation. A gravity-plane range does not constrain vertical displacement. The finite provider domain and explicit quotas still bound enumeration. An opaque model needs an explicit discovery distance. A global game-specific threshold would hide valid transitions, while enumerating every spatial pair would waste validation work.

This distinction follows [Box2D spatial queries](https://box2d.org/documentation/md_collision.html), [OMPL state and motion validation](https://ompl.kavrakilab.org/stateValidation.html) and [Unity's separate horizontal, vertical and clearance checks for generated links](https://docs.unity3d.com/cn/2018.4/Manual/nav-BuildingOffMeshLinksAutomatically.html). RGN implements these choices in its own providers.
