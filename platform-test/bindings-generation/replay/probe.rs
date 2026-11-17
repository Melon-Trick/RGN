// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
use std::marker::PhantomData;
use std::mem::MaybeUninit;
use std::ptr::NonNull;
use std::rc::Rc;

#[allow(
    dead_code,
    non_camel_case_types,
    non_snake_case,
    non_upper_case_globals
)]
mod raw {
    include!(env!("RGN_REPLAY_BINDINGS"));
}

use raw::*;

const MEMBERS: usize = 2;
const WORK: u64 = 65_536;

struct Probe {
    handle: Option<NonNull<RgnReplayProbe>>,
    confined: PhantomData<Rc<()>>,
}

struct Authority<'a> {
    handle: NonNull<RgnReplayProbeAuthority>,
    owner: PhantomData<&'a Probe>,
}

impl Probe {
    fn new(work: u64) -> Self {
        let handle = NonNull::new(unsafe { rgnReplayProbeCreate(work) }).expect("native fixture");
        Self {
            handle: Some(handle),
            confined: PhantomData,
        }
    }

    fn ptr(&self) -> *mut RgnReplayProbe {
        self.handle.expect("fixture already closed").as_ptr()
    }

    fn authority(&self, member: usize) -> Authority<'_> {
        let address = unsafe { rgnReplayProbeAuthority(self.ptr(), member) };
        Authority {
            handle: NonNull::new(address.cast_mut()).expect("known authority"),
            owner: PhantomData,
        }
    }

    fn members(&self) -> [Authority<'_>; MEMBERS] {
        [self.authority(0), self.authority(1)]
    }

    fn open(
        &self,
        authorities: &[Authority<'_>; MEMBERS],
        progress: &mut [u64],
    ) -> RgnReplayProbeStatus {
        let inputs = borrowed(authorities);
        // Both slices are live for the call. The native probe checks capacity
        // before touching authority state and only writes the route prefix.
        unsafe {
            rgnReplayProbeOpen(
                self.ptr(),
                inputs.as_ptr(),
                inputs.len(),
                progress.as_mut_ptr(),
                progress.len(),
            )
        }
    }

    fn approve(&self, index: usize, authority: &Authority<'_>) -> RgnReplayProbeStatus {
        index
            .try_into()
            .map_or(rgnReplayProbeInvalid, |member| unsafe {
                rgnReplayProbeApprove(self.ptr(), member, authority.handle.as_ptr())
            })
    }

    fn settle(&self, authorities: &[Authority<'_>; MEMBERS]) -> RgnReplayProbeStatus {
        let inputs = borrowed(authorities);
        unsafe { rgnReplayProbeSettle(self.ptr(), inputs.as_ptr(), inputs.len()) }
    }

    fn next(&self) -> usize {
        unsafe { rgnReplayProbeNextSlot(self.ptr()) }
    }

    fn read(&self, index: usize) -> Result<RgnReplayProbeSlot, RgnReplayProbeStatus> {
        let mut output = MaybeUninit::uninit();
        let status = unsafe { rgnReplayProbeReadSlot(self.ptr(), index, output.as_mut_ptr()) };
        if status == rgnReplayProbeReady {
            Ok(unsafe { output.assume_init() })
        } else {
            Err(status)
        }
    }

    fn work(&self) -> u64 {
        unsafe { rgnReplayProbeWork(self.ptr()) }
    }

    fn prepare(&self) {
        assert!(
            unsafe { rgnReplayProbePrepare(self.ptr()) },
            "real commands must be ready"
        );
    }

    fn apply(&self, lose_final_receipt: bool) {
        assert!(
            unsafe { rgnReplayProbeApply(self.ptr(), lose_final_receipt) },
            "atomic host application"
        );
    }

    fn reconcile(&self, original: bool) {
        assert!(
            unsafe { rgnReplayProbeReconcile(self.ptr(), original) },
            "original ledger and exact receipt"
        );
    }

    fn revise(&self) {
        unsafe { rgnReplayProbeRevise(self.ptr()) }
    }

    fn observed(&self, member: usize) -> RgnReplayProbeObserved {
        let mut output = MaybeUninit::uninit();
        assert!(unsafe { rgnReplayProbeObserve(self.ptr(), member, output.as_mut_ptr()) });
        unsafe { output.assume_init() }
    }

    fn try_close(&mut self) -> bool {
        if let Some(handle) = self.handle {
            if !unsafe { rgnReplayProbeDestroy(handle.as_ptr()) } {
                return false;
            }
            self.handle = None;
        }
        true
    }
}

impl Drop for Probe {
    fn drop(&mut self) {
        // This binary owns only isolated test fixtures. Explicit reconciliation
        // is mandatory. A test that abandons a pending effect fails the process.
        if !self.try_close() {
            eprintln!("replay test abandoned a live or unresolved authority");
            std::process::exit(70);
        }
    }
}

fn borrowed(authorities: &[Authority<'_>; MEMBERS]) -> [*const RgnReplayProbeAuthority; MEMBERS] {
    [
        authorities[0].handle.as_ptr(),
        authorities[1].handle.as_ptr(),
    ]
}

#[test]
fn parity() {
    let mut probe = Probe::new(WORK);
    let slot = probe.read(0).unwrap();
    assert_eq!((slot.identity, slot.revision, slot.index), (707, 1, 0));
    assert_eq!(
        (slot.firstProgress, slot.secondProgress, slot.movingMask),
        (0, 0, 3)
    );
    assert_eq!((slot.begin, slot.end), (0.0, 2.0));
    let mut progress = [11, 12, 13];
    assert_eq!(
        probe.open(&probe.members(), &mut progress),
        rgnReplayProbeReady
    );
    assert_eq!(progress, [slot.firstProgress, slot.secondProgress, 13]);
    assert_eq!(probe.next(), 0);
    probe.prepare();
    for (index, authority) in probe.members().iter().enumerate() {
        assert_eq!(probe.approve(index, authority), rgnReplayProbeReady);
        assert_eq!(probe.observed(index).effects, 0);
    }
    probe.apply(false);
    for _ in 0..15 {
        probe.prepare();
        probe.apply(false);
    }
    probe.prepare();
    probe.apply(true);
    probe.revise();
    assert_eq!(
        probe.settle(&probe.members()),
        rgnReplayProbeAwaitingReceipt
    );
    assert!(!probe.try_close(), "unknown receipt keeps same authority");
    let effects = probe.observed(1).effects;
    probe.reconcile(false);
    assert_eq!(
        probe.settle(&probe.members()),
        rgnReplayProbeAwaitingReceipt
    );
    assert_eq!(probe.next(), 0);
    probe.reconcile(true);
    assert_eq!(probe.settle(&probe.members()), rgnReplayProbeCompleted);
    assert_eq!(probe.next(), 1);
    let mut stale = [14, 15];
    assert_eq!(
        probe.open(&probe.members(), &mut stale),
        rgnReplayProbeStale
    );
    assert_eq!(stale, [14, 15]);
    assert_eq!(probe.read(0).unwrap_err(), rgnReplayProbeStale);
    let a = probe.observed(0);
    let b = probe.observed(1);
    assert_eq!(b.effects, effects);
    assert_eq!((a.body, a.time, a.x, a.owned), (1, 2.0, 2.0, false));
    assert_eq!((b.body, b.time, b.x, b.owned), (2, 2.0, -2.0, false));
    assert!(probe.try_close());
    println!(
        "coordination-replay-parity rev={}/{} slot={} time={:.3}-{:.3} progress={},{} moving={} open=READY approve=READY,READY unknown=AWAITING_RECEIPT wrong=AWAITING_RECEIPT close=REFUSED receipt=COMPLETED next=1 stale=STALE arrivals={}:{:.3}:{:.3}:{},{}:{:.3}:{:.3}:{}",
        slot.identity, slot.revision, slot.index, slot.begin, slot.end,
        progress[0], progress[1], slot.movingMask,
        a.body, a.time, a.x, a.effects, b.body, b.time, b.x, b.effects,
    );
}

#[test]
fn ownership() {
    let probe = Probe::new(WORK);
    let other = Probe::new(WORK);
    let mut progress = [18, 19];
    assert_eq!(
        probe.open(&other.members(), &mut progress),
        rgnReplayProbeInvalid
    );
    assert_eq!(progress, [18, 19]);
    let [first, second] = probe.members();
    let swapped = [second, first];
    assert_eq!(probe.open(&swapped, &mut progress), rgnReplayProbeInvalid);
    assert_eq!(progress, [18, 19]);
    assert_eq!(
        probe.open(&probe.members(), &mut progress),
        rgnReplayProbeReady
    );
    assert_eq!(progress, [0, 0]);
    assert_eq!(probe.settle(&swapped), rgnReplayProbeStale);
    assert_eq!(probe.approve(0, &swapped[0]), rgnReplayProbeStale);
    assert_eq!(probe.next(), 0);
}

#[test]
fn credits() {
    let measured = Probe::new(WORK);
    let before = measured.work();
    let mut short_output = [17];
    assert_eq!(
        measured.open(&measured.members(), &mut short_output),
        rgnReplayProbeStateLimit
    );
    assert_eq!(short_output, [17]);
    let inputs = borrowed(&measured.members());
    assert_eq!(
        unsafe {
            rgnReplayProbeOpen(
                measured.ptr(),
                inputs.as_ptr(),
                inputs.len(),
                std::ptr::null_mut(),
                MEMBERS,
            )
        },
        rgnReplayProbeInvalid,
    );
    assert_eq!(measured.work(), before);
    assert_eq!(measured.next(), 0);
    let mut progress = [16, 17];
    assert_eq!(
        measured.open(&measured.members(), &mut progress),
        rgnReplayProbeReady
    );
    let exact = measured.work();
    let full = Probe::new(exact);
    assert_eq!(
        full.open(&full.members(), &mut progress),
        rgnReplayProbeReady
    );
    assert_eq!(full.work(), exact);
    assert_eq!(full.settle(&full.members()), rgnReplayProbeWorkLimit);
    let short = Probe::new(exact - 1);
    progress = [16, 17];
    assert_eq!(
        short.open(&short.members(), &mut progress),
        rgnReplayProbeWorkLimit
    );
    assert_eq!(progress, [16, 17]);
    assert_eq!(short.next(), 0);
    assert_eq!(short.observed(0).effects, 0);
}

#[test]
fn slot_output() {
    let measured = Probe::new(WORK);
    assert!(measured.read(0).is_ok());
    let exact = measured.work();
    let probe = Probe::new(exact - 1);
    let mut unchanged = RgnReplayProbeSlot {
        identity: 7,
        revision: 8,
        index: 9,
        begin: 10.0,
        end: 11.0,
        firstProgress: 12,
        secondProgress: 13,
        movingMask: 14,
    };
    assert_eq!(
        unsafe { rgnReplayProbeReadSlot(probe.ptr(), 0, &mut unchanged) },
        rgnReplayProbeWorkLimit,
    );
    assert_eq!(
        (
            unchanged.identity,
            unchanged.revision,
            unchanged.index,
            unchanged.begin,
            unchanged.end,
            unchanged.firstProgress,
            unchanged.secondProgress,
            unchanged.movingMask
        ),
        (7, 8, 9, 10.0, 11.0, 12, 13, 14),
    );
}
