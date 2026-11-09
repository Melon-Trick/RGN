// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering.modes;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;
import java.util.function.Function;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSteeringClimbSupport;
import rgn.internal.ffm.RgnSteeringFieldObservation;
import rgn.internal.ffm.RgnSteeringSampleReport;
import rgn.internal.ffm.RgnSteeringSampleValue;
import rgn.internal.ffm.RgnSteeringSurfaceReference;
import rgn.internal.ffm.RgnSteeringSurfaceSample;
import rgn.internal.ffm.RgnSteeringTerrainSettings;
import rgn.internal.ffm.RgnSteeringVectorSample;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.steering.Steering.Drive;
import rgn.motion.steering.Steering.PlaneCorrection;
import rgn.motion.steering.SteeringTargets.FixedLimits;
import rgn.motion.steering.SteeringTargets.Outcome;
import rgn.motion.steering.modes.SideSteering.GuideEpoch;
import rgn.movement.Observation;
import rgn.support.Revision;

/** Local preferences from host-supplied samples, bound to an exact body and field epoch. */
public final class FieldSteering {
    public record Observed(Observation body, GuideEpoch epoch) {}

    /** Missing coverage differs from a literal zero velocity. */
    public record VectorSample(Observed observed, Optional<Vec3> velocity) {}

    public record SurfaceSample(Observed observed, long support, Vec3 normal) {}

    public record Plane(Vec3 point, Vec3 normal) {}

    public record SurfaceReference(Observed observed, Optional<Plane> plane) {}

    public record TerrainSettings(Vec3 elevationAxis, double clearance, double minimumAlignment) {}

    /** The host authorizes this movement revision on the observed support. */
    public record ClimbSupport(SurfaceSample surface, Optional<Revision> movement) {}

    private FieldSteering() {}

    public static Outcome<Drive> vector(VectorSample sample, Observed current, FixedLimits limits) {
        return resolve(current, limits,
            (wire, observed, output)
                -> RgnNative.rgnSteeringFollowVectorField(
                    writeVector(wire, sample), observed, limits.work(), output),
            FieldSteering::readDrive);
    }

    public static Outcome<Drive> surfaceFlow(
        VectorSample sample, SurfaceSample surface, Observed current, FixedLimits limits) {
        return resolve(current, limits, (wire, observed, output) -> {
            var support = RgnSteeringSurfaceSample.allocate(wire);
            writeSurface(support, surface);
            return RgnNative.rgnSteeringFollowSurfaceFlow(
                writeVector(wire, sample), support, observed, limits.work(), output);
        }, FieldSteering::readDrive);
    }

    public static Outcome<PlaneCorrection> surface(
        SurfaceReference sample, Observed current, double signedDistance, FixedLimits limits) {
        return resolve(current, limits,
            (wire, observed, output)
                -> RgnNative.rgnSteeringFollowSurface(
                    writePlane(wire, sample), observed, signedDistance, limits.work(), output),
            FieldSteering::readNormal);
    }

    public static Outcome<PlaneCorrection> terrain(
        SurfaceReference sample, Observed current, TerrainSettings settings, FixedLimits limits) {
        return resolve(current, limits, (wire, observed, output) -> {
            var configured = RgnSteeringTerrainSettings.allocate(wire);
            GeometryWire.write(
                RgnSteeringTerrainSettings.elevationAxis(configured), settings.elevationAxis());
            RgnSteeringTerrainSettings.clearance(configured, settings.clearance());
            RgnSteeringTerrainSettings.minimumAlignment(configured, settings.minimumAlignment());
            return RgnNative.rgnSteeringFollowTerrain(
                writePlane(wire, sample), observed, configured, limits.work(), output);
        }, FieldSteering::readNormal);
    }

    /** Use the same authorized movement for admission of the proposed tangent velocity. */
    public static Outcome<Drive> climb(VectorSample sample, ClimbSupport support, Observed current,
        Revision movement, FixedLimits limits) {
        return resolve(current, limits, (wire, observed, output) -> {
            var contact = RgnSteeringClimbSupport.allocate(wire);
            writeSurface(RgnSteeringClimbSupport.surface(contact), support.surface());
            support.movement().ifPresent(revision -> {
                GeometryWire.write(RgnSteeringClimbSupport.movement(contact), revision);
                RgnSteeringClimbSupport.hasMovement(contact, 1);
            });
            var authorized = RgnRevision.allocate(wire);
            GeometryWire.write(authorized, movement);
            return RgnNative.rgnSteeringClimbDirection(
                writeVector(wire, sample), contact, observed, authorized, limits.work(), output);
        }, FieldSteering::readDrive);
    }

    private static MemorySegment writeVector(SteeringWire wire, VectorSample input) {
        var output = RgnSteeringVectorSample.allocate(wire);
        SteeringWire.writeFieldObservation(
            RgnSteeringVectorSample.observed(output), input.observed());
        input.velocity().ifPresent(velocity -> {
            GeometryWire.write(RgnSteeringVectorSample.velocity(output), velocity);
            RgnSteeringVectorSample.hasVelocity(output, 1);
        });
        return output;
    }

    private static void writeSurface(MemorySegment output, SurfaceSample input) {
        SteeringWire.writeFieldObservation(
            RgnSteeringSurfaceSample.observed(output), input.observed());
        RgnSteeringSurfaceSample.support(output, input.support());
        GeometryWire.write(RgnSteeringSurfaceSample.normal(output), input.normal());
    }

    private static MemorySegment writePlane(SteeringWire wire, SurfaceReference input) {
        var output = RgnSteeringSurfaceReference.allocate(wire);
        SteeringWire.writeFieldObservation(
            RgnSteeringSurfaceReference.observed(output), input.observed());
        input.plane().ifPresent(plane -> {
            GeometryWire.write(RgnSteeringSurfaceReference.point(output), plane.point());
            GeometryWire.write(RgnSteeringSurfaceReference.normal(output), plane.normal());
            RgnSteeringSurfaceReference.hasPlane(output, 1);
        });
        return output;
    }

    private static Drive readDrive(MemorySegment value) {
        return SteeringWire.readVelocityDrive(RgnSteeringSampleValue.drive(value));
    }

    private static PlaneCorrection readNormal(MemorySegment value) {
        return SteeringWire.readPlaneCorrection(RgnSteeringSampleValue.normal(value));
    }

    @FunctionalInterface
    private interface Resolve {
        int invoke(SteeringWire wire, MemorySegment observed, MemorySegment output);
    }

    private static <T> Outcome<T> resolve(
        Observed current, FixedLimits limits, Resolve operation, Function<MemorySegment, T> read) {
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, limits.maximumWireBytes(), 0);
            try {
                // A fixed number of samples and one report use O(1) encoding work and wire space.
                var observed = RgnSteeringFieldObservation.allocate(wire);
                var output = RgnSteeringSampleReport.allocate(wire);
                SteeringWire.writeFieldObservation(observed, current);
                var status = NativeStatus.decode(operation.invoke(wire, observed, output));
                var preference = RgnSteeringSampleReport.hasPreference(output) == 0
                    ? Optional.<T>empty()
                    : Optional.of(read.apply(RgnSteeringSampleReport.value(output)));
                return new Outcome<>(status,
                    SteeringWire.issue(RgnSteeringSampleReport.issue(output)), preference,
                    RgnSteeringSampleReport.work(output), wire.used(), 0);
            } catch (SteeringWire.Failure failure) {
                return new Outcome<>(
                    failure.status, failure.issue, Optional.empty(), 0, wire.used(), 0);
            }
        }
    }
}
