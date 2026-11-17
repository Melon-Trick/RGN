// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
use std::cell::Cell;
use std::ffi::c_void;
use std::mem::{self, MaybeUninit};
use std::ptr;
use std::rc::Rc;

#[allow(
    dead_code,
    non_camel_case_types,
    non_snake_case,
    non_upper_case_globals
)]
mod raw {
    include!(env!("RGN_SESSION_BINDINGS"));
}
use raw::*;

const WORK: u64 = 1_000_000;
const MEMORY: usize = 1 << 20;
const DURATIONS: [f64; 1] = [2.0];
const KEY: &[u8] = b"rgn.lpastar";
const REPAIR_STRATEGIES: [&[u8]; 3] = [KEY, b"rgn.dstarlite", b"rgn.dstar"];

fn search_revision(identity: u64, revision: u64) -> RgnSearchRevision {
    RgnSearchRevision { identity, revision }
}

fn world_revision(revision: u64) -> RgnExecutionSourceRevision {
    RgnExecutionSourceRevision {
        identity: 7,
        revision,
    }
}

fn vector(x: f64, y: f64, z: f64) -> RgnExecutionVec3 {
    RgnExecutionVec3 { x, y, z }
}

fn state(x: f64) -> RgnExecutionMovementState {
    RgnExecutionMovementState {
        position: vector(x, 2.0, 1.0),
        velocity: vector(0.0, 0.0, 0.0),
        support: unsafe { mem::zeroed() },
        hostState: 0,
    }
}

const MAIN: &[u8] = b"host.main";
const VARIANTS: [RgnSessionVolumeMovementVariant; 1] = [RgnSessionVolumeMovementVariant {
    velocity: RgnExecutionVec3 {
        x: 0.0,
        y: 0.0,
        z: 0.0,
    },
    hostState: 0,
}];

fn key(bytes: &[u8]) -> RgnSessionKey {
    RgnSessionKey {
        bytes: bytes.as_ptr().cast(),
        length: bytes.len(),
    }
}

fn movement(name: &[u8], identity: u64, cost: f64) -> RgnSessionCatalogueEntry {
    RgnSessionCatalogueEntry {
        key: key(name),
        description: RgnExecutionMovementDescription {
            limits: RgnExecutionMovementLimits {
                maximumRange: 20.0,
                maximumSpeed: 40.0,
                maximumAcceleration: 40.0,
                maximumDuration: 3.0,
            },
            metric: rgnExecutionMovementMetricSpatial,
            objective: RgnExecutionMovementObjective {
                costPerSecond: cost,
                fixedCost: 0.0,
                priority: 0,
            },
            contact: rgnExecutionMovementContactEndpointSupport,
            endpoints: rgnExecutionEndpointSupportForbidden,
            velocityTransfer: unsafe { mem::zeroed() },
            maximumControlAcceleration: RgnExecutionOptionalDouble {
                present: true,
                value: 40.0,
            },
            poseFromWorld: false,
        },
        model: RgnExecutionSourceRevision {
            identity,
            revision: 1,
        },
        durations: DURATIONS.as_ptr(),
        durationCount: DURATIONS.len(),
        maximumDistance: 20.0,
    }
}

const CATALOGUE_LIMITS: RgnSessionMovementCatalogueLimits = RgnSessionMovementCatalogueLimits {
    maximumEntries: 8,
    maximumKeyBytes: 128,
    maximumDurations: 8,
    maximumBytes: MEMORY,
};

struct Catalogue(*mut RgnSessionCatalogueHandle);

impl Catalogue {
    fn create(entries: &[RgnSessionCatalogueEntry]) -> (Self, RgnSessionCatalogueReport) {
        assert_eq!(
            unsafe { rgnSessionAbiFingerprint() },
            rgnSessionAbiFingerprintValue as u64
        );
        let setup = RgnSessionCatalogueSetup {
            entries: entries.as_ptr(),
            count: entries.len(),
            revision: search_revision(59, 1),
            limits: CATALOGUE_LIMITS,
            work: WORK,
            maximumAdapterBytes: MEMORY,
            maximumHandleBytes: unsafe { rgnSessionCatalogueHandleBytes() },
        };
        let mut owner = Self(ptr::null_mut());
        let report = output(|out| unsafe { rgnSessionCatalogueCreate(&setup, &mut owner.0, out) });
        (owner, report)
    }
}

impl Drop for Catalogue {
    fn drop(&mut self) {
        assert_eq!(
            unsafe { rgnSessionCatalogueRelease(self.0) },
            rgnExecutionOk
        );
    }
}

struct Profile(*mut RgnSessionProfileHandle);

