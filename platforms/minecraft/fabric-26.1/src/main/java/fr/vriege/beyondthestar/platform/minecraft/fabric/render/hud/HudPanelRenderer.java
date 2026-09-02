package fr.vriege.beyondthestar.platform.minecraft.fabric.render.hud;

import fr.vriege.beyondthestar.platform.minecraft.presentation.hud.HudElement;
import fr.vriege.beyondthestar.platform.minecraft.presentation.hud.HudPanel;
import fr.vriege.beyondthestar.platform.minecraft.presentation.hud.HudProgress;
import fr.vriege.beyondthestar.platform.minecraft.presentation.hud.HudText;
import fr.vriege.beyondthestar.platform.minecraft.presentation.hud.HudTextFitter;
import fr.vriege.beyondthestar.platform.minecraft.presentation.hud.HudTheme;
import java.util.Objects;
import net.minecraft.client.gui.Font;
import net.minecraft.client.gui.GuiGraphicsExtractor;

/** Responsive layout and clipping backend for immutable {@link HudPanel} models. */
public final class HudPanelRenderer {
    private static final int SCREEN_MARGIN = 8;
    private final HudTheme theme;

    public HudPanelRenderer(HudTheme theme) {
        this.theme = Objects.requireNonNull(theme, "theme");
    }

    /** Draws a panel whose measured bounds can never exceed the current GUI viewport. */
    public void render(
            GuiGraphicsExtractor graphics, Font font, int left, int top, int preferredWidth, HudPanel panel) {
        Objects.requireNonNull(graphics, "graphics");
        Objects.requireNonNull(font, "font");
        Objects.requireNonNull(panel, "panel");
        int availableWidth = Math.max(0, graphics.guiWidth() - left - SCREEN_MARGIN);
        int width = Math.clamp(preferredWidth, 0, availableWidth);
        if (width <= theme.accentWidth()) {
            return;
        }
        int availableHeight = Math.max(0, graphics.guiHeight() - top - SCREEN_MARGIN);
        int height = Math.min(measuredHeight(panel), availableHeight);
        if (height <= 0) {
            return;
        }
        graphics.fill(left, top, left + width, top + height, theme.backgroundColor());
        graphics.fill(left, top, left + theme.accentWidth(), top + height, panel.accentColor());

        int contentLeft = left + theme.accentWidth() + theme.padding();
        int contentWidth = Math.max(0, width - theme.accentWidth() - theme.padding() * 2);
        int y = top + theme.padding();
        graphics.enableScissor(left, top, left + width, top + height);
        try {
            drawText(graphics, font, panel.title(), contentLeft, y, contentWidth, theme.contentColor());
            y += theme.rowHeight();
            for (HudElement element : panel.elements()) {
                switch (element) {
                    case HudText text -> {
                        drawText(graphics, font, text.value(), contentLeft, y, contentWidth, text.color());
                        y += theme.rowHeight();
                    }
                    case HudProgress progress -> {
                        int barTop = y + Math.max(0, (theme.rowHeight() - theme.progressHeight()) / 2);
                        graphics.fill(
                                contentLeft,
                                barTop,
                                contentLeft + contentWidth,
                                barTop + theme.progressHeight(),
                                theme.trackColor());
                        graphics.fill(
                                contentLeft,
                                barTop,
                                contentLeft + (int) Math.round(contentWidth * progress.value()),
                                barTop + theme.progressHeight(),
                                progress.color());
                        y += theme.rowHeight();
                    }
                }
            }
        } finally {
            graphics.disableScissor();
        }
    }

    private int measuredHeight(HudPanel panel) {
        return theme.padding() * 2 + theme.rowHeight() * (1 + panel.elements().size());
    }

    private void drawText(GuiGraphicsExtractor graphics, Font font, String text, int x, int y, int width, int color) {
        String fitted = HudTextFitter.fit(text, width, font::width);
        graphics.text(font, fitted, x, y, color, theme.textShadow());
    }
}
