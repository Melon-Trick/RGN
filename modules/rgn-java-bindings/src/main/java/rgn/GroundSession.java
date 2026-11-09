// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.ffm.RgnGroundHost;
import rgn.internal.ffm.RgnGroundProfileSource;
import rgn.internal.ffm.RgnNative;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.following.OrientedFollowingWire;
import rgn.internal.transport.ground.GroundHostWire;
import rgn.internal.transport.ground.GroundProfileWire;
import rgn.internal.transport.ground.GroundWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.navigation.NavigationOptionsWire;
import rgn.internal.transport.profile.NavigationProfileWire;
import rgn.motion.following.OrientedFollowing;
import rgn.movement.MovementValidator;
import rgn.navigation.NavigationOptions;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundRequest.Attempt;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.profile.NavigationProfile.SessionRevisions;
import rgn.navigation.search.IncrementalStrategy;
import rgn.support.Revision;
import rgn.support.Status;

/** Ground-specific opening for a revisable navigation session. */
public final class GroundSession extends NavigationSession {
    /** The static Ground search strategy field is superseded by the session strategy. */
    public record Input(GroundRequest ground, Revision source, Revision graph,
                        long searchScratchBytes, long changedStates) {
        public Input {
            if (searchScratchBytes < 0 || changedStates < 0) {
                throw new IllegalArgumentException("Session limits must be nonnegative");
            }
        }
    }

    public record Change(Revision source, Revision fromGraph, Revision toGraph, Revision request,
                         Revision world, long work, long inputBytes) {
        public Change {
            if (work < 0 || inputBytes < 0) {
                throw new IllegalArgumentException("Repair limits must be nonnegative");
            }
        }
    }

    public record Report(NavigationPlan.Report plan, Revision source, Revision graph, Revision request,
                         Revision snapshotWorld, Revision liveWorld, long episode, long totalSearchWork) {}

    public enum Disposition {
        ACCEPTED(RgnNative.rgnRepairAccepted()),
        BUSY(RgnNative.rgnRepairBusy()),
        TERMINAL(RgnNative.rgnRepairTerminal()),
        INVALID(RgnNative.rgnRepairInvalid()),
        RESTART_REQUIRED(RgnNative.rgnRepairRestartRequired()),
        REFUSED(RgnNative.rgnRepairRefused());

        private static final Disposition[] VALUES = values();
        private final int wire;

        Disposition(int wire) {
            this.wire = wire;
        }

        static Disposition fromWire(int wire) {
            for (var disposition : VALUES) {
                if (disposition.wire == wire) {
                    return disposition;
                }
            }
            throw new LinkageError("Unknown RGN repair disposition " + wire);
        }
    }

    public record Repair(Status status, Disposition disposition, boolean committed, long work,
                         Report session, Optional<Throwable> callbackFailure) {}

    public record Admission(Status status, boolean committed, Optional<MovementExecution.Report> execution,
                            Optional<Throwable> callbackFailure) {}

    private GroundSession(NavigationPlan plan, Arena snapshot, long changedStates) {
        super(plan, snapshot, changedStates);
    }

    static GroundSession open(Input input, IncrementalStrategy strategy, GroundHost initial, MovementValidator live,
                              NavigationOptions options, OrientedFollowing.Options oriented) {
        Objects.requireNonNull(strategy);
        Objects.requireNonNull(initial);
        Objects.requireNonNull(live);
        var geometry = GroundWire.geometry(input.ground());
        return open(input.changedStates(), GroundSession::new,
            (call, lifetime, snapshot, callbacks, handle, report) -> {
                var snapshotHost = snapshotHost(call, snapshot, callbacks, initial);
                var liveHost = callbacks.preparationHost(call, live, lifetime);
                if (oriented != null) {
                    if (oriented.avoidance() != null) {
                        return RgnNative.rgnGroundSessionWithAvoidingFollowing(SessionWire.input(call, input, strategy),
                            geometry.triangles(call), geometry.triangleCount(), geometry.moves(call),
                            geometry.moveCount(), snapshotHost, liveHost,
                            OrientedFollowingWire.write(call, lifetime, callbacks, oriented), handle, report);
                    }
                    return RgnNative.rgnGroundSessionWithOrientedFollowing(SessionWire.input(call, input, strategy),
                        geometry.triangles(call), geometry.triangleCount(), geometry.moves(call),
                        geometry.moveCount(), snapshotHost, liveHost,
                        OrientedFollowingWire.write(call, lifetime, callbacks, oriented), handle, report);
                }
                if (options != null) {
                    return RgnNative.rgnGroundSessionWithOptions(SessionWire.input(call, input, strategy),
                        geometry.triangles(call), geometry.triangleCount(), geometry.moves(call),
                        geometry.moveCount(), snapshotHost, liveHost, NavigationOptionsWire.write(call, options), handle, report);
                }
                return RgnNative.rgnGroundSession(SessionWire.input(call, input, strategy),
                    geometry.triangles(call), geometry.triangleCount(), geometry.moves(call),
                    geometry.moveCount(), snapshotHost, liveHost, handle, report);
            });
    }

    static GroundSession openResolved(MemorySegment profile, Attempt attempt, GroundSource source,
                                      AttemptLimits limits, SessionRevisions revisions, GroundHost initial,
                                      MovementValidator live, long changedStates, OrientedFollowing.SessionBinding following) {
        Objects.requireNonNull(initial);
        Objects.requireNonNull(live);
        var triangles = attempt.mesh().triangles();
        var geometry = new GroundWire.Geometry(triangles, List.of(), triangles.size(), 0);
        if (geometry.wireBytes() > limits.inputBytes()) {
            throw BindingFailures.inputLimit();
        }
        return open(changedStates, GroundSession::new,
            (call, lifetime, snapshot, callbacks, handle, report) -> {
                var routing = RgnGroundProfileSource.allocate(call);
                GroundProfileWire.writeSource(routing, source);
                return RgnNative.rgnNavigationProfileOpenGroundSessionWithOrientation(profile,
                    GroundProfileWire.request(call, attempt, limits), routing,
                    NavigationProfileWire.session(call, revisions), geometry.triangles(call), geometry.triangleCount(),
                    snapshotHost(call, snapshot, callbacks, initial), callbacks.preparationHost(call, live, lifetime),
                    OrientedFollowingWire.writeSessionBinding(call, lifetime, snapshot, callbacks, following),
                    handle, report);
            });
    }

    private static MemorySegment snapshotHost(Arena call, Arena snapshot, HostCallbacks callbacks, GroundHost initial) {
        var output = callbacks.preparationHost(call, initial::validate, snapshot);
        RgnGroundHost.sample(output, GroundHostWire.sampler(initial::sample, call, callbacks));
        return output;
    }
}