impl Profile {
    fn create(
        catalogue: &Catalogue,
        strategy: &[u8],
        selection: &[RgnSessionKey],
    ) -> (Self, RgnSessionProfileReport) {
        let setup = RgnSessionProfileSetup {
            strategy: key(strategy),
            maximumStrategyKeyBytes: strategy.len(),
            commonRevision: search_revision(60, 1),
            profileRevision: search_revision(61, 1),
            effectiveRevision: search_revision(62, 1),
            search: RgnSearchLimits {
                maximumStates: 64,
                maximumQueuedEntries: 64,
                maximumBytes: MEMORY,
            },
            checks: RgnExecutionMovementChecks {
                maximumBytes: MEMORY,
                positionTolerance: 1e-7,
                velocityTolerance: 1e-7,
            },
            sequence: RgnSessionMovementSequenceLimits {
                maximumPhases: 64,
                maximumScratchBytes: MEMORY,
                maximumRetainedBytes: MEMORY,
            },
            execution: RgnExecutionSettings {
                positionTolerance: 1e-6,
                velocityTolerance: 1e-6,
                timeTolerance: 1e-6,
                maximumStep: 0.125,
                maximumSamplingBytes: MEMORY,
                recovery: unsafe { mem::zeroed() },
            },
            maximumPathBytes: MEMORY,
            incremental: RgnSessionIncrementalResources {
                maximumScratchBytes: MEMORY,
                maximumChangedStates: 64,
            },
            selection: selection.as_ptr(),
            selectionCount: selection.len(),
            selectionLimits: CATALOGUE_LIMITS,
            work: WORK,
            maximumAdapterBytes: MEMORY,
            maximumHandleBytes: unsafe { rgnSessionProfileHandleBytes() },
        };
        let mut owner = Self(ptr::null_mut());
        let report = output(|out| unsafe {
            rgnSessionProfileCreate(&setup, catalogue.0, &mut owner.0, out)
        });
        (owner, report)
    }
}

impl Drop for Profile {
    fn drop(&mut self) {
        assert_eq!(unsafe { rgnSessionProfileRelease(self.0) }, rgnExecutionOk);
    }
}

fn profile(strategy: &[u8]) -> Profile {
    let (catalogue, built) = Catalogue::create(&[movement(MAIN, 71, 1.0)]);
    assert_eq!(built.status, rgnSessionMovementCatalogueStatusReady);
    let (profile, resolved) = Profile::create(&catalogue, strategy, &[key(MAIN)]);
    assert_eq!(
        resolved.status, rgnSessionConfigurationStatusReady,
        "{resolved:?}"
    );
    profile
}

fn request(profile: &Profile) -> RgnSessionRequest {
    RgnSessionRequest {
        profile: profile.0,
        body: RgnExecutionMovementBody { value: 1 },
        initial: state(1.0),
        terminal: state(7.0),
        revisions: RgnSessionRevisions {
            source: search_revision(22, 1),
            graph: search_revision(40, 1),
            request: search_revision(41, 1),
        },
        work: WORK,
        memoryBytes: MEMORY,
        maximumHandleBytes: unsafe { rgnSessionHandleBytes() },
    }
}

fn setup(profile: &Profile) -> RgnSessionVolumeSetup {
    RgnSessionVolumeSetup {
        request: request(profile),
        sourceLimits: RgnSessionVolumeMovementLimits {
            maximumRetainedBytes: MEMORY,
            maximumScratchBytes: MEMORY,
            maximumProposalsPerState: 64,
        },
        variants: VARIANTS.as_ptr(),
        variantCount: VARIANTS.len(),
    }
}

fn output<T>(invoke: impl FnOnce(*mut T) -> RgnExecutionStatus) -> T {
    let mut result = MaybeUninit::<T>::uninit();
    assert_eq!(invoke(result.as_mut_ptr()), rgnExecutionOk);
    unsafe { result.assume_init() }
}

#[derive(Default)]
struct Events {
    visits: Cell<usize>,
    retired: Cell<usize>,
    reentry: Cell<RgnExecutionStatus>,
}

struct World {
    revision: Rc<Cell<u64>>,
    blocked: bool,
    events: Rc<Events>,
}

unsafe extern "C" fn validate(
    state: *mut c_void,
    scope: RgnExecutionScope,
    _candidate: *const RgnExecutionMovementCandidate,
    output: *mut RgnExecutionMovementBodyCheck,
) -> bool {
    let world = unsafe { &*state.cast::<World>() };
    world.events.visits.set(world.events.visits.get() + 1);
    world
        .events
        .reentry
        .set(unsafe { rgnSessionReport(ptr::null_mut(), ptr::null_mut()) });
    if !unsafe { rgnExecutionConsume(scope, 1) } {
        return false;
    }
    unsafe {
        *output = RgnExecutionMovementBodyCheck {
            status: if world.blocked {
                rgnExecutionMovementStatusRefused
            } else {
                rgnExecutionMovementStatusReady
            },
            refusal: if world.blocked {
                rgnExecutionMovementRefusalCollision
            } else {
                rgnExecutionMovementRefusalNone
            },
            coverage: rgnExecutionMovementCoverageWholeMovement,
            source: world_revision(world.revision.get()),
        };
    }
    true
}

