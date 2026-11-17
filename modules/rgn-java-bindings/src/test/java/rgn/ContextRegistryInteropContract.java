// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.util.Optional;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSearchRegistryInput;
import rgn.internal.ffm.RgnSearchRegistryReport;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.transport.FfmLibrary;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchSpace;

/** A real C registry can neither be borrowed nor used by a JNI context. */
public final class ContextRegistryInteropContract {
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        FfmLibrary.load(Path.of(args[2]));
        try (var arena = Arena.ofConfined()) {
            var input = RgnSearchRegistryInput.allocate(arena);
            var address = arena.allocate(ValueLayout.ADDRESS);
            var report = RgnSearchRegistryReport.allocate(arena);
            RgnSearchRegistryInput.maximumStrategies(input, 16);
            RgnSearchRegistryInput.maximumKeyBytes(input, 4096);
            RgnSearchRegistryInput.work(input, 1_000_000);
            var status = RgnNative.rgnSearchRegistryCreate(input, address, report);
            var handle = address.get(ValueLayout.ADDRESS, 0);
            if (status != RgnNative.rgnReady() || handle.equals(MemorySegment.NULL))
                throw new AssertionError("Could not create the C registry: " + status);
            try (var registry = new ForeignRegistry(handle)) {
                JniPublicContextContract.refusesForeignRegistry(registry);
            }
        }
        System.out.println("PASS JNI context rejects a C registry before calling the host");
    }

    private record ForeignRegistry(MemorySegment handle) implements SearchRegistry {
        public Report add(String key, SearchAlgorithm algorithm) {
            throw new AssertionError("Unexpected registration on the foreign registry");
        }
        public Report inspect() {
            throw new AssertionError("Unexpected inspection of the foreign registry");
        }
        public Optional<Throwable> retirementFailure() {
            throw new AssertionError("Unexpected diagnostic from the foreign registry");
        }
        public SearchQuery.Build open(SearchSpace source, SearchQuery.Request request) {
            throw new AssertionError("Unexpected query on the foreign registry");
        }
        public void close() {
            var status = RgnNative.rgnSearchRegistryDestroy(handle);
            if (status != RgnNative.rgnReady())
                throw new AssertionError("Could not close the C registry: " + status);
        }
    }
}
