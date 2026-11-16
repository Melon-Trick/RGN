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
}

struct Host {
    observations: Rc<Observation>,
    choice: ffi::RgnSearchProbeChoice,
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

unsafe extern "C" fn retire(state: *mut c_void) {
    // Each call to open transfers one Box to C++, including unsuccessful opens.
    let host = unsafe { Box::from_raw(state.cast::<Host>()) };
    let count = &host.observations.closes;
    count.set(count.get().saturating_add(1));
}

struct Query(NonNull<ffi::RgnSearchProbe>);

impl Query {
    fn open(
        observations: Rc<Observation>,
        choice: ffi::RgnSearchProbeChoice,
        work: u64,
    ) -> (ffi::RgnSearchProbeStatus, Option<Self>) {
        let state = Box::into_raw(Box::new(Host { observations, choice })).cast();
        let host = ffi::RgnSearchProbeHost {
            state,
            create: Some(create),
            retire: Some(retire),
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
        assert_eq!(events.closes.get(), 0);
        drop(query);
        assert_eq!(events.closes.get(), 1);
        println!(
            "search-parity {} {} {} {:.1} {}",
            result.revision.identity,
            result.revision.revision,
            result.pathSize,
            result.cost,
            result.statistics.expansions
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
}
