// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
use std::marker::PhantomData;
use std::mem::MaybeUninit;
use std::ptr;
use std::rc::Rc;

#[allow(
    dead_code,
    non_camel_case_types,
    non_snake_case,
    non_upper_case_globals
)]
mod raw {
    include!(env!("RGN_EXECUTION_BINDINGS"));
}

use raw::*;

const STEP: f64 = 0.125;
const WORK: u64 = 1_000_000;
const MEMORY: usize = 1 << 20;

fn setup(
    ground: bool,
    navigation: u64,
    physics: u64,
    bytes: usize,
) -> RgnExecutionProbeExecutionSetup {
    RgnExecutionProbeExecutionSetup {
        checks: RgnExecutionProbeMovementChecks {
            maximumBytes: 1 << 16,
            positionTolerance: 1e-7,
            velocityTolerance: 1e-7,
        },
        execution: RgnExecutionProbeMovementExecutionSettings {
            positionTolerance: 1e-7,
            velocityTolerance: 1e-7,
            timeTolerance: 1e-7,
            maximumStep: STEP,
            maximumSamplingBytes: 1 << 16,
            recovery: RgnExecutionProbeOptionalNavigationRecoverySettings {
                present: false,
                value: RgnExecutionProbeNavigationRecoverySettings {
                    rejoin: RgnExecutionProbeOptionalRecoveryDeviationLimits {
                        present: false,
                        value: RgnExecutionProbeRecoveryDeviationLimits {
                            maximumPositionError: 0.0,
                            maximumVelocityError: 0.0,
                        },
                    },
                    afterDeviation: rgnExecutionProbeRecoveryContinuationStop,
                    afterStaleInput: rgnExecutionProbeRecoveryContinuationStop,
                    rejoinDuringPhase: false,
                },
            },
        },
        navigationWork: navigation,
        physicsWork: physics,
        memoryBytes: bytes,
        ground,
    }
}

struct Probe {
    slot: *mut RgnExecutionProbe,
    // The physical host is confined to the Rust thread that owns its slot.
    confined: PhantomData<Rc<()>>,
}

impl Probe {
    fn create(input: RgnExecutionProbeExecutionSetup) -> Result<Self, RgnExecutionProbeStatus> {
        let mut slot = ptr::null_mut();
        let status = unsafe { rgnExecutionProbeCreate(&input, &mut slot) };
        if status == rgnExecutionProbeOk {
            assert!(!slot.is_null());
            Ok(Self {
                slot,
                confined: PhantomData,
            })
        } else {
            assert!(slot.is_null());
            Err(status)
        }
    }

    fn new(ground: bool) -> Self {
        Self::create(setup(ground, WORK, WORK, MEMORY)).expect("physical fixture")
    }

    fn close(&mut self) -> RgnExecutionProbeStatus {
        unsafe { rgnExecutionProbeClose(&mut self.slot) }
    }

    fn report(&self) -> Result<RgnExecutionProbeExecutionReport, RgnExecutionProbeStatus> {
        value(|output| unsafe { rgnExecutionProbeReport(self.slot, output) })
    }

    fn observation(&self) -> RgnExecutionProbeMovementObservation {
        value(|output| unsafe { rgnExecutionProbeObservation(self.slot, output) }).unwrap()
    }

    fn counters(&self) -> (u64, u64, u64) {
        let navigation =
            value(|output| unsafe { rgnExecutionProbeNavigationUsed(self.slot, output) });
        let physics = value(|output| unsafe { rgnExecutionProbePhysicsUsed(self.slot, output) });
        let applied =
            value(|output| unsafe { rgnExecutionProbeAppliedCommands(self.slot, output) });
        (navigation.unwrap(), physics.unwrap(), applied.unwrap())
    }

    fn pending(&self) -> bool {
        value(|output| unsafe { rgnExecutionProbeHasPending(self.slot, output) }).unwrap()
    }

    fn sequence(&self) -> u64 {
        value(|output| unsafe { rgnExecutionProbePendingSequence(self.slot, output) }).unwrap()
    }

    fn propose(&mut self) -> Result<RgnExecutionProbeExecutionUpdate, RgnExecutionProbeStatus> {
        value(|output| unsafe { rgnExecutionProbePropose(self.slot, STEP, output) })
    }

