// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.search;

import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import java.nio.CharBuffer;
import java.nio.charset.StandardCharsets;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.internal.ffm.RgnSearchKey;
import rgn.internal.ffm.RgnSearchLimits;
import rgn.internal.ffm.RgnSearchReport;
import rgn.internal.ffm.RgnSearchPathStep;
import rgn.internal.ffm.RgnSearchStatistics;
import rgn.internal.ffm.RgnNative;
import rgn.internal.transport.GeometryWire;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchAlgorithm;
import rgn.internal.transport.NativeStatus;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchSpace;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;
import rgn.support.Status;

/** Search value conversion only; explicit closed codes, never Java enum ordinals. */
public final class SearchWire {
    private static final SearchSpace.Availability[] SOURCE_AVAILABILITY =
        SearchSpace.Availability.values();
    private SearchWire() {}
    public static SearchQuery.Step step(MemorySegment value) {
        return new SearchQuery.Step(RgnSearchPathStep.state(value),
                                    RgnSearchPathStep.hasAction(value) == 0
                                        ? OptionalLong.empty()
                                        : OptionalLong.of(RgnSearchPathStep.action(value)),
                                    RgnSearchPathStep.cost(value));
    }

    public static int strategy(SearchStrategy value) {
        return switch (value) {
            case A_STAR -> RgnNative.rgnAStar();
            case DIJKSTRA -> RgnNative.rgnDijkstra();
        };
    }

    public static int strategy(IncrementalStrategy value) {
        return switch (value) {
            case LPA_STAR -> RgnNative.rgnLpaStar();
            case D_STAR_LITE -> RgnNative.rgnDStarLite();
            case D_STAR -> RgnNative.rgnDStar();
        };
    }

