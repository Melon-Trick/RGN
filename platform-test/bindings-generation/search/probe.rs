// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
use std::cell::Cell;
use std::ffi::c_void;
use std::ptr::NonNull;
use std::rc::Rc;

mod ffi {
    #![allow(dead_code, non_camel_case_types, non_snake_case, non_upper_case_globals)]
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
}

#[derive(Clone, Copy, PartialEq)]
enum Fault {
    None,
    AdvanceAfterDelegate,
    Report,
    CopyAfterReading,
}

struct Host {
    observations: Rc<Observation>,
    choice: ffi::RgnSearchProbeChoice,
    fault: Fault,
}

unsafe extern "C" fn create(
    state: *mut c_void,
    scope: ffi::RgnSearchProbeScope,
    initial: u64,
    limits: ffi::RgnSearchProbeLimits,
) -> ffi::RgnSearchProbeChoice {
    // C++ guarantees the cookie is retained and this factory runs synchronously.
    let host = unsafe { &*state.cast::<Host>() };
    let events = &host.observations;
    events.opens.set(events.opens.get().saturating_add(1));
    events.scope.set(scope);
    let mut credits = 0;
    let live = unsafe { ffi::rgnSearchProbeAvailable(scope, &mut credits) };
    if !live || initial != 0 || limits.maximumStates == 0 {
        return ffi::rgnSearchProbeReject;
    }
    events.remaining.set(Some(credits));
    host.choice
}

unsafe extern "C" fn report(state: *mut c_void, scope: ffi::RgnSearchProbeScope) -> bool {
    let host = unsafe { &*state.cast::<Host>() };
    host.fault != Fault::Report && unsafe { ffi::rgnSearchProbeRun(scope) }
}

unsafe extern "C" fn advance(
    state: *mut c_void,
    scope: ffi::RgnSearchProbeScope,
    _max_expansions: u64,
) -> bool {
    let host = unsafe { &*state.cast::<Host>() };
    let count = &host.observations.advances;
    count.set(count.get().saturating_add(1));
    let ran = unsafe { ffi::rgnSearchProbeRun(scope) };
    ran && host.fault != Fault::AdvanceAfterDelegate
}

unsafe extern "C" fn cancel(state: *mut c_void, scope: ffi::RgnSearchProbeScope) -> bool {
    let host = unsafe { &*state.cast::<Host>() };
    let count = &host.observations.cancellations;
    count.set(count.get().saturating_add(1));
    unsafe { ffi::rgnSearchProbeRun(scope) }
}

