// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
use std::cell::Cell;
use std::ffi::c_void;
use std::ptr::NonNull;
use std::rc::Rc;

mod ffi {
    #![allow(
        dead_code,
        non_camel_case_types,
        non_snake_case,
        non_upper_case_globals
    )]
    include!(env!("RGN_SEARCH_BINDINGS"));
}

#[derive(Default)]
struct Observation {
    opens: Cell<usize>,
    closes: Cell<usize>,
    scope: Cell<u64>,
    remaining: Cell<Option<u64>>,
    advances: Cell<usize>,
    cancellations: Cell<usize>,
    copies: Cell<usize>,
    copy_scope: Cell<u64>,
    saw_first_step: Cell<bool>,
    source_scope: Cell<u64>,
    operation_scope: Cell<u64>,
    nested_scopes_isolated: Cell<bool>,
    query: Cell<*mut ffi::RgnSearchHandle>,
    reentrant_access_refused: Cell<bool>,
    foreign_scope_refused: Cell<bool>,
}

#[derive(Clone, Copy, PartialEq)]
enum Fault {
    None,
    AdvanceAfterDelegate,
    Report,
    CopyAfterReading,
}

#[derive(Clone, Copy)]
struct Graph {
    initial: u64,
    goal: u64,
    identity: u64,
    revision: u64,
    cost: f64,
    edge: bool,
    via: Option<u64>,
    exhaustion: ffi::RgnSearchSourceStatus,
    source_work: u64,
    observe_operations: bool,
}

impl Default for Graph {
    fn default() -> Self {
        Self {
            initial: 0,
            goal: u64::MAX,
            identity: 71,
            revision: 1,
            cost: 2.0,
            edge: true,
            via: None,
            exhaustion: ffi::rgnSearchSourceReady,
            source_work: 0,
            observe_operations: true,
        }
    }
}

struct Host {
    observations: Rc<Observation>,
    choice: ffi::RgnSearchChoice,
    fault: Fault,
    graph: Graph,
}

unsafe extern "C" fn create(
    state: *mut c_void,
    scope: ffi::RgnSearchScope,
    initial: ffi::RgnSearchState,
    limits: ffi::RgnSearchLimits,
) -> ffi::RgnSearchChoice {
    // C++ guarantees the cookie is retained and this factory runs synchronously.
    let host = unsafe { &*state.cast::<Host>() };
    let events = &host.observations;
    events.opens.set(events.opens.get().saturating_add(1));
    events.scope.set(scope);
    let mut credits = 0;
    let live = unsafe { ffi::rgnSearchAvailable(scope, &mut credits) };
    if !live || initial.value != host.graph.initial || limits.maximumStates == 0 {
        return ffi::rgnSearchReject;
    }
    events.remaining.set(Some(credits));
    host.choice
}

unsafe extern "C" fn evaluate(
    state: *mut c_void,
    scope: ffi::RgnSearchScope,
    vertex: ffi::RgnSearchState,
) -> ffi::RgnSearchEvaluation {
    let host = unsafe { &*state.cast::<Host>() };
    let events = &host.observations;
    events.source_scope.set(scope);
    let mut remaining = 0;
    let parent = events.operation_scope.get();
    let isolated = unsafe {
        ffi::rgnSearchAvailable(scope, &mut remaining)
            && !ffi::rgnSearchRun(scope)
            && !ffi::rgnSearchAvailable(parent, &mut remaining)
    };
    events.nested_scopes_isolated.set(isolated);
    let query = events.query.get();
    if !query.is_null() {
        let refused =
            unsafe { ffi::rgnSearchReportQuery(query) }.status == ffi::rgnSearchInvalidSource;
        unsafe { ffi::rgnSearchRelease(query) };
        events
            .reentrant_access_refused
            .set(refused && events.closes.get() == 0);
        let check = std::thread::Builder::new().spawn(move || {
            let mut remaining = 61;
            !unsafe { ffi::rgnSearchAvailable(scope, &mut remaining) } && remaining == 61
        });
        let refused = check
            .ok()
            .and_then(|thread| thread.join().ok())
            .unwrap_or(false);
        events.foreign_scope_refused.set(refused);
    }
    // The bridge must surface a failed grant even if a callback returns Ready.
    if host.graph.source_work != 0 {
        unsafe { ffi::rgnSearchConsume(scope, host.graph.source_work) };
    }
    ffi::RgnSearchEvaluation {
        status: ffi::rgnSearchSourceReady,
        goal: vertex.value == host.graph.goal,
        heuristic: 0.0,
    }
}

