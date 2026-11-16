// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.profile;

import java.util.List;
import java.util.Objects;
import java.util.OptionalDouble;
import rgn.internal.jni.geometry.ground.NativeGroundMesh;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.movement.AnchorValidator;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationOptions;
import rgn.navigation.NavigationPlan;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundProfileHandle;
import rgn.navigation.ground.GroundRequest.Attempt;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.ground.GroundRequest.Limits;
import rgn.navigation.ground.GroundRequest.Settings;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.support.Revision;
import rgn.support.Status;

/** Ground facade over the common profile and its normal context/plan opening. */
public final class BoundGroundProfile implements GroundProfileHandle {
    private final Thread owner = Thread.currentThread();
    private final NavigationProfile profile;
    private final GroundSource source;
    private final AttemptLimits defaults;
    private boolean opening;

    private BoundGroundProfile(NavigationProfile profile, GroundSource source,
                               AttemptLimits defaults) {
        this.profile = profile;
        this.source = source;
        this.defaults = defaults;
    }

    public static GroundProfileHandle resolve(Revision profile, Revision catalogueRevision,
        List<NamedMove> catalogue, List<String> selection, Settings settings, Limits limits,
        SetupLimits setup, NavigationOptions options) {
        if (NativeRawQuery.ownerCallActive())
            throw ProfileOpenings.failed(Status.REENTRANT, 0, null);
        Objects.requireNonNull(options);
        double spacing = settings.edgeSpacing();
        double projection = settings.projectionDistance();
        if (!Double.isFinite(spacing) || spacing <= 0 || !Double.isFinite(projection) ||
            projection < 0)
            throw ProfileOpenings.failed(Status.INVALID, 0, null);
        long entries = limits.movementChoices();
        // O(C + S) bounded input references and work for C catalogue and S selected
        // entries. The common builder accounts for conversion and native tables.
        var keys = BoundProfileBuilder.capture(selection, entries);
        var moves = BoundProfileBuilder.capture(catalogue, entries).stream()
            .map(move -> new NavigationProfile.NamedMove(
                move.key(), move.movement(), OptionalDouble.empty()))
            .toList();
        var source = new GroundSource(spacing, projection, limits.sourceStates(),
                                      limits.sourceBytes());
        var defaults = AttemptLimits.from(limits);
        try (var builder = new BoundProfileBuilder(null)) {
            builder.routing(settings.strategy())
                .execution(new PreparationSettings(settings.positionError(), settings.velocityError(),
                                                   settings.timeError(), settings.maximumStep()))
                .limits(new NavigationProfile.Limits(
                    limits.searchStates(), limits.queueEntries(), limits.searchBytes(),
                    limits.pathBytes(), limits.checkBytes(), limits.sequencePhases(),
                    limits.sequenceScratchBytes(), limits.sequenceBytes(), limits.samplingBytes()))
                .movements(moves, keys);
            if (options.smoothing() != null)
                builder.smoothing(options.smoothing());
            if (options.following() != null)
                builder.following(options.following());
            var resolved = builder.resolve(profile, catalogueRevision,
                new NavigationProfile.SetupLimits(setup.work(), setup.inputBytes(), entries,
                    setup.keyBytes(), setup.catalogueBytes(), setup.selectionBytes()));
            boolean published = false;
            try {
                var value = new BoundGroundProfile(resolved, source, defaults);
                published = true;
                return value;
            } finally {
                if (!published)
                    resolved.close();
            }
        }
    }

    @Override
    public long setupWork() { return profile.setupWork(); }

    @Override
    public NavigationPlan open(Attempt attempt, GroundHost host, AnchorValidator anchors) {
        return open(attempt, host, anchors, defaults);
    }

    @Override
    public NavigationPlan open(Attempt attempt, GroundHost host, AnchorValidator anchors,
                               AttemptLimits limits) {
        available();
        var peer = NativeProfile.nativeValue(profile);
        // O(1) facade pin covers the complete Java opening, including list getters
        // and host anchors. The native calls borrow and retain their own captures.
        opening = true;
        try {
            Objects.requireNonNull(host);
            int triangles = preflight(attempt, limits);
            return ProfileOpenings.ground(peer, attempt, source, limits, host, anchors, null,
                                          triangles);
        } finally {
            opening = false;
        }
    }

    private static int preflight(Attempt attempt, AttemptLimits limits) {
        int triangles = attempt.mesh().triangles().size();
        if (triangles <= 0)
            throw ProfileOpenings.failed(Status.INVALID, 0, null);
        var geometry = NativeGroundMesh.controls();
        if (limits.inputBytes() < geometry.buildBytes() ||
            triangles > (limits.inputBytes() - geometry.buildBytes()) / geometry.triangleBytes() ||
            limits.inputBytes() < NativeContext.controls().groundBytes())
            throw ProfileOpenings.failed(Status.MEMORY_LIMIT, 0, null);
        if (triangles > limits.work())
            throw ProfileOpenings.failed(Status.WORK_LIMIT, 0, null);
        // The specialized contract holds triangle credits before dispatching
        // anchors. The mesh owner charges them during its actual conversion.
        return triangles;
    }

    @Override
    public void close() {
        available();
        profile.close();
    }

    private void available() {
        if (Thread.currentThread() != owner)
            throw ProfileOpenings.failed(Status.WRONG_THREAD, 0, null);
        if (opening)
            throw ProfileOpenings.failed(Status.REENTRANT, 0, null);
    }
}
