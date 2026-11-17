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
const STEP: f64 = 0.125;
const KEY: &[u8] = b"rgn.lpastar";
const REPAIR_STRATEGIES: [&[u8]; 3] = [KEY, b"rgn.dstarlite", b"rgn.dstar"];
const VOLUME_CENTRE: RgnSearchState = RgnSearchState { value: 2 };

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
        hostModel: ptr::null(),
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
        Self::with_limits(entries, CATALOGUE_LIMITS, WORK, MEMORY)
    }

    fn with_limits(
        entries: &[RgnSessionCatalogueEntry],
        limits: RgnSessionMovementCatalogueLimits,
        work: u64,
        adapter_bytes: usize,
    ) -> (Self, RgnSessionCatalogueReport) {
        assert_eq!(
            unsafe { rgnSessionAbiFingerprint() },
            rgnSessionAbiFingerprintValue as u64
        );
        let setup = RgnSessionCatalogueSetup {
            entries: entries.as_ptr(),
            count: entries.len(),
            revision: search_revision(59, 1),
            limits,
            work,
            maximumAdapterBytes: adapter_bytes,
            maximumHandleBytes: unsafe { rgnSessionCatalogueHandleBytes() },
        };
        let mut owner = Self(ptr::null_mut());
        let report = output(|out| unsafe { rgnSessionCatalogueCreate(&setup, &mut owner.0, out) });
        (owner, report)
    }
}

#[test]
fn host_model_catalogue_limits() {
    let events = Rc::new(ModelEvents::default());
    let (model, configured) = Model::create(&events, MEMORY);
    assert_eq!(configured.status, rgnExecutionMovementStatusReady);
    let entries = [model.entry()];
    let (catalogue, measured) = Catalogue::create(&entries);
    assert_eq!(measured.status, rgnSessionMovementCatalogueStatusReady);
    assert_eq!(measured.statistics.externalModels, 1);
    let exact_work = measured.statistics.work + entries.len() as u64;
    let exact_bytes = measured.statistics.peakBytes;
    let exact_limits = RgnSessionMovementCatalogueLimits {
        maximumBytes: exact_bytes,
        ..CATALOGUE_LIMITS
    };
    let (exact, accepted) = Catalogue::with_limits(&entries, exact_limits, exact_work, MEMORY);
    assert_eq!(
        accepted.status, rgnSessionMovementCatalogueStatusReady,
        "{accepted:?}"
    );
    for (limits, work, adapter, status) in [
        (
            exact_limits,
            exact_work - 1,
            MEMORY,
            rgnSessionMovementCatalogueStatusWorkLimit,
        ),
        (
            RgnSessionMovementCatalogueLimits {
                maximumBytes: exact_bytes - 1,
                ..exact_limits
            },
            exact_work,
            MEMORY,
            rgnSessionMovementCatalogueStatusMemoryLimit,
        ),
        (
            exact_limits,
            exact_work,
            0,
            rgnSessionMovementCatalogueStatusMemoryLimit,
        ),
    ] {
        let (refused, result) = Catalogue::with_limits(&entries, limits, work, adapter);
        assert!(refused.0.is_null());
        assert_eq!(result.status, status, "{result:?}");
    }
    let (duplicate, report) = Catalogue::create(&[entries[0], entries[0]]);
    assert!(duplicate.0.is_null());
    assert_eq!(report.status, rgnSessionMovementCatalogueStatusDuplicateKey);

    let gravity = RgnExecutionOptionalGravityTransfer {
        present: true,
        value: RgnExecutionGravityTransfer {
            departureVelocity: RgnExecutionMovementInterval {
                minimum: 0.0,
                maximum: 16.0,
            },
            arrivalVelocity: RgnExecutionMovementInterval {
                minimum: -16.0,
                maximum: 0.0,
            },
            initialChange: RgnExecutionMovementInterval {
                minimum: 0.0,
                maximum: 16.0,
            },
            terminalChange: RgnExecutionMovementInterval {
                minimum: 0.0,
                maximum: 16.0,
            },
        },
    };
    let mut declared = movement(MAIN, 72, 1.0);
    declared.description.velocityTransfer = gravity;
    let (ambiguous, report) = Catalogue::create(&[entries[0], declared]);
    assert!(ambiguous.0.is_null());
    assert_eq!(
        report.status, rgnSessionMovementCatalogueStatusDuplicateKey,
        "{report:?}"
    );
    let mut conflict = entries[0];
    conflict.description.velocityTransfer = gravity;
    let (rejected, report) = Catalogue::create(&[conflict]);
    assert!(rejected.0.is_null());
    assert_eq!(
        report.status,
        rgnSessionMovementCatalogueStatusInvalidSettings
    );
    assert_eq!(events.predictions.get(), 0);
    drop(model);
    drop(exact);
    assert_eq!(events.retired.get(), 0);
    drop(catalogue);
    assert_eq!(events.retired.get(), 1);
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

#[derive(Default)]
struct MotionConfiguration<'a> {
    smoothing: Option<&'a RgnSessionSmoothingSetup>,
    following: Option<&'a RgnSessionFollowingSetup>,
    recovery: Option<RgnExecutionNavigationRecoverySettings>,
}

impl Profile {
    fn create(
        catalogue: &Catalogue,
        strategy: &[u8],
        selection: &[RgnSessionKey],
    ) -> (Self, RgnSessionProfileReport) {
        Self::with_motion(
            catalogue,
            strategy,
            selection,
            MotionConfiguration::default(),
        )
    }

