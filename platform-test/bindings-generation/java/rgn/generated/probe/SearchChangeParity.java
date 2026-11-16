// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.generated.probe;

import java.nio.file.Path;
import java.util.Arrays;
import rgn.internal.jni.navigation.search.NativeChanges;
import rgn.internal.runtime.NativeLibrary;
import rgn.support.Revision;
import rgn.support.Status;

public final class SearchChangeParity {
    private SearchChangeParity() {}

    private static void require(boolean predicate) {
        if (!predicate)
            throw new AssertionError("SearchChangeSet parity");
    }

    private static void refused(NativeChanges.Page page, Status status) {
        require(page.status() == status && page.work() == 0 && page.states().length == 0);
    }

    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        var from = new Revision(Long.MIN_VALUE + 71, 1);
        var to = new Revision(from.identity(), 2);
        long[] ids = {-1, 9, 0, Long.MIN_VALUE, 9};
        long inputBytes = ids.length * Long.BYTES;
        long handleBytes = NativeChanges.controls().peerBytes();
        var low = new NativeChanges.Limits(ids.length, inputBytes - 1, 16384, 10000, handleBytes);
        var refused = NativeChanges.create(from, to, ids, low);
        require(refused.report().status() == Status.MEMORY_LIMIT && refused.changes().isEmpty());
        var limits = new NativeChanges.Limits(ids.length, inputBytes, 16384, 10000, handleBytes);
        try (var original = NativeChanges.create(from, to, ids, limits).changes().orElseThrow()) {
            require(original.share(handleBytes - 1).changes().isEmpty());
            try (var shared = original.share(handleBytes).changes().orElseThrow()) {
                original.close();
                var info = shared.inspect();
                require(info.from().equals(from) && info.to().equals(to));
                require(info.statistics().inputStates() == 5 &&
                        info.statistics().changedStates() == 4);
                refused(shared.states(1, Long.MAX_VALUE, 0, 4 * Long.BYTES), Status.INVALID);
                refused(shared.states(0, 4, 4, 3 * Long.BYTES), Status.MEMORY_LIMIT);
                refused(shared.states(0, 4, 3, 4 * Long.BYTES), Status.WORK_LIMIT);
                var ready = shared.states(0, 4, 4, 4 * Long.BYTES);
                require(ready.status() == Status.READY && ready.work() == 4 &&
                        Arrays.equals(ready.states(), new long[] {0, 9, Long.MIN_VALUE, -1}));
                var end = shared.states(4, 0, 0, 0);
                require(end.status() == Status.READY && end.work() == 0 &&
                        end.states().length == 0);
                System.out.printf("changes-parity %s %d %d %d %d %d %d %s %s%n",
                                  Long.toUnsignedString(info.from().identity()),
                                  info.from().revision(), info.to().revision(),
                                  info.statistics().inputStates(),
                                  info.statistics().changedStates(), ready.work(),
                                  ready.states()[1], Long.toUnsignedString(ready.states()[2]),
                                  Long.toUnsignedString(ready.states()[3]));
            }
        }
    }
}