    fn apply(&mut self, delivery: RgnExecutionProbeReceiptDelivery) -> RgnExecutionProbeStatus {
        value(|output| unsafe { rgnExecutionProbeApply(self.slot, delivery, output) })
            .map_or_else(|status| status, |_| rgnExecutionProbeOk)
    }

    fn reconcile(&mut self) {
        value(|output| unsafe { rgnExecutionProbeReconcile(self.slot, output) }).unwrap();
    }
}

impl Drop for Probe {
    fn drop(&mut self) {
        // An unresolved fixture must never be deleted implicitly. Abort this
        // isolated executable if a test loses its last usable owner.
        if self.close() != rgnExecutionProbeOk {
            std::process::abort();
        }
    }
}

fn value<T>(
    call: impl FnOnce(*mut T) -> RgnExecutionProbeStatus,
) -> Result<T, RgnExecutionProbeStatus> {
    let mut output = MaybeUninit::uninit();
    let status = call(output.as_mut_ptr());
    if status == rgnExecutionProbeOk {
        // The bridge publishes exactly one complete value on success.
        Ok(unsafe { output.assume_init() })
    } else {
        Err(status)
    }
}

fn finish(owner: &mut Probe) -> RgnExecutionProbeExecutionPhase {
    // Same bounded loop as the Java fixture. Physics/reconciliation run only
    // when the native authority requires them under its original grants.
    for _ in 0..128 {
        let report = owner.report().unwrap();
        if report.phase == rgnExecutionProbeExecutionPhaseCompleted
            || report.phase == rgnExecutionProbeExecutionPhaseInterrupted
        {
            assert_eq!(
                report.authority,
                rgnExecutionProbeExecutionAuthorityNotOwned
            );
            assert!(!owner.pending() && !owner.observation().owner.present);
            return report.phase;
        }
        assert_ne!(report.phase, rgnExecutionProbeExecutionPhaseFailed);
        if owner.pending() {
            let stopping =
                value(|output| unsafe { rgnExecutionProbeStopping(owner.slot, output) }).unwrap();
            if stopping {
                assert_eq!(
                    unsafe { rgnExecutionProbeSafetyTick(owner.slot, STEP) },
                    rgnExecutionProbeOk
                );
            }
            owner.reconcile();
        } else {
            owner.propose().unwrap();
            assert!(owner.pending());
            assert_eq!(
                owner.apply(rgnExecutionProbeReceiptDeliveryConfirmed),
                rgnExecutionProbeOk
            );
        }
    }
    panic!("Physical fixture did not settle within its frame cap");
}

#[test]
fn ownership() {
    let mut owner = Probe::new(true);
    let original = owner.slot;
    assert_eq!(
        owner.propose().unwrap().event,
        rgnExecutionProbeExecutionEventCommandReady
    );
    let sequence = owner.sequence();
    let report = owner.report().unwrap();
    let counters = owner.counters();
    for _ in 0..2 {
        assert_eq!(owner.close(), rgnExecutionProbeUnresolved);
        assert_eq!(owner.slot, original);
        assert_eq!(owner.sequence(), sequence);
        assert_eq!(owner.counters(), counters);
        assert_eq!(owner.report().unwrap().phase, report.phase);
        assert_eq!(owner.report().unwrap().authority, report.authority);
        assert!(!owner.observation().owner.present);
    }
    assert_eq!(
        owner.apply(rgnExecutionProbeReceiptDeliveryLost),
        rgnExecutionProbeOk
    );
    assert_eq!(
        owner.report().unwrap().authority,
        rgnExecutionProbeExecutionAuthorityUnknown
    );
    assert!(owner.observation().owner.present);
    assert_eq!(owner.close(), rgnExecutionProbeUnresolved);
    assert_eq!(owner.slot, original);
    assert_eq!(owner.sequence(), sequence);
    assert_eq!(owner.counters().2, 1);
    owner.reconcile();
    assert_eq!(
        owner.report().unwrap().authority,
        rgnExecutionProbeExecutionAuthorityOwned
    );
    assert_eq!(owner.counters().2, 1);
    assert_eq!(finish(&mut owner), rgnExecutionProbeExecutionPhaseCompleted);
    assert_eq!(owner.close(), rgnExecutionProbeOk);
    assert!(owner.slot.is_null());
    assert_eq!(owner.close(), rgnExecutionProbeOk);
    assert_eq!(owner.report().err(), Some(rgnExecutionProbeInvalid));
}

