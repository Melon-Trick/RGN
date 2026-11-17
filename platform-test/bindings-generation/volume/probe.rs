// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
use std::cell::Cell;
use std::ffi::c_void;
use std::ptr::{self, NonNull};

#[allow(
    dead_code,
    non_camel_case_types,
    non_snake_case,
    non_upper_case_globals
)]
mod raw {
    include!(env!("RGN_VOLUME_BINDINGS"));
}
use raw::*;

const WORK: u64 = 256;
const SETTINGS: RgnVolumeSettings = RgnVolumeSettings { maximumDepth: 2 };
const LIMITS: RgnVolumeBuildLimits = RgnVolumeBuildLimits {
    maximumTemporaryBytes: 4096,
    maximumRetainedBytes: 4096,
    maximumCells: 64,
};

fn point(x: f64, y: f64, z: f64) -> RgnVolumePoint {
    RgnVolumePoint { x, y, z }
}

fn input() -> RgnVolumeBuildInput {
    RgnVolumeBuildInput {
        localBounds: RgnVolumeBounds {
            minimum: point(0.0, 0.0, 0.0),
            maximum: point(8.0, 8.0, 8.0),
        },
        origin: point(40.0, 0.0, 0.0),
        revision: RgnVolumeRevision {
            identity: 7,
            revision: 1,
        },
    }
}

#[derive(Clone, Copy, Default)]
enum Policy {
    #[default]
    Partition,
    Refuse,
    InvalidRegion,
    Unknown,
    ChangeRevision,
    TestReentry,
}

#[derive(Default)]
struct Scene {
    policy: Policy,
    calls: Cell<u64>,
    token: Cell<u64>,
    nested: Cell<Option<RgnVolumeStatus>>,
    stale_accepted: Cell<bool>,
    changed: Cell<bool>,
}

unsafe extern "C" fn classify(
    state: *mut c_void,
    scope: RgnVolumeScope,
    bounds: *const RgnVolumeBounds,
    output: *mut RgnVolumeCheck,
) -> bool {
    let scene = unsafe { &*state.cast::<Scene>() };
    let bounds = unsafe { &*bounds };
    let previous = scene.token.replace(scope);
    scene.calls.set(scene.calls.get() + 1);
    if previous != 0 && unsafe { rgnVolumeConsume(previous, 0) } {
        scene.stale_accepted.set(true);
    }
    if !unsafe { rgnVolumeConsume(scope, 1) } {
        return false;
    }
    let region = match scene.policy {
        Policy::Refuse => return false,
        Policy::InvalidRegion => u32::MAX,
        Policy::Unknown => rgnVolumeRegionUnknown,
        Policy::ChangeRevision => {
            scene.changed.set(true);
            rgnVolumeRegionFree
        }
        Policy::TestReentry => {
            let nested = unsafe {
                rgnVolumeBuild(
                    &input(),
                    SETTINGS,
                    LIMITS,
                    &geometry(scene),
                    WORK,
                    usize::MAX,
                )
            };
            scene.nested.set(Some(nested.status));
            unsafe { rgnVolumeRelease(nested.handle) };
            rgnVolumeRegionFree
        }
        Policy::Partition if bounds.maximum.x < 6.0 => rgnVolumeRegionFree,
        Policy::Partition if bounds.minimum.x >= 6.0 => rgnVolumeRegionBlocked,
        Policy::Partition => rgnVolumeRegionMixed,
    };
    unsafe {
        *output = RgnVolumeCheck {
            status: rgnVolumeStatusReady,
            region,
        };
    }
    true
}

unsafe extern "C" fn revision(state: *mut c_void) -> RgnVolumeRevision {
    let scene = unsafe { &*state.cast::<Scene>() };
    let mut value = input().revision;
    value.revision += u64::from(scene.changed.get());
    value
}

fn geometry(scene: &Scene) -> RgnVolumeGeometry {
    RgnVolumeGeometry {
        state: ptr::from_ref(scene).cast_mut().cast(),
        revision: Some(revision),
        classify: Some(classify),
    }
}

struct Volume(NonNull<RgnVolumeHandle>);

impl Drop for Volume {
    fn drop(&mut self) {
        unsafe { rgnVolumeRelease(self.0.as_ptr()) };
    }
}

