// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.steering;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import rgn.internal.jni.support.Utf8;
import rgn.motion.steering.Steering.Composition;
import rgn.motion.steering.Steering.CompositionSettings;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.ExtendedComposition;
import rgn.motion.steering.Steering.ExtendedReport;
import rgn.motion.steering.Steering.Input;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.Report;
import rgn.motion.steering.Steering.Selection;
import rgn.motion.steering.Steering.SelectionReport;
import rgn.motion.steering.Steering.SpringSettings;
import rgn.motion.steering.Steering.Target;
import rgn.motion.steering.Steering.Term;
import rgn.motion.steering.SteeringGuard;
import rgn.navigation.configuration.NavigationSections.SteeringSettings;
import rgn.support.Status;

/** Synchronous admission and value conversion for the built-in evaluator. */
public final class NativeStandaloneSteering {
    private record Layout(long input, long epoch, long scalar, long prediction, long range,
                          long facing, long report, long term, long motion, long spring,
                          StandaloneComposition.Layout composition, SelectionLayout selection) {}

    private record SelectionLayout(long selection, long guarded, long condition, long node) {}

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
            for (var term : terms) {
                if (index >= count)
                    throw new Refusal(Status.INVALID, Issue.INVALID_INPUT);
                int width = wire.key(term.strategy(), limits.maximumKeyBytes());
                if (wire.target(term.target()))
                    motions++;
                captured[index] = term;
                widths[index++] = width;
            }
            if (index != count)
                throw new Refusal(Status.INVALID, Issue.INVALID_INPUT);
            if (spring != null)
                wire.spring(spring, LAYOUT.spring());
            return evaluateValue(input, settings(input, spring), captured, widths, wire.keyBytes,
                                 motions, wire.used);
        } catch (Refusal refusal) {
            return refusal(refusal.status, refusal.issue, wire.used);
        }
    }

    public static Report compose(Input input, Composition composition) {
        var extended =
            new ExtendedComposition(composition, null, null, null, OptionalDouble.empty(), null,
                                    null, null, null, NO_AXIS_SETTINGS);
        return compose(input, extended, null, true).preference();
    }

    public static ExtendedReport compose(Input input, ExtendedComposition composition,
                                         SpringSettings spring) {
        return compose(input, composition, spring, false);
    }

    private static ExtendedReport compose(Input input, ExtendedComposition composition,
                                          SpringSettings spring, boolean basic) {
        var limits = input.limits();
        var wire = new WireBudget(limits.maximumWireBytes());
        var layout = LAYOUT.composition();
        try {
            wire.input(input);
            wire.charge(basic            ? LAYOUT.report()
                        : spring == null ? layout.extendedReport()
                                         : layout.selectionReport());
            StandaloneComposition.admit(wire, layout, composition, limits.maximumKeyBytes(), basic);
            if (spring != null)
                wire.spring(spring, layout.springRequest());
            return composeValue(input, settings(input, spring), composition, wire.keyBytes,
                                wire.used);
        } catch (Refusal refusal) {
            return new ExtendedReport(refusal(refusal.status, refusal.issue, wire.used), false,
                                      OptionalDouble.empty());
        }
    }

    private static SteeringSettings settings(Input input, SpringSettings spring) {
        var limits = input.limits();
        return new SteeringSettings(input.settings(), limits.maximumTerms(),
                                    limits.maximumScratchBytes(), NO_AXIS_SETTINGS,
                                    Optional.ofNullable(spring));
    }

    public static SelectionReport select(Input input, Selection selection, SpringSettings spring) {
        return select(input, selection, spring, null);
    }

    public static SelectionReport select(Input input, SteeringGuard.Selection selection,
                                         SpringSettings spring) {
        return select(input, null, spring, selection);
    }

    private static SelectionReport select(Input input, Selection simple, SpringSettings spring,
                                          SteeringGuard.Selection guarded) {
        var limits = input.limits();
        var wire = new WireBudget(limits.maximumWireBytes());
        var composition = LAYOUT.composition();
        var layout = LAYOUT.selection();
        try {
            wire.input(input);
            wire.charge(composition.selectionReport());
            var target = guarded == null ? simple.guardTarget() : guarded.guardTarget();
            if (target != null) {
                wire.charge(composition.vector());
                wire.charge(LAYOUT.epoch());
            }
            // O(B+K) for B immutable branches and K key bytes. Charge the
            // entire wire array before visiting branch values. Guard shape
            // is already recorded and its forest is converted only in JNI.
            if (guarded == null) {
                wire.chargeArray(simple.branches().size(), layout.condition());
                wire.chargeArray((long)simple.branches().size() + 1, composition.extended());
                for (var branch : simple.branches())
                    StandaloneComposition.fields(wire, composition, branch.composition(),
                                                 limits.maximumKeyBytes(), false);
                StandaloneComposition.fields(wire, composition, simple.fallback(),
                                             limits.maximumKeyBytes(), false);
                wire.charge(layout.selection());
            } else {
                if (guarded.nodes() > limits.work())
                    throw new Refusal(Status.WORK_LIMIT, Issue.NONE);
                wire.chargeArray(guarded.nodes(), layout.node());
                wire.chargeArray((long)guarded.branches().size() + 1, composition.extended());
                for (var branch : guarded.branches())
                    StandaloneComposition.fields(wire, composition, branch.composition(),
                                                 limits.maximumKeyBytes(), false);
                StandaloneComposition.fields(wire, composition, guarded.fallback(),
                                             limits.maximumKeyBytes(), false);
                wire.charge(layout.guarded());
            }
            if (spring != null)
                wire.spring(spring, composition.springRequest());
            return selectValue(input, settings(input, spring), guarded == null ? simple : guarded,
                               guarded != null, wire.keyBytes, wire.used);
        } catch (Refusal failure) {
            return new SelectionReport(
                new ExtendedReport(refusal(failure.status, failure.issue, wire.used), false,
                                   OptionalDouble.empty()),
                OptionalLong.empty());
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

    static final class WireBudget {
        private final long maximum;
        private long used;
        private long keyBytes;

        WireBudget(long maximum) { this.maximum = maximum; }

        void charge(long bytes) {
            if (bytes > maximum - used)
                throw new Refusal(Status.MEMORY_LIMIT, Issue.NONE);
            used += bytes;
        }

        void chargeArray(long count, long bytes) {
            if (count > (maximum - used) / bytes)
                throw new Refusal(Status.MEMORY_LIMIT, Issue.NONE);
            used += count * bytes;
        }

        void option(OptionalDouble option) {
            if (option.isPresent())
                charge(LAYOUT.scalar());
        }

        void spring(SpringSettings spring, long bytes) {
            charge(bytes);
            option(spring.preferredDistance());
        }

        static void epoch(Epoch epoch) { Objects.requireNonNull(epoch.frame()); }

        boolean target(Target target) {
            Objects.requireNonNull(target.position());
            var motion = target.motion();
            if (motion == null)
                return false;
            charge(LAYOUT.motion());
            Objects.requireNonNull(motion.velocity());
            Objects.requireNonNull(motion.frame());
            Objects.requireNonNull(motion.observation());
            Objects.requireNonNull(motion.timeModel());
            return true;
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
                epoch(input.epoch());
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
            keyBytes += bytes;
            return (int)bytes;
        }
    }

    private static native Layout wireLayout();

    private static native Report evaluateValue(Input input, SteeringSettings settings, Term[] terms,
                                               int[] widths, long keyBytes, int motions,
                                               long wireBytes);

    private static native ExtendedReport composeValue(Input input, SteeringSettings settings,
                                                      ExtendedComposition composition,
                                                      long keyBytes, long wireBytes);

    private static native SelectionReport selectValue(Input input, SteeringSettings settings,
                                                      Object selection, boolean guarded,
                                                      long keyBytes, long wireBytes);
}
