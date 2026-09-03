package fr.vriege.beyondthestar.platform.minecraft.navigation.session;

import fr.vriege.beyondthestar.BeyondTheStars;
import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngine;
import fr.vriege.beyondthestar.navigation.engine.NavigationRegion;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationInfo;
import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.navigation.config.MinecraftNavigationProfile;
import fr.vriege.beyondthestar.platform.minecraft.world.coordinate.MinecraftNavigationCoordinates;
import java.util.Iterator;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.Objects;

/**
 * Worker-confined owner of persistent Minecraft Ground regions.
 *
 * <p>The access-ordered region cache keeps native build state alive across target changes and
 * bounded recovery attempts. A fast fingerprint rejects different geometry, while an exact float
 * comparison protects cache hits from hash collisions. Query-only fields such as the planning
 * target intentionally do not participate in build identity.</p>
 */
public final class GroundNavigationSession implements AutoCloseable {
    private final BeyondTheStars sdk;
    private final LinkedHashMap<GroundNavigationBuildIdentity, CachedRegion> cachedRegions =
            new LinkedHashMap<>(16, 0.75F, true);
    private NavigationEngine navigation;
    private boolean closed;

    public GroundNavigationSession(BeyondTheStars sdk) {
        this.sdk = Objects.requireNonNull(sdk, "sdk");
    }

    public PreparedGroundRegion prepare(
            WorldGeometry geometry, PlayerFrame frame, MinecraftNavigationSettings settings) {
        Objects.requireNonNull(geometry, "geometry");
        Objects.requireNonNull(frame, "frame");
        Objects.requireNonNull(settings, "settings");
        requireOpen();

        float[] worldTriangles = geometry.triangles();
        Bounds3 bounds = new Bounds3(toVec3(geometry.minimum()), toVec3(geometry.maximum()));
        GroundNavigationConfig config = MinecraftNavigationProfile.ground(frame, settings);
        GroundNavigationBuildIdentity identity = GroundNavigationBuildIdentity.capture(worldTriangles, bounds, config);
        CachedRegion cached = cachedRegions.get(identity);
        if (cached != null && cached.matches(worldTriangles, identity)) {
            return cached.prepared(navigation, worldTriangles, true);
        }

        NavigationEngine activeNavigation = navigation();
        float[] nativeTriangles = MinecraftNavigationCoordinates.toNavigationTriangleSoup(worldTriangles);
        NavigationRegion replacement =
                activeNavigation.geometry().ground(new TriangleMesh(nativeTriangles), bounds, config);
        GroundNavigationInfo info = activeNavigation.groundInfo(replacement);
        CachedRegion current = new CachedRegion(worldTriangles, identity, replacement, info);
        CachedRegion previous = cachedRegions.put(identity, current);
        if (previous != null) {
            activeNavigation.removeRegion(previous.region());
        }
        evictOverflow(activeNavigation, settings.streaming().maximumCachedRegions());
        return current.prepared(activeNavigation, worldTriangles, false);
    }

    @Override
    public void close() {
        if (closed) {
            return;
        }
        closed = true;
        cachedRegions.clear();
        if (navigation != null) {
            navigation.close();
            navigation = null;
        }
    }

    private NavigationEngine navigation() {
        if (navigation == null) {
            navigation = sdk.createNavigationEngine();
        }
        return navigation;
    }

    private void requireOpen() {
        if (closed) {
            throw new IllegalStateException("ground navigation session is closed");
        }
    }

    private void evictOverflow(NavigationEngine activeNavigation, int maximumCachedRegions) {
        Iterator<Map.Entry<GroundNavigationBuildIdentity, CachedRegion>> entries =
                cachedRegions.entrySet().iterator();
        while (cachedRegions.size() > maximumCachedRegions && entries.hasNext()) {
            CachedRegion evicted = entries.next().getValue();
            entries.remove();
            activeNavigation.removeRegion(evicted.region());
        }
    }

    private static Vec3 toVec3(fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector value) {
        return new Vec3((float) value.x(), (float) value.z(), (float) value.y());
    }

    public record PreparedGroundRegion(
            NavigationEngine navigation,
            NavigationRegion region,
            GroundNavigationInfo info,
            GroundNavigationConfig config,
            float[] worldTriangles,
            boolean cacheHit) {
        public PreparedGroundRegion {
            Objects.requireNonNull(navigation, "navigation");
            Objects.requireNonNull(region, "region");
            Objects.requireNonNull(info, "info");
            Objects.requireNonNull(config, "config");
            worldTriangles = Objects.requireNonNull(worldTriangles, "worldTriangles");
        }
    }

    private record CachedRegion(
            float[] worldTriangles,
            GroundNavigationBuildIdentity identity,
            NavigationRegion region,
            GroundNavigationInfo info) {
        private boolean matches(float[] candidateTriangles, GroundNavigationBuildIdentity candidateIdentity) {
            return identity.matches(candidateIdentity, worldTriangles, candidateTriangles);
        }

        private PreparedGroundRegion prepared(
                NavigationEngine navigation, float[] currentWorldTriangles, boolean cacheHit) {
            return new PreparedGroundRegion(
                    navigation, region, info, identity.config(), currentWorldTriangles, cacheHit);
        }
    }
}
