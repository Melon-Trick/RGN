// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.io.IOException;
import java.lang.reflect.Modifier;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.List;
import java.util.OptionalLong;
import java.util.TreeSet;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.jni.navigation.search.NativeChanges;
import rgn.internal.jni.navigation.session.NativeSession;
import rgn.internal.jni.support.NativeOwner;
import rgn.internal.runtime.NativeLibrary;
import rgn.navigation.search.SearchChanges.Phase;
import rgn.support.Revision;
import rgn.support.Status;

/** Generated product family, with actual native sessions as consumers. */
public final class JniChangesContract {
    private static final long BYTES = 1 << 20, WORK = 1000000;
    private static final Revision FROM = new Revision(Long.MIN_VALUE + 71, 1);
    private static final Revision TO = new Revision(FROM.identity(), 2);
    private static final NativeChanges.Limits LIMITS =
        new NativeChanges.Limits(4096, BYTES, BYTES, WORK, BYTES);
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable action) {
        try {
            action.run();
        } catch (Throwable error) {
            if (type.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static NativeChanges create(long... ids) {
        var built = NativeChanges.create(FROM, TO, ids, LIMITS);
        require(built.report().status() == Status.READY && built.report().phase() == Phase.READY,
                "actual native creation " + built);
        return built.changes().orElseThrow();
    }
    private static void generation() throws Exception {
        require(NativeChanges.class.getSuperclass() == NativeOwner.class &&
                    NativeChanges.class.getConstructors().length == 0,
                "one existing owner protocol and no public pointers");
        require(NativeChanges.Info.class.isRecord() && NativeChanges.Statistics.class.isRecord() &&
                    NativeChanges.Limits.class.isRecord(),
                "C++ records are generated values");
        require(Arrays.stream(NativeChanges.class.getDeclaredMethods())
                    .noneMatch(m -> Modifier.isNative(m.getModifiers())),
                "retired handwritten JNI declarations");
        var declarations =
            Class.forName("rgn.internal.jni.navigation.search.ChangesJni").getDeclaredMethods();
        require(declarations.length == 6 &&
                    Arrays.stream(declarations).allMatch(m -> Modifier.isNative(m.getModifiers())),
                "six generated native operations");
        var revision = NativeLibrary.class.getDeclaredField("JNI_REVISION");
        require(revision.trySetAccessible() && revision.getInt(null) == 11,
                "explicit JNI11 compatibility gate");
    }
    private static void collections() {
        long[] input = new long[353];
        var expected = new TreeSet<Long>(Long::compareUnsigned);
        for (int i = 0; i < input.length; ++i) {
            input[i] = switch (i % 5) {
                case 0 -> 0;
                case 1 -> Long.MIN_VALUE + i;
                case 2 -> -1;
                default -> i / 2;
            };
            expected.add(input[i]);
        }
        long[] sorted = expected.stream().mapToLong(Long::longValue).toArray();
        try (var owner = create(input)) {
            Arrays.fill(input, 17);
            var info = owner.inspect();
            require(info.from().equals(FROM) && info.to().equals(TO),
                    "full revision identity bits");
            require(info.statistics().inputStates() == input.length &&
                        info.statistics().changedStates() == sorted.length,
                    "native input and canonical directory counts");
            var all = owner.states(0, sorted.length, WORK, BYTES);
            require(all.status() == Status.READY && all.work() == sorted.length &&
                        Arrays.equals(all.states(), sorted),
                    "unsigned ordering and capture across fixed JNI blocks");
            var page = owner.states(63, 65, 65, 65 * Long.BYTES);
            require(page.status() == Status.READY &&
                        Arrays.equals(page.states(), Arrays.copyOfRange(sorted, 63, 128)),
                    "multi-block bounded page");
            all.states()[0] = 42;
            require(owner.states(0, 1, 1, 8).states()[0] == 0,
                    "Java page never changes native snapshot");
            require(owner.states(sorted.length, 0, 0, 0).status() == Status.READY,
                    "exact empty suffix under zero output caps");
        }
        try (var empty = NativeChanges
                             .create(FROM, TO, new long[0],
                                     new NativeChanges.Limits(0, 0, BYTES, WORK, BYTES))
                             .changes()
                             .orElseThrow()) {
            require(empty.states(0, 0, 0, 0).states().length == 0 &&
                        empty.inspect().statistics().changedStates() == 0,
                    "empty native batch with no staging allocation");
        }
    }
    private static void ownership() throws Exception {
        var original = create(0, Long.MIN_VALUE, -1);
        var facts = original.inspect();
        var cap = original.share(0).report().handleBytes();
        var shared = original.share(cap).changes().orElseThrow();
        original.close();
        original.close();
        expect(IllegalStateException.class, original::inspect);
        require(shared.inspect().equals(facts) && Arrays.equals(shared.states(0, 3, 3, 24).states(),
                                                                new long[] {0, Long.MIN_VALUE, -1}),
                "last shared native snapshot survives its parent");
        var foreign = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try {
                    shared.close();
                } catch (Throwable error) {
                    foreign.set(error);
                }
            })
            .join();
        require(foreign.get() instanceof WrongThreadException,
                "sharing does not transfer thread ownership");
        shared.close();
        expect(IllegalStateException.class, () -> shared.states(0, 0, 0, 0));
        var failure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try (var owner = create(0, -1)) {
                    Thread.sleep(1);
                    require(owner.inspect().statistics().changedStates() == 2,
                            "virtual owner after suspension");
                } catch (Throwable error) {
                    failure.set(error);
                }
            })
            .join();
        require(failure.get() == null, "virtual snapshot: " + failure.get());
    }
    private static void resources() {
        var invalid = NativeChanges.create(FROM, FROM, new long[] {1}, LIMITS);
        require(invalid.changes().isEmpty() && invalid.report().status() == Status.INVALID &&
                    invalid.report().phase() == Phase.INVALID_REVISION,
                "native revision refusal remains distinct from preflight");
        for (var limits : List.of(new NativeChanges.Limits(0, BYTES, BYTES, WORK, BYTES),
                                  new NativeChanges.Limits(3, 0, BYTES, WORK, BYTES),
                                  new NativeChanges.Limits(3, BYTES, BYTES, 0, BYTES),
                                  new NativeChanges.Limits(3, BYTES, BYTES, WORK, 0))) {
            var refused =
                NativeChanges.create(FROM, TO, new long[] {0, Long.MIN_VALUE, -1}, limits);
            require(refused.changes().isEmpty() && refused.report().phase() == Phase.NOT_STARTED &&
                        refused.report().status() != Status.READY,
                    "literal preflight limits " + refused);
        }
        var nativeMemory = NativeChanges.create(FROM, TO, new long[] {0},
                                                new NativeChanges.Limits(1, 8, 0, WORK, BYTES));
        require(nativeMemory.changes().isEmpty() &&
                    nativeMemory.report().phase() == Phase.MEMORY_LIMIT &&
                    nativeMemory.report().statistics().isPresent(),
                "native construction cap after successful capture");
        expect(IllegalArgumentException.class,
               () -> new NativeChanges.Limits(1, -1, BYTES, WORK, BYTES));
        expect(NullPointerException.class, () -> NativeChanges.create(FROM, TO, null, LIMITS));
        try (var owner = create(0, 1, -1)) {
            require(owner.states(0, 3, 2, 24).status() == Status.WORK_LIMIT &&
                        owner.states(0, 3, 2, 24).states().length == 0,
                    "all-or-zero work refusal");
            require(owner.states(0, 3, 3, 23).status() == Status.MEMORY_LIMIT &&
                        owner.states(0, 3, 3, 23).states().length == 0,
                    "all-or-zero output cap refusal");
            require(owner.states(4, 0, 0, 0).status() == Status.INVALID &&
                        owner.states(1, Long.MAX_VALUE, WORK, BYTES).status() == Status.INVALID,
                    "overflow-safe page range refusal");
            require(owner.share(0).changes().isEmpty(), "no peer published without its cap");
            expect(IllegalArgumentException.class, () -> owner.share(-1));
            expect(IllegalArgumentException.class, () -> owner.states(-1, 0, 0, 0));
            require(owner.states(0, 3, 3, 24).status() == Status.READY,
                    "refusals preserve original snapshot");
        }
    }
    private static void consumers() {
        for (var algorithm : List.of("rgn.lpastar", "rgn.dstarlite", "rgn.dstar")) {
            try (var fixture = new JniSessionContract.Fixture(algorithm)) {
                var session = fixture.open();
                require(JniSessionContract.finish(session).status() == Status.READY,
                        "initial native route");
                for (int episode = 0; episode < 2; ++episode) {
                    fixture.live.revision = new Revision(7, episode + 3);
                    try (var first = NativeChanges
                                         .create(new Revision(900, episode + 1),
                                                 new Revision(900, episode + 2),
                                                 new long[] {0, Long.MIN_VALUE + 15, -1}, LIMITS)
                                         .changes()
                                         .orElseThrow();
                         var shared = first.share(BYTES).changes().orElseThrow()) {
                        first.close();
                        var mutation = session.update(
                            new JniSessionContract.World(fixture.live.revision, episode == 0),
                            shared, new Revision(17, episode + 2), OptionalLong.empty(),
                            new NativeSession.MutationLimits(WORK, BYTES));
                        require(mutation.committed(),
                                "actual snapshot captured by session " + algorithm);
                    }
                    var report = JniSessionContract.finish(session);
                    require(report.status() == (episode == 0 ? Status.NO_PATH : Status.READY) &&
                                report.snapshot().orElseThrow().search().graph().equals(
                                    new Revision(900, episode + 2)),
                            "native repair after all Java change handles close " + report);
                }
            }
        }
    }
    public static void main(String[] args) throws Exception {
        if (args[1].equals("old-client")) {
            try {
                NativeLibrary.load(Path.of(args[0]));
                throw new AssertionError("Old JNI client accepted new native revision");
            } catch (LinkageError error) {
                require(error.getClass() == LinkageError.class && error.getCause() == null &&
                            "Unsupported RGN native ABI".equals(error.getMessage()),
                        "version gate must reject before missing symbol or ABI calls");
            } catch (IOException error) {
                throw new AssertionError(error);
            }
            System.out.println("Older JNI client refuses current product before owner calls");
            return;
        }
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "generation" -> generation();
        case "collections" -> collections();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("JNI generated changes " + args[1] + " passed");
    }
}
