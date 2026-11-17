// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
use std::cell::Cell;
use std::ffi::c_void;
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
use raw::{
    rgnExecutionMovementCommandKindAdvance as ADVANCE,
    rgnExecutionMovementCommandKindBegin as BEGIN,
    rgnExecutionMovementCommandKindInterrupt as INTERRUPT,
};

const STEP: f64 = 0.25;
const WORK: u64 = 4096;
const MEMORY: usize = 1 << 16;
const SOURCE: RgnExecutionSourceRevision = RgnExecutionSourceRevision {
    identity: 7,
    revision: 1,
};
const GRANT: RgnExecutionSourceRevision = RgnExecutionSourceRevision {
    identity: 80,
    revision: 1,
};

fn vec(x: f64, y: f64, z: f64) -> RgnExecutionVec3 {
    RgnExecutionVec3 { x, y, z }
}

fn absent_revision() -> RgnExecutionOptionalSourceRevision {
    RgnExecutionOptionalSourceRevision {
        present: false,
        value: RgnExecutionSourceRevision {
            identity: 0,
            revision: 0,
        },
    }
}

fn optional_revision(
    value: RgnExecutionSourceRevision,
    present: bool,
) -> RgnExecutionOptionalSourceRevision {
    RgnExecutionOptionalSourceRevision { present, value }
}

fn problem() -> RgnExecutionProblem {
    RgnExecutionProblem {
        issue: rgnExecutionIssueNone,
        movement: rgnExecutionMovementStatusReady,
        refusal: rgnExecutionMovementRefusalNone,
    }
}

fn state(x: f64, ground: bool) -> RgnExecutionMovementState {
    RgnExecutionMovementState {
        position: vec(x, if ground { 0.0 } else { 2.0 }, 0.0),
        velocity: vec(0.0, 0.0, 0.0),
        support: RgnExecutionOptionalMovementSupport {
            present: ground,
            value: RgnExecutionMovementSupport { value: 7 },
        },
        hostState: 1,
    }
}

fn setup(ground: bool) -> RgnExecutionSetup {
    let interval = RgnExecutionMovementInterval {
        minimum: 0.0,
        maximum: 0.0,
    };
    RgnExecutionSetup {
        movement: RgnExecutionMovementDescription {
            limits: RgnExecutionMovementLimits {
                maximumSpeed: 12.0,
                maximumAcceleration: 30.0,
                maximumRange: 5.0,
                maximumDuration: 3.0,
            },
            metric: if ground {
                rgnExecutionMovementMetricGravityPlane
            } else {
                rgnExecutionMovementMetricSpatial
            },
            objective: RgnExecutionMovementObjective {
                costPerSecond: 2.0,
                fixedCost: 0.0,
                priority: 0,
            },
            contact: if ground {
                rgnExecutionMovementContactContinuousSupport
            } else {
                rgnExecutionMovementContactEndpointSupport
            },
            endpoints: if ground {
                rgnExecutionEndpointSupportRequired
            } else {
                rgnExecutionEndpointSupportForbidden
            },
            velocityTransfer: RgnExecutionOptionalGravityTransfer {
                present: false,
                value: RgnExecutionGravityTransfer {
                    departureVelocity: interval,
                    arrivalVelocity: interval,
                    initialChange: interval,
                    terminalChange: interval,
                },
            },
            maximumControlAcceleration: RgnExecutionOptionalDouble {
                present: true,
                value: 40.0,
            },
            poseFromWorld: false,
        },
        model: RgnExecutionSourceRevision {
            identity: 19,
            revision: 3,
        },
        execution: GRANT,
        request: RgnExecutionMovementRequest {
            initial: state(1.0, ground),
            terminal: state(3.0, ground),
            body: RgnExecutionMovementBody { value: 12 },
            duration: 1.0,
        },
        checks: RgnExecutionMovementChecks {
            maximumBytes: MEMORY,
            positionTolerance: 1e-8,
            velocityTolerance: 1e-8,
        },
        settings: RgnExecutionSettings {
            positionTolerance: 1e-8,
            velocityTolerance: 1e-8,
            timeTolerance: 1e-8,
            maximumStep: STEP,
            maximumSamplingBytes: MEMORY,
            recovery: RgnExecutionOptionalNavigationRecoverySettings {
                present: false,
                value: RgnExecutionNavigationRecoverySettings {
                    rejoin: RgnExecutionOptionalRecoveryDeviationLimits {
                        present: false,
                        value: RgnExecutionRecoveryDeviationLimits {
                            maximumPositionError: 0.0,
                            maximumVelocityError: 0.0,
                        },
                    },
                    afterDeviation: rgnExecutionRecoveryContinuationStop,
                    afterStaleInput: rgnExecutionRecoveryContinuationStop,
                    rejoinDuringPhase: false,
                },
            },
        },
        work: WORK,
        memoryBytes: MEMORY,
        maximumHandleBytes: unsafe { rgnExecutionHandleBytes() },
    }
}