unsafe extern "C" fn retire(state: *mut c_void) {
    let world = unsafe { Box::from_raw(state.cast::<World>()) };
    world.events.retired.set(world.events.retired.get() + 1);
}

fn host(epoch: &Rc<Cell<u64>>, blocked: bool, events: &Rc<Events>) -> RgnExecutionHost {
    RgnExecutionHost {
        state: Box::into_raw(Box::new(World {
            revision: epoch.clone(),
            blocked,
            events: events.clone(),
        }))
        .cast(),
        retire: Some(retire),
        revision: world_revision(epoch.get()),
        gravity: vector(0.0, 0.0, 0.0),
        validate: Some(validate),
        samplePose: None,
    }
}

unsafe extern "C" fn geometry_revision(_state: *mut c_void) -> RgnVolumeRevision {
    RgnVolumeRevision {
        identity: 31,
        revision: 1,
    }
}

unsafe extern "C" fn classify(
    _state: *mut c_void,
    _scope: RgnVolumeScope,
    _bounds: *const RgnVolumeBounds,
    output: *mut RgnVolumeCheck,
) -> bool {
    unsafe {
        *output = RgnVolumeCheck {
            status: rgnVolumeStatusReady,
            region: rgnVolumeRegionFree,
        };
    }
    true
}

struct Volume(*mut RgnVolumeHandle);

impl Volume {
    fn build() -> Self {
        let revision = unsafe { geometry_revision(ptr::null_mut()) };
        let result = unsafe {
            rgnVolumeBuild(
                &RgnVolumeBuildInput {
                    localBounds: RgnVolumeBounds {
                        minimum: RgnVolumePoint {
                            x: 0.0,
                            y: 0.0,
                            z: 0.0,
                        },
                        maximum: RgnVolumePoint {
                            x: 8.0,
                            y: 8.0,
                            z: 8.0,
                        },
                    },
                    origin: RgnVolumePoint {
                        x: 0.0,
                        y: 0.0,
                        z: 0.0,
                    },
                    revision,
                },
                RgnVolumeSettings { maximumDepth: 2 },
                RgnVolumeBuildLimits {
                    maximumTemporaryBytes: MEMORY,
                    maximumRetainedBytes: MEMORY,
                    maximumCells: 64,
                },
                &RgnVolumeGeometry {
                    state: ptr::null_mut(),
                    revision: Some(geometry_revision),
                    classify: Some(classify),
                },
                WORK,
                rgnVolumeHandleBytes(),
            )
        };
        assert_eq!(result.status, rgnVolumeStatusReady);
        assert!(!result.handle.is_null());
        Self(result.handle)
    }
}

impl Drop for Volume {
    fn drop(&mut self) {
        unsafe { rgnVolumeRelease(self.0) }
    }
}

struct Changes(*mut RgnChangeHandle);

impl Changes {
    fn new(from: u64, to: u64) -> Self {
        // The complete case has two endpoint states and the single free-leaf centre.
        Self::with_ids(from, to, &[0, 1, 2])
    }

    fn with_ids(from: u64, to: u64, ids: &[u64]) -> Self {
        let revision = |revision| RgnChangeRevision {
            identity: 40,
            revision,
        };
        let result = unsafe {
            rgnChangeCreate(
                revision(from),
                revision(to),
                ids.as_ptr(),
                ids.len(),
                RgnChangeLimits {
                    maximumInputStates: ids.len(),
                    maximumBytes: MEMORY,
                },
                mem::size_of_val(ids),
                rgnChangeHandleBytes(),
                WORK,
            )
        };
        assert_eq!(result.status, rgnChangeBuildReady);
        Self(result.handle)
    }
}

impl Drop for Changes {
    fn drop(&mut self) {
        unsafe { rgnChangeRelease(self.0) }
    }
}

struct Session(*mut RgnSessionHandle);

impl Session {
    fn open(
        setup: RgnSessionVolumeSetup,
        current: RgnExecutionHost,
        planning: RgnExecutionHost,
    ) -> (Self, RgnSessionOpening) {
        assert_eq!(
            unsafe { rgnSessionAbiFingerprint() },
            rgnSessionAbiFingerprintValue as u64
        );
        let volume = Volume::build();
        Self::open_on(&volume, setup, current, planning)
    }

    fn open_on(
        volume: &Volume,
        setup: RgnSessionVolumeSetup,
        current: RgnExecutionHost,
        planning: RgnExecutionHost,
    ) -> (Self, RgnSessionOpening) {
        let mut slot = Self(ptr::null_mut());
        let result = output(|out| unsafe {
            rgnSessionOpenVolume(&setup, volume.0, current, planning, &mut slot.0, out)
        });
        // Rust releases its topology handle on return. The session pins the tree.
        (slot, result)
    }

    fn report(&self) -> RgnSessionReport {
        output(|out| unsafe { rgnSessionReport(self.0, out) })
    }