unsafe extern "C" fn expand(
    state: *mut c_void,
    scope: ffi::RgnSearchScope,
    vertex: ffi::RgnSearchState,
) -> ffi::RgnSearchSourceStatus {
    let host = unsafe { &*state.cast::<Host>() };
    let offer = |target, cost| {
        let transition = ffi::RgnSearchTransition {
            target: ffi::RgnSearchState { value: target },
            action: ffi::RgnSearchAction {
                value: u64::MAX - 1,
            },
            cost,
            priority: 0,
        };
        unsafe { ffi::rgnSearchOffer(scope, transition) }
    };
    let graph = &host.graph;
    if graph.edge && vertex.value == graph.initial {
        if !offer(graph.goal, graph.cost) {
            // Deliberately return Ready. The delegate's refusal must survive.
            return ffi::rgnSearchSourceReady;
        }
        if let Some(via) = graph.via {
            offer(via, 1.0);
        }
    } else if graph.via == Some(vertex.value) {
        offer(graph.goal, 1.0);
    }
    ffi::rgnSearchSourceReady
}

unsafe extern "C" fn report(state: *mut c_void, scope: ffi::RgnSearchScope) -> bool {
    let host = unsafe { &*state.cast::<Host>() };
    host.fault != Fault::Report && unsafe { ffi::rgnSearchRun(scope) }
}

unsafe extern "C" fn advance(
    state: *mut c_void,
    scope: ffi::RgnSearchScope,
    _max_expansions: u64,
) -> bool {
    let host = unsafe { &*state.cast::<Host>() };
    let count = &host.observations.advances;
    count.set(count.get().saturating_add(1));
    host.observations.operation_scope.set(scope);
    let ran = unsafe { ffi::rgnSearchRun(scope) };
    let mut remaining = 0;
    let restored = unsafe { ffi::rgnSearchAvailable(scope, &mut remaining) };
    ran && restored && host.fault != Fault::AdvanceAfterDelegate
}

unsafe extern "C" fn cancel(state: *mut c_void, scope: ffi::RgnSearchScope) -> bool {
    let host = unsafe { &*state.cast::<Host>() };
    let count = &host.observations.cancellations;
    count.set(count.get().saturating_add(1));
    unsafe { ffi::rgnSearchRun(scope) }
}

unsafe extern "C" fn copy_path(
    state: *mut c_void,
    scope: ffi::RgnSearchScope,
    capacity: usize,
) -> bool {
    let host = unsafe { &*state.cast::<Host>() };
    let events = &host.observations;
    events.copies.set(events.copies.get().saturating_add(1));
    events.copy_scope.set(scope);
    if !unsafe { ffi::rgnSearchRun(scope) } {
        return false;
    }
    let mut first = step(u64::MAX);
    let read = capacity != 0 && unsafe { ffi::rgnSearchReadStep(scope, 0, &mut first) };
    events
        .saw_first_step
        .set(read && first.state.value == host.graph.initial && !first.action.present);
    // Even a faulty host cannot run the same operation and debit the path twice.
    if unsafe { ffi::rgnSearchRun(scope) } {
        return false;
    }
    host.fault != Fault::CopyAfterReading
}