#[derive(Default)]
struct Events {
    validated: Cell<usize>,
    retired: Cell<usize>,
    scope: Cell<u64>,
    reentrant: Cell<RgnExecutionStatus>,
    saw_trajectory: Cell<bool>,
    pose_samples: Cell<usize>,
}

struct World {
    events: Rc<Events>,
    obstacle: bool,
    extra_work: u64,
    cover_whole_body: bool,
}

unsafe extern "C" fn validate(
    state: *mut c_void,
    token: RgnExecutionScope,
    candidate: *const RgnExecutionMovementCandidate,
    output: *mut RgnExecutionMovementBodyCheck,
) -> bool {
    let world = unsafe { &*state.cast::<World>() };
    let input = unsafe { &*candidate };
    let events = &world.events;
    events
        .validated
        .set(events.validated.get().saturating_add(1));
    events.scope.set(token);
    events
        .reentrant
        .set(unsafe { rgnExecutionClose(ptr::null_mut()) });
    let mut bounds = MaybeUninit::uninit();
    let mut sample = MaybeUninit::uninit();
    if !unsafe { rgnExecutionBoundsFor(token, 0.0, input.request.duration, bounds.as_mut_ptr()) }
        || !unsafe { rgnExecutionSample(token, 0.5 * input.request.duration, sample.as_mut_ptr()) }
    {
        return false;
    }
    let bounds = unsafe { bounds.assume_init() };
    let sample = unsafe { sample.assume_init() };
    let trajectory = bounds.status == rgnExecutionMovementStatusReady
        && bounds.present
        && sample.status == rgnExecutionMovementStatusReady
        && input.request.body.value == 12
        && input.modelRevision.identity == 19
        && input.program.cost == 2.0
        && bounds.bounds.minimum.x <= input.request.initial.position.x
        && bounds.bounds.maximum.x >= input.request.terminal.position.x
        && sample.sample.position.x > input.request.initial.position.x
        && sample.sample.position.x < input.request.terminal.position.x;
    events.saw_trajectory.set(trajectory);
    let hull_half_width = 0.2;
    let collides = world.obstacle && bounds.bounds.maximum.x + hull_half_width >= 2.0;
    // Deliberately report ready when source work is refused. Native preparation
    // must still preserve the latched work limit and withhold the handle.
    unsafe { rgnExecutionConsume(token, world.extra_work) };
    unsafe {
        output.write(RgnExecutionMovementBodyCheck {
            status: if !trajectory {
                rgnExecutionMovementStatusInvalidInput
            } else if collides {
                rgnExecutionMovementStatusRefused
            } else {
                rgnExecutionMovementStatusReady
            },
            refusal: if collides {
                rgnExecutionMovementRefusalCollision
            } else {
                rgnExecutionMovementRefusalNone
            },
            coverage: if world.cover_whole_body {
                rgnExecutionMovementCoverageWholeMovement
            } else {
                rgnExecutionMovementCoverageEndpoints
            },
            source: input.sourceRevision,
        });
    }
    true
}

