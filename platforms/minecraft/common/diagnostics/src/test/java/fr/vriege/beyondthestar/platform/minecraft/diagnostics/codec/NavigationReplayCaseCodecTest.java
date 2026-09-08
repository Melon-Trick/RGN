package fr.vriege.beyondthestar.platform.minecraft.diagnostics.codec;

import static org.junit.jupiter.api.Assertions.assertArrayEquals;
import static org.junit.jupiter.api.Assertions.assertEquals;

import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.model.NavigationReplayCase;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import org.junit.jupiter.api.Test;

final class NavigationReplayCaseCodecTest {
    @Test
    void roundTripsACompletePortableCase() throws Exception {
        WorldVector start = new WorldVector(1.25, 64.0, -2.5);
        WorldVector target = new WorldVector(4.0, 65.0, 3.0);
        float[] triangles = {0.0F, 64.0F, 0.0F, 1.0F, 64.0F, 0.0F, 0.0F, 64.0F, 1.0F};
        WorldGeometry geometry = new WorldGeometry(
                new WorldVector(0.0, 60.0, -4.0), new WorldVector(8.0, 70.0, 8.0), target, true, triangles);
        PlayerFrame player = new PlayerFrame(42L, 0.05F, start, WorldVector.ZERO, 90.0F, -5.0F, true, false, true);
        var defaults = MinecraftNavigationSettings.defaults();
        var settings = new MinecraftNavigationSettings(
                defaults.capture(),
                defaults.groundMesh(),
                defaults.query(),
                defaults.agent(),
                defaults.following(),
                defaults.streaming(),
                defaults.recovery(),
                new MinecraftNavigationSettings.Preview(0.125F, 256));
        NavigationReplayCase original = new NavigationReplayCase(
                NavigationReplayCase.CURRENT_SCHEMA_VERSION,
                "BTS-case",
                NavigationReplayCase.MINECRAFT_GROUND_PROFILE,
                "path-query",
                "NativeException",
                geometry,
                player,
                target,
                0.35,
                settings);

        ByteArrayOutputStream encoded = new ByteArrayOutputStream();
        NavigationReplayCaseCodec.write(encoded, original);
        NavigationReplayCase decoded = NavigationReplayCaseCodec.read(new ByteArrayInputStream(encoded.toByteArray()));

        assertEquals(original.sourceReportId(), decoded.sourceReportId());
        assertEquals(original.profile(), decoded.profile());
        assertEquals(original.settings(), decoded.settings());
        assertEquals(original.playerFrame(), decoded.playerFrame());
        assertEquals(original.requestedTarget(), decoded.requestedTarget());
        assertEquals(original.geometry().minimum(), decoded.geometry().minimum());
        assertEquals(original.geometry().maximum(), decoded.geometry().maximum());
        assertEquals(original.geometry().planningTarget(), decoded.geometry().planningTarget());
        assertEquals(original.geometry().finalTarget(), decoded.geometry().finalTarget());
        assertArrayEquals(triangles, decoded.geometry().triangles());
    }
}
