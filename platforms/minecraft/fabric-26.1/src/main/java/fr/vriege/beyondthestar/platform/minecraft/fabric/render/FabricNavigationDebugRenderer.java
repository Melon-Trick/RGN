package fr.vriege.beyondthestar.platform.minecraft.fabric.render;

import fr.vriege.beyondthestar.platform.minecraft.fabric.render.hud.HudPanelRenderer;
import fr.vriege.beyondthestar.platform.minecraft.fabric.render.world.FabricWorldSceneRenderer;
import fr.vriege.beyondthestar.platform.minecraft.presentation.navigation.NavigationDebugPresenter;
import java.util.Objects;
import net.fabricmc.fabric.api.client.rendering.v1.hud.HudElementRegistry;
import net.fabricmc.fabric.api.client.rendering.v1.hud.VanillaHudElements;
import net.minecraft.client.Minecraft;
import net.minecraft.client.gui.GuiGraphicsExtractor;
import net.minecraft.resources.Identifier;

/** Connects common debug presentation models to Fabric's HUD and world-render callbacks. */
public final class FabricNavigationDebugRenderer {
    private static final int PANEL_LEFT = 8;
    private static final int PANEL_TOP = 8;

    private final NavigationDebugPresenter presenter;
    private final HudPanelRenderer hudRenderer;

    public FabricNavigationDebugRenderer(NavigationDebugPresenter presenter) {
        this.presenter = Objects.requireNonNull(presenter, "presenter");
        hudRenderer = new HudPanelRenderer(presenter.theme());
    }

    /** Registers the two Fabric rendering adapters. */
    public void install() {
        HudElementRegistry.attachElementBefore(
                VanillaHudElements.CHAT,
                Identifier.fromNamespaceAndPath("beyond_the_stars", "navigation_debug"),
                this::renderHud);
        new FabricWorldSceneRenderer(presenter::scene).install();
    }

    private void renderHud(GuiGraphicsExtractor graphics, net.minecraft.client.DeltaTracker deltaTracker) {
        if (!presenter.enabled()) {
            return;
        }
        Minecraft minecraft = Minecraft.getInstance();
        hudRenderer.render(
                graphics, minecraft.font, PANEL_LEFT, PANEL_TOP, presenter.preferredPanelWidth(), presenter.panel());
    }
}