impl Volume {
    fn locate(&self, local: RgnVolumePoint, work: u64) -> RgnVolumeLocation {
        unsafe { rgnVolumeLocate(self.0.as_ptr(), local, work) }
    }
}

fn build(scene: &Scene, work: u64, bytes: usize) -> (RgnVolumeCreated, Option<Volume>) {
    assert_eq!(
        unsafe { rgnVolumeAbiFingerprint() },
        rgnVolumeAbiFingerprintValue as u64
    );
    let result =
        unsafe { rgnVolumeBuild(&input(), SETTINGS, LIMITS, &geometry(scene), work, bytes) };
    (result, NonNull::new(result.handle).map(Volume))
}

#[test]
fn classified_cells() {
    let scene = Scene::default();
    let (result, volume) = build(&scene, WORK, unsafe { rgnVolumeHandleBytes() });
    assert_eq!(result.status, rgnVolumeStatusReady);
    assert_eq!(scene.calls.get(), 41);
    assert_eq!(result.statistics.classifications, 41);
    assert!(!scene.stale_accepted.get());
    let volume = volume.unwrap();
    let free = volume.locate(point(1.0, 1.0, 1.0), 2);
    let blocked = volume.locate(point(7.0, 1.0, 1.0), 3);
    assert_eq!(free.status, rgnVolumeStatusReady);
    assert_eq!(blocked.status, rgnVolumeStatusReady);
    assert!(free.present && blocked.present);
    assert_eq!(free.cell.region, rgnVolumeRegionFree);
    assert_eq!(blocked.cell.region, rgnVolumeRegionBlocked);
    assert_ne!(free.cell.id.value, blocked.cell.id.value);
    assert_eq!(free.cell.depth, 1);
    assert_eq!(free.cell.bounds.maximum.x, 4.0);
    assert_eq!(
        volume.locate(point(41.0, 1.0, 1.0), 2).status,
        rgnVolumeStatusOutside
    );
}

#[test]
fn resources() {
    let scene = Scene::default();
    let bytes = unsafe { rgnVolumeHandleBytes() };
    let (refused, handle) = build(&scene, WORK, bytes - 1);
    assert!(handle.is_none());
    assert_eq!(refused.status, rgnVolumeStatusRetainedMemoryLimit);
    assert_eq!(scene.calls.get(), 0);
    let (refused, handle) = build(&scene, 1, bytes);
    assert!(handle.is_none());
    assert_eq!(refused.status, rgnVolumeStatusWorkLimit);
    let volume = build(&scene, WORK, bytes).1.unwrap();
    let refused = volume.locate(point(1.0, 1.0, 1.0), 1);
    assert_eq!(refused.status, rgnVolumeStatusWorkLimit);
    assert!(!refused.present);
}

#[test]
fn host_faults() {
    for policy in [Policy::Refuse, Policy::InvalidRegion] {
        let scene = Scene {
            policy,
            ..Scene::default()
        };
        let (result, volume) = build(&scene, WORK, usize::MAX);
        assert!(volume.is_none());
        assert_eq!(result.status, rgnVolumeStatusCallbackFailure);
        assert_eq!(scene.calls.get(), 1);
    }
    let changed = Scene {
        policy: Policy::ChangeRevision,
        ..Scene::default()
    };
    let (result, volume) = build(&changed, WORK, usize::MAX);
    assert!(volume.is_none());
    assert_eq!(result.status, rgnVolumeStatusStale);
    let scene = Scene {
        policy: Policy::Unknown,
        ..Scene::default()
    };
    let volume = build(&scene, WORK, usize::MAX).1.unwrap();
    let cell = volume.locate(point(1.0, 1.0, 1.0), 1).cell;
    assert_eq!(cell.region, rgnVolumeRegionUnknown);
}

#[test]
fn scopes() {
    let volume = {
        let scene = Scene {
            policy: Policy::TestReentry,
            ..Scene::default()
        };
        let volume = build(&scene, WORK, usize::MAX).1.unwrap();
        assert_eq!(scene.nested.get(), Some(rgnVolumeStatusInvalidInput));
        assert_eq!(scene.calls.get(), 1);
        assert!(!unsafe { rgnVolumeConsume(scene.token.get(), 0) });
        volume
    };
    assert_eq!(
        volume.locate(point(1.0, 1.0, 1.0), 1).status,
        rgnVolumeStatusReady
    );
}