unsafe extern "C" fn pose(
    state: *mut c_void,
    token: RgnExecutionScope,
    _model: RgnExecutionSourceRevision,
    request: *const RgnExecutionMovementRequest,
    elapsed: f64,
    output: *mut RgnExecutionMovementPoseSample,
) -> bool {
    let world = unsafe { &*state.cast::<World>() };
    let input = unsafe { &*request };
    let count = &world.events.pose_samples;
    count.set(count.get().saturating_add(1));
    let mut invalid = MaybeUninit::uninit();
    if unsafe { rgnExecutionSample(token, elapsed, invalid.as_mut_ptr()) }
        || !unsafe { rgnExecutionConsume(token, 1) }
    {
        return false;
    }
    unsafe {
        output.write(RgnExecutionMovementPoseSample {
            status: rgnExecutionMovementStatusReady,
            hostState: if elapsed < input.duration {
                input.initial.hostState
            } else {
                input.terminal.hostState
            },
        });
    }
    true
}

unsafe extern "C" fn retire(state: *mut c_void) {
    let world = unsafe { Box::from_raw(state.cast::<World>()) };
    let count = &world.events.retired;
    count.set(count.get().saturating_add(1));
}

struct Execution {
    slot: *mut RgnExecutionHandle,
    confined: PhantomData<Rc<()>>,
}

impl Execution {
    fn create(
        setup: RgnExecutionSetup,
        ground: bool,
        world: World,
    ) -> (
        RgnExecutionStatus,
        Option<RgnExecutionPreparation>,
        Option<Self>,
    ) {
        assert_eq!(
            unsafe { rgnExecutionAbiFingerprint() },
            rgnExecutionAbiFingerprintValue as u64
        );
        let host = RgnExecutionHost {
            state: Box::into_raw(Box::new(world)).cast(),
            retire: Some(retire),
            revision: SOURCE,
            gravity: vec(0.0, if ground { -10.0 } else { 0.0 }, 0.0),
            validate: Some(validate),
            samplePose: setup.movement.poseFromWorld.then_some(pose),
        };
        let mut slot = ptr::null_mut();
        let mut output = MaybeUninit::uninit();
        let status = unsafe { rgnExecutionCreate(&setup, host, &mut slot, output.as_mut_ptr()) };
        let prepared = (status == rgnExecutionOk).then(|| unsafe { output.assume_init() });
        let execution = (!slot.is_null()).then(|| Self {
            slot,
            confined: PhantomData,
        });
        (status, prepared, execution)
    }

    fn new(ground: bool) -> (Self, Rc<Events>) {
        let events = Rc::new(Events::default());
        let (status, report, owner) = Self::create(setup(ground), ground, world(&events));
        assert_eq!(status, rgnExecutionOk);
        assert_eq!(report.unwrap().status, rgnExecutionMovementStatusReady);
        (owner.unwrap(), events)
    }

    fn close(&mut self) -> RgnExecutionStatus {
        unsafe { rgnExecutionClose(&mut self.slot) }
    }

    fn report(&self) -> RgnExecutionReport {
        read(|out| unsafe { rgnExecutionReportState(self.slot, out) })
    }

    fn pending(&self) -> RgnExecutionMovementCommand {
        read(|out| unsafe { rgnExecutionPending(self.slot, out) })
    }

    fn propose(&mut self, obs: &RgnExecutionMovementObservation) -> RgnExecutionProposal {
        read(|out| unsafe { rgnExecutionPropose(self.slot, obs, STEP, out) })
    }

    fn receipt(&mut self, receipt: RgnExecutionReceipt) -> RgnExecutionUpdate {
        read(|out| unsafe { rgnExecutionAcknowledge(self.slot, &receipt, out) })
    }

    fn interrupt(&mut self) -> RgnExecutionUpdate {
        read(|out| unsafe { rgnExecutionInterrupt(self.slot, out) })
    }
}

impl Drop for Execution {
    fn drop(&mut self) {
        let status = self.close();
        if !std::thread::panicking() {
            assert_eq!(
                status, rgnExecutionOk,
                "test must settle every real host effect"
            );
        }
    }
}

fn world(events: &Rc<Events>) -> World {
    World {
        events: events.clone(),
        obstacle: false,
        extra_work: 0,
        cover_whole_body: true,
    }
}

fn read<T>(read: impl FnOnce(*mut T) -> RgnExecutionStatus) -> T {
    let mut output = MaybeUninit::uninit();
    assert_eq!(read(output.as_mut_ptr()), rgnExecutionOk);
    unsafe { output.assume_init() }
}

struct Ledger {
    observation: RgnExecutionMovementObservation,
    last: Option<RgnExecutionReceipt>,
    effects: usize,
}

