// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.regional;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.concurrent.locks.ReentrantReadWriteLock;
import java.util.function.Function;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeOwner;
import rgn.navigation.regional.RegionalGeometry;
import rgn.navigation.regional.RegionalStreaming;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.support.Revision;

public final class NativeRegionalStreaming extends NativeOwner implements RegionalStreaming {
    private final ReentrantReadWriteLock lifetime = new ReentrantReadWriteLock();
    private final Thread owner = Thread.currentThread();
    private volatile long workerAddress;

    private NativeRegionalStreaming(long address) {
        super(address);
        workerAddress = address;
    }

    public static NativeRegionalStreaming open(Limits limits, RevisionView revisions,
                                               Builder builder) {
        return openValue(Objects.requireNonNull(limits), Objects.requireNonNull(revisions),
                         Objects.requireNonNull(builder));
    }

    @Override
    public Frame advance(List<Observation> observations, FrameLimits limits) {
        long address = enter();
        try {
            return advanceValue(address, Objects.requireNonNull(observations),
                                Objects.requireNonNull(limits));
        } finally {
            leave();
        }
    }

    @Override
    public boolean runOne() {
        if (Thread.currentThread() == owner)
            throw new WrongThreadException("Regional geometry work requires a worker thread");
        var pin = lifetime.readLock();
        if (workerAddress == 0 || !pin.tryLock())
            return false;
        try {
            long address = workerAddress;
            return address != 0 && runOneValue(address);
        } finally {
            pin.unlock();
        }
    }

    @Override
    public RegionalGeometry.Provider residentProvider(RegionalGeometry.Provider descriptions,
                                                       Function<Revision, Key> keys) {
        checkOpen();
        Objects.requireNonNull(descriptions);
        Objects.requireNonNull(keys);
        return descriptions instanceof RegionalGeometry.ProfiledProvider
            ? new ProfiledResident(this, descriptions, keys)
            : new Resident(this, descriptions, keys);
    }

    static class Resident implements RegionalGeometry.Provider {
        private final NativeRegionalStreaming stream;
        private final RegionalGeometry.Provider descriptions;
        private final Function<Revision, Key> keys;

        Resident(NativeRegionalStreaming stream, RegionalGeometry.Provider descriptions,
                 Function<Revision, Key> keys) {
            this.stream = stream;
            this.descriptions = descriptions;
            this.keys = keys;
        }

        NativeRegionalStreaming stream() { return stream; }
        Key key(Revision requested) { return Objects.requireNonNull(keys.apply(requested)); }

        @Override
        public RegionalGeometry.Load load(Revision region, long transferBytes, long availableWork) {
            stream.checkOpen();
            return descriptions.load(region, transferBytes, availableWork);
        }
    }

    private static final class ProfiledResident extends Resident
        implements RegionalGeometry.ProfiledProvider {
        ProfiledResident(NativeRegionalStreaming stream, RegionalGeometry.Provider descriptions,
                         Function<Revision, Key> keys) {
            super(stream, descriptions, keys);
        }
    }

    @Override
    protected void destroy(long address) {
        destroyValue(address, this);
    }

    private void retireWorkers() {
        // Close the entrance first. A reader that already captured the address
        // keeps its loan until runOneValue returns; new readers observe zero.
        workerAddress = 0;
        var retirement = lifetime.writeLock();
        retirement.lock();
        retirement.unlock();
    }

    private record RevisionReply(Availability status, Optional<Long> changedFrame, long work) {}
    private record GeometryReply(Availability status, Geometry geometry, long work) {}

    private static final class Callbacks extends NativeCallback {
        private static RevisionReply revision(RevisionView view, Key key, long work) {
            var reply = view.inspect(key, work);
            return new RevisionReply(NativeRegionCallbacks.availability(reply.status()),
                                     reply.changedFrame(), reply.work());
        }
    }

    private static GeometryReply geometry(Builder builder, Key key, long bytes, long work) {
        var reply = builder.geometry(key, bytes, work);
        return new GeometryReply(NativeRegionCallbacks.availability(reply.status()),
                                 reply.geometry(), reply.work());
    }

    private static native NativeRegionalStreaming openValue(Limits limits, RevisionView revisions,
                                                            Builder builder);
    private static native Frame advanceValue(long address, List<Observation> observations,
                                             FrameLimits limits);
    private static native boolean runOneValue(long address);
    private static native void destroyValue(long address, NativeRegionalStreaming owner);
}