    fn finish(&self) -> RgnSessionReport {
        for _ in 0..128 {
            let report: RgnSessionReport =
                output(|out| unsafe { rgnSessionAdvance(self.0, 2, out) });
            if report.phase != rgnSessionPhasePlanning {
                return report;
            }
        }
        panic!("session did not finish its bounded fixture");
    }

    fn update(
        &self,
        host: RgnExecutionHost,
        batch: &Changes,
        request: u64,
        work: u64,
    ) -> RgnSessionUpdate {
        output(|out| unsafe {
            rgnSessionUpdate(
                self.0,
                host,
                batch.0,
                search_revision(41, request),
                work,
                out,
            )
        })
    }

    fn admit(&self, revision: u64) -> RgnSessionAdmission {
        output(|out| unsafe { rgnSessionAdmit(self.0, search_revision(42, revision), WORK, out) })
    }
}

impl Drop for Session {
    fn drop(&mut self) {
        let status = unsafe { rgnSessionClose(&mut self.0) };
        if !std::thread::panicking() {
            assert_eq!(status, rgnExecutionOk);
        }
    }
}

fn open(events: &Rc<Events>) -> (Session, Rc<Cell<u64>>) {
    open_with_strategy(events, KEY)
}

fn open_with_strategy(events: &Rc<Events>, strategy: &[u8]) -> (Session, Rc<Cell<u64>>) {
    let current = Rc::new(Cell::new(1));
    let planning = Rc::new(Cell::new(1));
    let configured = profile(strategy);
    let (session, result) = Session::open(
        setup(&configured),
        host(&current, false, events),
        host(&planning, false, events),
    );
    assert_eq!(result.problem.issue, rgnSessionIssueNone, "{result:?}");
    assert!(!session.0.is_null());
    (session, current)
}

fn publish(session: &Session, live: &Cell<u64>, epoch: u64) {
    assert_eq!(
        unsafe { rgnSessionPublishWorld(session.0, world_revision(epoch), vector(0.0, 0.0, 0.0)) },
        rgnExecutionOk
    );
    live.set(epoch);
}

fn acknowledge(
    session: &Session,
    command: RgnExecutionMovementCommand,
    status: RgnExecutionReceiptStatus,
    observation: RgnExecutionMovementObservation,
) -> RgnExecutionUpdate {
    let mut receipt: RgnExecutionReceipt = unsafe { mem::zeroed() };
    receipt.execution = command.execution;
    receipt.sequence = command.sequence;
    receipt.status = status;
    receipt.observation.present = status != rgnExecutionReceiptStatusUnknown;
    receipt.observation.value = observation;
    output(|out| unsafe { rgnSessionAcknowledge(session.0, &receipt, out) })
}

fn propose(
    session: &Session,
    observation: &RgnExecutionMovementObservation,
) -> RgnExecutionProposal {
    output(|out| unsafe { rgnSessionPropose(session.0, observation, 0.125, out) })
}

fn execute_and_stop(session: &mut Session, events: &Events) {
    let mut observation = RgnExecutionMovementObservation {
        body: RgnExecutionMovementBody { value: 1 },
        source: world_revision(3),
        version: 1,
        time: 0.0,
        state: state(1.0),
        owner: unsafe { mem::zeroed() },
    };
    let begin = propose(session, &observation);
    assert!(begin.present);
    assert_eq!(begin.command.kind, rgnExecutionMovementCommandKindBegin);
    assert_eq!(
        (
            begin.command.execution.identity,
            begin.command.execution.revision
        ),
        (42, 3)
    );
    let retained = session.0;
    assert_eq!(
        unsafe { rgnSessionClose(&mut session.0) },
        rgnExecutionUnresolved
    );
    assert_eq!(session.0, retained);
    assert_eq!(events.retired.get(), 2);

    acknowledge(
        session,
        begin.command,
        rgnExecutionReceiptStatusUnknown,
        observation,
    );
    let pending: RgnExecutionMovementCommand =
        output(|out| unsafe { rgnSessionPending(session.0, out) });
    assert_eq!(pending.sequence, begin.command.sequence);
    assert!(!propose(session, &observation).present);
    observation.owner = RgnExecutionOptionalSourceRevision {
        present: true,
        value: begin.command.execution,
    };
    observation.version += 1;
    let applied = acknowledge(
        session,
        begin.command,
        rgnExecutionReceiptStatusApplied,
        observation,
    );
    assert_eq!(applied.event, rgnExecutionEventBegan);
    let report: RgnExecutionReport = output(|out| unsafe { rgnSessionExecution(session.0, out) });
    assert_eq!(report.authority, rgnExecutionAuthorityOwned);

    let step = propose(session, &observation);
    assert!(step.present);
    assert_eq!(step.command.kind, rgnExecutionMovementCommandKindAdvance);
    let sample: RgnExecutionMovementSampling = output(|out| unsafe {
        rgnSessionSamplePending(
            session.0,
            step.command.sequence,
            step.command.end,
            WORK,
            MEMORY,
            out,
        )
    });
    assert_eq!(sample.status, rgnExecutionMovementStatusReady);
    observation.state.position = sample.sample.position;
    observation.state.velocity = sample.sample.velocity;
    observation.state.hostState = sample.sample.hostState;
    observation.time += step.command.end - step.command.begin;
    observation.version += 1;
    let applied = acknowledge(
        session,
        step.command,
        rgnExecutionReceiptStatusApplied,
        observation,
    );
    assert_eq!(applied.event, rgnExecutionEventAdvanced);
    assert!(observation.state.position.x > 1.0);

    let stopped: RgnExecutionUpdate = output(|out| unsafe { rgnSessionInterrupt(session.0, out) });
    assert_eq!(stopped.event, rgnExecutionEventInterruptionRequested);
    let stop = propose(session, &observation);
    assert!(stop.present);
    assert_eq!(stop.command.kind, rgnExecutionMovementCommandKindInterrupt);
    observation.owner.present = false;
    observation.state.velocity = vector(0.0, 0.0, 0.0);
    observation.version += 1;
    let applied = acknowledge(
        session,
        stop.command,
        rgnExecutionReceiptStatusApplied,
        observation,
    );
    assert_eq!(applied.event, rgnExecutionEventInterrupted);
    assert_eq!(unsafe { rgnSessionClose(&mut session.0) }, rgnExecutionOk);
    assert!(session.0.is_null());
}