impl Ledger {
    fn new(ground: bool) -> Self {
        Self {
            observation: RgnExecutionMovementObservation {
                body: RgnExecutionMovementBody { value: 12 },
                source: SOURCE,
                version: 1,
                time: 0.0,
                state: state(1.0, ground),
                owner: absent_revision(),
            },
            last: None,
            effects: 0,
        }
    }

    fn apply(
        &mut self,
        owner: &Execution,
        command: RgnExecutionMovementCommand,
    ) -> RgnExecutionReceipt {
        if let Some(last) = self.last {
            if last.sequence == command.sequence {
                return last;
            }
            assert!(command.sequence > last.sequence);
        }
        assert_eq!(command.before.version, self.observation.version);
        assert_eq!(command.execution.identity, GRANT.identity);
        assert_eq!(
            command.candidate.request.body.value,
            self.observation.body.value
        );
        match command.kind {
            BEGIN => {
                assert!(!self.observation.owner.present);
                self.observation.owner = optional_revision(GRANT, true);
            }
            ADVANCE => {
                assert!(self.observation.owner.present);
                let sample: RgnExecutionMovementSampling = read(|out| unsafe {
                    rgnExecutionSamplePending(
                        owner.slot,
                        command.sequence,
                        command.end,
                        WORK,
                        MEMORY,
                        out,
                    )
                });
                assert_eq!(sample.status, rgnExecutionMovementStatusReady);
                self.observation.state.position = sample.sample.position;
                self.observation.state.velocity = sample.sample.velocity;
                self.observation.state.hostState = sample.sample.hostState;
                if sample.sample.contact.present {
                    self.observation.state.support = sample.sample.contact.value.support;
                }
                self.observation.time += command.end - command.begin;
                if command.isFinal {
                    self.observation.owner = absent_revision();
                }
            }
            INTERRUPT => {
                assert!(self.observation.owner.present);
                self.observation.state.velocity = vec(0.0, 0.0, 0.0);
                self.observation.owner = absent_revision();
            }
            _ => panic!("single phase must have no transition or retarget"),
        }
        self.observation.version += 1;
        self.effects += 1;
        let applied = receipt(command, rgnExecutionReceiptStatusApplied, self.observation);
        self.last = Some(applied);
        applied
    }
}

fn receipt(
    command: RgnExecutionMovementCommand,
    status: RgnExecutionReceiptStatus,
    observation: RgnExecutionMovementObservation,
) -> RgnExecutionReceipt {
    RgnExecutionReceipt {
        execution: command.execution,
        sequence: command.sequence,
        status,
        problem: problem(),
        observation: RgnExecutionOptionalMovementObservation {
            present: status != rgnExecutionReceiptStatusUnknown,
            value: observation,
        },
        coordination: absent_revision(),
        regionalRevision: absent_revision(),
        regionalContinuation: absent_revision(),
        steeringBoundary: absent_revision(),
    }
}

#[test]
fn ownership() {
    assert_ne!(
        unsafe { rgnExecutionAbiFingerprint() },
        rgnExecutionAbiFingerprintValue as u64 ^ 1
    );
    let (mut owner, events) = Execution::new(true);
    let scope = events.scope.get();
    assert_eq!(events.reentrant.get(), rgnExecutionReentrant);
    assert!(events.saw_trajectory.get());
    assert!(!unsafe { rgnExecutionConsume(scope, 1) });
    let handle = owner.slot as usize;
    let wrong_thread = std::thread::spawn(move || unsafe {
        rgnExecutionReportState(handle as *mut RgnExecutionHandle, ptr::null_mut())
    })
    .join()
    .unwrap();
    assert_eq!(wrong_thread, rgnExecutionWrongThread);
    let ledger = Ledger::new(true);
    let proposed = owner.propose(&ledger.observation);
    assert!(proposed.present);
    let retained = owner.slot;
    assert_eq!(owner.close(), rgnExecutionUnresolved);
    assert_eq!(owner.slot, retained);
    assert_eq!(events.retired.get(), 0);
    assert_eq!(
        owner
            .receipt(receipt(
                proposed.command,
                rgnExecutionReceiptStatusDeclined,
                ledger.observation
            ))
            .event,
        rgnExecutionEventDeclined
    );
    assert_eq!(owner.close(), rgnExecutionOk);
    assert!(owner.slot.is_null());
    assert_eq!(owner.close(), rgnExecutionOk);
    assert_eq!(events.retired.get(), 1);
}