unsafe extern "C" fn retire(state: *mut c_void) {
    // Each call to open transfers one Box to C++, including unsuccessful opens.
    let host = unsafe { Box::from_raw(state.cast::<Host>()) };
    let count = &host.observations.closes;
    count.set(count.get().saturating_add(1));
}

struct Query(NonNull<ffi::RgnSearchHandle>);

fn step(state: u64) -> ffi::RgnSearchStep {
    ffi::RgnSearchStep {
        state: ffi::RgnSearchState { value: state },
        action: ffi::RgnSearchOptionalAction {
            present: false,
            value: ffi::RgnSearchAction { value: 0 },
        },
        cost: 0.0,
    }
}

impl Query {
    fn open(
        observations: Rc<Observation>,
        choice: ffi::RgnSearchChoice,
        work: u64,
    ) -> (ffi::RgnSearchStatus, Option<Self>) {
        Self::open_with_fault(observations, choice, work, Fault::None)
    }

    fn open_with_fault(
        observations: Rc<Observation>,
        choice: ffi::RgnSearchChoice,
        work: u64,
        fault: Fault,
    ) -> (ffi::RgnSearchStatus, Option<Self>) {
        Self::open_graph(
            observations,
            choice,
            work,
            fault,
            Graph::default(),
            unsafe { ffi::rgnSearchHandleBytes() },
        )
    }

    fn open_graph(
        observations: Rc<Observation>,
        choice: ffi::RgnSearchChoice,
        work: u64,
        fault: Fault,
        graph: Graph,
        handle_bytes: usize,
    ) -> (ffi::RgnSearchStatus, Option<Self>) {
        assert!(matches_contract(ffi::rgnSearchAbiFingerprintValue));
        let state = Box::into_raw(Box::new(Host {
            observations,
            choice,
            fault,
            graph,
        }))
        .cast();
        let host = ffi::RgnSearchHost {
            state,
            create: Some(create),
            retire: Some(retire),
            revision: ffi::RgnSearchRevision {
                identity: graph.identity,
                revision: graph.revision,
            },
            exhaustion: graph.exhaustion,
            evaluate: Some(evaluate),
            expand: Some(expand),
            report: graph.observe_operations.then_some(report),
            advance: graph.observe_operations.then_some(advance),
            cancel: graph.observe_operations.then_some(cancel),
            copyPath: graph.observe_operations.then_some(copy_path),
        };
        let limits = ffi::RgnSearchLimits {
            maximumStates: 16,
            maximumQueuedEntries: 16,
            maximumBytes: 65_536,
        };
        let initial = ffi::RgnSearchState {
            value: graph.initial,
        };
        let opened = unsafe { ffi::rgnSearchOpen(host, initial, limits, handle_bytes, work) };
        (opened.status, NonNull::new(opened.query).map(Self))
    }

    fn advance(&mut self, slice: u64) -> ffi::RgnSearchReport {
        unsafe { ffi::rgnSearchAdvance(self.0.as_ptr(), slice) }
    }

    fn report(&self) -> ffi::RgnSearchReport {
        unsafe { ffi::rgnSearchReportQuery(self.0.as_ptr()) }
    }

    fn cancel(&mut self) {
        unsafe { ffi::rgnSearchCancel(self.0.as_ptr()) }
    }

    fn copy(&mut self, output: &mut [ffi::RgnSearchStep]) -> ffi::RgnSearchCopyStatus {
        unsafe { ffi::rgnSearchCopyPath(self.0.as_ptr(), output.as_mut_ptr(), output.len()) }
    }
}

impl Drop for Query {
    fn drop(&mut self) {
        unsafe { ffi::rgnSearchRelease(self.0.as_ptr()) }
    }
}

fn matches_contract(expected: u64) -> bool {
    unsafe { ffi::rgnSearchAbiFingerprint() == expected }
}