    fn with_motion(
        catalogue: &Catalogue,
        strategy: &[u8],
        selection: &[RgnSessionKey],
        motion: MotionConfiguration<'_>,
    ) -> (Self, RgnSessionProfileReport) {
        let setup = RgnSessionProfileSetup {
            strategy: key(strategy),
            maximumStrategyKeyBytes: strategy.len().max(NATURAL_CUBIC.len()),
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
                recovery: RgnExecutionOptionalNavigationRecoverySettings {
                    present: motion.recovery.is_some(),
                    value: motion.recovery.unwrap_or_else(|| unsafe { mem::zeroed() }),
                },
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
            smoothing: motion.smoothing.map_or(ptr::null(), std::ptr::from_ref),
            following: motion.following.map_or(ptr::null(), std::ptr::from_ref),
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
    blocked_model: Option<u64>,
    events: Rc<Events>,
}

unsafe extern "C" fn validate(
    state: *mut c_void,
    scope: RgnExecutionScope,
    candidate: *const RgnExecutionMovementCandidate,
    output: *mut RgnExecutionMovementBodyCheck,
) -> bool {
    let world = unsafe { &*state.cast::<World>() };
    world.events.visits.set(world.events.visits.get() + 1);
    world
        .events
        .reentry
        .set(unsafe { rgnSessionCancel(ptr::null_mut(), ptr::null_mut()) });
    if !unsafe { rgnExecutionConsume(scope, 1) } {
        return false;
    }
    let blocked = world.blocked
        || world
            .blocked_model
            .is_some_and(|model| unsafe { (*candidate).modelRevision.identity == model });
    unsafe {
        *output = RgnExecutionMovementBodyCheck {
            status: if blocked {
                rgnExecutionMovementStatusRefused
            } else {
                rgnExecutionMovementStatusReady
            },
            refusal: if blocked {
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
    configured_host(epoch, blocked, None, events)
}

fn configured_host(
    epoch: &Rc<Cell<u64>>,
    blocked: bool,
    blocked_model: Option<u64>,
    events: &Rc<Events>,
) -> RgnExecutionHost {
    RgnExecutionHost {
        state: Box::into_raw(Box::new(World {
            revision: epoch.clone(),
            blocked,
            blocked_model,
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

unsafe extern "C" fn refine_free_space(
    _state: *mut c_void,
    scope: RgnVolumeScope,
    bounds: *const RgnVolumeBounds,
    output: *mut RgnVolumeCheck,
) -> bool {
    if !unsafe { rgnVolumeConsume(scope, 1) } {
        return false;
    }
    let bounds = unsafe { &*bounds };
    unsafe {
        *output = RgnVolumeCheck {
            status: rgnVolumeStatusReady,
            region: if bounds.maximum.x - bounds.minimum.x > 2.0 {
                rgnVolumeRegionMixed
            } else {
                rgnVolumeRegionFree
            },
        };
    }
    true
}

struct Volume(*mut RgnVolumeHandle);

impl Volume {
    fn build() -> Self {
        Self::with_classifier(Some(classify), 64)
    }

    fn with_classifier(classifier: RgnVolumeClassify, maximum_cells: usize) -> Self {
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
                    maximumCells: maximum_cells,
                },
                &RgnVolumeGeometry {
                    state: ptr::null_mut(),
                    revision: Some(geometry_revision),
                    classify: classifier,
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

    fn cancel(&self) -> RgnSessionReport {
        output(|out| unsafe { rgnSessionCancel(self.0, out) })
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
    output(|out| unsafe { rgnSessionPropose(session.0, observation, STEP, out) })
}

fn begin(
    session: &Session,
    observation: &mut RgnExecutionMovementObservation,
) -> RgnExecutionMovementCommand {
    let proposal = propose(session, observation);
    assert!(proposal.present);
    assert_eq!(proposal.command.kind, rgnExecutionMovementCommandKindBegin);
    observation.owner = RgnExecutionOptionalSourceRevision {
        present: true,
        value: proposal.command.execution,
    };
    observation.version += 1;
    let applied = acknowledge(
        session,
        proposal.command,
        rgnExecutionReceiptStatusApplied,
        *observation,
    );
    assert_eq!(applied.event, rgnExecutionEventBegan);
    proposal.command
}

fn apply_advance(
    session: &Session,
    observation: &mut RgnExecutionMovementObservation,
    command: RgnExecutionMovementCommand,
) -> RgnExecutionUpdate {
    assert_eq!(command.kind, rgnExecutionMovementCommandKindAdvance);
    let sample: RgnExecutionMovementSampling = output(|out| unsafe {
        rgnSessionSamplePending(session.0, command.sequence, command.end, WORK, MEMORY, out)
    });
    assert_eq!(sample.status, rgnExecutionMovementStatusReady);
    observation.state.position = sample.sample.position;
    observation.state.velocity = sample.sample.velocity;
    observation.state.hostState = sample.sample.hostState;
    if command.phaseFinal {
        observation.state.support = command.candidate.request.terminal.support;
    } else if sample.sample.contact.present {
        observation.state.support = sample.sample.contact.value.support;
    }
    observation.time += command.end - command.begin;
    observation.version += 1;
    observation.owner.present = !command.isFinal;
    acknowledge(
        session,
        command,
        rgnExecutionReceiptStatusApplied,
        *observation,
    )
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
    let before: RgnExecutionReport = output(|out| unsafe { rgnSessionExecution(session.0, out) });
    assert_eq!(session.cancel().phase, rgnSessionPhaseCancelled);
    let after: RgnExecutionReport = output(|out| unsafe { rgnSessionExecution(session.0, out) });
    assert_eq!(after.authority, rgnExecutionAuthorityUnknown);
    assert_eq!(after.work, before.work);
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
    let engagement: RgnExecutionMovementEngagement =
        output(|out| unsafe { rgnSessionEngagement(session.0, out) });
    assert_eq!(engagement.receiptSequence, begin.command.sequence);
    assert_eq!(engagement.observation.version, observation.version);
    let bounds: RgnExecutionEngagementBounds = output(|out| unsafe {
        rgnSessionEngagementBoundsFor(
            session.0,
            &engagement,
            0.0,
            engagement.remaining,
            WORK,
            MEMORY,
            out,
        )
    });
    assert_eq!(bounds.result.status, rgnExecutionMovementStatusReady);
    assert!(bounds.result.present);
    assert_eq!(
        output::<RgnExecutionReport>(|out| unsafe { rgnSessionExecution(session.0, out) }).work,
        report.work
    );

    assert_eq!(
        unsafe { rgnSessionInterrupt(session.0, ptr::null_mut()) },
        rgnExecutionInvalid
    );
    let step = propose(session, &observation);
    assert!(step.present);
    assert_eq!(step.command.kind, rgnExecutionMovementCommandKindAdvance);
    let mut copied = MaybeUninit::<RgnExecutionMovementEngagement>::uninit();
    assert_eq!(
        unsafe { rgnSessionEngagement(session.0, copied.as_mut_ptr()) },
        rgnExecutionAbsent
    );
    let applied = apply_advance(session, &mut observation, step.command);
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

fn departure(report: RgnSessionReport, next: u64) -> RgnSessionDeparture {
    RgnSessionDeparture {
        expected: RgnSessionRevisions {
            source: report.source,
            graph: report.search.graph,
            request: report.search.search.revision,
        },
        request: search_revision(41, next),
        work: WORK,
    }
}

fn path(session: &Session, report: RgnSessionReport) -> Vec<RgnSearchStep> {
    let mut steps = vec![unsafe { mem::zeroed() }; report.search.search.pathSize];
    let copied: RgnSessionPathCopy = output(|out| unsafe {
        rgnSessionCopyPath(session.0, steps.as_mut_ptr(), steps.len(), MEMORY, out)
    });
    assert_eq!(copied.status, rgnSearchCopyCopied);
    assert_eq!(copied.count, steps.len());
    steps
}

fn assert_path_provenance(copied: RgnSessionPathCopy, source: RgnSessionReport) {
    let check = |actual: RgnSearchRevision, expected: RgnSearchRevision| {
        assert_eq!(
            (actual.identity, actual.revision),
            (expected.identity, expected.revision)
        );
    };
    check(copied.revisions.source, source.source);
    check(copied.revisions.graph, source.search.graph);
    check(copied.revisions.request, source.search.search.revision);
}

#[test]
fn mobile_departure() {
    for strategy in REPAIR_STRATEGIES {
        let events = Rc::new(Events::default());
        let (session, _) = open_with_strategy(&events, strategy);
        let before = session.finish();
        let anchor = VOLUME_CENTRE;
        let input = departure(before, 2);
        let apply = |request: &RgnSessionDeparture| -> RgnSessionUpdate {
            output(|out| unsafe { rgnSessionReanchor(session.0, request, anchor, out) })
        };
        let mut stale = input;
        stale.expected.graph.revision += 1;
        let stale_result = apply(&stale);
        assert_eq!(stale_result.problem.issue, rgnSessionIssueStale);
        assert!(!stale_result.committed);
        assert_eq!(stale_result.work, 0);

        let mut short = input;
        short.work = 0;
        let refused = apply(&short);
        assert_eq!(refused.problem.issue, rgnSessionIssueWorkLimit);
        assert!(!refused.committed);
        assert_eq!(session.report().search.episode, before.search.episode);
        assert_eq!(path(&session, before)[0].state.value, before.initial.value);
        let absent: RgnSessionUpdate = output(|out| unsafe {
            rgnSessionReanchor(session.0, &input, RgnSearchState { value: u64::MAX }, out)
        });
        assert!(!absent.committed);
        assert_eq!(session.report().initial.value, before.initial.value);

        let result = apply(&input);
        if strategy == KEY {
            assert_eq!(
                result.search.status,
                rgnSessionIncrementalUpdateStatusRequiresRestart
            );
            assert!(!result.committed);
            assert_eq!(session.report().initial.value, before.initial.value);
        } else {
            assert!(result.committed, "{result:?}");
            let ready = session.finish();
            assert_eq!(ready.search.episode, before.search.episode + 1);
            assert_eq!(ready.search.graph.revision, before.search.graph.revision);
            assert_eq!(ready.search.search.revision.revision, 2);
            let steps = path(&session, ready);
            assert_eq!(steps[0].state.value, anchor.value);
            assert_eq!(steps.last().unwrap().state.value, before.terminal.value);
            assert!(session.admit(1).committed);
            let wrong = RgnExecutionMovementObservation {
                body: RgnExecutionMovementBody { value: 1 },
                source: world_revision(1),
                version: 1,
                time: 0.0,
                state: state(1.0),
                owner: unsafe { mem::zeroed() },
            };
            let refused_start = propose(&session, &wrong);
            assert!(!refused_start.present);
            assert_eq!(
                refused_start.update.report.authority,
                rgnExecutionAuthorityNotOwned
            );
        }
    }
}

#[test]
fn atomic_departure() {
    let events = Rc::new(Events::default());
    let (mut session, live) = open_with_strategy(&events, b"rgn.dstarlite");
    let before = session.finish();
    let anchor = VOLUME_CENTRE;
    let changes = Changes::new(1, 2);
    let update = |session: &Session, batch: &Changes, initial, work| -> RgnSessionUpdate {
        output(|out| unsafe {
            rgnSessionUpdateFrom(
                session.0,
                host(&Rc::new(Cell::new(2)), true, &events),
                batch.0,
                initial,
                search_revision(41, 2),
                work,
                out,
            )
        })
    };
    let visits = events.visits.get();
    let stale = update(&session, &Changes::new(7, 8), anchor, WORK);
    assert!(!stale.committed);
    assert_eq!(stale.problem.issue, rgnSessionIssueStale);
    assert_eq!(stale.work, 0);
    assert_eq!(events.visits.get(), visits);
    let short = update(&session, &changes, anchor, 0);
    assert!(!short.committed);
    assert_eq!(short.problem.issue, rgnSessionIssueWorkLimit);
    let unchanged = session.report();
    assert_eq!(unchanged.search.graph.revision, 1);
    assert_eq!(unchanged.search.search.revision.revision, 1);
    assert_eq!(unchanged.initial.value, before.initial.value);
    let missing = update(&session, &changes, RgnSearchState { value: u64::MAX }, WORK);
    assert!(!missing.committed);
    assert_eq!(events.retired.get(), 3);
    let fixed_events = Rc::new(Events::default());
    let (fixed, _) = open(&fixed_events);
    let fixed_before = fixed.finish();
    let unsupported: RgnSessionUpdate = output(|out| unsafe {
        rgnSessionUpdateFrom(
            fixed.0,
            host(&Rc::new(Cell::new(2)), false, &fixed_events),
            changes.0,
            anchor,
            search_revision(41, 2),
            WORK,
            out,
        )
    });
    assert!(!unsupported.committed);
    assert_eq!(
        unsupported.search.status,
        rgnSessionIncrementalUpdateStatusRequiresRestart
    );
    assert_eq!(fixed.report().search.episode, fixed_before.search.episode);
    assert_eq!(fixed.report().initial.value, fixed_before.initial.value);
    drop(fixed);

    assert!(session.admit(1).committed);
    let mut observation = RgnExecutionMovementObservation {
        body: RgnExecutionMovementBody { value: 1 },
        source: world_revision(1),
        version: 1,
        time: 0.0,
        state: state(1.0),
        owner: unsafe { mem::zeroed() },
    };
    begin(&session, &mut observation);
    let step = propose(&session, &observation);
    assert!(step.present);
    let authority: RgnExecutionReport =
        output(|out| unsafe { rgnSessionExecution(session.0, out) });
    assert!(update(&session, &changes, anchor, WORK).committed);
    let changed = session.report();
    assert_eq!(changed.initial.value, anchor.value);
    assert_eq!(changed.search.graph.revision, 2);
    assert_eq!(changed.search.search.revision.revision, 2);
    assert_eq!(changed.search.episode, before.search.episode + 1);
    let pending: RgnExecutionMovementCommand =
        output(|out| unsafe { rgnSessionPending(session.0, out) });
    assert_eq!(pending.sequence, step.command.sequence);
    let retained: RgnExecutionReport = output(|out| unsafe { rgnSessionExecution(session.0, out) });
    assert_eq!(retained.work, authority.work);
    assert!(!session.admit(2).committed);
    assert_eq!(
        unsafe { rgnSessionClose(&mut session.0) },
        rgnExecutionUnresolved
    );
    assert_eq!(
        apply_advance(&session, &mut observation, step.command).event,
        rgnExecutionEventAdvanced
    );
    let _: RgnExecutionUpdate = output(|out| unsafe { rgnSessionInterrupt(session.0, out) });
    let stop = propose(&session, &observation);
    assert!(stop.present);
    assert_eq!(stop.command.kind, rgnExecutionMovementCommandKindInterrupt);
    observation.owner.present = false;
    observation.state.velocity = vector(0.0, 0.0, 0.0);
    observation.version += 1;
    assert_eq!(
        acknowledge(
            &session,
            stop.command,
            rgnExecutionReceiptStatusApplied,
            observation
        )
        .event,
        rgnExecutionEventInterrupted
    );
    publish(&session, &live, 2);
    assert_eq!(session.finish().phase, rgnSessionPhaseNoPath);
    let reopened = session.update(
        host(&Rc::new(Cell::new(3)), false, &events),
        &Changes::new(2, 3),
        3,
        WORK,
    );
    assert!(reopened.committed);
    publish(&session, &live, 3);
    let ready = session.finish();
    assert_eq!(path(&session, ready)[0].state.value, anchor.value);
    assert!(session.admit(2).committed);
    observation.source = world_revision(3);
    observation.state = RgnExecutionMovementState {
        position: vector(4.0, 4.0, 4.0),
        ..state(4.0)
    };
    observation.version += 1;
    let start = propose(&session, &observation);
    assert!(start.present);
    assert_eq!(start.command.kind, rgnExecutionMovementCommandKindBegin);
    assert_eq!(start.command.before.state.position.x, 4.0);
    assert_eq!(start.command.candidate.request.terminal.position.x, 7.0);
    assert_eq!(
        acknowledge(
            &session,
            start.command,
            rgnExecutionReceiptStatusDeclined,
            observation
        )
        .event,
        rgnExecutionEventDeclined
    );
}

#[test]
fn stopped_departure() {
    for strategy in [KEY, b"rgn.dstarlite"] {
        for off_graph in [false, true] {
            resume_after_stop(strategy, off_graph);
        }
    }
}

fn resume_after_stop(strategy: &[u8], off_graph: bool) {
    let events = Rc::new(Events::default());
    let (mut session, _) = open_with_strategy(&events, strategy);
    let before = session.finish();
    let steps = path(&session, before);
    let input = departure(before, 2);
    assert!(session.admit(3).committed);
    let mut facts = unsafe { MaybeUninit::<RgnSessionStop>::zeroed().assume_init() };
    facts.observation.version = u64::MAX;
    assert_eq!(
        unsafe { rgnSessionStopped(session.0, &mut facts) },
        rgnExecutionAbsent
    );
    assert_eq!(facts.observation.version, u64::MAX);
    let mut stopped = RgnSessionStoppedDeparture {
        observation: RgnExecutionMovementObservation {
            body: RgnExecutionMovementBody { value: 1 },
            source: world_revision(1),
            version: 1,
            time: 0.0,
            state: state(1.0),
            owner: unsafe { mem::zeroed() },
        },
        anchor: before.initial,
        connector: unsafe { mem::zeroed() },
    };
    let apply = |session: &Session,
                 input: &RgnSessionDeparture,
                 value: &RgnSessionStoppedDeparture|
     -> RgnSessionUpdate {
        output(|out| unsafe { rgnSessionReanchorFromStop(session.0, input, value, out) })
    };
    assert!(!apply(&session, &input, &stopped).committed);
    let mut observation = stopped.observation;
    begin(&session, &mut observation);
    if off_graph {
        let step = propose(&session, &observation);
        assert!(step.present);
        assert_eq!(
            apply_advance(&session, &mut observation, step.command).event,
            rgnExecutionEventAdvanced
        );
    }
    let _: RgnExecutionUpdate = output(|out| unsafe { rgnSessionInterrupt(session.0, out) });
    let stop = propose(&session, &observation);
    assert!(stop.present);
    assert_eq!(stop.command.kind, rgnExecutionMovementCommandKindInterrupt);
    stopped.observation = observation;
    stopped.observation.owner.present = false;
    stopped.observation.state.velocity = vector(0.0, 0.0, 0.0);
    stopped.observation.version += 1;
    acknowledge(
        &session,
        stop.command,
        rgnExecutionReceiptStatusUnknown,
        observation,
    );
    let uncertain = apply(&session, &input, &stopped);
    assert!(!uncertain.committed);
    assert_eq!(
        uncertain.search.status,
        rgnSessionIncrementalUpdateStatusBusy
    );
    assert_eq!(
        unsafe { rgnSessionStopped(session.0, &mut facts) },
        rgnExecutionAbsent
    );
    assert_eq!(facts.observation.version, u64::MAX);
    assert_eq!(
        unsafe { rgnSessionClose(&mut session.0) },
        rgnExecutionUnresolved
    );
    assert_eq!(
        acknowledge(
            &session,
            stop.command,
            rgnExecutionReceiptStatusApplied,
            stopped.observation
        )
        .event,
        rgnExecutionEventInterrupted
    );
    let before_read: RgnExecutionReport =
        output(|out| unsafe { rgnSessionExecution(session.0, out) });
    assert_eq!(
        unsafe { rgnSessionStopped(session.0, &mut facts) },
        rgnExecutionOk
    );
    assert_eq!(
        facts.executionRevision.identity,
        stop.command.execution.identity
    );
    assert_eq!(
        facts.executionRevision.revision,
        stop.command.execution.revision
    );
    assert_eq!(
        facts.observation.source.revision,
        stopped.observation.source.revision
    );
    assert_eq!(facts.observation.version, stopped.observation.version);
    assert_eq!(facts.observation.time, stopped.observation.time);
    assert_eq!(
        facts.observation.state.position.x,
        stopped.observation.state.position.x
    );
    assert!(!facts.observation.owner.present);
    assert_eq!(
        output::<RgnExecutionReport>(|out| unsafe { rgnSessionExecution(session.0, out) }).work,
        before_read.work
    );
    stopped.observation = facts.observation;
    assert_eq!(stopped.observation.state.position.x > 1.0, off_graph);
    let mut stale = stopped;
    stale.observation.version -= 1;
    assert_eq!(
        apply(&session, &input, &stale).problem.issue,
        rgnSessionIssueStale
    );
    if off_graph {
        let missing = apply(&session, &input, &stopped);
        assert_eq!(
            missing.search.status,
            rgnSessionIncrementalUpdateStatusRequiresRestart
        );
        assert!(!missing.committed);
        assert!(steps[1].action.present);
        stopped.connector = steps[1].action;
        stopped.connector.value.value = u64::MAX;
        assert!(!apply(&session, &input, &stopped).committed);
        stopped.connector = steps[1].action;
    }
    assert_eq!(session.report().search.episode, before.search.episode);

    let mut short = input;
    short.work = 0;
    let refused = apply(&session, &short, &stopped);
    assert_eq!(refused.problem.issue, rgnSessionIssueWorkLimit);
    assert!(!refused.committed);
    let resumed = apply(&session, &input, &stopped);
    assert!(resumed.committed, "{resumed:?}");
    let ready = session.finish();
    assert_eq!(ready.phase, rgnSessionPhaseReady, "{ready:?}");
    assert_eq!(ready.search.episode, before.search.episode + 1);
    assert_eq!(ready.search.search.cost, before.search.search.cost);
    assert_eq!(ready.stopConnectorCost.present, off_graph);
    if off_graph {
        assert!(ready.stopConnectorCost.value.is_finite());
    }
    assert!(!session.admit(3).committed);
    assert!(session.admit(4).committed);
    assert_eq!(
        unsafe { rgnSessionStopped(session.0, &mut facts) },
        rgnExecutionAbsent
    );
    assert_eq!(facts.observation.version, stopped.observation.version);
    let mut observation = stopped.observation;
    let first_candidate = begin(&session, &mut observation).candidate.request;
    assert_eq!(observation.owner.value.revision, 4);
    assert_eq!(
        first_candidate.initial.position.x,
        stopped.observation.state.position.x
    );
    assert_eq!(
        first_candidate.terminal.position.x,
        if off_graph { 1.0 } else { 7.0 }
    );
    let ticks_per_phase = (DURATIONS[0] / STEP).ceil() as usize;
    for _ in 0..steps.len() * (ticks_per_phase + 1) {
        let next = propose(&session, &observation);
        assert!(next.present);
        if next.command.kind == rgnExecutionMovementCommandKindTransition {
            observation.version += 1;
            let applied = acknowledge(
                &session,
                next.command,
                rgnExecutionReceiptStatusApplied,
                observation,
            );
            assert_eq!(applied.event, rgnExecutionEventBegan);
            continue;
        }
        let applied = apply_advance(&session, &mut observation, next.command);
        if applied.event == rgnExecutionEventCompleted {
            assert!(!observation.owner.present);
            assert_eq!(observation.state.position.x, 7.0);
            assert_eq!(observation.state.velocity.x, 0.0);
            assert_eq!(applied.report.authority, rgnExecutionAuthorityNotOwned);
            assert_eq!(
                unsafe { rgnSessionStopped(session.0, &mut facts) },
                rgnExecutionAbsent
            );
            assert_eq!(facts.observation.version, stopped.observation.version);
            return;
        }
        assert_eq!(applied.event, rgnExecutionEventAdvanced);
    }
    panic!("resumed route did not reach the goal within its phase durations");
}

fn untouched_path(step: &MaybeUninit<RgnSearchStep>) -> bool {
    // The refusal and unused tail are inspected as bytes. No Rust bool or
    // native padding in the sentinel is interpreted as an initialized value.
    unsafe { std::slice::from_raw_parts(step.as_ptr().cast::<u8>(), mem::size_of_val(step)) }
        .iter()
        .all(|&byte| byte == 0xa5)
}

#[test]
fn path_copy() {
    let events = Rc::new(Events::default());
    let (session, _) = open(&events);
    let ready = session.finish();
    assert_eq!(ready.phase, rgnSessionPhaseReady);
    let count = ready.search.search.pathSize;
    assert!(count > 1);
    let mut steps = vec![MaybeUninit::<RgnSearchStep>::uninit(); count + 1];
    unsafe { ptr::write_bytes(steps.as_mut_ptr(), 0xa5, steps.len()) };
    let report: RgnSessionPathCopy =
        output(|out| unsafe { rgnSessionCopyPath(session.0, ptr::null_mut(), 0, 0, out) });
    assert_eq!(report.status, rgnSearchCopyBufferTooSmall);
    assert_eq!(report.count, count);
    assert!(report.requiredTemporaryBytes > 0);
    assert_path_provenance(report, ready);
    let mut aliased = report;
    aliased.status = rgnSearchCopyCopied;
    aliased.count = usize::MAX;
    let aliased_report = ptr::addr_of_mut!(aliased);
    for offset in [0, std::mem::size_of::<RgnSearchState>()] {
        let alias = aliased_report.cast::<u8>().wrapping_add(offset).cast();
        assert_eq!(
            unsafe {
                rgnSessionCopyPath(session.0, alias, 1, report.requiredTemporaryBytes, aliased_report)
            },
            rgnExecutionInvalid
        );
        assert_eq!(aliased.status, rgnSearchCopyCopied);
        assert_eq!(aliased.count, usize::MAX);
        assert_eq!(aliased.requiredTemporaryBytes, report.requiredTemporaryBytes);
        assert_path_provenance(aliased, ready);
        assert_eq!(session.report().planningWork, ready.planningWork);
    }
    let copy = |steps: &mut [MaybeUninit<RgnSearchStep>], capacity, bytes| -> RgnSessionPathCopy {
        output(|out| unsafe {
            rgnSessionCopyPath(session.0, steps.as_mut_ptr().cast(), capacity, bytes, out)
        })
    };
    for (capacity, bytes) in [
        (count - 1, report.requiredTemporaryBytes),
        (count + 1, report.requiredTemporaryBytes - 1),
    ] {
        let refused = copy(&mut steps, capacity, bytes);
        assert_eq!(refused.status, rgnSearchCopyBufferTooSmall);
        assert_eq!(
            (refused.count, refused.requiredTemporaryBytes),
            (report.count, report.requiredTemporaryBytes)
        );
        assert_path_provenance(refused, ready);
        assert!(steps.iter().all(untouched_path));
        assert_eq!(session.report().planningWork, ready.planningWork);
    }

    let copied = copy(&mut steps, count + 1, report.requiredTemporaryBytes);
    assert_eq!(copied.status, rgnSearchCopyCopied);
    assert_path_provenance(copied, ready);
    let root = unsafe { steps[0].assume_init_ref() };
    let destination = unsafe { steps[count - 1].assume_init_ref() };
    assert_eq!(root.state.value, ready.initial.value);
    assert!(!root.action.present);
    assert!(destination.action.present);
    assert_eq!(destination.state.value, ready.terminal.value);
    assert_eq!(destination.cost, ready.search.search.cost);
    assert!(untouched_path(&steps[count]));
    assert_eq!(
        session.report().planningWork,
        ready.planningWork + count as u64
    );

    let update = session.update(
        host(&Rc::new(Cell::new(2)), false, &events),
        &Changes::new(1, 2),
        2,
        WORK,
    );
    assert!(update.committed);
    let stale = session.finish();
    assert_eq!(stale.phase, rgnSessionPhaseFailed);
    assert_eq!(stale.problem.issue, rgnSessionIssueStale);
    let absent: RgnSessionPathCopy = output(|out| unsafe {
        rgnSessionCopyPath(session.0, steps[count].as_mut_ptr(), 1, MEMORY, out)
    });
    assert_eq!(absent.status, rgnSearchCopyNotReady);
    assert_eq!((absent.count, absent.requiredTemporaryBytes), (0, 0));
    assert_path_provenance(absent, stale);
    assert!(untouched_path(&steps[count]));
    assert!(!session.admit(1).committed);
}

#[test]
fn path_copy_work() {
    let events = Rc::new(Events::default());
    let (baseline, _) = open(&events);
    let measured = baseline.finish();
    assert_eq!(measured.phase, rgnSessionPhaseReady);
    drop(baseline);

    let configured = profile(KEY);
    let mut limited = setup(&configured);
    limited.request.work = measured.planningWork + measured.search.search.pathSize as u64 - 1;
    let epoch = Rc::new(Cell::new(1));
    let (session, opening) = Session::open(
        limited,
        host(&epoch, false, &events),
        host(&epoch, false, &events),
    );
    assert_eq!(opening.problem.issue, rgnSessionIssueNone);
    let ready = session.finish();
    assert_eq!(ready.phase, rgnSessionPhaseReady);
    let count = ready.search.search.pathSize;
    let mut steps = vec![MaybeUninit::<RgnSearchStep>::uninit(); count];
    unsafe { ptr::write_bytes(steps.as_mut_ptr(), 0xa5, steps.len()) };
    let refused: RgnSessionPathCopy = output(|out| unsafe {
        rgnSessionCopyPath(session.0, steps.as_mut_ptr().cast(), count, MEMORY, out)
    });
    assert_eq!(refused.status, rgnSearchCopyWorkLimit);
    assert_eq!(refused.count, count);
    assert_path_provenance(refused, ready);
    assert!(steps.iter().all(untouched_path));
    assert_eq!(session.report().phase, rgnSessionPhaseFailed);
}

#[test]
fn ownership() {
    let events = Rc::new(Events::default());
    let (session, _) = open(&events);
    let opaque = session.0 as usize;
    let wrong = std::thread::spawn(move || unsafe {
        rgnSessionCancel(opaque as *mut RgnSessionHandle, ptr::null_mut())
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
fn cancel_planning() {
    for prepared in [false, true] {
        let events = Rc::new(Events::default());
        let (session, _) = open(&events);
        let before = if prepared {
            session.finish()
        } else {
            session.report()
        };
        let visits = events.visits.get();
        let mut command: RgnExecutionMovementCommand = unsafe { mem::zeroed() };
        command.sequence = 700;
        let mut update: RgnExecutionUpdate = unsafe { mem::zeroed() };
        update.report.work = 701;
        assert_eq!(
            unsafe { rgnSessionPending(session.0, &mut command) },
            rgnExecutionAbsent
        );
        assert_eq!(
            unsafe { rgnSessionInterrupt(session.0, &mut update) },
            rgnExecutionAbsent
        );
        assert_eq!(command.sequence, 700);
        assert_eq!(update.report.work, 701);
        assert_eq!(
            unsafe { rgnSessionCancel(session.0, ptr::null_mut()) },
            rgnExecutionInvalid
        );
        assert_eq!(session.report().phase, before.phase);
        let cancelled = session.cancel();
        assert_eq!(cancelled.phase, rgnSessionPhaseCancelled);
        assert_eq!(cancelled.search.episode, before.search.episode);
        assert_eq!(cancelled.planningWork, before.planningWork);
        assert_eq!(session.cancel().phase, rgnSessionPhaseCancelled);
        assert_eq!(session.finish().phase, rgnSessionPhaseCancelled);
        assert_eq!(session.report().planningWork, before.planningWork);
        let mut step = [MaybeUninit::<RgnSearchStep>::uninit()];
        unsafe { ptr::write_bytes(step.as_mut_ptr(), 0xa5, step.len()) };
        let copy: RgnSessionPathCopy = output(|out| unsafe {
            rgnSessionCopyPath(session.0, step.as_mut_ptr().cast(), step.len(), MEMORY, out)
        });
        assert_eq!(copy.status, rgnSearchCopyNotReady);
        assert!(untouched_path(&step[0]));
        assert_eq!(session.admit(1).status, rgnSessionAdmissionStatusNotReady);
        assert_eq!(events.visits.get(), visits);
    }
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

fn ground_sampler(samples: &Rc<Samples>) -> RgnSessionGroundSampler {
    samples.epoch.set(1);
    RgnSessionGroundSampler {
        state: Box::into_raw(Box::new(samples.clone())).cast(),
        retire: Some(retire_sampler),
        revision: Some(sample_revision),
        sample: Some(sample_state),
    }
}

#[test]
fn ground() {
    let mesh = Ground::build();
    let mut supported = movement(MAIN, 81, 1.0);
    supported.description.endpoints = rgnExecutionEndpointSupportRequired;
    supported.description.contact = rgnExecutionMovementContactContinuousSupport;
    let (catalogue, built) = Catalogue::create(&[supported]);
    assert_eq!(built.status, rgnSessionMovementCatalogueStatusReady);
    let (profile, resolved) = Profile::create(&catalogue, b"rgn.dstarlite", &[key(MAIN)]);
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
    let sampler = ground_sampler(&samples);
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

    let input = departure(repaired, 4);
    let moved: RgnSessionUpdate =
        output(|out| unsafe { rgnSessionReanchor(session.0, &input, repaired.terminal, out) });
    assert!(moved.committed, "{moved:?}");
    let reached = session.finish();
    assert_eq!(reached.phase, rgnSessionPhaseReady);
    assert_eq!(reached.search.search.pathSize, 1);
    assert_eq!(reached.search.search.cost, 0.0);
    assert!(session.admit(2).committed);
    let arrival = RgnExecutionMovementObservation {
        state: setup.request.terminal,
        ..observation
    };
    let mut untouched = observation;
    assert_eq!(
        unsafe { rgnSessionArrival(session.0, &mut untouched) },
        rgnExecutionAbsent
    );
    assert_eq!(untouched.state.position.x, observation.state.position.x);
    let completed = propose(&session, &arrival);
    assert!(!completed.present);
    assert_eq!(completed.update.event, rgnExecutionEventCompleted);
    let confirmed: RgnExecutionMovementObservation =
        output(|out| unsafe { rgnSessionArrival(session.0, out) });
    assert_eq!(confirmed.state.position.x, arrival.state.position.x);
    assert_eq!(confirmed.version, arrival.version);
    assert_eq!(confirmed.time, arrival.time);
    assert!(!confirmed.owner.present);

    samples.epoch.set(2);
    let blank: RgnSearchStep = unsafe { mem::zeroed() };
    let mut path = vec![blank; reached.search.search.pathSize];
    let copied: RgnSessionPathCopy = output(|out| unsafe {
        rgnSessionCopyPath(session.0, path.as_mut_ptr(), path.len(), MEMORY, out)
    });
    assert_eq!(copied.status, rgnSearchCopyStale);
    assert_eq!(copied.count, 1);
    assert_path_provenance(copied, reached);
    assert_eq!(session.report().problem.issue, rgnSessionIssueStale);
    drop(session);
    assert_eq!(samples.retired.get(), 1);
    assert_eq!(events.retired.get(), 4);
}

const MIXED_GROUND: &[u8] = b"host.ground";
const MIXED_TRANSFER: &[u8] = b"host.transfer";
const MIXED_TRANSFER_MODEL: u64 = 83;
const MIXED_VOLUME_ORIGIN: f64 = GROUND_ORIGIN + 10.0;

struct MixedFixture {
    ground: Ground,
    volume: Volume,
    profile: Profile,
    ground_keys: [RgnSessionKey; 1],
    volume_keys: [RgnSessionKey; 1],
    ports: [RgnSessionSourcePort; 2],
    transfers: [RgnSessionSourceTransfer; 1],
}

impl MixedFixture {
    fn new() -> Self {
        Self::with_smoothing(None)
    }

    fn with_smoothing(smoothing: Option<&RgnSessionSmoothingSetup>) -> Self {
        let mut floor = movement(MIXED_GROUND, 81, 1.0);
        floor.description.endpoints = rgnExecutionEndpointSupportRequired;
        floor.description.contact = rgnExecutionMovementContactContinuousSupport;
        let mut transfer = movement(MIXED_TRANSFER, MIXED_TRANSFER_MODEL, 1.0);
        transfer.description.endpoints = rgnExecutionEndpointSupportAny;
        let (catalogue, created) = Catalogue::create(&[floor, movement(MAIN, 82, 1.0), transfer]);
        assert_eq!(created.status, rgnSessionMovementCatalogueStatusReady);
        let ground_keys = [key(MIXED_GROUND)];
        let volume_keys = [key(MAIN)];
        let (profile, resolved) = Profile::with_motion(
            &catalogue,
            b"rgn.dstarlite",
            &[ground_keys[0], volume_keys[0], key(MIXED_TRANSFER)],
            MotionConfiguration {
                smoothing,
                ..MotionConfiguration::default()
            },
        );
        assert_eq!(resolved.status, rgnSessionConfigurationStatusReady);
        Self {
            ground: Ground::build(),
            volume: Volume::build(),
            profile,
            ground_keys,
            volume_keys,
            ports: [
                RgnSessionSourcePort {
                    domain: rgnSessionSourceDomainGround,
                    state: ground_state(GROUND_ORIGIN + 5.0, 1.0),
                },
                RgnSessionSourcePort {
                    domain: rgnSessionSourceDomainVolume,
                    state: state(2.0),
                },
            ],
            transfers: [RgnSessionSourceTransfer {
                from: 0,
                target: 1,
                movement: key(MIXED_TRANSFER),
                duration: DURATIONS[0],
            }],
        }
    }

    fn setup(&self) -> RgnSessionCompositionSetup {
        let base = setup(&self.profile);
        let mut request = base.request;
        request.initial = ground_state(GROUND_ORIGIN + 1.0, 1.0);
        RgnSessionCompositionSetup {
            request,
            ground: RgnSessionCompositionGround {
                mesh: self.ground.0,
                settings: RgnSessionGroundMovementSettings {
                    edgeSpacing: 4.0,
                    maximumProjectionDistance: 1.0,
                },
                limits: RgnSessionGroundMovementLimits {
                    maximumStates: 64,
                    maximumBytes: MEMORY,
                },
                movements: self.ground_keys.as_ptr(),
                movementCount: self.ground_keys.len(),
            },
            volume: RgnSessionCompositionVolume {
                volume: self.volume.0,
                limits: base.sourceLimits,
                variants: base.variants,
                variantCount: base.variantCount,
                movements: self.volume_keys.as_ptr(),
                movementCount: self.volume_keys.len(),
                translation: vector(MIXED_VOLUME_ORIGIN, 0.0, 0.0),
                useQuaternion: false,
                x: rgnSessionCardinalAxisNegativeX,
                y: rgnSessionCardinalAxisPositiveY,
                z: rgnSessionCardinalAxisNegativeZ,
                rotationScalar: 0.0,
                rotationVector: vector(0.0, 0.0, 0.0),
                maximumPositionRoundTripError: unsafe { mem::zeroed() },
                maximumVelocityRoundTripError: unsafe { mem::zeroed() },
            },
            ports: self.ports.as_ptr(),
            portCount: self.ports.len(),
            transfers: self.transfers.as_ptr(),
            transferCount: self.transfers.len(),
            initialDomain: rgnSessionSourceDomainGround,
            terminalDomain: rgnSessionSourceDomainVolume,
            limits: RgnSessionSourceCompositionLimits {
                maximumPorts: 16,
                maximumTransfers: 16,
                maximumMovementKeys: 16,
                maximumKeyBytes: 128,
                maximumRetainedBytes: MEMORY,
                maximumScratchBytes: MEMORY,
            },
        }
    }
}

fn open_mixed(
    setup: &RgnSessionCompositionSetup,
    current: &Rc<Cell<u64>>,
    events: &Rc<Events>,
    samples: &Rc<Samples>,
) -> (Session, RgnExecutionStatus, RgnSessionOpening) {
    let mut session = Session(ptr::null_mut());
    let mut result: RgnSessionOpening = unsafe { mem::zeroed() };
    let status = unsafe {
        rgnSessionOpenComposition(
            setup,
            ground_sampler(samples),
            host(current, false, events),
            host(&Rc::new(Cell::new(1)), false, events),
            &mut session.0,
            &mut result,
        )
    };
    (session, status, result)
}

fn composition_statistics(session: &Session) -> RgnSessionSourceCompositionStatistics {
    output(|out| unsafe { rgnSessionCompositionStatistics(session.0, out) })
}

#[test]
fn mixed() {
    let fixture = MixedFixture::new();
    let input = fixture.setup();
    let events = Rc::new(Events::default());
    let samples = Rc::new(Samples::default());
    let live = Rc::new(Cell::new(1));
    let (session, status, opening) = open_mixed(&input, &live, &events, &samples);
    assert_eq!(status, rgnExecutionOk);
    assert_eq!(opening.problem.issue, rgnSessionIssueNone, "{opening:?}");
    assert!(!session.0.is_null());
    drop(fixture);
    assert_eq!(samples.retired.get(), 0);

    let ready = session.finish();
    assert_eq!(ready.phase, rgnSessionPhaseReady, "{ready:?}");
    let stats = composition_statistics(&session);
    assert_eq!((stats.ports, stats.transfers), (2, 1));
    assert!(stats.work > 0 && stats.retainedBytes > 0);
    assert!(stats.peakRetainedBytes >= stats.retainedBytes && stats.peakScratchBytes > 0);
    let sentinel = RgnSearchState { value: u64::MAX };
    let mut ports = [sentinel; 3];
    let short: RgnSessionPortCopy =
        output(|out| unsafe { rgnSessionCopySourcePorts(session.0, ports.as_mut_ptr(), 1, out) });
    assert_eq!(short.status, rgnSearchCopyBufferTooSmall);
    assert_eq!(short.count, 2);
    assert_eq!(
        (short.source.identity, short.source.revision),
        (ready.source.identity, ready.source.revision)
    );
    assert!(ports.iter().all(|id| id.value == sentinel.value));

    let mut alias = short;
    let report = std::ptr::addr_of_mut!(alias);
    assert_eq!(
        unsafe { rgnSessionCopySourcePorts(session.0, report.cast(), 2, report) },
        rgnExecutionInvalid
    );
    assert_eq!((alias.status, alias.count), (short.status, short.count));
    assert_eq!(alias.source.identity, short.source.identity);
    assert_eq!(alias.source.revision, short.source.revision);

    let copied: RgnSessionPortCopy = output(|out| unsafe {
        rgnSessionCopySourcePorts(session.0, ports.as_mut_ptr(), ports.len(), out)
    });
    assert_eq!(copied.status, rgnSearchCopyCopied);
    assert_eq!(ports[2].value, sentinel.value);
    let ids = [ports[0].value, ports[1].value];
    let original = path(&session, ready);
    let left = original
        .iter()
        .position(|step| step.state.value == ids[0])
        .unwrap();
    let right = original
        .iter()
        .position(|step| step.state.value == ids[1])
        .unwrap();
    assert_eq!(right, left + 1);
    assert!(original[right].action.present);

    publish(&session, &live, 2);
    let blocked = session.update(
        configured_host(
            &Rc::new(Cell::new(2)),
            false,
            Some(MIXED_TRANSFER_MODEL),
            &events,
        ),
        &Changes::with_ids(1, 2, &ids),
        2,
        WORK,
    );
    assert!(blocked.committed, "{blocked:?}");
    assert_eq!(session.finish().phase, rgnSessionPhaseNoPath);
    publish(&session, &live, 3);
    let reopened = session.update(
        host(&Rc::new(Cell::new(3)), false, &events),
        &Changes::with_ids(2, 3, &ids),
        3,
        WORK,
    );
    assert!(reopened.committed, "{reopened:?}");
    let repaired = session.finish();
    assert_eq!(repaired.phase, rgnSessionPhaseReady);
    assert_eq!(repaired.search.search.cost, ready.search.search.cost);
    let mut repaired_ports = [sentinel; 2];
    let copied: RgnSessionPortCopy = output(|out| unsafe {
        rgnSessionCopySourcePorts(
            session.0,
            repaired_ports.as_mut_ptr(),
            repaired_ports.len(),
            out,
        )
    });
    assert_eq!(copied.status, rgnSearchCopyCopied);
    assert_eq!(repaired_ports.map(|id| id.value), ids);

    assert!(session.admit(1).committed);
    let mut observation = RgnExecutionMovementObservation {
        body: input.request.body,
        source: world_revision(3),
        version: 1,
        time: 0.0,
        state: input.request.initial,
        owner: unsafe { mem::zeroed() },
    };
    begin(&session, &mut observation);
    let mut crossed = false;
    let ticks_per_phase = (DURATIONS[0] / STEP).ceil() as usize;
    for _ in 0..original.len() * (ticks_per_phase + 1) {
        let proposal = propose(&session, &observation);
        assert!(proposal.present, "{proposal:?}");
        let command = proposal.command;
        if command.kind == rgnExecutionMovementCommandKindTransition {
            if command.candidate.modelRevision.identity == MIXED_TRANSFER_MODEL {
                assert_eq!(
                    command.candidate.request.terminal.position.x,
                    MIXED_VOLUME_ORIGIN - 2.0
                );
                assert_eq!(command.candidate.request.terminal.position.z, -1.0);
                crossed = true;
            }
            observation.version += 1;
            let applied = acknowledge(
                &session,
                command,
                rgnExecutionReceiptStatusApplied,
                observation,
            );
            assert_eq!(applied.event, rgnExecutionEventBegan);
            continue;
        }
        let applied = apply_advance(&session, &mut observation, command);
        if applied.event == rgnExecutionEventCompleted {
            break;
        }
        assert_eq!(applied.event, rgnExecutionEventAdvanced, "{applied:?}");
    }
    let arrival: RgnExecutionMovementObservation =
        output(|out| unsafe { rgnSessionArrival(session.0, out) });
    assert!(crossed);
    assert_eq!(arrival.state.position.x, MIXED_VOLUME_ORIGIN - 7.0);
    assert_eq!(arrival.state.position.z, -1.0);
    assert!(!arrival.state.support.present && !arrival.owner.present);
    drop(session);
    assert_eq!(samples.retired.get(), 1);
    assert_eq!(events.retired.get(), 4);
}

#[test]
fn mixed_limits() {
    let fixture = MixedFixture::new();
    let valid = fixture.setup();
    for (input, issue) in [
        (
            RgnSessionCompositionSetup {
                request: RgnSessionRequest {
                    work: 0,
                    ..valid.request
                },
                ..valid
            },
            rgnSessionIssueWorkLimit,
        ),
        (
            RgnSessionCompositionSetup {
                request: RgnSessionRequest {
                    memoryBytes: 0,
                    ..valid.request
                },
                ..valid
            },
            rgnSessionIssueMemoryLimit,
        ),
        (
            RgnSessionCompositionSetup {
                limits: RgnSessionSourceCompositionLimits {
                    maximumPorts: 1,
                    ..valid.limits
                },
                ..valid
            },
            rgnSessionIssueMemoryLimit,
        ),
    ] {
        let events = Rc::new(Events::default());
        let samples = Rc::new(Samples::default());
        let (session, status, result) =
            open_mixed(&input, &Rc::new(Cell::new(1)), &events, &samples);
        assert_eq!(status, rgnExecutionOk);
        assert!(session.0.is_null());
        assert_eq!(result.problem.issue, issue);
        assert_eq!(samples.token.get(), 0);
        assert_eq!(samples.retired.get(), 1);
        assert_eq!(events.retired.get(), 2);
        assert_eq!(events.visits.get(), 0);
    }
    let events = Rc::new(Events::default());
    let samples = Rc::new(Samples::default());
    let (baseline, status, opened) = open_mixed(&valid, &Rc::new(Cell::new(1)), &events, &samples);
    assert_eq!(status, rgnExecutionOk);
    assert_eq!(opened.problem.issue, rgnSessionIssueNone);
    let measured = composition_statistics(&baseline);
    let baseline_cost = baseline.finish().search.search.cost;
    drop(baseline);
    let retained = measured.peakRetainedBytes;
    let scratch = measured.peakScratchBytes;
    for (maximum_retained, maximum_scratch, short) in [
        (retained, valid.limits.maximumScratchBytes, false),
        (retained - 1, valid.limits.maximumScratchBytes, true),
        (valid.limits.maximumRetainedBytes, scratch, false),
        (valid.limits.maximumRetainedBytes, scratch - 1, true),
    ] {
        let input = RgnSessionCompositionSetup {
            limits: RgnSessionSourceCompositionLimits {
                maximumRetainedBytes: maximum_retained,
                maximumScratchBytes: maximum_scratch,
                ..valid.limits
            },
            ..valid
        };
        let (session, status, result) =
            open_mixed(&input, &Rc::new(Cell::new(1)), &events, &samples);
        assert_eq!(status, rgnExecutionOk);
        if short {
            assert!(session.0.is_null());
            assert_eq!(
                result.problem.issue, rgnSessionIssueMemoryLimit,
                "{result:?}"
            );
        } else {
            assert_eq!(result.problem.issue, rgnSessionIssueNone, "{result:?}");
            let report = session.finish();
            assert_eq!(report.phase, rgnSessionPhaseReady);
            assert_eq!(report.search.search.cost, baseline_cost);
        }
    }
}

#[test]
fn mixed_frame() {
    let fixture = MixedFixture::new();
    let valid = fixture.setup();
    let events = Rc::new(Events::default());
    let samples = Rc::new(Samples::default());
    let reflected = RgnSessionCompositionSetup {
        volume: RgnSessionCompositionVolume {
            z: rgnSessionCardinalAxisPositiveZ,
            ..valid.volume
        },
        ..valid
    };
    let (session, status, _) = open_mixed(&reflected, &Rc::new(Cell::new(1)), &events, &samples);
    assert_eq!(status, rgnExecutionInvalid);
    assert!(session.0.is_null());
    assert_eq!(samples.token.get(), 0);
    assert_eq!(samples.retired.get(), 1);
    assert_eq!(events.retired.get(), 2);

    let (baseline, status, opened) = open_mixed(&valid, &Rc::new(Cell::new(1)), &events, &samples);
    assert_eq!(status, rgnExecutionOk);
    assert_eq!(opened.problem.issue, rgnSessionIssueNone);
    let ready = baseline.finish();
    assert_eq!(ready.phase, rgnSessionPhaseReady);
    let baseline_cost = ready.search.search.cost;
    drop(baseline);
    let mut quaternion = RgnSessionCompositionSetup {
        volume: RgnSessionCompositionVolume {
            useQuaternion: true,
            rotationVector: vector(0.0, 1.0, 0.0),
            ..valid.volume
        },
        ..valid
    };
    let (unbounded, status, refused) =
        open_mixed(&quaternion, &Rc::new(Cell::new(1)), &events, &samples);
    assert_eq!(status, rgnExecutionOk);
    assert!(unbounded.0.is_null());
    assert_eq!(refused.problem.issue, rgnSessionIssueSource);
    assert_eq!(refused.problem.source, rgnSearchSourceInvalid);
    let exact = RgnExecutionOptionalDouble {
        present: true,
        value: 0.0,
    };
    quaternion.volume.maximumPositionRoundTripError = exact;
    quaternion.volume.maximumVelocityRoundTripError = exact;
    let (rotated, status, opened) =
        open_mixed(&quaternion, &Rc::new(Cell::new(1)), &events, &samples);
    assert_eq!(status, rgnExecutionOk);
    assert_eq!(opened.problem.issue, rgnSessionIssueNone, "{opened:?}");
    let report = rotated.finish();
    assert_eq!(report.phase, rgnSessionPhaseReady);
    assert_eq!(report.search.search.cost, baseline_cost);
}

#[derive(Default)]
struct ModelEvents {
    revision: Cell<u64>,
    predictions: Cell<usize>,
    samples: Cell<usize>,
    bounds: Cell<usize>,
    bounds_extra_work: Cell<u64>,
    poses: Cell<usize>,
    advances: Cell<usize>,
    references: Cell<usize>,
    retargets: Cell<usize>,
    replacement: Cell<Option<RgnExecutionMovementCandidate>>,
    retired: Cell<usize>,
    token: Cell<RgnExecutionScope>,
    reentry: Cell<RgnExecutionStatus>,
    exhaust: bool,
    ignore_pose_failure: bool,
    cubic: Option<CubicReference>,
    permit_retarget: Option<bool>,
}

enum CubicReference {
    Exact,
    WrongEndpoint,
}

const NATURAL_CUBIC: &[u8] = b"rgn.natural-cubic";
const CURVE_ERROR: f64 = 1e-6;
const MODEL_PROGRAM: u64 = 0x9abc;

fn map_vector(vector_value: RgnExecutionVec3, f: impl Fn(f64) -> f64) -> RgnExecutionVec3 {
    vector(f(vector_value.x), f(vector_value.y), f(vector_value.z))
}

fn combine_vectors(
    a: RgnExecutionVec3,
    b: RgnExecutionVec3,
    f: impl Fn(f64, f64) -> f64,
) -> RgnExecutionVec3 {
    vector(f(a.x, b.x), f(a.y, b.y), f(a.z, b.z))
}

fn fixture_controls(request: &RgnExecutionMovementRequest) -> [RgnExecutionVec3; 4] {
    let start = request.initial;
    let end = request.terminal;
    let third = request.duration / 3.0;
    let delta = combine_vectors(end.position, start.position, |a, b| a - b);
    [
        vector(0.0, 0.0, 0.0),
        map_vector(start.velocity, |v| third * v),
        combine_vectors(delta, end.velocity, |d, v| d - third * v),
        delta,
    ]
}

fn fixture_point(request: &RgnExecutionMovementRequest, time: f64) -> RgnExecutionMovementSample {
    let t = time / request.duration;
    let u = 1.0 - t;
    let [_, b, c, d] = fixture_controls(request);
    let bezier = |b, c, d| {
        [
            t * (3.0 * u * u * b + 3.0 * t * u * c + t * t * d),
            3.0 * (u * u * b + 2.0 * t * u * (c - b) + t * t * (d - c)) / request.duration,
            6.0 * (u * (c - 2.0 * b) + t * (d - 2.0 * c + b)) / request.duration.powi(2),
        ]
    };
    let [x, vx, ax] = bezier(b.x, c.x, d.x);
    let [y, vy, ay] = bezier(b.y, c.y, d.y);
    let [z, vz, az] = bezier(b.z, c.z, d.z);
    let (position, velocity) = if time == 0.0 {
        (request.initial.position, request.initial.velocity)
    } else if time == request.duration {
        (request.terminal.position, request.terminal.velocity)
    } else {
        (
            combine_vectors(request.initial.position, vector(x, y, z), |a, b| a + b),
            vector(vx, vy, vz),
        )
    };
    RgnExecutionMovementSample {
        position,
        velocity,
        acceleration: vector(ax, ay, az),
        hostState: request.initial.hostState,
        contact: unsafe { mem::zeroed() },
    }
}

unsafe extern "C" fn model_predict(
    state: *mut c_void,
    scope: RgnExecutionScope,
    _request: *const RgnExecutionMovementRequest,
    _gravity: RgnExecutionVec3,
    output: *mut RgnExecutionMovementPrediction,
) -> bool {
    let events = unsafe { &*state.cast::<ModelEvents>() };
    events.predictions.set(events.predictions.get() + 1);
    events.token.set(scope);
    events
        .reentry
        .set(unsafe { rgnExecutionModelRelease(ptr::null_mut()) });
    // Deliberately ignore debit failure in the quota test.
    unsafe {
        rgnExecutionConsume(scope, if events.exhaust { u64::MAX } else { 1 });
        *output = RgnExecutionMovementPrediction {
            status: rgnExecutionMovementStatusReady,
            refusal: rgnExecutionMovementRefusalNone,
            program: RgnExecutionMovementProgram {
                initialVelocityChange: vector(0.0, 0.0, 0.0),
                terminalVelocityChange: vector(0.0, 0.0, 0.0),
                cost: 7.0,
                priority: 0,
                contact: rgnExecutionMovementContactEndpointSupport,
                extension: MODEL_PROGRAM,
            },
        };
    }
    true
}

unsafe extern "C" fn model_sample(
    state: *mut c_void,
    scope: RgnExecutionScope,
    candidate: *const RgnExecutionMovementCandidate,
    time: f64,
    output: *mut RgnExecutionMovementSampleResult,
) -> bool {
    let events = unsafe { &*state.cast::<ModelEvents>() };
    let candidate = unsafe { &*candidate };
    events.samples.set(events.samples.get() + 1);
    if candidate.program.extension != MODEL_PROGRAM {
        return false;
    }
    let mut sample = fixture_point(&candidate.request, time);
    let mut revision = candidate.sourceRevision;
    let mut gravity = vector(0.0, 0.0, 0.0);
    if unsafe { rgnExecutionModelWorldMetadata(scope, &mut revision, &mut gravity) } {
        let mut pose = RgnExecutionMovementPoseSample {
            status: rgnExecutionMovementStatusCallbackFailure,
            hostState: 0,
        };
        if revision.identity != candidate.sourceRevision.identity
            || revision.revision != candidate.sourceRevision.revision
            || !unsafe { rgnExecutionModelWorldPose(scope, time, &mut pose) }
        {
            return false;
        }
        if pose.status != rgnExecutionMovementStatusReady && !events.ignore_pose_failure {
            return false;
        }
        events.revision.set(revision.revision);
        events.poses.set(events.poses.get() + 1);
        sample.hostState = pose.hostState;
    }
    unsafe {
        *output = RgnExecutionMovementSampleResult {
            status: rgnExecutionMovementStatusReady,
            sample,
        };
    }
    true
}

unsafe extern "C" fn model_bounds(
    state: *mut c_void,
    scope: RgnExecutionScope,
    candidate: *const RgnExecutionMovementCandidate,
    _begin: f64,
    _end: f64,
    output: *mut RgnExecutionBounds,
) -> bool {
    let events = unsafe { &*state.cast::<ModelEvents>() };
    events.bounds.set(events.bounds.get() + 1);
    if events.bounds_extra_work.get() > 0 {
        events
            .reentry
            .set(unsafe { rgnSessionEngagement(ptr::null_mut(), ptr::null_mut()) });
        events.token.set(scope);
        // Simulate a cooperative callback reporting a valid envelope even
        // after the work charge was refused. The native latch must prevail.
        unsafe { rgnExecutionConsume(scope, events.bounds_extra_work.get()) };
    }
    let request = unsafe { &(*candidate).request };
    let mut lower = combine_vectors(
        request.initial.position,
        request.terminal.position,
        f64::min,
    );
    let mut upper = combine_vectors(
        request.initial.position,
        request.terminal.position,
        f64::max,
    );
    // The full control hull encloses every requested subinterval, including
    // nonmonotonic phases introduced by the natural spline.
    for control in fixture_controls(request) {
        let point = combine_vectors(request.initial.position, control, |a, b| a + b);
        lower = combine_vectors(lower, point, f64::min);
        upper = combine_vectors(upper, point, f64::max);
    }
    unsafe {
        *output = RgnExecutionBounds {
            status: rgnExecutionMovementStatusReady,
            present: true,
            bounds: RgnExecutionAabb {
                minimum: lower,
                maximum: upper,
            },
        };
    }
    true
}

unsafe extern "C" fn model_pose(
    _state: *mut c_void,
    scope: RgnExecutionScope,
    _model: RgnExecutionSourceRevision,
    request: *const RgnExecutionMovementRequest,
    time: f64,
    output: *mut RgnExecutionMovementPoseSample,
) -> bool {
    if !unsafe { rgnExecutionConsume(scope, 1) } {
        return false;
    }
    let request = unsafe { &*request };
    unsafe {
        *output = RgnExecutionMovementPoseSample {
            status: rgnExecutionMovementStatusReady,
            hostState: if time == request.duration {
                request.terminal.hostState
            } else {
                request.initial.hostState
            },
        };
    }
    true
}

unsafe extern "C" fn model_retire(state: *mut c_void) {
    let events = unsafe { Rc::from_raw(state.cast::<ModelEvents>()) };
    events.retired.set(events.retired.get() + 1);
}

unsafe extern "C" fn bad_model_pose(
    _state: *mut c_void,
    _scope: RgnExecutionScope,
    _model: RgnExecutionSourceRevision,
    _request: *const RgnExecutionMovementRequest,
    _time: f64,
    output: *mut RgnExecutionMovementPoseSample,
) -> bool {
    unsafe {
        *output = RgnExecutionMovementPoseSample {
            status: rgnExecutionMovementStatusCallbackFailure,
            hostState: 0,
        };
    }
    true
}

unsafe extern "C" fn model_advance(state: *mut c_void, begin: f64, end: f64) -> bool {
    let events = unsafe { &*state.cast::<ModelEvents>() };
    events.advances.set(events.advances.get() + 1);
    end > begin && end - begin <= STEP
}

fn model_descriptor(events: &Rc<ModelEvents>) -> RgnExecutionModelHost {
    RgnExecutionModelHost {
        state: Rc::into_raw(events.clone()).cast_mut().cast(),
        retire: Some(model_retire),
        revision: RgnExecutionSourceRevision {
            identity: 71,
            revision: 1,
        },
        predict: Some(model_predict),
        sample: Some(model_sample),
        bounds: Some(model_bounds),
        advance: Some(model_advance),
        retarget: events.permit_retarget.map(|_| model_retarget as _),
        cubic: events.cubic.as_ref().map(|_| model_cubic as _),
        passiveTranslation: events.cubic.is_none() && events.permit_retarget.is_none(),
    }
}

unsafe extern "C" fn model_retarget(
    state: *mut c_void,
    active: *const RgnExecutionMovementCandidate,
    elapsed: f64,
    replacement: *const RgnExecutionMovementCandidate,
) -> bool {
    let events = unsafe { &*state.cast::<ModelEvents>() };
    let active = unsafe { &*active };
    let replacement = unsafe { &*replacement };
    events.retargets.set(events.retargets.get() + 1);
    events.replacement.set(Some(*replacement));
    events
        .reentry
        .set(unsafe { rgnExecutionModelRelease(ptr::null_mut()) });
    events.permit_retarget == Some(true)
        && active.program.extension == MODEL_PROGRAM
        && replacement.program.extension == MODEL_PROGRAM
        && active.modelRevision.identity == replacement.modelRevision.identity
        && active.modelRevision.revision == replacement.modelRevision.revision
        && active.sourceRevision.identity == replacement.sourceRevision.identity
        && active.sourceRevision.revision == replacement.sourceRevision.revision
        && replacement.request.duration == active.request.duration - elapsed
}

unsafe extern "C" fn model_cubic(
    state: *mut c_void,
    candidate: *const RgnExecutionMovementCandidate,
    output: *mut RgnExecutionCubicReference,
) -> bool {
    let events = unsafe { &*state.cast::<ModelEvents>() };
    let candidate = unsafe { &*candidate };
    events.references.set(events.references.get() + 1);
    events
        .reentry
        .set(unsafe { rgnExecutionModelRelease(ptr::null_mut()) });
    if candidate.program.extension != MODEL_PROGRAM {
        return false;
    }
    let mut controls = fixture_controls(&candidate.request);
    if matches!(events.cubic, Some(CubicReference::WrongEndpoint)) {
        controls[3].x += 1.0;
    }
    unsafe { *output = RgnExecutionCubicReference { controls } };
    true
}

struct Model(*mut RgnExecutionModelHandle);

impl Model {
    fn create(events: &Rc<ModelEvents>, cap: usize) -> (Self, RgnExecutionModelCreation) {
        let mut model = Self(ptr::null_mut());
        let report = output(|out| unsafe {
            rgnExecutionModelCreate(model_descriptor(events), cap, &mut model.0, out)
        });
        (model, report)
    }

    fn entry(&self) -> RgnSessionCatalogueEntry {
        RgnSessionCatalogueEntry {
            hostModel: self.0,
            ..movement(MAIN, 71, 1.0)
        }
    }
}

impl Drop for Model {
    fn drop(&mut self) {
        assert_eq!(unsafe { rgnExecutionModelRelease(self.0) }, rgnExecutionOk);
    }
}

#[test]
fn host_model_ownership() {
    let events = Rc::new(ModelEvents::default());
    let (model, measured) = Model::create(&events, MEMORY);
    assert_eq!(measured.status, rgnExecutionMovementStatusReady);
    let handle = model.0 as usize;
    let wrong_thread = std::thread::spawn(move || unsafe {
        rgnExecutionModelRelease(handle as *mut RgnExecutionModelHandle)
    });
    assert_eq!(wrong_thread.join().unwrap(), rgnExecutionWrongThread);
    let mut stale = model.entry();
    stale.model.revision += 1;
    let (rejected, report) = Catalogue::create(&[stale]);
    assert!(rejected.0.is_null());
    assert_eq!(report.status, rgnSessionMovementCatalogueStatusStale);
    assert_eq!(events.retired.get(), 0);
    let (short, refused) = Model::create(&events, measured.retainedBytes - 1);
    assert!(short.0.is_null());
    assert_eq!(refused.status, rgnExecutionMovementStatusMemoryLimit);
    let (exact, accepted) = Model::create(&events, measured.retainedBytes);
    assert_eq!(accepted.status, rgnExecutionMovementStatusReady);
    assert_eq!(accepted.retainedBytes, measured.retainedBytes);
    drop(exact);
    drop(model);
    assert_eq!(events.retired.get(), 3);
}

fn host_model_session(
    model_events: &Rc<ModelEvents>,
    events: &Rc<Events>,
    smoothing: Option<&RgnSessionSmoothingSetup>,
) -> Session {
    open_host_model_session(
        model_events,
        events,
        MotionConfiguration {
            smoothing,
            ..MotionConfiguration::default()
        },
    )
}

fn open_host_model_session(
    model_events: &Rc<ModelEvents>,
    events: &Rc<Events>,
    motion: MotionConfiguration<'_>,
) -> Session {
    let (model, created) = Model::create(model_events, MEMORY);
    assert_eq!(created.status, rgnExecutionMovementStatusReady);
    let mut entry = model.entry();
    let refined = motion.smoothing.is_some();
    if refined {
        entry.maximumDistance = 2.9;
    }
    let (catalogue, built) = Catalogue::create(&[entry]);
    assert_eq!(built.status, rgnSessionMovementCatalogueStatusReady);
    assert_eq!(built.statistics.externalModels, 1);
    drop(model);
    let (profile, resolved) = Profile::with_motion(&catalogue, KEY, &[key(MAIN)], motion);
    assert_eq!(resolved.status, rgnSessionConfigurationStatusReady);
    drop(catalogue);
    let revision = Rc::new(Cell::new(1));
    let current = RgnExecutionHost {
        samplePose: Some(model_pose),
        ..host(&revision, false, events)
    };
    let planning = RgnExecutionHost {
        samplePose: if model_events.ignore_pose_failure {
            Some(bad_model_pose)
        } else {
            Some(model_pose)
        },
        ..host(&revision, false, events)
    };
    let (session, opened) = if refined {
        let volume = Volume::with_classifier(Some(refine_free_space), 96);
        Session::open_on(&volume, setup(&profile), current, planning)
    } else {
        Session::open(setup(&profile), current, planning)
    };
    assert_eq!(opened.problem.issue, rgnSessionIssueNone, "{opened:?}");
    drop(profile);
    assert_eq!(model_events.retired.get(), 0);
    session
}

#[test]
fn host_model_session_motion() {
    let events = Rc::new(Events::default());
    let model_events = Rc::new(ModelEvents::default());
    let session = host_model_session(&model_events, &events, None);
    let plan = session.finish();
    assert_eq!(plan.phase, rgnSessionPhaseReady, "{plan:?}");
    assert!(model_events.predictions.get() > 0);
    assert!(model_events.bounds.get() > 0);
    assert!(model_events.samples.get() > 0);
    assert!(model_events.poses.get() > 0);
    assert_eq!(model_events.revision.get(), 1);
    assert_eq!(model_events.reentry.get(), rgnExecutionReentrant);
    assert!(!unsafe { rgnExecutionConsume(model_events.token.get(), 1) });
    drive_host_session(&session, plan.sequence.preparedPhases);
    assert!(model_events.advances.get() > 0);
    assert_eq!(model_events.retired.get(), 0);
    drop(session);
    assert_eq!(model_events.retired.get(), 1);
    assert_eq!(events.retired.get(), 2);
}

#[test]
fn host_model_engagement() {
    let events = Rc::new(Events::default());
    let model_events = Rc::new(ModelEvents::default());
    let session = host_model_session(&model_events, &events, None);
    assert_eq!(session.finish().phase, rgnSessionPhaseReady);
    assert!(session.admit(1).committed);
    let mut observation = RgnExecutionMovementObservation {
        body: RgnExecutionMovementBody { value: 1 },
        source: world_revision(1),
        version: 1,
        time: 0.0,
        state: state(1.0),
        owner: unsafe { mem::zeroed() },
    };
    begin(&session, &mut observation);
    let live: RgnExecutionMovementEngagement =
        output(|out| unsafe { rgnSessionEngagement(session.0, out) });
    let before = model_events.bounds.get();
    let report: RgnExecutionReport = output(|out| unsafe { rgnSessionExecution(session.0, out) });
    model_events.bounds_extra_work.set(2);
    // One credit for engagement.bounds, one for dispatch and two from the host.
    for (credits, status, spent) in [
        (3, rgnExecutionMovementStatusWorkLimit, 2),
        (4, rgnExecutionMovementStatusReady, 4),
    ] {
        let result: RgnExecutionEngagementBounds = output(|out| unsafe {
            rgnSessionEngagementBoundsFor(session.0, &live, 0.0, 0.0, credits, MEMORY, out)
        });
        assert_eq!(result.result.status, status);
        assert_eq!(result.work, spent);
        assert_eq!(
            result.result.present,
            status == rgnExecutionMovementStatusReady
        );
        assert_eq!(model_events.reentry.get(), rgnExecutionReentrant);
        assert!(!unsafe { rgnExecutionConsume(model_events.token.get(), 1) });
    }
    assert_eq!(model_events.bounds.get(), before + 2);
    assert_eq!(
        output::<RgnExecutionReport>(|out| unsafe { rgnSessionExecution(session.0, out) }).work,
        report.work
    );
    model_events.bounds_extra_work.set(0);
    let _: RgnExecutionUpdate = output(|out| unsafe { rgnSessionInterrupt(session.0, out) });
    let stop = propose(&session, &observation);
    assert!(stop.present);
    assert_eq!(stop.command.kind, rgnExecutionMovementCommandKindInterrupt);
    observation.owner.present = false;
    observation.state.velocity = vector(0.0, 0.0, 0.0);
    observation.version += 1;
    assert_eq!(
        acknowledge(
            &session,
            stop.command,
            rgnExecutionReceiptStatusApplied,
            observation
        )
        .event,
        rgnExecutionEventInterrupted
    );
    drop(session);
    assert_eq!(model_events.retired.get(), 1);
}

fn drive_host_session(session: &Session, phases: usize) {
    assert!(session.admit(1).committed);
    let mut observation = RgnExecutionMovementObservation {
        body: RgnExecutionMovementBody { value: 1 },
        source: world_revision(1),
        version: 1,
        time: 0.0,
        state: state(1.0),
        owner: unsafe { mem::zeroed() },
    };
    let first = begin(session, &mut observation);
    assert_eq!(first.candidate.program.extension, MODEL_PROGRAM);
    let max_ticks = phases * ((DURATIONS[0] / STEP) as usize + 1);
    for _ in 0..max_ticks {
        let proposal = propose(session, &observation);
        assert!(proposal.present, "{proposal:?}");
        let command = proposal.command;
        assert_eq!(command.candidate.program.extension, MODEL_PROGRAM);
        if command.kind == rgnExecutionMovementCommandKindTransition {
            observation.version += 1;
            let applied = acknowledge(
                session,
                command,
                rgnExecutionReceiptStatusApplied,
                observation,
            );
            assert_eq!(applied.event, rgnExecutionEventBegan);
            continue;
        }
        let applied = apply_advance(session, &mut observation, command);
        if applied.event == rgnExecutionEventCompleted {
            break;
        }
        assert_eq!(applied.event, rgnExecutionEventAdvanced, "{applied:?}");
    }
    let arrival: RgnExecutionMovementObservation =
        output(|out| unsafe { rgnSessionArrival(session.0, out) });
    assert_eq!(arrival.state.position.x, 7.0);
    assert!(!arrival.owner.present);
}

#[test]
fn host_model_work() {
    let events = Rc::new(Events::default());
    let model_events = Rc::new(ModelEvents {
        exhaust: true,
        ..ModelEvents::default()
    });
    let session = host_model_session(&model_events, &events, None);
    let refused = session.finish();
    assert_eq!(
        refused.problem.issue, rgnSessionIssueWorkLimit,
        "{refused:?}"
    );
    assert!(model_events.predictions.get() > 0);
    assert_eq!(model_events.samples.get(), 0);
    assert_eq!(model_events.bounds.get(), 0);
    drop(session);
    assert_eq!(model_events.retired.get(), 1);
}

#[test]
fn host_model_world_refusal() {
    let events = Rc::new(Events::default());
    let model_events = Rc::new(ModelEvents {
        ignore_pose_failure: true,
        ..ModelEvents::default()
    });
    let session = host_model_session(&model_events, &events, None);
    let refused = session.finish();
    assert_ne!(refused.phase, rgnSessionPhaseReady);
    assert_eq!(
        refused.search.search.status, rgnSearchCallbackFailure,
        "{refused:?}"
    );
    assert!(model_events.poses.get() > 0);
    assert_eq!(model_events.bounds.get(), 0);
    drop(session);
    assert_eq!(model_events.retired.get(), 1);
}

const NATURAL_LIMITS: RgnSessionSmoothingNaturalSettings = RgnSessionSmoothingNaturalSettings {
    maximumDisplacement: 4.0,
    maximumAccelerationError: CURVE_ERROR,
};

fn natural_settings(passes: &[RgnSessionKey]) -> RgnSessionSmoothingSetup {
    RgnSessionSmoothingSetup {
        passes: passes.as_ptr(),
        passCount: passes.len(),
        maximumPasses: passes.len(),
        maximumAttempts: 64,
        maximumSpan: 32,
        maximumModels: 1,
        maximumFixedJunctions: 8,
        maximumScratchBytes: MEMORY,
        maximumOutputBytes: MEMORY,
        gradient: ptr::null(),
        natural: &NATURAL_LIMITS,
    }
}

fn prepared_revision(session: &Session) -> RgnSearchRevision {
    output(|out| unsafe { rgnSessionPreparedRevision(session.0, out) })
}

fn prepared_phase(
    session: &Session,
    revision: RgnSearchRevision,
    index: usize,
) -> RgnSessionPreparedPhase {
    output(|out| unsafe { rgnSessionCopyPreparedPhase(session.0, revision, index, out) })
}

fn smoothing_input(session: &Session, selection: &[usize]) -> RgnSessionSmoothingInput {
    let current = prepared_revision(session);
    RgnSessionSmoothingInput {
        input: current,
        output: search_revision(current.identity, current.revision + 1),
        permissions: search_revision(102, 1),
        modelPhases: selection.as_ptr(),
        modelCount: selection.len(),
        fixedJunctions: ptr::null(),
        fixedCount: 0,
        maximumInputBytes: MEMORY,
        work: WORK,
        allowReshape: true,
    }
}

fn smooth_session(session: &Session, input: &RgnSessionSmoothingInput) -> RgnSessionSmoothing {
    output(|out| unsafe { rgnSessionSmooth(session.0, input, out) })
}

// Independent Hermite formula for the two endpoint accelerations in
// physical time. The host's sampled trajectory uses Bézier evaluation.
fn acceleration(request: &RgnExecutionMovementRequest, end: bool) -> RgnExecutionVec3 {
    let duration = request.duration;
    let displacement = combine_vectors(
        request.terminal.position,
        request.initial.position,
        |a, b| a - b,
    );
    let sign = if end { -1.0 } else { 1.0 };
    let velocities = combine_vectors(
        request.initial.velocity,
        request.terminal.velocity,
        |a, b| {
            if end {
                a + 2.0 * b
            } else {
                -2.0 * a - b
            }
        },
    );
    combine_vectors(displacement, velocities, |d, v| {
        sign * 6.0 * d / duration.powi(2) + 2.0 * v / duration
    })
}

fn near(a: RgnExecutionVec3, b: RgnExecutionVec3) {
    let error = combine_vectors(a, b, |a, b| a - b);
    assert!(
        error.x.hypot(error.y).hypot(error.z) <= CURVE_ERROR,
        "{a:?} vs {b:?}"
    );
}

#[test]
fn host_model_cubic_smoothing() {
    let events = Rc::new(Events::default());
    let passes = [key(NATURAL_CUBIC)];
    let settings = natural_settings(&passes);
    let selected = [0];
    for mode in [
        None,
        Some(CubicReference::WrongEndpoint),
        Some(CubicReference::Exact),
    ] {
        let changed = matches!(mode, Some(CubicReference::Exact));
        let has_callback = mode.is_some();
        let model_events = Rc::new(ModelEvents {
            cubic: mode,
            ..ModelEvents::default()
        });
        let session = host_model_session(&model_events, &events, Some(&settings));
        let ready = session.finish();
        assert_eq!(ready.phase, rgnSessionPhaseReady);
        assert!(ready.sequence.preparedPhases >= 2);
        let input = smoothing_input(&session, &selected);
        let original = prepared_phase(&session, input.input, 0);
        let result = smooth_session(&session, &input);
        assert!(result.committed, "{result:?}");
        assert_eq!(result.report.status, rgnExecutionMovementStatusReady);
        assert_eq!(result.report.changed, changed, "{result:?}");
        assert_eq!(result.report.input.revision, input.input.revision);
        assert_eq!(result.report.output.revision, input.output.revision);
        assert_eq!(result.report.inputCost, result.report.outputCost);
        assert_eq!(session.report().planningWork, ready.planningWork);
        assert_eq!(model_events.references.get() > 0, has_callback);
        let first = prepared_phase(&session, input.output, 0);
        let mut absent = original;
        assert_eq!(
            unsafe { rgnSessionCopyPreparedPhase(session.0, input.input, 0, &mut absent) },
            rgnExecutionAbsent
        );
        assert_eq!(absent.end, original.end);
        if changed {
            let zero = vector(0.0, 0.0, 0.0);
            let mut last = first.candidate.request;
            near(acceleration(&last, false), zero);
            for index in 1..result.report.statistics.sequence.preparedPhases {
                let next = prepared_phase(&session, input.output, index)
                    .candidate
                    .request;
                near(last.terminal.position, next.initial.position);
                near(last.terminal.velocity, next.initial.velocity);
                near(acceleration(&last, true), acceleration(&next, false));
                last = next;
            }
            near(acceleration(&last, true), zero);
            drive_host_session(&session, result.report.statistics.sequence.preparedPhases);
        } else {
            near(
                first.candidate.request.terminal.position,
                original.candidate.request.terminal.position,
            );
            near(
                first.candidate.request.terminal.velocity,
                original.candidate.request.terminal.velocity,
            );
        }
        drop(session);
        assert_eq!(model_events.retired.get(), 1);
    }
}

#[test]
fn host_model_cubic_admission_limits() {
    let events = Rc::new(Events::default());
    let passes = [key(NATURAL_CUBIC)];
    let settings = natural_settings(&passes);
    let model_events = Rc::new(ModelEvents {
        cubic: Some(CubicReference::Exact),
        ..ModelEvents::default()
    });
    let session = host_model_session(&model_events, &events, Some(&settings));
    assert_eq!(session.finish().phase, rgnSessionPhaseReady);
    let selected = [0];
    let input = smoothing_input(&session, &selected);
    for (bad, status) in [
        (
            RgnSessionSmoothingInput {
                input: search_revision(0, 0),
                ..input
            },
            rgnExecutionMovementStatusStale,
        ),
        (
            RgnSessionSmoothingInput {
                output: input.input,
                ..input
            },
            rgnExecutionMovementStatusInvalidInput,
        ),
        (
            RgnSessionSmoothingInput {
                maximumInputBytes: 0,
                ..input
            },
            rgnExecutionMovementStatusMemoryLimit,
        ),
        (
            RgnSessionSmoothingInput { work: 0, ..input },
            rgnExecutionMovementStatusWorkLimit,
        ),
    ] {
        let refused = smooth_session(&session, &bad);
        assert!(!refused.committed, "{refused:?}");
        assert_eq!(refused.report.status, status, "{refused:?}");
        assert_eq!(prepared_revision(&session).revision, input.input.revision);
        assert_eq!(model_events.references.get(), 0);
    }
    let accepted = smooth_session(&session, &input);
    assert!(
        accepted.committed && accepted.report.changed,
        "{accepted:?}"
    );
    assert!(accepted.work > accepted.report.statistics.work);
}

#[test]
fn smoothing_respects_mixed_transfer() {
    let passes = [key(NATURAL_CUBIC)];
    let settings = natural_settings(&passes);
    let fixture = MixedFixture::with_smoothing(Some(&settings));
    let events = Rc::new(Events::default());
    let samples = Rc::new(Samples::default());
    let (session, status, opened) =
        open_mixed(&fixture.setup(), &Rc::new(Cell::new(1)), &events, &samples);
    assert_eq!(status, rgnExecutionOk);
    assert_eq!(opened.problem.issue, rgnSessionIssueNone);
    let ready = session.finish();
    assert_eq!(ready.phase, rgnSessionPhaseReady);
    let revision = prepared_revision(&session);
    let transfer = (0..ready.sequence.preparedPhases)
        .find(|&index| {
            prepared_phase(&session, revision, index)
                .candidate
                .modelRevision
                .identity
                == MIXED_TRANSFER_MODEL
        })
        .expect("a prepared transfer");
    let selected = [transfer];
    let refused = smooth_session(&session, &smoothing_input(&session, &selected));
    assert!(!refused.committed);
    assert_eq!(refused.report.status, rgnExecutionMovementStatusRefused);
    assert_eq!(prepared_revision(&session).revision, revision.revision);
    let before = prepared_phase(&session, revision, transfer);
    let adjacent = [if transfer == 0 { 1 } else { transfer - 1 }];
    let setup = smoothing_input(&session, &adjacent);
    let accepted = smooth_session(&session, &setup);
    assert!(accepted.committed, "{accepted:?}");
    let after = (0..accepted.report.statistics.sequence.preparedPhases)
        .map(|index| prepared_phase(&session, setup.output, index))
        .find(|phase| phase.candidate.modelRevision.identity == MIXED_TRANSFER_MODEL)
        .expect("the protected transfer remains in the published sequence");
    assert_eq!(before.begin, after.begin);
    assert_eq!(before.end, after.end);
    near(
        before.candidate.request.initial.position,
        after.candidate.request.initial.position,
    );
    near(
        before.candidate.request.terminal.position,
        after.candidate.request.terminal.position,
    );
}

const STEERING_SEEK: &[u8] = b"rgn.seek";
const GUIDE_WEIGHTS: [f64; 1] = [0.0];
const FOLLOW_EXECUTION: RgnSearchRevision = RgnSearchRevision {
    identity: 42,
    revision: 1,
};

fn retarget_fixture(permit: bool) -> (Session, Rc<ModelEvents>) {
    let events = Rc::new(Events::default());
    let model = Rc::new(ModelEvents {
        permit_retarget: Some(permit),
        ..ModelEvents::default()
    });
    let following = RgnSessionFollowingSetup {
        strategy: key(STEERING_SEEK),
        weights: GUIDE_WEIGHTS.as_ptr(),
        weightCount: GUIDE_WEIGHTS.len(),
        maximumCandidates: GUIDE_WEIGHTS.len(),
        maximumKeyBytes: STEERING_SEEK.len(),
        maximumSpeed: 16.0,
        maximumAcceleration: 64.0,
        arrivalRadius: 0.125,
        slowingRadius: 1.0,
        maximumTerms: 4,
        maximumSteeringScratchBytes: MEMORY,
        lookAheadDistance: 0.0,
        maximumPhaseCost: 7.0,
        maximumLookAheadPhases: 2,
        maximumModels: 1,
        maximumFixedJunctions: 0,
        maximumScratchBytes: MEMORY,
        maximumRecoveryPhases: 1,
        maximumPolicyBytes: MEMORY,
        maximumConfigurationBytes: MEMORY,
    };
    let recovery = RgnExecutionNavigationRecoverySettings {
        rejoin: RgnExecutionOptionalRecoveryDeviationLimits {
            present: true,
            value: RgnExecutionRecoveryDeviationLimits {
                maximumPositionError: 0.125,
                maximumVelocityError: 0.125,
            },
        },
        afterDeviation: rgnExecutionRecoveryContinuationStop,
        afterStaleInput: rgnExecutionRecoveryContinuationStop,
        rejoinDuringPhase: true,
    };
    let session = open_host_model_session(
        &model,
        &events,
        MotionConfiguration {
            following: Some(&following),
            recovery: Some(recovery),
            ..MotionConfiguration::default()
        },
    );
    let ready = session.finish();
    assert_eq!(ready.phase, rgnSessionPhaseReady, "{ready:?}");
    assert_eq!(ready.sequence.preparedPhases, 1);
    (session, model)
}

fn following_input(session: &Session, phases: &[usize]) -> RgnSessionFollowingInput {
    RgnSessionFollowingInput {
        input: prepared_revision(session),
        permissions: search_revision(103, 1),
        policy: search_revision(104, 1),
        episode: session.report().search.episode,
        modelPhases: phases.as_ptr(),
        modelCount: phases.len(),
        fixedJunctions: ptr::null(),
        fixedCount: 0,
        maximumInputBytes: MEMORY,
        maximumControlBytes: MEMORY,
        work: WORK,
    }
}

fn follow_session(
    session: &Session,
    input: &RgnSessionFollowingInput,
) -> RgnSessionFollowingAdmission {
    output(|out| unsafe { rgnSessionFollow(session.0, FOLLOW_EXECUTION, input, out) })
}

fn follow_ready(
    session: &Session,
    input: &RgnSessionFollowingInput,
) -> RgnSessionFollowingAdmission {
    let planning_work = session.report().planningWork;
    let result = follow_session(session, input);
    assert!(result.admission.committed, "{result:?}");
    assert!(result.hasFollowing, "{result:?}");
    assert_eq!(result.following.status, rgnExecutionMovementStatusReady);
    assert_eq!(result.following.input.revision, input.input.revision);
    assert_eq!(result.following.policy.identity, input.policy.identity);
    assert_eq!(
        result.following.permissions.identity,
        input.permissions.identity
    );
    assert_eq!(session.report().planningWork, planning_work);
    result
}

fn observed_deviation(
    session: &Session,
) -> (RgnExecutionMovementCommand, RgnExecutionMovementObservation) {
    let mut observation = RgnExecutionMovementObservation {
        body: RgnExecutionMovementBody { value: 1 },
        source: world_revision(1),
        version: 1,
        time: 0.0,
        state: state(1.0),
        owner: unsafe { mem::zeroed() },
    };
    let initial = begin(session, &mut observation);
    let step = propose(session, &observation);
    assert!(step.present, "{step:?}");
    assert!(!step.command.phaseFinal);
    assert_eq!(
        apply_advance(session, &mut observation, step.command).event,
        rgnExecutionEventAdvanced
    );
    observation.state.velocity.z += 0.01;
    observation.version += 1;
    (initial, observation)
}

fn settle_interruption(
    session: &Session,
    mut observation: RgnExecutionMovementObservation,
    duration: f64,
) {
    let stop = propose(session, &observation);
    assert!(stop.present, "{stop:?}");
    assert_eq!(stop.command.kind, rgnExecutionMovementCommandKindInterrupt);
    assert_eq!(stop.command.candidate.request.duration, duration);
    observation.owner.present = false;
    observation.state.velocity = vector(0.0, 0.0, 0.0);
    observation.version += 1;
    let released = acknowledge(
        session,
        stop.command,
        rgnExecutionReceiptStatusApplied,
        observation,
    );
    assert_eq!(released.event, rgnExecutionEventInterrupted, "{released:?}");
    assert_eq!(released.report.authority, rgnExecutionAuthorityNotOwned);
}

#[test]
fn host_model_retarget_arrival() {
    let (session, model) = retarget_fixture(true);
    let selected = [0];
    let input = following_input(&session, &selected);
    follow_ready(&session, &input);
    let (initial, mut observation) = observed_deviation(&session);
    let replacement = propose(&session, &observation);
    assert!(replacement.present, "{replacement:?}");
    let command = replacement.command;
    assert_eq!(command.kind, rgnExecutionMovementCommandKindRetarget);
    assert_eq!(command.execution.identity, initial.execution.identity);
    assert_eq!(command.execution.revision, initial.execution.revision);
    assert_eq!(command.before.time, observation.time);
    near(
        command.candidate.request.initial.velocity,
        observation.state.velocity,
    );
    near(
        command.candidate.request.terminal.position,
        initial.candidate.request.terminal.position,
    );
    assert_eq!(
        observation.time + command.candidate.request.duration,
        initial.candidate.request.duration
    );
    assert_eq!(model.retargets.get(), 1);
    assert_eq!(model.reentry.get(), rgnExecutionReentrant);
    assert_eq!(
        model.replacement.get().unwrap().request.duration,
        command.candidate.request.duration
    );
    observation.version += 1;
    let applied = acknowledge(
        &session,
        command,
        rgnExecutionReceiptStatusApplied,
        observation,
    );
    assert_eq!(applied.report.authority, rgnExecutionAuthorityOwned);
    assert_eq!(applied.report.elapsed, observation.time);
    assert_eq!(applied.report.movementElapsed, 0.0);
    let first = propose(&session, &observation);
    assert!(first.present, "{first:?}");
    assert_eq!(first.command.begin, 0.0);
    let mut next = first;
    for _ in 0..(DURATIONS[0] / STEP) as usize {
        assert!(next.present, "{next:?}");
        let result = apply_advance(&session, &mut observation, next.command);
        if result.event == rgnExecutionEventCompleted {
            break;
        }
        assert_eq!(result.event, rgnExecutionEventAdvanced, "{result:?}");
        next = propose(&session, &observation);
    }
    let arrival: RgnExecutionMovementObservation =
        output(|out| unsafe { rgnSessionArrival(session.0, out) });
    assert_eq!(arrival.time, initial.candidate.request.duration);
    assert_eq!(arrival.state.position.x, 7.0);
    assert!(!arrival.owner.present);
    drop(session);
    assert_eq!(model.retired.get(), 1);
}

#[test]
fn host_model_retarget_refused() {
    let (session, model) = retarget_fixture(false);
    let selected = [0];
    follow_ready(&session, &following_input(&session, &selected));
    let (initial, observation) = observed_deviation(&session);
    let result = propose(&session, &observation);
    assert!(!result.present);
    assert_eq!(
        result.update.report.problem.movement,
        rgnExecutionMovementStatusUnsupported
    );
    assert_eq!(result.update.report.authority, rgnExecutionAuthorityOwned);
    assert_eq!(model.retargets.get(), 1);
    settle_interruption(&session, observation, initial.candidate.request.duration);
}

#[test]
fn host_model_retarget_unknown_receipt() {
    let (mut session, model) = retarget_fixture(true);
    let selected = [0];
    let input = following_input(&session, &selected);
    follow_ready(&session, &input);
    let (_, mut observation) = observed_deviation(&session);
    let replacement = propose(&session, &observation);
    assert!(replacement.present, "{replacement:?}");
    let command = replacement.command;
    assert_eq!(command.kind, rgnExecutionMovementCommandKindRetarget);
    let unknown = acknowledge(
        &session,
        command,
        rgnExecutionReceiptStatusUnknown,
        observation,
    );
    assert_eq!(unknown.report.authority, rgnExecutionAuthorityUnknown);
    assert_eq!(unknown.report.movementElapsed, STEP);
    assert!(!propose(&session, &observation).present);
    let pending: RgnExecutionMovementCommand =
        output(|out| unsafe { rgnSessionPending(session.0, out) });
    assert_eq!(pending.sequence, command.sequence);
    assert_eq!(
        unsafe { rgnSessionClose(&mut session.0) },
        rgnExecutionUnresolved
    );
    let reentry = follow_session(&session, &input);
    assert_eq!(
        reentry.admission.status,
        rgnSessionAdmissionStatusAuthorityUnresolved
    );
    assert!(!reentry.admission.committed);
    assert_eq!(reentry.work, 0);
    let queued: RgnExecutionUpdate = output(|out| unsafe { rgnSessionInterrupt(session.0, out) });
    assert_eq!(queued.report.work, unknown.report.work);
    observation.version += 1;
    let settled = acknowledge(
        &session,
        command,
        rgnExecutionReceiptStatusApplied,
        observation,
    );
    assert_eq!(settled.report.authority, rgnExecutionAuthorityOwned);
    assert_eq!(model.retargets.get(), 1);
    settle_interruption(&session, observation, command.candidate.request.duration);
}

#[test]
fn following_admission_limits() {
    let (probe, _) = retarget_fixture(true);
    let selected = [0];
    let measured = follow_ready(&probe, &following_input(&probe, &selected));
    assert!(measured.controlBytes > 0 && measured.peakInputBytes > 0);
    drop(probe);

    let (session, model) = retarget_fixture(true);
    let input = following_input(&session, &selected);
    for (short, issue) in [
        (
            RgnSessionFollowingInput {
                episode: input.episode + 1,
                ..input
            },
            rgnSessionIssueStale,
        ),
        (
            RgnSessionFollowingInput {
                maximumControlBytes: measured.controlBytes - 1,
                ..input
            },
            rgnSessionIssueMemoryLimit,
        ),
        (
            RgnSessionFollowingInput {
                maximumInputBytes: measured.peakInputBytes - 1,
                ..input
            },
            rgnSessionIssueMemoryLimit,
        ),
        (
            RgnSessionFollowingInput { work: 0, ..input },
            rgnSessionIssueWorkLimit,
        ),
    ] {
        let refused = follow_session(&session, &short);
        assert!(!refused.admission.committed);
        assert_eq!(refused.admission.problem.issue, issue, "{refused:?}");
        assert_eq!(prepared_revision(&session).revision, input.input.revision);
        let mut report: RgnExecutionReport = unsafe { mem::zeroed() };
        assert_eq!(
            unsafe { rgnSessionExecution(session.0, &mut report) },
            rgnExecutionAbsent
        );
        assert_eq!(model.retargets.get(), 0);
    }
    let exact = RgnSessionFollowingInput {
        maximumControlBytes: measured.controlBytes,
        maximumInputBytes: measured.peakInputBytes,
        ..input
    };
    let accepted = follow_ready(&session, &exact);
    assert_eq!(accepted.peakInputBytes, measured.peakInputBytes);
}
