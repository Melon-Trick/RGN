// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnObservation;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnState;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.movement.Contact;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.support.Revision;
import rgn.support.Status;

public final class BindingRuntimeFfmContract {
    private BindingRuntimeFfmContract() {}

    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        require(RgnNative.rgnAbiVersion() == RgnNative.rgnAbiCurrent(), "actual C ABI");
        statuses();
        values();
        lifetime();
        System.out.println("PASS direct binding FFM: ABI, statuses, values, lifetime");
    }
    private static void statuses() {
        for (var status : Status.values())
            require(NativeStatus.decode(NativeStatus.encode(status)) == status,
                    "closed status roundtrip");
        require(NativeStatus.decode(RgnNative.rgnReady()) == Status.READY &&
                    NativeStatus.encode(Status.AUTHORITY_UNRESOLVED) ==
                        RgnNative.rgnAuthorityUnresolved(),
                "mapping uses native codes, not Java ordinal as an ABI");
        for (int code : new int[] {-1, Integer.MAX_VALUE}) {
            try {
                NativeStatus.decode(code);
                throw new AssertionError("unknown status accepted");
            } catch (LinkageError expected) {
            }
        }
    }
    private static void values() {
        for (var contact : Contact.values()) {
            require(MovementWire.contact(MovementWire.contact(contact)) == contact,
                    "contact metadata round trip");
        }
        try {
            MovementWire.contact(Integer.MAX_VALUE);
            throw new AssertionError("unknown physical contact accepted");
        } catch (LinkageError expected) {
        }

        try (var arena = Arena.ofConfined()) {
            var point = RgnVec3.allocate(arena);
            var revision = RgnRevision.allocate(arena);
            var bounds = RgnBounds.allocate(arena);
            var state = RgnState.allocate(arena);
            var vector = new Vec3(1e12 + .25, -3.5, 7.75);
            var source = new Revision(0x123456789ABCDEFL, Long.MAX_VALUE);
            var box = new Bounds(vector, new Vec3(vector.x() + 1, 2, 9));
            GeometryWire.write(point, vector);
            GeometryWire.write(revision, source);
            GeometryWire.write(bounds, box);
            require(GeometryWire.point(point).equals(vector) &&
                        GeometryWire.revision(revision).equals(source) &&
                        GeometryWire.bounds(bounds).equals(box),
                    "double coordinates and identities are unchanged");
            for (var support : new OptionalLong[] {OptionalLong.empty(), OptionalLong.of(0),
                                                   OptionalLong.of(23)}) {
                var observed = new State(vector, new Vec3(-1, 2, -3), support, Long.MAX_VALUE);
                GeometryWire.write(state, observed);
                require(GeometryWire.state(state).equals(observed),
                        "absence and support zero remain distinct");
                GeometryWire.write(state, new State(vector, vector, OptionalLong.empty(), 0));
                require(GeometryWire.state(state).support().isEmpty(),
                        "no stale support bit on reuse");
            }
            var observation = RgnObservation.allocate(arena);
            var physical = new State(vector, vector, OptionalLong.of(0), Long.MAX_VALUE);
            for (var owner : List.of(Optional.of(source), Optional.of(new Revision(0, 0)),
                                     Optional.<Revision>empty())) {
                var observed = new Observation(17, source, Long.MAX_VALUE, 2.5, physical, owner);
                MovementWire.write(observation, observed);
                require(
                    MovementWire.observation(observation).equals(observed),
                    "physical observation preserves clock/body/version and owner absent or zero");
            }
        }
    }
    private static void lifetime() throws InterruptedException {
        MemorySegment expired;
        try (var arena = Arena.ofConfined()) {
            var memory = RgnVec3.allocate(arena);
            expired = memory;
            GeometryWire.write(memory, new Vec3(1, 2, 3));
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    GeometryWire.point(memory);
                } catch (Throwable thrown) {
                    failure.set(thrown);
                }
            });
            thread.start();
            thread.join();
            require(failure.get() instanceof WrongThreadException,
                    "confined input is not accessed cross-thread");
            try {
                GeometryWire.write(arena.allocate(8), new Vec3(1, 2, 3));
                throw new AssertionError("undersized layout accepted");
            } catch (IndexOutOfBoundsException expected) {
            }
        }
        try {
            GeometryWire.point(expired);
            throw new AssertionError("expired memory read");
        } catch (IllegalStateException expected) {
        }
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
}
