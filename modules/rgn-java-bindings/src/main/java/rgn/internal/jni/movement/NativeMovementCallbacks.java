// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement;

import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.movement.CorridorClearance;
import rgn.movement.HostMovementModel.Callbacks;
import rgn.movement.HostMovementModel.Capabilities;
import rgn.movement.HostMovementModel.CubicReference;
import rgn.movement.HostMovementModel.Program;
import rgn.movement.HostMovementModel.Result;
import rgn.movement.MovementModel.Candidate;
import rgn.movement.MovementModel.Request;
import rgn.movement.MovementModel.Sample;
import rgn.movement.MovementPoseSampler;
import rgn.movement.MovementWorld;
import rgn.motion.following.OrientedFollowing;
import rgn.navigation.search.CorridorObjective;
import rgn.support.Revision;

/** Typed dispatch only. No model, interpolation, validation or root registry lives here. */
public final class NativeMovementCallbacks extends NativeCallback {
    private NativeMovementCallbacks() {}
    private static MovementPoseSampler.Sample pose(MovementPoseSampler callback, Revision model,
                                                   Request request, double elapsed, long token) {
        try (var context = new NativeMovementCall(token)) {
            return callback.sample(model, request, elapsed, context);
        }
    }
    private static Result<Program> predict(Callbacks callback, Request request, Vec3 gravity,
                                           long token) {
        try (var context = new NativeMovementCall(token)) {
            return callback.predict(request, gravity, context);
        }
    }
    private static Result<Sample> sample(Callbacks callback, Candidate candidate, double elapsed,
                                         long token, boolean inWorld) {
        try (var context = new NativeMovementCall(token)) {
            return inWorld ? callback.sampleInWorld(candidate, elapsed, context, context)
                           : callback.sample(candidate, elapsed, context);
        }
    }
    private static Result<Bounds> bounds(Callbacks callback, Candidate candidate, double begin,
                                         double end, long token) {
        try (var context = new NativeMovementCall(token)) {
            return callback.bounds(candidate, begin, end, context);
        }
    }
    private static boolean advance(Callbacks callback, double begin, double end) {
        return callback.supportsAdvance(begin, end);
    }
    private static CubicReference cubic(Capabilities capabilities, Candidate candidate) {
        return capabilities.cubic() == null ? null : capabilities.cubic().reference(candidate);
    }
    private static boolean retarget(Capabilities capabilities, Candidate active, double elapsed,
                                    Candidate replacement) {
        return capabilities.retarget() != null &&
            capabilities.retarget().permits(active, elapsed, replacement);
    }
    private static MovementWorld.Metadata worldMetadata(MovementWorld world) {
        return Objects.requireNonNull(world.metadata());
    }
    private static OrientedFollowing.PoseSampler worldPoseProvider(MovementWorld world) {
        return world.poseSampler();
    }
    private static NativeWorldBindings.Definition worldCapabilities(MovementWorld world) {
        return world instanceof NativeWorldBindings.Provider provider ? provider.capabilities()
                                                                      : null;
    }
    private static CorridorClearance worldRouteClearanceProvider(MovementWorld world) {
        return world.routeClearance();
    }
    private static CorridorClearance.Measurement worldRouteClearance(CorridorClearance provider,
                                                                    Candidate candidate,
                                                                    long token) {
        try (var trajectory = new NativeTrajectory(token, candidate)) {
            return provider.measure(candidate, trajectory);
        }
    }
    private static CorridorObjective.Score scoreCorridor(CorridorObjective objective,
                                                         Candidate candidate, long token) {
        try (var trajectory = new NativeTrajectory(token, candidate)) {
            return objective.scorer().score(candidate, trajectory);
        }
    }
    private static OrientedFollowing.PoseSample worldPose(OrientedFollowing.PoseSampler sampler,
                                                          Revision model, Request request,
                                                          double time, long work) {
        return Objects.requireNonNull(sampler.sample(
            new OrientedFollowing.PoseRequest(model, request.initial(), request.terminal(),
                                              request.body(), request.duration()),
            time, work));
    }
    private static MovementWorld.Check worldValidate(MovementWorld world, Candidate candidate,
                                                     long token) {
        try (var trajectory = new NativeTrajectory(token, candidate)) {
            return world.validate(candidate, trajectory);
        }
    }
    static native MovementWorld.Metadata metadata(long token);
    static native MovementWorld.PoseSample samplePose(long token, double elapsed);
}