#[test]
fn rejects_foreign_contract() {
    assert!(matches_contract(ffi::rgnSearchAbiFingerprintValue));
    assert!(!matches_contract(ffi::rgnSearchAbiFingerprintValue ^ 1));
}

#[test]
fn parity() {
    for choice in [ffi::rgnSearchUseAStar, ffi::rgnSearchUseDijkstra] {
        let events = Rc::new(Observation::default());
        let (status, query) = Query::open(events.clone(), choice, 128);
        assert_eq!(status, ffi::rgnSearchInProgress);
        let mut query = query.unwrap();
        assert_eq!(events.opens.get(), 1);
        let result = query.advance(8);
        assert_eq!(result.status, ffi::rgnSearchFound);
        assert_eq!(
            (result.revision.identity, result.revision.revision),
            (71, 1)
        );
        assert_eq!((result.pathSize, result.cost), (2, 2.0));
        assert_eq!(result.statistics.expansions, 1);
        let mut path = [step(61); 2];
        assert_eq!(query.copy(&mut path), ffi::rgnSearchCopyCopied);
        assert_eq!((path[0].state.value, path[1].state.value), (0, u64::MAX));
        assert!(!path[0].action.present && path[1].action.present);
        assert_eq!(
            (path[1].action.value.value, path[1].cost),
            (u64::MAX - 1, 2.0)
        );
        assert_eq!(events.closes.get(), 0);
        drop(query);
        assert_eq!(events.closes.get(), 1);
        println!(
            "search-parity {} {} {} {:.1} {} {} {} {}",
            result.revision.identity,
            result.revision.revision,
            result.pathSize,
            result.cost,
            result.statistics.expansions,
            path[0].state.value,
            path[1].state.value,
            path[1].action.value.value
        );
    }
}

#[test]
fn scope_expiration() {
    let events = Rc::new(Observation::default());
    let (_, query) = Query::open(events.clone(), ffi::rgnSearchUseAStar, 128);
    let mut query = query.unwrap();
    assert_eq!(events.remaining.get(), Some(127));
    assert_ne!(events.scope.get(), 0);
    let mut sentinel = 61;
    assert!(!unsafe { ffi::rgnSearchAvailable(events.scope.get(), &mut sentinel) });
    assert_eq!(sentinel, 61);
    events.query.set(query.0.as_ptr());
    assert_eq!(query.advance(8).status, ffi::rgnSearchFound);
    assert!(events.nested_scopes_isolated.get());
    assert!(events.reentrant_access_refused.get());
    assert!(events.foreign_scope_refused.get());
    let scope = events.source_scope.get();
    assert_ne!(scope, 0);
    assert!(!unsafe { ffi::rgnSearchAvailable(scope, &mut sentinel) });
    assert_eq!(sentinel, 61);
    drop(query);
    assert_eq!(events.closes.get(), 1);
    assert!(!unsafe { ffi::rgnSearchAvailable(events.scope.get(), &mut sentinel) });
}

#[test]
fn credits() {
    let events = Rc::new(Observation::default());
    let (status, refused) = Query::open_graph(
        events.clone(),
        ffi::rgnSearchUseAStar,
        128,
        Fault::None,
        Graph::default(),
        unsafe { ffi::rgnSearchHandleBytes() } - 1,
    );
    assert_eq!(status, ffi::rgnSearchMemoryLimit);
    assert!(refused.is_none());
    assert_eq!((events.opens.get(), events.closes.get()), (0, 1));

    let events = Rc::new(Observation::default());
    let (status, refused) = Query::open(events.clone(), ffi::rgnSearchUseAStar, 0);
    assert_eq!(status, ffi::rgnSearchWorkLimit);
    assert!(refused.is_none());
    assert_eq!((events.opens.get(), events.closes.get()), (0, 1));
    let (_, query) = Query::open(events.clone(), ffi::rgnSearchUseAStar, 1);
    // The host call fits exactly. The selected native query has no credits left.
    assert_eq!(events.remaining.get(), Some(0));
    assert_eq!(query.unwrap().advance(8).status, ffi::rgnSearchWorkLimit);
    assert_eq!((events.opens.get(), events.closes.get()), (1, 2));
}