#[test]
fn settlement() {
    let (mut owner, events) = Execution::new(true);
    let mut ledger = Ledger::new(true);
    let first = owner.propose(&ledger.observation);
    assert_eq!(first.command.kind, rgnExecutionMovementCommandKindBegin);
    let applied = ledger.apply(&owner, first.command);
    let lost = receipt(
        first.command,
        rgnExecutionReceiptStatusUnknown,
        ledger.observation,
    );
    assert_eq!(owner.receipt(lost).event, rgnExecutionEventAwaitingReceipt);
    let before = owner.report();
    assert_eq!(before.authority, rgnExecutionAuthorityUnknown);
    assert_eq!(owner.close(), rgnExecutionUnresolved);
    assert!(!owner.propose(&ledger.observation).present);
    assert_eq!(owner.pending().sequence, first.command.sequence);
    assert_eq!(owner.report().work, before.work);
    assert_eq!(ledger.effects, 1);
    assert_eq!(owner.receipt(applied).event, rgnExecutionEventBegan);
    assert_eq!(owner.receipt(applied).event, rgnExecutionEventIgnored);
    assert_eq!(owner.close(), rgnExecutionUnresolved);

    let next = owner.propose(&ledger.observation);
    assert_eq!(next.command.kind, rgnExecutionMovementCommandKindAdvance);
    let mut sampled = MaybeUninit::<RgnExecutionMovementSampling>::uninit();
    assert_eq!(
        unsafe {
            rgnExecutionSamplePending(
                owner.slot,
                next.command.sequence,
                next.command.end,
                0,
                MEMORY,
                sampled.as_mut_ptr(),
            )
        },
        rgnExecutionOk
    );
    assert_eq!(
        unsafe { sampled.assume_init() }.status,
        rgnExecutionMovementStatusWorkLimit
    );
    let advance = ledger.apply(&owner, next.command);
    assert_eq!(owner.receipt(advance).event, rgnExecutionEventAdvanced);
    assert_eq!(ledger.effects, 2);
    let revision = RgnExecutionSourceRevision {
        identity: SOURCE.identity,
        revision: 2,
    };
    assert_eq!(
        unsafe { rgnExecutionUpdateWorld(owner.slot, revision, vec(0.0, -10.0, 0.0)) },
        rgnExecutionOk
    );
    assert_eq!(owner.close(), rgnExecutionUnresolved);
    assert_eq!(
        owner.interrupt().event,
        rgnExecutionEventInterruptionRequested
    );
    let stop = owner.propose(&ledger.observation);
    assert_eq!(stop.command.kind, rgnExecutionMovementCommandKindInterrupt);
    ledger.observation.source = revision;
    let stopped = ledger.apply(&owner, stop.command);
    assert_eq!(owner.receipt(stopped).event, rgnExecutionEventInterrupted);
    let proof: RgnExecutionMovementObservation =
        read(|out| unsafe { rgnExecutionStopped(owner.slot, out) });
    assert_eq!(proof.source.revision, 2);
    assert!(!proof.owner.present);
    assert_eq!(proof.state.velocity.x, 0.0);
    assert_eq!(ledger.effects, 3);
    assert_eq!(owner.close(), rgnExecutionOk);
    assert_eq!(events.retired.get(), 1);
}