    /** Logical payload/visited bytes. Host objects, metadata and arena overhead are separate. */
    public static final class Payload implements SegmentAllocator {
        private final SegmentAllocator allocator;
        private final long maximum;
        private long used;
        private Status failure;
        public Payload(SegmentAllocator allocator, long maximum) {
            this.allocator = allocator;
            this.maximum = maximum;
        }
        public long used() { return used; }
        public Status failure() { return failure; }
        public void refuse(Status status) {
            if (failure == null)
                failure = status;
        }
        public void charge(long bytes) {
            if (bytes < 0 || bytes > maximum - used) {
                refuse(Status.MEMORY_LIMIT);
                throw new SearchException(failure);
            }
            used += bytes;
        }
        @Override
        public MemorySegment allocate(long bytes, long alignment) {
            charge(bytes);
            return allocator.allocate(bytes, alignment);
        }
        /** O(K) scan/UTF-8 encoding, bounded before allocation; no intermediate key byte array. */
        public void key(MemorySegment output, String value, long maximumKeyBytes) {
            if (value.isEmpty() || value.length() > maximumKeyBytes)
                throw new SearchException(Status.INVALID);
            if (value.length() > maximum - used) {
                refuse(Status.MEMORY_LIMIT);
                throw new SearchException(failure);
            }
            long bytes = 0;
            for (int i = 0; i < value.length();) {
                int point = value.codePointAt(i);
                int width = Character.charCount(point);
                if (width == 1 && Character.isSurrogate(value.charAt(i)))
                    throw new SearchException(Status.INVALID);
                bytes += point < 0x80 ? 1 : point < 0x800 ? 2 : width + 2;
                if (bytes > maximumKeyBytes || bytes > Integer.MAX_VALUE)
                    throw new SearchException(Status.INVALID);
                i += width;
            }
            var memory = allocate(bytes, 1);
            var encoder = StandardCharsets.UTF_8.newEncoder();
            var buffer = memory.asByteBuffer();
            if (!encoder.encode(CharBuffer.wrap(value), buffer, true).isUnderflow() ||
                !encoder.flush(buffer).isUnderflow())
                throw new SearchException(Status.INVALID);
            RgnSearchKey.data(output, memory);
            RgnSearchKey.bytes(output, bytes);
        }
    }
    public static void limits(MemorySegment output, SearchQuery.Limits value) {
        RgnSearchLimits.maximumStates(output, value.maximumStates());
        RgnSearchLimits.maximumQueuedEntries(output, value.maximumQueuedEntries());
        RgnSearchLimits.maximumBytes(output, value.maximumBytes());
    }
    public static int availability(SearchSpace.Availability value) {
        return switch (value) {
            case READY -> RgnNative.rgnSearchSourceReady();
            case MISSING_DATA -> RgnNative.rgnSearchSourceMissingData();
            case UNSUPPORTED -> RgnNative.rgnSearchSourceUnsupported();
            case INVALID -> RgnNative.rgnSearchSourceInvalid();
            case WORK_LIMIT -> RgnNative.rgnSearchSourceWorkLimit();
            case MEMORY_LIMIT -> RgnNative.rgnSearchSourceMemoryLimit();
            case STATE_LIMIT -> RgnNative.rgnSearchSourceStateLimit();
            case STALE -> RgnNative.rgnSearchSourceStale();
            case ALLOCATION_FAILURE -> RgnNative.rgnSearchSourceAllocationFailure();
            case CALLBACK_FAILURE -> RgnNative.rgnSearchSourceCallbackFailure();
            case NUMERIC_RANGE -> RgnNative.rgnSearchSourceNumericRange();
        };
    }
    public static SearchQuery.Phase phase(int code) {
        if (code == RgnNative.rgnSearchInProgress())
            return SearchQuery.Phase.IN_PROGRESS;
        if (code == RgnNative.rgnSearchFound())
            return SearchQuery.Phase.FOUND;
        if (code == RgnNative.rgnSearchNoPath())
            return SearchQuery.Phase.NO_PATH;
        if (code == RgnNative.rgnSearchWorkLimit())
            return SearchQuery.Phase.WORK_LIMIT;
        if (code == RgnNative.rgnSearchMemoryLimit())
            return SearchQuery.Phase.MEMORY_LIMIT;
        if (code == RgnNative.rgnSearchStateLimit())
            return SearchQuery.Phase.STATE_LIMIT;
        if (code == RgnNative.rgnSearchFrontierLimit())
            return SearchQuery.Phase.FRONTIER_LIMIT;
        if (code == RgnNative.rgnSearchMissingData())
            return SearchQuery.Phase.MISSING_DATA;
        if (code == RgnNative.rgnSearchStale())
            return SearchQuery.Phase.STALE;
        if (code == RgnNative.rgnSearchUnsupported())
            return SearchQuery.Phase.UNSUPPORTED;
        if (code == RgnNative.rgnSearchInvalidSource())
            return SearchQuery.Phase.INVALID_SOURCE;
        if (code == RgnNative.rgnSearchCancelled())
            return SearchQuery.Phase.CANCELLED;
        if (code == RgnNative.rgnSearchAllocationFailure())
            return SearchQuery.Phase.ALLOCATION_FAILURE;
        if (code == RgnNative.rgnSearchCallbackFailure())
            return SearchQuery.Phase.CALLBACK_FAILURE;
        if (code == RgnNative.rgnSearchNumericRange())
            return SearchQuery.Phase.NUMERIC_RANGE;
        throw new LinkageError("Unknown native search phase: " + code);
    }
    public static int phase(SearchQuery.Phase phase) {
        return switch (phase) {
            case IN_PROGRESS -> RgnNative.rgnSearchInProgress();
            case FOUND -> RgnNative.rgnSearchFound();
            case NO_PATH -> RgnNative.rgnSearchNoPath();
            case WORK_LIMIT -> RgnNative.rgnSearchWorkLimit();
            case MEMORY_LIMIT -> RgnNative.rgnSearchMemoryLimit();
            case STATE_LIMIT -> RgnNative.rgnSearchStateLimit();
            case FRONTIER_LIMIT -> RgnNative.rgnSearchFrontierLimit();
            case MISSING_DATA -> RgnNative.rgnSearchMissingData();
            case STALE -> RgnNative.rgnSearchStale();
            case UNSUPPORTED -> RgnNative.rgnSearchUnsupported();
            case INVALID_SOURCE -> RgnNative.rgnSearchInvalidSource();
            case CANCELLED -> RgnNative.rgnSearchCancelled();
            case ALLOCATION_FAILURE -> RgnNative.rgnSearchAllocationFailure();
            case CALLBACK_FAILURE -> RgnNative.rgnSearchCallbackFailure();
            case NUMERIC_RANGE -> RgnNative.rgnSearchNumericRange();
        };
    }
    public static SearchSpace.Availability availability(int code) {
        for (var value : SOURCE_AVAILABILITY)
            if (availability(value) == code)
                return value;
        throw new LinkageError("Unknown native source availability: " + code);
    }
    public static SearchQuery.Report report(Status status, MemorySegment output, long bytes,
                                            Throwable failure) {
        var value = RgnSearchReport.statistics(output);
        var stats = statistics(value);
        return new SearchQuery.Report(
            status, GeometryWire.revision(RgnSearchReport.revision(output)),
            phase(RgnSearchReport.status(output)), RgnSearchReport.pathSize(output),
            RgnSearchReport.cost(output), stats, RgnSearchReport.outputPeakBytes(output),
            RgnSearchReport.transportControlBytes(output), bytes, Optional.ofNullable(failure));
    }
    public static SearchQuery.Statistics statistics(MemorySegment value) {
        return new SearchQuery.Statistics(
            RgnSearchStatistics.work(value), RgnSearchStatistics.sourceCalls(value),
            RgnSearchStatistics.expansions(value), RgnSearchStatistics.generated(value),
            RgnSearchStatistics.staleEntries(value), RgnSearchStatistics.states(value),
            RgnSearchStatistics.queued(value), RgnSearchStatistics.residentBytes(value),
            RgnSearchStatistics.peakBytes(value), RgnSearchStatistics.controlBytes(value));
    }
    public static SearchQuery.Report refusal(Status status, SearchQuery.Report previous, long bytes,
                                             Throwable failure) {
        if (previous == null)
            return new SearchQuery.Report(status, new Revision(0, 0),
                                          SearchQuery.Phase.INVALID_SOURCE, 0, 0,
                                          new SearchQuery.Statistics(0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
                                          0, 0, bytes, Optional.ofNullable(failure));
        return new SearchQuery.Report(status, previous.revision(), previous.phase(),
                                      previous.pathSize(), previous.cost(), previous.statistics(),
                                      previous.outputPeakBytes(), previous.transportControlBytes(),
                                      bytes, Optional.ofNullable(failure));
    }
    public static void snapshot(MemorySegment output, SearchAlgorithm.Snapshot value) {
        GeometryWire.write(RgnSearchReport.revision(output), value.revision());
        RgnSearchReport.status(output, SearchWire.phase(value.phase()));
        RgnSearchReport.pathSize(output, value.pathSize());
        RgnSearchReport.cost(output, value.cost());
        var stats = RgnSearchReport.statistics(output);
        RgnSearchStatistics.states(stats, value.states());
        RgnSearchStatistics.queued(stats, value.queued());
        RgnSearchStatistics.staleEntries(stats, value.staleEntries());
    }
    public static SearchAlgorithm.Snapshot readSnapshot(MemorySegment report) {
        var stats = RgnSearchReport.statistics(report);
        return new SearchAlgorithm.Snapshot(
            GeometryWire.revision(RgnSearchReport.revision(report)),
            SearchWire.phase(RgnSearchReport.status(report)), RgnSearchReport.pathSize(report),
            RgnSearchReport.cost(report), RgnSearchStatistics.states(stats),
            RgnSearchStatistics.queued(stats), RgnSearchStatistics.staleEntries(stats));
    }
    public static SearchSpace.Availability unavailable(int code) {
        return switch (NativeStatus.decode(code)) {
            case MISSING_DATA -> SearchSpace.Availability.MISSING_DATA;
            case UNSUPPORTED -> SearchSpace.Availability.UNSUPPORTED;
            case WORK_LIMIT -> SearchSpace.Availability.WORK_LIMIT;
            case MEMORY_LIMIT -> SearchSpace.Availability.MEMORY_LIMIT;
            case STALE -> SearchSpace.Availability.STALE;
            case ALLOCATION_FAILURE -> SearchSpace.Availability.ALLOCATION_FAILURE;
            case CALLBACK_FAILURE -> SearchSpace.Availability.CALLBACK_FAILURE;
            case NUMERIC_RANGE -> SearchSpace.Availability.NUMERIC_RANGE;
            default -> SearchSpace.Availability.INVALID;
        };
    }
}
