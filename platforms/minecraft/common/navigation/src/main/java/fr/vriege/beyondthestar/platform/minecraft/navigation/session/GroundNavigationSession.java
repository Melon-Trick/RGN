package fr.vriege.beyondthestar.platform.minecraft.navigation.session;

import fr.vriege.beyondthestar.BeyondTheStars;
import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.engine.GroundStream;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngine;
import fr.vriege.beyondthestar.navigation.engine.NavigationRegion;
import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionPolicy;
import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionTarget;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationInfo;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingUpdate;
import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.navigation.config.MinecraftNavigationProfile;
import fr.vriege.beyondthestar.platform.minecraft.world.coordinate.MinecraftNavigationCoordinates;
import java.util.Objects;

/**
 * Worker-confined geometry adapter for one persistent native-owned Minecraft Ground world.
 *
 * <p>Minecraft supplies coordinate-converted geometry and policy only. Native code owns tiling,
 * hashes, dirty borders, portal topology and progressive publication. A prepared agent may be
 * transferred to the game thread for following. The client clears that follower before submitting
 * another geometry build, and closes all transferred agents before closing this session.</p>
 */
public final class GroundNavigationSession implements AutoCloseable {
    private final BeyondTheStars sdk;
    private NavigationEngine navigation;
    private GroundStream groundStream;
    private GroundNavigationBuildIdentity retainedIdentity;
    private float[] retainedWorldTriangles;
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
        GroundNavigationConfig groundConfig = MinecraftNavigationProfile.ground(frame, settings);
        GroundStreamingConfig streamingConfig = streamingPolicy(settings);
        GroundNavigationBuildIdentity candidateIdentity =
                GroundNavigationBuildIdentity.capture(worldTriangles, bounds, groundConfig, streamingConfig);
        NavigationEngine activeNavigation = navigation();

        GroundStreamingUpdate update;
        boolean cacheHit = canReuse(candidateIdentity, worldTriangles);
        if (cacheHit) {
            update = reusedUpdate(groundStream.lastUpdate(), worldTriangles.length / 9L);
        } else {
            float[] nativeTriangles = MinecraftNavigationCoordinates.toNavigationTriangleSoup(worldTriangles);
            TriangleMesh mesh = new TriangleMesh(nativeTriangles);
            if (groundStream == null) {
                groundStream = activeNavigation.geometry().groundStream(mesh, bounds, groundConfig, streamingConfig);
                update = groundStream.lastUpdate();
            } else {
                update = groundStream.synchronize(mesh, bounds, groundConfig, streamingConfig);
            }
            retainedIdentity = candidateIdentity;
            retainedWorldTriangles = worldTriangles;
        }

        NavigationRegion region = groundStream.region();
        GroundNavigationInfo info = activeNavigation.groundInfo(region);
        return new PreparedGroundRegion(activeNavigation, region, info, groundConfig, worldTriangles, update, cacheHit);
    }

    @Override
    public void close() {
        if (closed) {
            return;
        }
        closed = true;
        groundStream = null;
        retainedIdentity = null;
        retainedWorldTriangles = null;
        if (navigation != null) {
            navigation.close();
            navigation = null;
        }
    }

    private NavigationEngine navigation() {
        if (navigation == null) {
            navigation = sdk.createNavigationEngine();
            navigation
                    .actions()
                    .register(
                            NavigationActionTarget.DOMAIN,
                            NavigationDomains.GROUND,
                            NavigationActionPolicy.DEFAULT.withLandingSupport(true));
        }
        return navigation;
    }

    private void requireOpen() {
        if (closed) {
            throw new IllegalStateException("ground navigation session is closed");
        }
    }

    private boolean canReuse(GroundNavigationBuildIdentity candidateIdentity, float[] candidateTriangles) {
        if (groundStream == null || retainedIdentity == null || retainedWorldTriangles == null) {
            return false;
        }
        GroundStreamingUpdate previous = groundStream.lastUpdate();
        return previous.pendingRefinementCount() == 0
                && retainedIdentity.matches(candidateIdentity, retainedWorldTriangles, candidateTriangles);
    }

    private static GroundStreamingUpdate reusedUpdate(GroundStreamingUpdate previous, long inputTriangleCount) {
        return new GroundStreamingUpdate(
                previous.revision(),
                inputTriangleCount,
                previous.activeTileCount(),
                previous.activeTileCount(),
                0L,
                0L,
                0L,
                0L,
                0L,
                0L,
                0L);
    }

    private static GroundStreamingConfig streamingPolicy(MinecraftNavigationSettings settings) {
        GroundStreamingConfig defaults = GroundStreamingConfig.defaults();
        return new GroundStreamingConfig(
                defaults.tileSize(),
                defaults.tileBorder(),
                defaults.coarseCellScale(),
                Math.max(defaults.maximumTiles(), settings.streaming().maximumCachedRegions() * 32L),
                defaults.maximumInputTriangles(),
                defaults.maximumTriangleReferences(),
                defaults.asynchronousRefinement());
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
            GroundStreamingUpdate streaming,
            boolean cacheHit) {
        public PreparedGroundRegion {
            Objects.requireNonNull(navigation, "navigation");
            Objects.requireNonNull(region, "region");
            Objects.requireNonNull(info, "info");
            Objects.requireNonNull(config, "config");
            Objects.requireNonNull(streaming, "streaming");
            worldTriangles = Objects.requireNonNull(worldTriangles, "worldTriangles");
        }
    }
}