#[test]
fn engagement() {
    let (mut owner, _) = Execution::new(true);
    let mut ledger = Ledger::new(true);
    let mut copied = MaybeUninit::<RgnExecutionMovementEngagement>::uninit();
    assert_eq!(
        unsafe { rgnExecutionEngagement(owner.slot, copied.as_mut_ptr()) },
        rgnExecutionAbsent
    );
    let first = owner.propose(&ledger.observation).command;
    let applied = ledger.apply(&owner, first);
    owner.receipt(receipt(
        first,
        rgnExecutionReceiptStatusUnknown,
        ledger.observation,
    ));
    assert_eq!(
        unsafe { rgnExecutionEngagement(owner.slot, copied.as_mut_ptr()) },
        rgnExecutionAbsent
    );
    assert_eq!(owner.receipt(applied).event, rgnExecutionEventBegan);
    let engaged: RgnExecutionMovementEngagement =
        read(|out| unsafe { rgnExecutionEngagement(owner.slot, out) });
    assert_eq!(engaged.receiptSequence, first.sequence);
    assert_eq!(engaged.observation.version, ledger.observation.version);
    assert_eq!(engaged.observation.owner.value.identity, GRANT.identity);
    assert_eq!(engaged.remaining, first.candidate.request.duration);
    let work = owner.report().work;
    for (end, credits, status) in [
        (engaged.remaining, 0, rgnExecutionMovementStatusWorkLimit),
        (f64::NAN, WORK, rgnExecutionMovementStatusInvalidInput),
        (engaged.remaining, WORK, rgnExecutionMovementStatusReady),
    ] {
        let bounds: RgnExecutionEngagementBounds = read(|out| unsafe {
            rgnExecutionEngagementBoundsFor(owner.slot, &engaged, 0.0, end, credits, MEMORY, out)
        });
        assert_eq!(bounds.result.status, status);
        assert_eq!(
            bounds.result.present,
            status == rgnExecutionMovementStatusReady
        );
        assert!(bounds.work <= credits && bounds.peakBytes <= MEMORY);
        if bounds.result.present {
            assert!(bounds.result.bounds.minimum.x <= ledger.observation.state.position.x);
            assert!(bounds.result.bounds.maximum.x >= first.candidate.request.terminal.position.x);
        }
        assert_eq!(owner.report().work, work);
    }

    let next = owner.propose(&ledger.observation).command;
    let advance = ledger.apply(&owner, next);
    owner.receipt(advance);
    let mut bounds = unsafe { MaybeUninit::<RgnExecutionEngagementBounds>::zeroed().assume_init() };
    bounds.work = WORK;
    assert_eq!(
        unsafe {
            rgnExecutionEngagementBoundsFor(
                owner.slot,
                &engaged,
                0.0,
                0.0,
                WORK,
                MEMORY,
                &mut bounds,
            )
        },
        rgnExecutionAbsent
    );
    assert_eq!(bounds.work, WORK);
    let current: RgnExecutionMovementEngagement =
        read(|out| unsafe { rgnExecutionEngagement(owner.slot, out) });
    assert_eq!(current.receiptSequence, next.sequence);
    assert!(current.remaining < engaged.remaining);
    let mut wrong_grant = current;
    wrong_grant.observation.owner.value.revision ^= 1;
    assert_eq!(
        unsafe {
            rgnExecutionEngagementBoundsFor(
                owner.slot,
                &wrong_grant,
                0.0,
                0.0,
                WORK,
                MEMORY,
                &mut bounds,
            )
        },
        rgnExecutionAbsent
    );
    let raw = owner.slot as usize;
    assert_eq!(
        std::thread::spawn(move || unsafe {
            rgnExecutionEngagement(raw as *mut RgnExecutionHandle, ptr::null_mut())
        })
        .join()
        .unwrap(),
        rgnExecutionWrongThread
    );

    owner.interrupt();
    assert_eq!(
        unsafe { rgnExecutionEngagement(owner.slot, copied.as_mut_ptr()) },
        rgnExecutionAbsent
    );
    let stop = owner.propose(&ledger.observation).command;
    let stopped = ledger.apply(&owner, stop);
    assert_eq!(owner.receipt(stopped).event, rgnExecutionEventInterrupted);
    assert_eq!(owner.close(), rgnExecutionOk);
    assert_eq!(
        current.observation.version,
        advance.observation.value.version
    );
}

