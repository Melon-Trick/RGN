package fr.vriege.beyondthestar.platform.minecraft.fabric.command;

/** Installs the BeyondTheStars command catalog into Fabric's client command dispatcher. */
public final class FabricNavigationCommands {
    private FabricNavigationCommands() {}

    public static void register() {
        FabricClientCommandAdapter.register(BeyondTheStarsCommandCatalog.create());
    }
}
