// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.field;

import java.util.Optional;
import rgn.internal.runtime.field.NativeDestinationField;
import rgn.motion.steering.Steering.Drive;
import rgn.motion.steering.SteeringTargets.Outcome;
import rgn.motion.steering.modes.FieldSteering.Observed;
import rgn.movement.State;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;

/** Shared native destination table and physical source, confined to the creating thread.
 * Load the native library with GroundPlanner or VolumePlanner before building a field.
 * Host snapshot data and sampling/profile semantics remain immutable through the last close.
 */
public interface DestinationField extends AutoCloseable {
    public record Revisions(Revision source, Revision graph) {}

    /** Native requested payloads and control sizes; allocator overhead is separate. */
    public record Memory(long residentBytes, long peakBytes, long controlBytes) {}

    /** States counts entries reaching the root, rather than the entire canonical domain. */
    public record Report(Revisions revisions, Revision world, long initial, long destination,
        long work, long states, Memory table, Memory source, Memory geometry, long ownerBytes) {}

    /** An absent report means Java refused before entering the native builder. */
    public record Build(Status status, Optional<DestinationField> field, Optional<Report> report,
        long wireBytes, Optional<Throwable> callbackFailure) {}

    public record ReadLimits(long maximumWireBytes, long scratchBytes, long work) {
        public ReadLimits {
            if (maximumWireBytes < 0 || scratchBytes < 0 || work < 0) {
                throw new IllegalArgumentException("Field read limits must be nonnegative");
            }
        }
    }

    public record Step(long target, long action) {}

    /** READY with no step identifies the destination; NO_PATH identifies missing coverage. */
    public record Lookup(Status status, Optional<Step> step, long work, long wireBytes) {}

    public record StateResult(
        Status status, Optional<State> state, long work, long scratchPeakBytes, long wireBytes) {}

    /** Existing Ground geometry/movement/check/search quotas apply; execution settings are unused.
     * maximumWireBytes bounds flat input records and arrays, excluding the fixed VM upcall stubs.
     */
    public static Build ground(
        GroundRequest request, Revisions revisions, GroundHost host, long maximumWireBytes) {
        return NativeDestinationField.ground(request, revisions, host, maximumWireBytes);
    }

    /** The Volume classifier is borrowed during construction; its validator remains owned. */
    public static Build volume(
        VolumeRequest request, Revisions revisions, VolumeHost host, long maximumWireBytes) {
        return NativeDestinationField.volume(request, revisions, host, maximumWireBytes);
    }

    public Report report();

    /** Share the existing table/source and callback lifetime in O(1) work and fixed handle storage. */
    public DestinationField share();

    public Lookup lookup(long state, Revision expectedGraph, ReadLimits limits);

    /** The host selects a canonical ID under this field's source revision. */
    public StateResult state(long state, ReadLimits limits);

    /** Produces a velocity preference. Prepare and admit the current body's physical movement separately.
     * Location and current must identify the same observation and a compatible profile.
     * The root's zero velocity leaves arrival detection to the execution authority.
     * A stationary non-root action is refused because it has no translation direction.
     */
    public Outcome<Drive> follow(
        long state, Observed location, Observed current, double speed, ReadLimits limits);

    public void close();
}