#[test]
fn repair() {
    for strategy in REPAIR_STRATEGIES {
        println!("strategy {}", std::str::from_utf8(strategy).unwrap());
        repair_with(strategy);
    }
}

fn repair_with(strategy: &[u8]) {
    let events = Rc::new(Events::default());
    let (mut session, live) = open_with_strategy(&events, strategy);
    let initial = session.finish();
    assert_eq!(initial.phase, rgnSessionPhaseReady, "{initial:?}");
    publish(&session, &live, 2);
    let refused = session.admit(1);
    assert_eq!(refused.status, rgnSessionAdmissionStatusRefused);
    assert_eq!(refused.problem.issue, rgnSessionIssueStale);
    assert!(!refused.committed);

    let blocked = session.update(
        host(&Rc::new(Cell::new(2)), true, &events),
        &Changes::new(1, 2),
        2,
        WORK,
    );
    assert!(blocked.committed, "{blocked:?}");
    assert_eq!(session.finish().phase, rgnSessionPhaseNoPath);
    let repaired = session.update(
        host(&Rc::new(Cell::new(3)), false, &events),
        &Changes::new(2, 3),
        3,
        WORK,
    );
    assert!(repaired.committed, "{repaired:?}");
    assert_eq!(session.admit(2).status, rgnSessionAdmissionStatusNotReady);
    publish(&session, &live, 3);
    let final_plan = session.finish();
    assert_eq!(final_plan.phase, rgnSessionPhaseReady, "{final_plan:?}");
    assert_eq!(
        (final_plan.search.graph.revision, final_plan.search.episode),
        (3, 3)
    );
    assert_eq!(final_plan.search.search.cost, initial.search.search.cost);
    let admitted = session.admit(3);
    assert_eq!(admitted.status, rgnSessionAdmissionStatusReady);
    assert!(admitted.committed);
    assert_eq!(
        session.admit(4).status,
        rgnSessionAdmissionStatusAuthorityUnresolved
    );
    execute_and_stop(&mut session, &events);
    drop(session);
    assert_eq!(events.retired.get(), 4);
}

#[test]
fn path_copy() {
    let events = Rc::new(Events::default());
    let (session, _) = open(&events);
    let ready = session.finish();
    assert_eq!(ready.phase, rgnSessionPhaseReady);
    let mut sentinel = RgnSearchStep {
        state: RgnSearchState { value: u64::MAX },
        action: unsafe { mem::zeroed() },
        cost: -1.0,
    };
    let status = output(|out| unsafe { rgnSessionCopyPath(session.0, &mut sentinel, 1, out) });
    assert_eq!(status, rgnSearchCopyBufferTooSmall);
    assert_eq!(sentinel.state.value, u64::MAX);
    assert_eq!(sentinel.cost, -1.0);
    let mut path = vec![sentinel; ready.search.search.pathSize];
    let status =
        output(|out| unsafe { rgnSessionCopyPath(session.0, path.as_mut_ptr(), path.len(), out) });
    assert_eq!(status, rgnSearchCopyCopied);
    assert_eq!(path[0].state.value, ready.initial.value);
    assert!(!path[0].action.present);
    assert_eq!(path.last().unwrap().state.value, ready.terminal.value);
    assert_eq!(path.last().unwrap().cost, ready.search.search.cost);

    let update = session.update(
        host(&Rc::new(Cell::new(2)), false, &events),
        &Changes::new(1, 2),
        2,
        WORK,
    );
    assert!(update.committed);
    // The new search can settle before the live epoch is published.
    // Its path still cannot become a prepared or admitted movement.
    let stale = session.finish();
    assert_eq!(stale.phase, rgnSessionPhaseFailed);
    assert_eq!(stale.problem.issue, rgnSessionIssueStale);
    let status = output(|out| unsafe { rgnSessionCopyPath(session.0, &mut sentinel, 1, out) });
    assert_eq!(status, rgnSearchCopyNotReady);
    assert_eq!(sentinel.state.value, u64::MAX);
    assert!(!session.admit(1).committed);
}

