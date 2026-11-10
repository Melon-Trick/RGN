// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.context;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.movement.State;
import rgn.navigation.ground.GroundSamplingProvider;
import rgn.navigation.mixed.MixedRequest.Frame;
import rgn.navigation.volume.VolumeHost.Classifier;
import rgn.support.Revision;
import rgn.support.Status;

/** Inputs borrowed through context creation; the C++ capture owns its tables afterwards.
 * Geometry and policies remain separate from the profile and its explicit movement selection. */
public record NavigationSourceComposition(Optional<Ground> ground,
                                          Optional<Volume> volume,
                                          List<Port> ports,
                                          List<Transfer> transfers,
                                          Domain initialDomain,
                                          Domain terminalDomain,
                                          Limits limits) {
    public NavigationSourceComposition {
        Objects.requireNonNull(ground);
        Objects.requireNonNull(volume);
        Objects.requireNonNull(ports);
        Objects.requireNonNull(transfers);
        Objects.requireNonNull(initialDomain);
        Objects.requireNonNull(terminalDomain);
        Objects.requireNonNull(limits);
    }
    public enum Domain { GROUND, VOLUME }
    public record Ground(NavigationContext.Ground setup,
                         GroundSamplingProvider sampling,
                         GroundSamplingProvider.Limits samplingLimits,
                         List<String> movements) {
        public Ground {
            Objects.requireNonNull(setup);
            Objects.requireNonNull(sampling);
            Objects.requireNonNull(samplingLimits);
            Objects.requireNonNull(movements);
        }
    }
    public record Volume(NavigationContext.Volume setup,
                         Classifier classifier,
                         List<String> movements,
                         Optional<Frame> frame) {
        public Volume {
            Objects.requireNonNull(setup);
            Objects.requireNonNull(classifier);
            Objects.requireNonNull(movements);
            Objects.requireNonNull(frame);
        }
    }
    /** Ground state is common/world space; Volume state is local to its declared frame. */
    public record Port(Domain domain, State state) {
        public Port {
            Objects.requireNonNull(domain);
            Objects.requireNonNull(state);
        }
    }
    /** Directed cross-domain edge. Indices refer to the declared port order. */
    public record Transfer(long from, long target, String movement, double duration) {
        public Transfer {
            Objects.requireNonNull(movement);
        }
    }
    public record Limits(long maximumPorts,
                         long maximumTransfers,
                         long maximumMovementKeys,
                         long maximumKeyBytes,
                         long maximumRetainedBytes,
                         long maximumScratchBytes) {
        public Limits {
            if (maximumPorts < 0 || maximumTransfers < 0 || maximumMovementKeys < 0 ||
                maximumKeyBytes < 0 || maximumRetainedBytes < 0 || maximumScratchBytes < 0)
                throw new IllegalArgumentException("Negative composition limit");
        }
    }
    /** Immutable opening counters, excluding geometry, foreign host storage and standard controls. */
    public record Statistics(long work,
                             long ports,
                             long transfers,
                             long retainedBytes,
                             long peakRetainedBytes,
                             long peakScratchBytes) {}
    /** Required count and qualified source, including on insufficient capacity. Zero token on
     * refusal before a source is available. No IDs are written unless status is READY. */
    public record PortCopy(Status status, Revision source, long ports) {}
}
