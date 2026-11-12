// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.preparation;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;
import rgn.internal.ffm.RgnMovementSequenceInput;
import rgn.internal.ffm.RgnMovementSequencePhase;
import rgn.internal.ffm.RgnMovementSequenceReport;
import rgn.internal.ffm.RgnMovementEndpointContext;
import rgn.internal.ffm.RgnMovementEndpointHost;
import rgn.internal.ffm.RgnMovementEndpointResult;
import rgn.internal.ffm.RgnMovementEndpointRevision;
import rgn.internal.ffm.RgnResolveMovementEndpoint;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSnapshotPoseHost;
import rgn.internal.ffm.RgnPlanReport;
import rgn.internal.ffm.RgnNative;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.context.ContextWire.Payload;
import rgn.internal.transport.following.OrientedFollowingWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.search.SearchCallback;
import rgn.movement.preparation.MovementEndpointQueries;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.MovementPreparation.Request;
import rgn.movement.preparation.MovementPreparation.Report;
import rgn.movement.preparation.MovementPreparation.Statistics;
import rgn.movement.preparation.MovementPreparation.Sequence;
import rgn.support.QueryContext;
import rgn.support.Status;
import rgn.navigation.search.SearchQuery.SearchException;

/** Value conversion and scoped callbacks only; all preparation calculations stay native. */
public final class GenericPreparationWire {
    private GenericPreparationWire() {}
    public static MemorySegment input(Payload wire, Request request) {
        var value = RgnMovementSequenceInput.allocate(wire);
        GeometryWire.write(RgnMovementSequenceInput.world(value), request.world());
        GeometryWire.write(RgnMovementSequenceInput.request(value), request.request());
        GeometryWire.write(RgnMovementSequenceInput.initial(value), request.start());
        GeometryWire.write(RgnMovementSequenceInput.terminal(value), request.goal());
        GeometryWire.write(RgnMovementSequenceInput.gravity(value), request.gravity());
        RgnMovementSequenceInput.body(value, request.body());
        var settings = request.settings();
        RgnMovementSequenceInput.positionError(value, settings.positionError());
        RgnMovementSequenceInput.velocityError(value, settings.velocityError());
        RgnMovementSequenceInput.timeError(value, settings.timeError());
        RgnMovementSequenceInput.maximumStep(value, settings.maximumStep());
        var limits = request.limits();
        RgnMovementSequenceInput.work(value, limits.work());
        RgnMovementSequenceInput.conversionBytes(value, limits.conversionBytes());
        RgnMovementSequenceInput.checkBytes(value, limits.checkBytes());
        RgnMovementSequenceInput.maximumPhases(value, limits.maximumPhases());
        RgnMovementSequenceInput.sequenceScratchBytes(value, limits.sequenceScratchBytes());
        RgnMovementSequenceInput.sequenceBytes(value, limits.sequenceBytes());
        RgnMovementSequenceInput.samplingBytes(value, limits.samplingBytes());
        RgnMovementSequenceInput.maximumPlanBytes(value, limits.maximumPlanBytes());
        return value;
    }
    public static void phase(MemorySegment output, MovementPreparation.Phase phase,
                             MemorySegment model) {
        RgnMovementSequencePhase.model(output, model);
        RgnMovementSequencePhase.duration(output, phase.duration());
        var target = phase.target();
        if (target instanceof MovementPreparation.Endpoint endpoint) {
            RgnMovementSequencePhase.target(output, RgnNative.rgnMovementEndpoint());
            GeometryWire.write(RgnMovementSequencePhase.endpoint(output), endpoint.state());
        } else if (target instanceof MovementPreparation.Query query) {
            RgnMovementSequencePhase.target(output, RgnNative.rgnMovementQuery());
            RgnMovementSequencePhase.query(output, query.id());
        } else if (target instanceof MovementPreparation.Goal) {
            RgnMovementSequencePhase.target(output, RgnNative.rgnMovementGoal());
        } else {
            throw new IllegalArgumentException("Unknown endpoint target");
        }
    }
    public static MemorySegment endpoints(Payload wire, Arena lifetime, HostCallbacks callbacks,
                                          MovementEndpointQueries queries,
                                          long maximumCallbackBytes) {
        if (queries == null)
            return MemorySegment.NULL;
        var output = RgnMovementEndpointHost.allocate(wire);
        wire.charge(RgnRevision.sizeof());
        var metadata = RgnRevision.allocate(lifetime);
        // One fixed revision slot, O(1) retained state across metadata reads.
        // Upcall/VM controls and user closures are separate costs.
        RgnMovementEndpointHost.revision(output, RgnMovementEndpointRevision.allocate(user -> {
            callbacks.enterCallback();
            try {
                GeometryWire.write(metadata, queries.revision());
            } catch (Throwable error) {
                metadata.fill((byte)0);
                callbacks.failed(error);
            } finally {
                callbacks.leaveCallback();
            }
            return metadata;
        }, lifetime));
        RgnMovementEndpointHost.resolve(
            output, RgnResolveMovementEndpoint.allocate((user, token, query, input, result) -> {
                callbacks.enterCallback();
                try (var call = new EndpointCall(token, maximumCallbackBytes)) {
                    var context = input.reinterpret(RgnMovementEndpointContext.sizeof());
                    var copied = new MovementEndpointQueries.Context(
                        GeometryWire.state(RgnMovementEndpointContext.start(context)),
                        GeometryWire.state(RgnMovementEndpointContext.goal(context)),
                        GeometryWire.state(RgnMovementEndpointContext.initial(context)),
                        RgnMovementEndpointContext.body(context),
                        RgnMovementEndpointContext.phase(context),
                        RgnMovementEndpointContext.elapsed(context),
                        RgnMovementEndpointContext.duration(context));
                    var resolved = queries.resolve(query, copied, call.view);
                    var outputValue = result.reinterpret(RgnMovementEndpointResult.sizeof());
                    RgnMovementEndpointResult.detail(
                        outputValue, MovementWire.movementStatus(resolved.status()));
                    RgnMovementEndpointResult.refusal(
                        outputValue, MovementWire.movementRefusal(resolved.refusal()));
                    RgnMovementEndpointResult.hasState(outputValue,
                                                       resolved.state().isPresent() ? 1 : 0);
                    if (resolved.state().isPresent())
                        GeometryWire.write(RgnMovementEndpointResult.state(outputValue),
                                           resolved.state().orElseThrow());
                    return call.finish(NativeStatus.encode(Status.READY));
                } catch (SearchException error) {
                    callbacks.failed(error);
                    return NativeStatus.encode(error.status());
                } catch (Throwable error) {
                    return callbacks.failed(error);
                } finally {
                    callbacks.leaveCallback();
                }
            }, lifetime));
        return output;
    }
    public static MemorySegment pose(Payload wire, Arena lifetime, HostCallbacks callbacks,
                                     Request request) {
        if (request.pose() == null)
            return MemorySegment.NULL;
        var output = RgnSnapshotPoseHost.allocate(wire);
        OrientedFollowingWire.writeSnapshotPose(output, lifetime, callbacks, request.pose());
        return output;
    }
    private static final class EndpointCall extends SearchCallback {
        private final QueryContext view = new QueryContext() {
            public long remainingWork() { return EndpointCall.this.remainingWork(); }
            public boolean consume(long credits) { return EndpointCall.this.consume(credits); }
            public MemorySegment allocate(long bytes, long alignment) {
                return EndpointCall.this.allocate(bytes, alignment);
            }
        };
        private EndpointCall(long token, long maximumBytes) { super(token, maximumBytes); }
    }
    private static boolean flag(int value) {
        if (value != 0 && value != 1)
            throw new LinkageError("Invalid preparation presence");
        return value != 0;
    }
    public static Report report(Status status, MemorySegment value, long wireBytes) {
        boolean hasSequence = flag(RgnMovementSequenceReport.hasSequence(value));
        boolean hasQueries = flag(RgnMovementSequenceReport.hasQueries(value));
        if (hasQueries && !hasSequence || hasSequence != (status == Status.READY))
            throw new LinkageError("Invalid preparation result presence");
        var statistics = new Statistics(RgnMovementSequenceReport.totalWork(value),
                                        RgnMovementSequenceReport.work(value),
                                        RgnMovementSequenceReport.preparedPhases(value),
                                        RgnMovementSequenceReport.peakScratchBytes(value),
                                        RgnMovementSequenceReport.residentBytes(value),
                                        RgnMovementSequenceReport.peakRetainedBytes(value),
                                        RgnMovementSequenceReport.controlBytes(value),
                                        RgnMovementSequenceReport.conversionPeakBytes(value),
                                        RgnMovementSequenceReport.planBytes(value));
        var sequence = hasSequence
                           ? Optional.of(new Sequence(
                                 GeometryWire.revision(RgnMovementSequenceReport.source(value)),
                                 hasQueries ? Optional.of(GeometryWire.revision(
                                                  RgnMovementSequenceReport.queries(value)))
                                            : Optional.empty(),
                                 RgnMovementSequenceReport.duration(value),
                                 RgnMovementSequenceReport.cost(value)))
                           : Optional.<Sequence>empty();
        return new Report(status, GeometryWire.revision(RgnMovementSequenceReport.request(value)),
                          MovementWire.movementStatus(RgnMovementSequenceReport.detail(value)),
                          MovementWire.movementRefusal(RgnMovementSequenceReport.refusal(value)),
                          statistics, sequence, wireBytes);
    }
    public static void planReport(MemorySegment output, Report report) {
        RgnPlanReport.status(output, NativeStatus.encode(report.status()));
        RgnPlanReport.work(output, report.statistics().totalWork());
        RgnPlanReport.phases(
            output, report.sequence().isPresent() ? report.statistics().preparedPhases() : 0);
        RgnPlanReport.duration(output, report.sequence().map(Sequence::duration).orElse(0.0));
        RgnPlanReport.cost(output, report.sequence().map(Sequence::cost).orElse(0.0));
    }
}