#[test]
fn settlement() {
    for ground in [true, false] {
        let mut owner = Probe::new(ground);
        for _ in 0..2 {
            owner.propose().unwrap();
            assert_eq!(
                owner.apply(rgnExecutionProbeReceiptDeliveryConfirmed),
                rgnExecutionProbeOk
            );
        }
        let observation = owner.observation();
        assert_eq!(observation.state.support.present, ground);
        assert!(observation.state.position.x > 1.0);
        assert_ne!(
            value(|output| unsafe { rgnExecutionProbePhysicsSteps(owner.slot, output) }).unwrap(),
            0
        );
        value(|output| unsafe { rgnExecutionProbeRequestInterruption(owner.slot, output) })
            .unwrap();
        assert_eq!(owner.close(), rgnExecutionProbeUnresolved);
        owner.propose().unwrap();
        assert_eq!(
            owner.apply(rgnExecutionProbeReceiptDeliveryLost),
            rgnExecutionProbeOk
        );
        assert_eq!(owner.close(), rgnExecutionProbeUnresolved);
        assert_eq!(
            finish(&mut owner),
            rgnExecutionProbeExecutionPhaseInterrupted
        );
        let velocity = owner.observation().state.velocity;
        assert_eq!((velocity.x, velocity.y, velocity.z), (0.0, 0.0, 0.0));
        assert_eq!(owner.close(), rgnExecutionProbeOk);
    }
}

#[test]
fn resources() {
    assert_eq!(
        Probe::create(setup(true, 0, WORK, MEMORY)).err(),
        Some(rgnExecutionProbeFailed)
    );
    assert_eq!(
        Probe::create(setup(true, WORK, WORK, 0)).err(),
        Some(rgnExecutionProbeFailed)
    );
    let mut invalid = setup(true, WORK, WORK, MEMORY);
    invalid.execution.recovery.present = true;
    invalid.execution.recovery.value.rejoin.present = true;
    invalid
        .execution
        .recovery
        .value
        .rejoin
        .value
        .maximumPositionError = -1.0;
    let mut invalid = Probe::create(invalid).unwrap();
    let rejected = invalid.propose().unwrap().report;
    assert_eq!(rejected.phase, rgnExecutionProbeExecutionPhaseFailed);
    assert_eq!(
        rejected.problem.issue,
        rgnExecutionProbeExecutionIssueInvalidSettings
    );
    assert!(!invalid.pending());
    assert_eq!(invalid.close(), rgnExecutionProbeOk);

    let mut no_physics = Probe::create(setup(true, WORK, 0, MEMORY)).unwrap();
    assert_eq!(no_physics.propose().err(), Some(rgnExecutionProbeFailed));
    assert!(!no_physics.pending() && no_physics.counters().1 == 0);
    assert_eq!(no_physics.close(), rgnExecutionProbeOk);

    let mut owner = Probe::new(false);
    owner.propose().unwrap();
    let sequence = owner.sequence();
    let report = owner.report().unwrap();
    let mut output = RgnExecutionProbeExecutionUpdate {
        event: u32::MAX,
        report,
    };
    let status = unsafe { rgnExecutionProbeApply(owner.slot, u32::MAX, &mut output) };
    assert_eq!(status, rgnExecutionProbeInvalid);
    assert_eq!(output.event, u32::MAX);
    assert_eq!(owner.counters().2, 0);
    assert_eq!(
        owner.apply(rgnExecutionProbeReceiptDeliveryExceptionAfterEffect),
        rgnExecutionProbeFailed
    );
    assert!(owner.observation().owner.present);
    assert_eq!(owner.close(), rgnExecutionProbeUnresolved);
    assert_eq!(owner.sequence(), sequence);
    owner.reconcile();
    assert_eq!(owner.counters().2, 1);
    finish(&mut owner);
    assert_eq!(owner.close(), rgnExecutionProbeOk);
}