#[test]
fn ownership() {
    let events = Rc::new(Events::default());
    let (session, _) = open(&events);
    let opaque = session.0 as usize;
    let wrong = std::thread::spawn(move || unsafe {
        rgnSessionReport(opaque as *mut RgnSessionHandle, ptr::null_mut())
    });
    assert_eq!(wrong.join().unwrap(), rgnExecutionWrongThread);
    assert_eq!(session.finish().phase, rgnSessionPhaseReady);
    assert!(events.visits.get() > 0);
    assert_eq!(events.reentry.get(), rgnExecutionReentrant);
    let refused = session.update(
        host(&Rc::new(Cell::new(2)), false, &events),
        &Changes::new(5, 6),
        2,
        WORK,
    );
    assert!(!refused.committed);
    assert_eq!(events.retired.get(), 1);
    assert_eq!(session.report().phase, rgnSessionPhaseReady);
    drop(session);
    assert_eq!(events.retired.get(), 3);
}

#[test]
fn catalogue() {
    const SHORT: &[u8] = b"host.short";
    const UNSELECTED: &[u8] = b"host.unselected";
    let entries = [
        movement(MAIN, 71, 2.0),
        movement(SHORT, 72, 1.0),
        movement(UNSELECTED, 73, 0.0),
    ];
    let (catalogue, built) = Catalogue::create(&entries);
    assert!(!catalogue.0.is_null());
    assert_eq!(built.status, rgnSessionMovementCatalogueStatusReady);
    assert_eq!(built.statistics.entries, 3);
    let (duplicate, refused) = Catalogue::create(&[entries[0], entries[0]]);
    assert!(duplicate.0.is_null());
    assert_eq!(
        refused.status,
        rgnSessionMovementCatalogueStatusDuplicateKey
    );
    let (unknown, refused) = Profile::create(&catalogue, KEY, &[key(b"host.absent")]);
    assert!(unknown.0.is_null());
    assert_eq!(
        refused.movementIssue,
        rgnSessionMovementCatalogueStatusUnknownKey
    );

    let (both, resolved) = Profile::create(&catalogue, KEY, &[key(MAIN), key(SHORT)]);
    assert_eq!(resolved.status, rgnSessionConfigurationStatusReady);
    let (main_only, resolved) = Profile::create(&catalogue, KEY, &[key(MAIN)]);
    assert_eq!(resolved.status, rgnSessionConfigurationStatusReady);
    drop(catalogue);

    let topology = Volume::build();
    let events = Rc::new(Events::default());
    let alternate = [
        VARIANTS[0],
        RgnSessionVolumeMovementVariant {
            velocity: vector(0.5, 0.0, 0.0),
            ..VARIANTS[0]
        },
    ];
    let open = |profile: &Profile| {
        let epoch = Rc::new(Cell::new(1));
        let mut request = setup(profile);
        request.variants = alternate.as_ptr();
        request.variantCount = alternate.len();
        let (owner, opening) = Session::open_on(
            &topology,
            request,
            host(&epoch, false, &events),
            host(&epoch, false, &events),
        );
        assert_eq!(opening.problem.issue, rgnSessionIssueNone, "{opening:?}");
        owner
    };
    let first = open(&both);
    let second = open(&both);
    let third = open(&main_only);
    drop(topology);
    drop(both);
    drop(main_only);

    let plans = [first.finish(), second.finish(), third.finish()];
    for plan in &plans {
        assert_eq!(plan.phase, rgnSessionPhaseReady, "{plan:?}");
    }
    assert_eq!(plans[0].search.search.cost, 2.0);
    assert_eq!(plans[1].search.search.cost, 2.0);
    assert_eq!(plans[2].search.search.cost, 4.0);
    assert_eq!(first.admit(1).status, rgnSessionAdmissionStatusReady);
    let observation = RgnExecutionMovementObservation {
        body: RgnExecutionMovementBody { value: 1 },
        source: world_revision(1),
        version: 1,
        time: 0.0,
        state: state(1.0),
        owner: unsafe { mem::zeroed() },
    };
    let begin = propose(&first, &observation);
    assert!(begin.present);
    assert_eq!(begin.command.candidate.modelRevision.identity, 72);
    let declined = acknowledge(
        &first,
        begin.command,
        rgnExecutionReceiptStatusDeclined,
        observation,
    );
    assert_eq!(declined.event, rgnExecutionEventDeclined);
    for owner in [first, second, third] {
        drop(owner);
    }
    assert_eq!(events.retired.get(), 6);
}

