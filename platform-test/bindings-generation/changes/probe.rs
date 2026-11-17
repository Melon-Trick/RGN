// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
use std::ptr::NonNull;

mod ffi {
    #![allow(
        dead_code,
        non_camel_case_types,
        non_snake_case,
        non_upper_case_globals
    )]
    include!(env!("RGN_CHANGE_BINDINGS"));
}

struct Changes(NonNull<ffi::RgnChangeHandle>);

fn verify_contract(expected: u64) -> Result<(), u64> {
    // The bootstrap call crosses FFI with a fixed scalar signature.
    let installed = unsafe { ffi::rgnChangeAbiFingerprint() };
    if installed == expected {
        Ok(())
    } else {
        Err(installed)
    }
}

impl Changes {
    fn create(
        from: ffi::RgnChangeRevision,
        to: ffi::RgnChangeRevision,
        ids: &[u64],
        limits: ffi::RgnChangeLimits,
        input_bytes: usize,
        handle_bytes: usize,
        work: u64,
    ) -> Result<Self, ffi::RgnChangeBuildStatus> {
        // Slice holds count readable IDs for the call. The result owns its directory.
        let result = unsafe {
            ffi::rgnChangeCreate(
                from,
                to,
                ids.as_ptr(),
                ids.len(),
                limits,
                input_bytes,
                handle_bytes,
                work,
            )
        };
        let owner = NonNull::new(result.handle).map(Self);
        if result.status == ffi::rgnChangeBuildReady {
            return Ok(owner.expect("ready publishes an owner"));
        }
        assert!(owner.is_none(), "refusal publishes no owner");
        Err(result.status)
    }

    fn share(&self, maximum_handle_bytes: usize) -> Option<Self> {
        // The native call publishes a separately releasable handle.
        NonNull::new(unsafe { ffi::rgnChangeShare(self.0.as_ptr(), maximum_handle_bytes) })
            .map(Self)
    }

    fn inspect(&self) -> ffi::RgnChangeInfo {
        // The return contains only copied values.
        unsafe { ffi::rgnChangeInspect(self.0.as_ptr()) }
    }

    fn read(
        &self,
        begin: ffi::RgnChangeIndex,
        count: ffi::RgnChangeCount,
        work: u64,
        output: &mut [u64],
    ) -> ffi::RgnChangeRead {
        // The owner is live and the slice supplies exactly its writable capacity.
        unsafe {
            ffi::rgnChangeRead(
                self.0.as_ptr(),
                begin,
                count,
                work,
                output.as_mut_ptr(),
                output.len(),
            )
        }
    }
}

impl Drop for Changes {
    fn drop(&mut self) {
        // Each successful create or share transfers one handle to this owner.
        unsafe { ffi::rgnChangeRelease(self.0.as_ptr()) }
    }
}

#[test]
fn parity() {
    verify_contract(ffi::rgnChangeAbiFingerprintValue).expect("installed C contract matches");
    let high = 1u64 << 63;
    let from = ffi::RgnChangeRevision {
        identity: high + 71,
        revision: 1,
    };
    let to = ffi::RgnChangeRevision {
        revision: 2,
        ..from
    };
    let ids = [u64::MAX, 9, 0, high, 9];
    let limits = ffi::RgnChangeLimits {
        maximumInputStates: ids.len(),
        maximumBytes: 16_384,
    };
    let bytes = unsafe { ffi::rgnChangeHandleBytes() };
    let input_bytes = std::mem::size_of_val(&ids);
    assert!(matches!(
        Changes::create(from, to, &ids, limits, input_bytes - 1, bytes, 10_000),
        Err(ffi::rgnChangeBuildMemoryLimit)
    ));
    let original = Changes::create(from, to, &ids, limits, input_bytes, bytes, 10_000).unwrap();
    assert!(original.share(bytes - 1).is_none());
    let changes = original.share(bytes).unwrap();
    drop(original);

    let info = changes.inspect();
    assert_eq!(
        (info.from.identity, info.from.revision, info.to.revision),
        (high + 71, 1, 2)
    );
    assert_eq!(
        (info.statistics.inputStates, info.statistics.changedStates),
        (5, 4)
    );
    let mut target = [42; 4];
    let invalid = changes.read(1, ffi::RgnChangeCount::MAX, 0, &mut target);
    let memory = changes.read(0, 4, 4, &mut target[..3]);
    let work = changes.read(0, 4, 3, &mut target);
    for (report, status) in [
        (invalid, ffi::rgnChangePageInvalidRange),
        (memory, ffi::rgnChangePageMemoryLimit),
        (work, ffi::rgnChangePageWorkLimit),
    ] {
        assert_eq!((report.status, report.work, report.written), (status, 0, 0));
    }
    assert_eq!(target, [42; 4]);
    let ready = changes.read(0, 4, 4, &mut target);
    assert_eq!(
        (ready.status, ready.work, ready.written),
        (ffi::rgnChangePageReady, 4, 4)
    );
    assert_eq!(target, [0, 9, high, u64::MAX]);
    let end = changes.read(4, 0, 0, &mut []);
    assert_eq!(
        (end.status, end.work, end.written),
        (ffi::rgnChangePageReady, 0, 0)
    );
    println!(
        "changes-parity {} {} {} {} {} {} {} {} {}",
        info.from.identity,
        info.from.revision,
        info.to.revision,
        info.statistics.inputStates,
        info.statistics.changedStates,
        ready.work,
        target[1],
        target[2],
        target[3]
    );
}

#[test]
fn rejects_foreign_contract() {
    let expected = ffi::rgnChangeAbiFingerprintValue;
    assert_eq!(verify_contract(expected ^ 1), Err(expected));
}
