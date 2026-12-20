# Planar control stability

## Instantaneous reference

These are synthetic closed-loop measurements. The original Voyager report records 95 changes of axes and 11 isolated lateral inputs over 242 ticks. It does not contain a raw trace or separate actual reversals from changes between forward and diagonal motion.

The fixture integrates the applied velocity for three seconds. The first second follows the mean of the forward and diagonal unit vectors. The second follows the forward axis. A lateral perturbation of alternating sign and magnitude 0.015 affects the requested velocity on those two segments. The final second requires an immediate protected turn toward the right. The trajectory reference itself stays noise-free. The discrete baseline uses the existing eight-direction projector. The analog reference clamps the requested velocity to the unit disk. These are unit-speed controls on a flat plane with direct response. Both receive the same guide in three rotated frames.

An axis change counts a tick where either component changes sign category, including zero. A reversal requires a strict sign flip on a component. An isolated press has a nonzero lateral component surrounded by zero lateral components. Peak error is the largest Euclidean distance to the time-matched guide after integration. Arrival requires final error at most 0.005. No run stopped, delayed the protected turn or missed arrival.

| Rate | Control | Changes | Reversals | Isolated | Peak error | Final error |
|---|---|---:|---:|---:|---:|---:|
| 20 Hz | Discrete | 21 | 0 | 10 | 0.019134 | < 0.000001 |
| 40 Hz | Discrete | 41 | 0 | 20 | 0.009567 | < 0.000001 |
| 80 Hz | Discrete | 81 | 0 | 40 | 0.004784 | < 0.000001 |
| 20 Hz | Analog | 21 | 20 | 0 | 0.000757 | 0.000112 |
| 40 Hz | Analog | 41 | 40 | 0 | 0.000391 | 0.000112 |
| 80 Hz | Analog | 81 | 80 | 0 | 0.000218 | 0.000112 |

The same change count hides two different problems. A rule that penalizes sign reversal alone cannot remove the alternating forward and diagonal commands. Holding one direction indefinitely introduces lateral drift. Compare tracking error and the duration of a confirmed input alongside switching cost.

The baseline handoff, danger and stale-input checks exercise a host veto. The instantaneous projection has no clock, ownership or receipt input. It cannot verify freshness or manage control transfer on its own.

The [before FlameGraph](autonomy-controls-instant.svg) uses Linux x64 GCC with optimization level 2, debug symbols and frame pointers, user CPU at 799 Hz, and the pinned FlameGraph scripts. The `profile` run repeats all 18 routes 2,400 times. The projector accounts for 71.1% inclusive and 9.3% exclusive period weight. Vector length accounts for 44.9% inclusive and exclusive, including the fixture's error measurement. These are sample proportions for the full loop.