#[test]
fn resources() {
    for (work, handle_bytes, issue) in [
        (WORK, 0, rgnSessionIssueMemoryLimit),
        (
            0,
            unsafe { rgnSessionHandleBytes() },
            rgnSessionIssueWorkLimit,
        ),
    ] {
        let events = Rc::new(Events::default());
        let configured = profile(KEY);
        let mut limited = setup(&configured);
        limited.request.work = work;
        limited.request.maximumHandleBytes = handle_bytes;
        let epoch = Rc::new(Cell::new(1));
        let (session, result) = Session::open(
            limited,
            host(&epoch, false, &events),
            host(&epoch, false, &events),
        );
        assert_eq!(result.problem.issue, issue, "{result:?}");
        assert!(session.0.is_null());
        assert_eq!(events.visits.get(), 0);
        assert_eq!(events.retired.get(), 2);
    }
}

const GROUND_ORIGIN: f64 = 1024.0;

fn ground_vertex(x: f64, z: f64) -> RgnExecutionVec3 {
    vector(GROUND_ORIGIN + x, 0.0, z)
}

fn ground_state(x: f64, z: f64) -> RgnExecutionMovementState {
    RgnExecutionMovementState {
        position: vector(x, 0.0, z),
        velocity: vector(0.0, 0.0, 0.0),
        support: RgnExecutionOptionalMovementSupport {
            present: true,
            value: RgnExecutionMovementSupport { value: 1 },
        },
        hostState: 0,
    }
}

struct Ground(*mut RgnGroundHandle);

impl Ground {
    fn build() -> Self {
        assert_eq!(
            unsafe { rgnGroundAbiFingerprint() },
            rgnGroundAbiFingerprintValue as u64
        );
        let a = ground_vertex(0.0, 0.0);
        let b = ground_vertex(0.0, 8.0);
        let c = ground_vertex(8.0, 8.0);
        let triangles = [
            RgnGroundTriangle { a, b, c },
            RgnGroundTriangle {
                a,
                b: c,
                c: ground_vertex(8.0, 0.0),
            },
        ];
        let mut input = RgnGroundBuildSetup {
            triangles: triangles.as_ptr(),
            triangleCount: triangles.len(),
            frame: RgnGroundFrame {
                origin: vector(GROUND_ORIGIN, 0.0, 0.0),
                up: rgnGroundUpAxisPositiveY,
            },
            localBounds: RgnExecutionAabb {
                minimum: vector(-1.0, -1.0, -1.0),
                maximum: vector(9.0, 3.0, 9.0),
            },
            revision: world_revision(11),
            settings: RgnGroundSettings {
                cellSize: 0.5,
                cellHeight: 0.25,
                bodyHeight: 1.0,
                bodyRadius: 0.2,
                maximumClimb: 0.5,
                maximumSlopeDegrees: 45.0,
                maximumContourErrorCells: 1.3,
                maximumEdgeLengthCells: 12,
                minimumRegionAreaCells: 0,
                mergeRegionAreaCells: 0,
                maximumVerticesPerPolygon: 6,
                maximumInputError: 0.0001,
            },
            limits: RgnGroundBuildLimits {
                maximumTemporaryBytes: MEMORY,
                maximumRetainedBytes: MEMORY,
                maximumCells: 1024,
            },
            work: WORK,
            maximumAdapterBytes: 0,
            maximumHandleBytes: unsafe { rgnGroundHandleBytes() },
        };
        let refused = unsafe { rgnGroundBuild(&input) };
        assert_eq!(refused.status, rgnGroundBuildStatusTemporaryMemoryLimit);
        assert!(refused.handle.is_null());
        input.maximumAdapterBytes = MEMORY;
        let built = unsafe { rgnGroundBuild(&input) };
        assert_eq!(built.status, rgnGroundBuildStatusBuilt, "{built:?}");
        assert!(!built.handle.is_null());
        assert!(built.statistics.cellsX > 0 && built.statistics.cellsZ > 0);
        Self(built.handle)
    }
}

impl Drop for Ground {
    fn drop(&mut self) {
        unsafe { rgnGroundRelease(self.0) }
    }
}

#[derive(Default)]
struct Samples {
    epoch: Cell<u64>,
    token: Cell<u64>,
    retired: Cell<usize>,
}

unsafe extern "C" fn sample_revision(state: *mut c_void) -> RgnExecutionSourceRevision {
    let samples = unsafe { &*state.cast::<Rc<Samples>>() };
    RgnExecutionSourceRevision {
        identity: 81,
        revision: samples.epoch.get(),
    }
}

unsafe extern "C" fn sample_state(
    state: *mut c_void,
    scope: RgnSessionGroundScope,
    point: *const RgnSessionGroundPoint,
) -> RgnSearchSourceStatus {
    let samples = unsafe { &*state.cast::<Rc<Samples>>() };
    let point = unsafe { &*point };
    samples.token.set(scope);
    if point.world.x != point.local.x + GROUND_ORIGIN
        || point.topology.revision != 11
        || !unsafe { rgnSessionGroundConsume(scope, 1) }
        || !unsafe { rgnSessionGroundOffer(scope, &ground_state(point.world.x, point.world.z)) }
    {
        return rgnSearchSourceInvalid;
    }
    rgnSearchSourceReady
}

