// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.geometry.Vec3;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.Contact;
import rgn.movement.MovementPhase;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.execution.MovementCalibration;
import rgn.navigation.execution.MovementCalibration.Confidence;
import rgn.navigation.execution.MovementCalibration.Domain;
import rgn.navigation.execution.MovementCalibration.Limits;
import rgn.navigation.execution.MovementCalibration.Mode;
import rgn.navigation.execution.MovementCalibration.Settings;
import rgn.navigation.execution.MovementCalibration.Timing;
import rgn.navigation.execution.MovementCalibration.Tolerances;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Event;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.Reference;
import rgn.navigation.execution.MovementExecution.References;
import rgn.support.Revision;
import rgn.support.Status;

public final class JniCalibrationContract {
    private static final Revision WORLD = new Revision(2, 1), MODEL = new Revision(3, 1),
                                  SETUP = new Revision(4, 1), TRAIN = new Revision(5, 1),
                                  TEST = new Revision(5, 2);
    private static final Domain DOMAIN = new Domain(1, WORLD, MODEL, SETUP);
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Limits LIMITS = new Limits(64, 4096);
    private static final Settings SETTINGS =
        new Settings(32, 3, 3, .01, .01, 0, new Tolerances(.125, .25, .125, .03125));

    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }

    private record Pair(Command command, References references, Receipt receipt, Timing timing) {
        MovementCalibration.Status send(MovementCalibration owner) {
            return owner.observe(SETUP, command, references, receipt, Event.ADVANCED,
                                 Optional.of(timing));
        }
    }

    private static Pair pair(int n, Revision run, double speed, double response) {
        var start =
            new State(new Vec3(100000, 8, -16), new Vec3(speed, 0, 0), OptionalLong.empty(), 0);
        var end =
            new State(new Vec3(100001, 8, -16), new Vec3(speed - 1, 0, 0), OptionalLong.empty(), 0);
        var actual = new State(new Vec3(100001, 8.125, -16), new Vec3(speed - response, 0, 0),
                               OptionalLong.empty(), 0);
        if (run.equals(TEST)) {
            start = new State(start.position(), new Vec3(0, 0, -speed), OptionalLong.empty(), 0);
            end = new State(new Vec3(100000, 8, -17), new Vec3(0, 0, 1 - speed),
                            OptionalLong.empty(), 0);
            actual = new State(new Vec3(100000.125, 8, -17), new Vec3(0, 0, response - speed),
                               OptionalLong.empty(), 0);
        }
        var before = new Observation(1, WORLD, 2L * n, n, start, Optional.of(run));
        var after = new Observation(1, WORLD, 2L * n + 1, n + .5, actual, Optional.of(run));
        var phase =
            new MovementPhase(start, end, MODEL, .5, 1, Contact.ENDPOINT_SUPPORT, ZERO, ZERO);
        return new Pair(
            new Command(run, n, CommandKind.ADVANCE, before, phase, 0, .5, true, false),
            new References(new Reference(start.position(), start.velocity(), ZERO, 0),
                           new Reference(end.position(), end.velocity(), ZERO, 0)),
            new Receipt(run, n, Disposition.APPLIED, Issue.NONE, Status.READY, Optional.of(after)),
            new Timing(n, n + .0625));
    }
    private static MovementCalibration open(Mode mode, Limits limits) {
        return MovementCalibration.open(DOMAIN, TRAIN, SETTINGS, mode, limits)
            .calibration()
            .orElseThrow();
    }
    private static void estimates() {
        for (var mode : Mode.values()) {
            try (var model = open(mode, LIMITS)) {
                for (int n = 1; n <= 3; ++n)
                    require(pair(n, TRAIN, 4, .75).send(model) ==
                                MovementCalibration.Status.ACCEPTED,
                            "applied");
                var report = model.report();
                require(report.response().mean() == .75 && report.braking().mean() == 1.5 &&
                            report.drift().mean() == .25 && report.latency().mean() == .0625 &&
                            report.latency().confidence() == Confidence.UNVERIFIED &&
                            report.work() == 3,
                        "native readings");
                require(model.detail().isPresent() == (mode == Mode.DETAIL), "explicit detail");
                model.detail().ifPresent(detail
                                         -> require(detail.braking().orElseThrow() == 1.5 &&
                                                        detail.latency().orElseThrow() == .0625,
                                                    "last readings"));
            }
        }
    }
    private static void validation() {
        for (int variant = 0; variant < 3; variant++) {
            try (var model = open(Mode.AGGREGATE, LIMITS)) {
                for (int n = 1; n <= 3; n++)
                    require(pair(n, TRAIN, 2 + n, .5 + .125 * n).send(model) ==
                                MovementCalibration.Status.ACCEPTED,
                            "fit");
                require(model.beginValidation(TRAIN) == MovementCalibration.Status.INVALID_INPUT &&
                            model.beginValidation(TEST) == MovementCalibration.Status.ACCEPTED,
                        "new run");
                for (int n = 1; n <= 3; n++)
                    require(pair(n, TEST, variant == 2 && n == 1 ? 9 : 3.5,
                                 variant == 1 && n == 1 ? .25 : .8125)
                                    .send(model) == MovementCalibration.Status.ACCEPTED,
                            "holdout");
                var report = model.report();
                int index = 0;
                for (var metric : new MovementCalibration.Estimate[] {
                         report.response(), report.braking(), report.drift(), report.latency()})
                    System.out.println("rgn-calibration " + variant + " " + index++ + " " +
                                       metric.fitted() + " " + metric.checked() + " " +
                                       metric.outside() + " " + Math.round(metric.mean() * 1e6) +
                                       " " + Math.round(metric.meanAbsoluteError() * 1e6) + " " +
                                       Math.round(metric.maximumAbsoluteError() * 1e6) + " " +
                                       metric.confidence().ordinal());
                var result = report.response();
                require(result.fitted() == 3 && result.mean() == .75 &&
                            result.speed().minimum() == 3 && result.speed().maximum() == 5 &&
                            result.confidence() == (variant == 0   ? Confidence.VALIDATED
                                                    : variant == 1 ? Confidence.REJECTED
                                                                   : Confidence.OUTSIDE_RANGE),
                        "frozen fit");
                if (variant == 0)
                    require(result.checked() == 3 && result.meanAbsoluteError() == .0625, "error");
            }
        }
    }
    private static void evidence() {
        try (var model = open(Mode.DETAIL, LIMITS)) {
            var first = pair(1, TRAIN, 4, .75);
            require(first.send(model) == MovementCalibration.Status.ACCEPTED &&
                        first.send(model) == MovementCalibration.Status.OUT_OF_ORDER &&
                        model.detail().isEmpty(),
                    "duplicate");
            var second = pair(2, TRAIN, 4, .75);
            require(model.observe(SETUP, second.command, second.references, second.receipt,
                                  Event.AWAITING_RECEIPT,
                                  Optional.empty()) == MovementCalibration.Status.UNCONFIRMED,
                    "unknown");
            require(model.observe(MODEL, second.command, second.references, second.receipt,
                                  Event.ADVANCED,
                                  Optional.empty()) == MovementCalibration.Status.WRONG_DOMAIN,
                    "setup");
            require(model.observe(SETUP, second.command, second.references, second.receipt,
                                  Event.ADVANCED, Optional.of(new Timing(2, 3))) ==
                        MovementCalibration.Status.CLOCK_MISMATCH,
                    "clock");
            require(model.observe(SETUP, second.command, second.references, second.receipt,
                                  Event.ADVANCED,
                                  Optional.empty()) == MovementCalibration.Status.ACCEPTED &&
                        model.detail().orElseThrow().latency().isEmpty() &&
                        model.report().latency().fitted() == 1,
                    "missing");
        }
    }
    private static void limits() throws InterruptedException {
        require(MovementCalibration.open(DOMAIN, TRAIN, SETTINGS, Mode.DETAIL, new Limits(1, 0))
                        .status() == MovementCalibration.Status.MEMORY_LIMIT,
                "bytes");
        var model = open(Mode.AGGREGATE, new Limits(0, 4096));
        try (model) {
            require(pair(1, TRAIN, 4, .75).send(model) == MovementCalibration.Status.WORK_LIMIT,
                    "work");
            var denied = new boolean[1];
            Thread.ofPlatform()
                .start(() -> {
                    try {
                        model.report();
                    } catch (WrongThreadException expected) {
                        denied[0] = true;
                    }
                })
                .join();
            require(denied[0] && model.report().pairs() == 0, "confined");
        }
        try {
            model.report();
            throw new AssertionError("closed");
        } catch (IllegalStateException expected) {
        }
    }

    static final class Run implements AutoCloseable {
        private final Mode mode;
        private MovementCalibration model;
        Run(Mode mode) { this.mode = mode; }
        void observe(Command command, References refs, Receipt receipt, Event event) {
            if (model == null) {
                var before = command.before();
                var domain =
                    new Domain(before.body(), before.source(), command.phase().model(), SETUP);
                model =
                    MovementCalibration.open(domain, command.execution(), SETTINGS, mode, LIMITS)
                        .calibration()
                        .orElseThrow();
            }
            require(model.observe(SETUP, command, refs, receipt, event, Optional.empty()) ==
                        MovementCalibration.Status.ACCEPTED,
                    "confirmed advance");
            if (mode == Mode.DETAIL)
                require(model.detail().orElseThrow().latency().isEmpty(), "no timestamp");
        }
        void verify() {
            var report = model.report();
            require(report.pairs() == 16 && report.drift().fitted() == 16 &&
                        report.response().fitted() == 0 && report.drift().mean() == 0 &&
                        report.latency().fitted() == 0,
                    "trajectory metrics");
        }
        public void close() {
            if (model != null)
                model.close();
        }
    }

    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NativeLibrary.load(Path.of(args[0]));
        switch (args[args.length - 1]) {
        case "estimates" -> estimates();
        case "validation" -> validation();
        case "evidence" -> evidence();
        case "limits" -> limits();
        case "journey" -> {
            for (var mode : Mode.values())
                JniMissionRobotContract.calibrated(mode);
        }
        default -> throw new IllegalArgumentException("category");
        }
    }
}