#[test]
fn host_error() {
    let events = Rc::new(Observation::default());
    let (status, query) = Query::open(events.clone(), ffi::rgnSearchReject, 128);
    assert_eq!(status, ffi::rgnSearchCallbackFailure);
    assert!(query.is_none());
    assert_eq!((events.opens.get(), events.closes.get()), (1, 1));
    let mut sentinel = 61;
    assert!(!unsafe { ffi::rgnSearchAvailable(events.scope.get(), &mut sentinel) });
    assert_eq!(sentinel, 61);

    let events = Rc::new(Observation::default());
    let (status, query) =
        Query::open_with_fault(events.clone(), ffi::rgnSearchUseAStar, 128, Fault::Report);
    assert_eq!(status, ffi::rgnSearchCallbackFailure);
    assert!(query.is_none());
    assert_eq!((events.opens.get(), events.closes.get()), (1, 1));

    let events = Rc::new(Observation::default());
    let (_, query) = Query::open_with_fault(
        events.clone(),
        ffi::rgnSearchUseAStar,
        128,
        Fault::AdvanceAfterDelegate,
    );
    let mut query = query.unwrap();
    let failed = query.advance(8);
    assert_eq!(failed.status, ffi::rgnSearchCallbackFailure);
    assert_eq!(failed.statistics.expansions, 1);
    assert_eq!(failed.pathSize, 0);
    assert_eq!(query.advance(8).status, failed.status);
    assert_eq!(query.report().statistics.work, failed.statistics.work);
    assert_eq!(events.advances.get(), 1);
    drop(query);
    assert_eq!(events.closes.get(), 1);
}

#[test]
fn copy_transaction() {
    let events = Rc::new(Observation::default());
    let (_, query) = Query::open(events.clone(), ffi::rgnSearchUseDijkstra, 128);
    let mut query = query.unwrap();
    let work = query.advance(8).statistics.work;
    let mut output = [step(61); 3];
    assert_eq!(
        query.copy(&mut output[..1]),
        ffi::rgnSearchCopyBufferTooSmall
    );
    assert_eq!(output[0].state.value, 61);
    assert_eq!(query.report().statistics.work, work);
    assert_eq!(events.copies.get(), 0);
    assert_eq!(query.copy(&mut output), ffi::rgnSearchCopyCopied);
    assert_eq!(output[2].state.value, 61);
    assert_eq!(query.report().statistics.work, work + 2);
    assert!(events.saw_first_step.get());
    assert!(!unsafe { ffi::rgnSearchReadStep(events.copy_scope.get(), 0, &mut output[2]) });
    assert_eq!(output[2].state.value, 61);

    for (remaining, expected) in [
        (1, ffi::rgnSearchCopyWorkLimit),
        (2, ffi::rgnSearchCopyCopied),
    ] {
        let events = Rc::new(Observation::default());
        let (_, query) = Query::open(events, ffi::rgnSearchUseDijkstra, work + remaining);
        let mut query = query.unwrap();
        assert_eq!(query.advance(8).status, ffi::rgnSearchFound);
        let mut limited = [step(61); 2];
        assert_eq!(query.copy(&mut limited), expected);
        assert_eq!(limited[0].state.value, if remaining == 1 { 61 } else { 0 });
        assert_eq!(
            limited[1].state.value,
            if remaining == 1 { 61 } else { u64::MAX }
        );
    }

    let events = Rc::new(Observation::default());
    let (_, query) = Query::open_with_fault(
        events.clone(),
        ffi::rgnSearchUseDijkstra,
        128,
        Fault::CopyAfterReading,
    );
    let mut query = query.unwrap();
    let found = query.advance(8);
    let mut refused = [step(61); 2];
    assert_eq!(query.copy(&mut refused), ffi::rgnSearchCopyNotReady);
    assert_eq!((refused[0].state.value, refused[1].state.value), (61, 61));
    assert!(events.saw_first_step.get());
    let failure = query.report();
    assert_eq!(failure.status, ffi::rgnSearchCallbackFailure);
    assert_eq!(failure.statistics.work, found.statistics.work + 2);
    drop(query);
    assert_eq!(events.closes.get(), 1);
}