unsafe extern "C" fn retire_sampler(state: *mut c_void) {
    let samples = unsafe { Box::from_raw(state.cast::<Rc<Samples>>()) };
    samples.retired.set(samples.retired.get() + 1);
}

#[test]
fn ground() {
    let mesh = Ground::build();
    let mut supported = movement(MAIN, 81, 1.0);
    supported.description.endpoints = rgnExecutionEndpointSupportRequired;
    supported.description.contact = rgnExecutionMovementContactContinuousSupport;
    let (catalogue, built) = Catalogue::create(&[supported]);
    assert_eq!(built.status, rgnSessionMovementCatalogueStatusReady);
    let (profile, resolved) = Profile::create(&catalogue, KEY, &[key(MAIN)]);
    assert_eq!(resolved.status, rgnSessionConfigurationStatusReady);

    let mut request = request(&profile);
    request.initial = ground_state(GROUND_ORIGIN + 1.0, 1.0);
    request.terminal = ground_state(GROUND_ORIGIN + 7.0, 1.0);
    let setup = RgnSessionGroundSetup {
        request,
        sampling: RgnSessionGroundMovementSettings {
            edgeSpacing: 4.0,
            maximumProjectionDistance: 1.0,
        },
        sourceLimits: RgnSessionGroundMovementLimits {
            maximumStates: 64,
            maximumBytes: MEMORY,
        },
    };
    let samples = Rc::new(Samples::default());
    samples.epoch.set(1);
    let sampler = RgnSessionGroundSampler {
        state: Box::into_raw(Box::new(samples.clone())).cast(),
        retire: Some(retire_sampler),
        revision: Some(sample_revision),
        sample: Some(sample_state),
    };
    let events = Rc::new(Events::default());
    let current = Rc::new(Cell::new(1));
    let mut session = Session(ptr::null_mut());
    let opening: RgnSessionOpening = output(|out| unsafe {
        rgnSessionOpenGround(
            &setup,
            mesh.0,
            sampler,
            host(&current, false, &events),
            host(&Rc::new(Cell::new(1)), false, &events),
            &mut session.0,
            out,
        )
    });
    assert_eq!(opening.problem.issue, rgnSessionIssueNone, "{opening:?}");
    drop(mesh);
    drop(profile);
    drop(catalogue);
    assert_eq!(samples.retired.get(), 0);
    let expired = samples.token.get();
    assert_ne!(expired, 0);
    assert!(!unsafe { rgnSessionGroundConsume(expired, 0) });
    let initial = session.finish();
    assert_eq!(initial.phase, rgnSessionPhaseReady, "{initial:?}");
    let range = initial.canonicalStateCount;
    assert!(range.present && range.value > 2 && range.value <= 64);
    let ids: Vec<_> = (0..range.value).collect();
    let revise = |from, to, blocked| {
        publish(&session, &current, to);
        let updated = session.update(
            host(&Rc::new(Cell::new(to)), blocked, &events),
            &Changes::with_ids(from, to, &ids),
            to,
            WORK,
        );
        assert!(updated.committed, "{updated:?}");
        session.finish()
    };
    assert_eq!(revise(1, 2, true).phase, rgnSessionPhaseNoPath);
    let repaired = revise(2, 3, false);
    assert_eq!(repaired.phase, rgnSessionPhaseReady, "{repaired:?}");
    assert_eq!(repaired.search.search.cost, initial.search.search.cost);
    assert_eq!(session.admit(1).status, rgnSessionAdmissionStatusReady);
    let observation = RgnExecutionMovementObservation {
        body: setup.request.body,
        source: world_revision(3),
        version: 1,
        time: 0.0,
        state: setup.request.initial,
        owner: unsafe { mem::zeroed() },
    };
    let begin = propose(&session, &observation);
    assert!(begin.present);
    assert_eq!(begin.command.candidate.modelRevision.identity, 81);
    let declined = acknowledge(
        &session,
        begin.command,
        rgnExecutionReceiptStatusDeclined,
        observation,
    );
    assert_eq!(declined.event, rgnExecutionEventDeclined);

    samples.epoch.set(2);
    let blank: RgnSearchStep = unsafe { mem::zeroed() };
    let mut path = vec![blank; repaired.search.search.pathSize];
    let status =
        output(|out| unsafe { rgnSessionCopyPath(session.0, path.as_mut_ptr(), path.len(), out) });
    assert_eq!(status, rgnSearchCopyStale);
    assert_eq!(session.report().problem.issue, rgnSessionIssueStale);
    drop(session);
    assert_eq!(samples.retired.get(), 1);
    assert_eq!(events.retired.get(), 4);
}