#[test]
fn resources() {
    for (mut config, expected) in [
        (setup(false), rgnExecutionMovementStatusWorkLimit),
        (setup(false), rgnExecutionMovementStatusMemoryLimit),
    ] {
        if expected == rgnExecutionMovementStatusWorkLimit {
            config.work = 0;
        } else {
            config.maximumHandleBytes -= 1;
        }
        let events = Rc::new(Events::default());
        let (status, report, owner) = Execution::create(config, false, world(&events));
        assert_eq!(status, rgnExecutionOk);
        assert_eq!(report.unwrap().status, expected);
        assert!(owner.is_none());
        assert_eq!((events.validated.get(), events.retired.get()), (0, 1));
    }
    let events = Rc::new(Events::default());
    let mut config = setup(false);
    config.memoryBytes = 0;
    let (_, report, owner) = Execution::create(config, false, world(&events));
    assert!(owner.is_none());
    assert_eq!(
        report.unwrap().status,
        rgnExecutionMovementStatusMemoryLimit
    );
    assert_eq!((events.validated.get(), events.retired.get()), (0, 1));
    let mut config = setup(false);
    config.settings.recovery.present = true;
    config.settings.recovery.value.afterDeviation = u32::MAX;
    let (status, report, owner) = Execution::create(config, false, world(&events));
    assert_eq!(status, rgnExecutionInvalid);
    assert!(owner.is_none() && report.is_none());
    assert_eq!((events.validated.get(), events.retired.get()), (0, 2));

    for (obstacle, whole, credits, expected, refusal) in [
        (
            true,
            true,
            0,
            rgnExecutionMovementStatusRefused,
            rgnExecutionMovementRefusalCollision,
        ),
        (
            false,
            false,
            0,
            rgnExecutionMovementStatusUnsupported,
            rgnExecutionMovementRefusalCoverage,
        ),
        (
            false,
            true,
            WORK + 1,
            rgnExecutionMovementStatusWorkLimit,
            rgnExecutionMovementRefusalNone,
        ),
    ] {
        let events = Rc::new(Events::default());
        let (_, report, owner) = Execution::create(
            setup(false),
            false,
            World {
                obstacle,
                cover_whole_body: whole,
                extra_work: credits,
                ..world(&events)
            },
        );
        assert!(owner.is_none());
        let preparation = report.unwrap();
        assert_eq!(
            (preparation.status, preparation.refusal),
            (expected, refusal)
        );
        assert!(preparation.statistics.work > 0);
        assert_eq!((events.validated.get(), events.retired.get()), (1, 1));
    }
}

#[test]
fn arrival() {
    for ground in [false, true] {
        let mut config = setup(ground);
        config.movement.poseFromWorld = !ground;
        if !ground {
            config.request.terminal.hostState = 2;
        }
        let events = Rc::new(Events::default());
        let (_, report, owner) = Execution::create(config, ground, world(&events));
        assert_eq!(report.unwrap().status, rgnExecutionMovementStatusReady);
        let mut owner = owner.unwrap();
        let mut ledger = Ledger::new(ground);
        let first = owner.propose(&ledger.observation);
        let malformed = receipt(first.command, u32::MAX, ledger.observation);
        let mut sentinel = RgnExecutionUpdate {
            event: rgnExecutionEventInterrupted,
            report: owner.report(),
        };
        assert_eq!(
            unsafe { rgnExecutionAcknowledge(owner.slot, &malformed, &mut sentinel) },
            rgnExecutionInvalid
        );
        assert_eq!(sentinel.event, rgnExecutionEventInterrupted);
        assert_eq!(sentinel.report.work, owner.report().work);
        assert_eq!(owner.pending().sequence, first.command.sequence);
        let applied = ledger.apply(&owner, first.command);
        assert_eq!(owner.receipt(applied).event, rgnExecutionEventBegan);
        for index in 1..=4 {
            let planned = owner.propose(&ledger.observation);
            assert!(planned.present);
            assert_eq!(planned.command.isFinal, index == 4);
            let applied = ledger.apply(&owner, planned.command);
            assert_eq!(
                owner.receipt(applied).event,
                if index == 4 {
                    rgnExecutionEventCompleted
                } else {
                    rgnExecutionEventAdvanced
                }
            );
        }
        let arrived: RgnExecutionMovementObservation =
            read(|out| unsafe { rgnExecutionArrival(owner.slot, out) });
        assert_eq!(
            (arrived.state.position.x, arrived.state.velocity.x),
            (3.0, 0.0)
        );
        assert_eq!(arrived.state.hostState, if ground { 1 } else { 2 });
        assert!(!arrived.owner.present);
        assert_eq!(ledger.effects, 5);
        assert_eq!(events.pose_samples.get() == 0, ground);
        assert_eq!(owner.close(), rgnExecutionOk);
    }
}