unsafe extern "C" fn copy_path(
    state: *mut c_void,
    scope: ffi::RgnSearchProbeScope,
    capacity: usize,
) -> bool {
    let host = unsafe { &*state.cast::<Host>() };
    let events = &host.observations;
    events.copies.set(events.copies.get().saturating_add(1));
    events.copy_scope.set(scope);
    if !unsafe { ffi::rgnSearchProbeRun(scope) } {
        return false;
    }
    let mut first = step(u64::MAX);
    let read = capacity != 0 && unsafe { ffi::rgnSearchProbeReadStep(scope, 0, &mut first) };
    events.saw_first_step.set(read && first.state.value == 0 && !first.action.present);
    // Even a faulty host cannot run the same operation and debit the path twice.
    if unsafe { ffi::rgnSearchProbeRun(scope) } {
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

struct Query(NonNull<ffi::RgnSearchProbe>);

fn step(state: u64) -> ffi::RgnSearchProbeStep {
    ffi::RgnSearchProbeStep {
        state: ffi::RgnSearchProbeState { value: state },
        action: ffi::RgnSearchProbeOptionalAction {
            present: false,
            value: ffi::RgnSearchProbeAction { value: 0 },
        },
        cost: 0.0,
    }
}

impl Query {
    fn open(
        observations: Rc<Observation>,
        choice: ffi::RgnSearchProbeChoice,
        work: u64,
    ) -> (ffi::RgnSearchProbeStatus, Option<Self>) {
        Self::open_with_fault(observations, choice, work, Fault::None)
    }

    fn open_with_fault(
        observations: Rc<Observation>,
        choice: ffi::RgnSearchProbeChoice,
        work: u64,
        fault: Fault,
    ) -> (ffi::RgnSearchProbeStatus, Option<Self>) {
        let state = Box::into_raw(Box::new(Host { observations, choice, fault })).cast();
        let host = ffi::RgnSearchProbeHost {
            state,
            create: Some(create),
            retire: Some(retire),
            report: Some(report),
            advance: Some(advance),
            cancel: Some(cancel),
            copyPath: Some(copy_path),
        };
        let limits = ffi::RgnSearchProbeLimits {
            maximumStates: 16,
            maximumQueuedEntries: 16,
            maximumBytes: 65_536,
        };
        let opened = unsafe { ffi::rgnSearchProbeOpen(host, limits, work) };
        (opened.status, NonNull::new(opened.query).map(Self))
    }

    fn advance(&mut self, slice: u64) -> ffi::RgnSearchProbeReport {
        unsafe { ffi::rgnSearchProbeAdvance(self.0.as_ptr(), slice) }
    }

    fn report(&self) -> ffi::RgnSearchProbeReport {
        unsafe { ffi::rgnSearchProbeReportQuery(self.0.as_ptr()) }
    }

    fn cancel(&mut self) {
        unsafe { ffi::rgnSearchProbeCancel(self.0.as_ptr()) }
    }

    fn copy(&mut self, output: &mut [ffi::RgnSearchProbeStep]) -> ffi::RgnSearchProbeCopyStatus {
        unsafe { ffi::rgnSearchProbeCopyPath(self.0.as_ptr(), output.as_mut_ptr(), output.len()) }
    }
}

impl Drop for Query {
    fn drop(&mut self) {
        unsafe { ffi::rgnSearchProbeRelease(self.0.as_ptr()) }
    }
}

#[test]
fn parity() {
    for choice in [ffi::rgnSearchProbeUseAStar, ffi::rgnSearchProbeUseDijkstra] {
        let events = Rc::new(Observation::default());
        let (status, query) = Query::open(events.clone(), choice, 128);
        assert_eq!(status, ffi::rgnSearchProbeInProgress);
        let mut query = query.unwrap();
        assert_eq!(events.opens.get(), 1);
        let result = query.advance(8);
        assert_eq!(result.status, ffi::rgnSearchProbeFound);
        assert_eq!((result.revision.identity, result.revision.revision), (71, 1));
        assert_eq!((result.pathSize, result.cost), (2, 2.0));
        assert_eq!(result.statistics.expansions, 1);
        let mut path = [step(61); 2];
        assert_eq!(query.copy(&mut path), ffi::rgnSearchProbeCopyCopied);
        assert_eq!((path[0].state.value, path[1].state.value), (0, u64::MAX));
        assert!(!path[0].action.present && path[1].action.present);
        assert_eq!((path[1].action.value.value, path[1].cost), (u64::MAX - 1, 2.0));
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
    let (_, query) = Query::open(events.clone(), ffi::rgnSearchProbeUseAStar, 128);
    let query = query.unwrap();
    assert_eq!(events.remaining.get(), Some(127));
    assert_ne!(events.scope.get(), 0);
    let mut sentinel = 61;
    assert!(!unsafe { ffi::rgnSearchProbeAvailable(events.scope.get(), &mut sentinel) });
    assert_eq!(sentinel, 61);
    drop(query);
    assert!(!unsafe { ffi::rgnSearchProbeAvailable(events.scope.get(), &mut sentinel) });
}

#[test]
fn credits() {
    let events = Rc::new(Observation::default());
    let (status, refused) = Query::open(events.clone(), ffi::rgnSearchProbeUseAStar, 0);
    assert_eq!(status, ffi::rgnSearchProbeWorkLimit);
    assert!(refused.is_none());
    assert_eq!((events.opens.get(), events.closes.get()), (0, 1));
    let (_, query) = Query::open(events.clone(), ffi::rgnSearchProbeUseAStar, 1);
    // The host call fits exactly. The selected native query has no credits left.
    assert_eq!(events.remaining.get(), Some(0));
    assert_eq!(query.unwrap().advance(8).status, ffi::rgnSearchProbeWorkLimit);
    assert_eq!((events.opens.get(), events.closes.get()), (1, 2));
}

#[test]
fn host_error() {
    let events = Rc::new(Observation::default());
    let (status, query) = Query::open(events.clone(), ffi::rgnSearchProbeReject, 128);
    assert_eq!(status, ffi::rgnSearchProbeCallbackFailure);
    assert!(query.is_none());
    assert_eq!((events.opens.get(), events.closes.get()), (1, 1));
    let mut sentinel = 61;
    assert!(!unsafe { ffi::rgnSearchProbeAvailable(events.scope.get(), &mut sentinel) });
    assert_eq!(sentinel, 61);

    let events = Rc::new(Observation::default());
    let (status, query) = Query::open_with_fault(
        events.clone(), ffi::rgnSearchProbeUseAStar, 128, Fault::Report,
    );
    assert_eq!(status, ffi::rgnSearchProbeCallbackFailure);
    assert!(query.is_none());
    assert_eq!((events.opens.get(), events.closes.get()), (1, 1));

    let events = Rc::new(Observation::default());
    let (_, query) = Query::open_with_fault(
        events.clone(), ffi::rgnSearchProbeUseAStar, 128, Fault::AdvanceAfterDelegate,
    );
    let mut query = query.unwrap();
    let failed = query.advance(8);
    assert_eq!(failed.status, ffi::rgnSearchProbeCallbackFailure);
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
    let (_, query) = Query::open(events.clone(), ffi::rgnSearchProbeUseDijkstra, 128);
    let mut query = query.unwrap();
    let work = query.advance(8).statistics.work;
    let mut output = [step(61); 3];
    assert_eq!(query.copy(&mut output[..1]), ffi::rgnSearchProbeCopyBufferTooSmall);
    assert_eq!(output[0].state.value, 61);
    assert_eq!(query.report().statistics.work, work);
    assert_eq!(events.copies.get(), 0);
    assert_eq!(query.copy(&mut output), ffi::rgnSearchProbeCopyCopied);
    assert_eq!(output[2].state.value, 61);
    assert_eq!(query.report().statistics.work, work + 2);
    assert!(events.saw_first_step.get());
    assert!(!unsafe { ffi::rgnSearchProbeReadStep(events.copy_scope.get(), 0, &mut output[2]) });
    assert_eq!(output[2].state.value, 61);

    for (remaining, expected) in [(1, ffi::rgnSearchProbeCopyWorkLimit),
                                  (2, ffi::rgnSearchProbeCopyCopied)] {
        let events = Rc::new(Observation::default());
        let (_, query) = Query::open(events, ffi::rgnSearchProbeUseDijkstra, work + remaining);
        let mut query = query.unwrap();
        assert_eq!(query.advance(8).status, ffi::rgnSearchProbeFound);
        let mut limited = [step(61); 2];
        assert_eq!(query.copy(&mut limited), expected);
        assert_eq!(limited[0].state.value, if remaining == 1 { 61 } else { 0 });
        assert_eq!(limited[1].state.value, if remaining == 1 { 61 } else { u64::MAX });
    }

    let events = Rc::new(Observation::default());
    let (_, query) = Query::open_with_fault(
        events.clone(), ffi::rgnSearchProbeUseDijkstra, 128, Fault::CopyAfterReading,
    );
    let mut query = query.unwrap();
    let found = query.advance(8);
    let mut refused = [step(61); 2];
    assert_eq!(query.copy(&mut refused), ffi::rgnSearchProbeCopyNotReady);
    assert_eq!((refused[0].state.value, refused[1].state.value), (61, 61));
    assert!(events.saw_first_step.get());
    let failure = query.report();
    assert_eq!(failure.status, ffi::rgnSearchProbeCallbackFailure);
    assert_eq!(failure.statistics.work, found.statistics.work + 2);
    drop(query);
    assert_eq!(events.closes.get(), 1);
}

#[test]
fn query_cancel() {
    let events = Rc::new(Observation::default());
    let (_, query) = Query::open(events.clone(), ffi::rgnSearchProbeUseAStar, 128);
    let mut query = query.unwrap();
    query.cancel();
    let cancelled = query.report();
    assert_eq!(cancelled.status, ffi::rgnSearchProbeCancelled);
    assert_eq!(events.cancellations.get(), 1);
    let mut output = [step(61); 2];
    assert_eq!(query.copy(&mut output), ffi::rgnSearchProbeCopyNotReady);
    assert_eq!(output[0].state.value, 61);
    assert_eq!(query.report().statistics.work, cancelled.statistics.work);
    assert_eq!(events.copies.get(), 0);
    drop(query);
    assert_eq!(events.closes.get(), 1);
}
