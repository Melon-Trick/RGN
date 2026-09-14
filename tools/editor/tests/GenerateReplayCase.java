import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.codec.NavigationReplayCaseCodec;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.model.NavigationReplayCase;
import java.nio.file.Files;
import java.nio.file.Path;

/** Generates the importer fixture through the production Java writer, not a second codec. */
public final class GenerateReplayCase {
    public static void main(String[] args) throws Exception {
        var start = new WorldVector(-8, 2, -8);
        var goal = new WorldVector(8, 2, 8);
        var geometry = new WorldGeometry(new WorldVector(-16, -2, -16),
            new WorldVector(16, 8, 16), goal, true,
            new float[] {-16,0,-16,16,0,16,16,0,-16, -16,0,-16,-16,0,16,16,0,16});
        var player = new PlayerFrame(1, .05F, start, new WorldVector(0,0,0), 0,0,true,false,false);
        var capture = new NavigationReplayCase(NavigationReplayCase.CURRENT_SCHEMA_VERSION,
            "editor-codec-fixture", NavigationReplayCase.MINECRAFT_GROUND_PROFILE,
            "test", "none", geometry, player, goal, .35, MinecraftNavigationSettings.defaults());
        try (var output = Files.newOutputStream(Path.of(args[0]))) {
            NavigationReplayCaseCodec.write(output, capture);
        }
        try (var input = Files.newInputStream(Path.of(args[0]))) {
            if (NavigationReplayCaseCodec.read(input).geometry().triangleCount() != 2)
                throw new AssertionError("Production codec roundtrip failed");
        }
    }
}
