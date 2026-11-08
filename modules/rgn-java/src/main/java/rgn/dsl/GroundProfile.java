// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.dsl;

import java.util.List;
import java.util.Objects;
import rgn.GroundRequest.Limits;
import rgn.GroundRequest.Move;
import rgn.GroundRequest.Settings;
import rgn.NavigationOptions;
import rgn.PathFollowing;
import rgn.PlanSmoothing;

/** Reusable Ground profile input. RGN resolves it when opening a native plan. */
public record GroundProfile(List<Move> movements, Settings routing, Limits limits, NavigationOptions options) {
    public GroundProfile {
        movements = List.copyOf(movements);
        Objects.requireNonNull(routing, "routing");
        Objects.requireNonNull(limits, "limits");
        Objects.requireNonNull(options, "options");
    }

    public static Builder profile() {
        return new Builder();
    }

    public static final class Builder {
        private List<Move> movements;
        private Settings routing;
        private Limits limits;
        private PlanSmoothing.Settings smoothing;
        private PathFollowing.Settings following;

        private Builder() {}

        public Builder movements(List<Move> selection) {
            movements = List.copyOf(selection);
            return this;
        }

        public Builder routing(Settings settings) {
            routing = Objects.requireNonNull(settings);
            return this;
        }

        public Builder smoothing(PlanSmoothing.Settings settings) {
            smoothing = Objects.requireNonNull(settings);
            return this;
        }

        public Builder following(PathFollowing.Settings settings) {
            following = Objects.requireNonNull(settings);
            return this;
        }

        public Builder limits(Limits value) {
            limits = Objects.requireNonNull(value);
            return this;
        }

        public GroundProfile build() {
            if (movements == null || routing == null || limits == null) {
                throw new IllegalStateException("Ground profile requires movements, routing and limits");
            }
            return new GroundProfile(movements, routing, limits, new NavigationOptions(smoothing, following));
        }
    }
}