#[test]
fn query_cancel() {
    let events = Rc::new(Observation::default());
    let (_, query) = Query::open(events.clone(), ffi::rgnSearchUseAStar, 128);
    let mut query = query.unwrap();
    query.cancel();
    let cancelled = query.report();
    assert_eq!(cancelled.status, ffi::rgnSearchCancelled);
    assert_eq!(events.cancellations.get(), 1);
    let mut output = [step(61); 2];
    assert_eq!(query.copy(&mut output), ffi::rgnSearchCopyNotReady);
    assert_eq!(output[0].state.value, 61);
    assert_eq!(query.report().statistics.work, cancelled.statistics.work);
    assert_eq!(events.copies.get(), 0);
    drop(query);
    assert_eq!(events.closes.get(), 1);
}

#[test]
fn source_contract() {
    for (edge, exhaustion, expected) in [
        (true, ffi::rgnSearchSourceMissingData, ffi::rgnSearchFound),
        (false, ffi::rgnSearchSourceReady, ffi::rgnSearchNoPath),
        (
            false,
            ffi::rgnSearchSourceMissingData,
            ffi::rgnSearchMissingData,
        ),
        (false, u32::MAX, ffi::rgnSearchInvalidSource),
    ] {
        let graph = Graph {
            initial: 37,
            goal: 99,
            identity: 92,
            revision: 5,
            cost: 3.25,
            edge,
            exhaustion,
            observe_operations: false,
            ..Graph::default()
        };
        let (_, query) = Query::open_graph(
            Rc::new(Observation::default()),
            ffi::rgnSearchUseAStar,
            128,
            Fault::None,
            graph,
            unsafe { ffi::rgnSearchHandleBytes() },
        );
        let mut query = query.unwrap();
        let result = query.advance(8);
        assert_eq!(result.status, expected);
        assert_eq!(
            (result.revision.identity, result.revision.revision),
            (92, 5)
        );
        if edge {
            let mut path = [step(61); 2];
            assert_eq!(query.copy(&mut path), ffi::rgnSearchCopyCopied);
            assert_eq!(
                (path[0].state.value, path[1].state.value, result.cost),
                (37, 99, 3.25)
            );
        }
    }
    let graph = Graph {
        initial: 37,
        goal: 99,
        via: Some(42),
        cost: 3.25,
        observe_operations: false,
        ..Graph::default()
    };
    let (_, query) = Query::open_graph(
        Rc::new(Observation::default()),
        ffi::rgnSearchUseDijkstra,
        128,
        Fault::None,
        graph,
        unsafe { ffi::rgnSearchHandleBytes() },
    );
    let mut query = query.unwrap();
    assert_eq!(query.advance(8).cost, 2.0);
    let mut path = [step(61); 3];
    assert_eq!(query.copy(&mut path), ffi::rgnSearchCopyCopied);
    assert_eq!(path.map(|step| step.state.value), [37, 42, 99]);

    let graph = Graph {
        source_work: 128,
        ..Graph::default()
    };
    let (_, query) = Query::open_graph(
        Rc::new(Observation::default()),
        ffi::rgnSearchUseAStar,
        128,
        Fault::None,
        graph,
        unsafe { ffi::rgnSearchHandleBytes() },
    );
    assert_eq!(query.unwrap().advance(8).status, ffi::rgnSearchWorkLimit);
}
