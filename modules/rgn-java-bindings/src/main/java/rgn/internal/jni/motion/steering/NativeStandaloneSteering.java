// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.steering;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.internal.jni.support.Utf8;
import rgn.motion.steering.Steering.CompositionSettings;
import rgn.motion.steering.Steering.Input;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.Report;
import rgn.motion.steering.Steering.SpringSettings;
import rgn.motion.steering.Steering.Term;
import rgn.navigation.configuration.NavigationSections.SteeringSettings;
import rgn.support.Status;

/** Synchronous admission and value conversion for the built-in weighted evaluator. */
public final class NativeStandaloneSteering {
    private record Layout(long input, long epoch, long scalar, long prediction, long range,
                          long facing, long report, long term, long motion, long spring) {}

    private static final Layout LAYOUT = wireLayout();
    private static final CompositionSettings NO_AXIS_SETTINGS =
        new CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty());

    private NativeStandaloneSteering() {}

    public static Report evaluate(Input input, List<Term> terms, SpringSettings spring) {
        Objects.requireNonNull(terms);
        int count = terms.size();
        var limits = input.limits();
        if (count > limits.maximumTerms())
            return refusal(Status.MEMORY_LIMIT, Issue.TERM_LIMIT, 0);
        if (count < 0)
            throw new IllegalArgumentException("Negative steering term count");

        var wire = new WireBudget(limits.maximumWireBytes());
        try {
            wire.input(input);
            wire.charge(LAYOUT.report());
            wire.charge(count * LAYOUT.term());
            // N admitted terms and K key code units: O(N+K) time and O(N) VM
            // references/widths. The logical wire term block bounds these arrays.
            // Iterate once, including for sequential lists. Native code never
            // calls the list again and cannot retain its elements after return.
            var captured = new Term[count];
            var widths = new int[count];
            int index = 0;
            int motions = 0;
            long keyBytes = 0;
            for (var term : terms) {
                if (index >= count)
                    throw new Refusal(Status.INVALID, Issue.INVALID_INPUT);
                int width = wire.key(term.strategy(), limits.maximumKeyBytes());
                var target = term.target();
                Objects.requireNonNull(target.position());
                var motion = target.motion();
                if (motion != null) {
                    wire.charge(LAYOUT.motion());
                    Objects.requireNonNull(motion.velocity());
                    Objects.requireNonNull(motion.frame());
                    Objects.requireNonNull(motion.observation());
                    Objects.requireNonNull(motion.timeModel());
                    motions++;
                }
                captured[index] = term;
                widths[index++] = width;
                keyBytes += width;
            }
            if (index != count)
                throw new Refusal(Status.INVALID, Issue.INVALID_INPUT);
            if (spring != null) {
                wire.charge(LAYOUT.spring());
                wire.option(spring.preferredDistance());
            }
            var settings = new SteeringSettings(input.settings(), limits.maximumTerms(),
                                                limits.maximumScratchBytes(), NO_AXIS_SETTINGS,
                                                Optional.ofNullable(spring));
            return evaluateValue(input, settings, captured, widths, keyBytes, motions, wire.used);
        } catch (Refusal refusal) {
            return refusal(refusal.status, refusal.issue, wire.used);
        }
    }

    private static Report refusal(Status status, Issue issue, long wireBytes) {
        return new Report(status, issue, Optional.empty(), Optional.empty(), Optional.empty(),
                          Optional.empty(), 0, wireBytes, 0, 0);
    }

    private static final class Refusal extends RuntimeException {
        final Status status;
        final Issue issue;

        Refusal(Status status, Issue issue) {
            super(null, null, false, false);
            this.status = status;
            this.issue = issue;
        }
    }

    private static final class WireBudget {
        private final long maximum;
        private long used;

        WireBudget(long maximum) { this.maximum = maximum; }

        void charge(long bytes) {
            if (bytes > maximum - used)
                throw new Refusal(Status.MEMORY_LIMIT, Issue.NONE);
            used += bytes;
        }

        void option(OptionalDouble option) {
            if (option.isPresent())
                charge(LAYOUT.scalar());
        }

        void input(Input input) {
            charge(LAYOUT.input());
            var observed = input.observed();
            Objects.requireNonNull(observed.position());
            Objects.requireNonNull(observed.velocity());
            Objects.requireNonNull(observed.support());
            Objects.requireNonNull(input.configuration());
            if (input.epoch() != null) {
                charge(LAYOUT.epoch());
                Objects.requireNonNull(input.epoch().frame());
            }
            var settings = input.settings();
            option(settings.fleeDistance());
            var prediction = settings.prediction();
            if (prediction != null) {
                charge(LAYOUT.prediction());
                option(prediction.maximumAcceleration());
            }
            if (settings.range() != null)
                charge(LAYOUT.range());
            option(settings.tangentialSpeed());
            if (settings.facing() != null)
                charge(LAYOUT.facing());
        }

        int key(String key, long maximumKeyBytes) {
            if (key == null || key.isEmpty() || key.length() > maximumKeyBytes)
                throw new Refusal(Status.INVALID, Issue.INVALID_INPUT);
            long bytes = Utf8.length(key);
            if (bytes < 0 || bytes > maximumKeyBytes || bytes > Integer.MAX_VALUE)
                throw new Refusal(Status.INVALID, Issue.INVALID_INPUT);
            charge(bytes);
            return (int)bytes;
        }
    }

    private static native Layout wireLayout();

    private static native Report evaluateValue(Input input, SteeringSettings settings, Term[] terms,
                                               int[] widths, long keyBytes, int motions,
                                               long wireBytes);
}
