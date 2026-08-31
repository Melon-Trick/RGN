package fr.vriege.beyondthestar.platform.minecraft.fabric.render.hud;

import java.util.Objects;
import java.util.function.ToIntFunction;

/** Unicode-safe single-line overflow policy shared by all HUD renderers. */
public final class HudTextFitter {
    private static final String ELLIPSIS = "…";

    private HudTextFitter() {}

    /**
     * Fits text inside an exact pixel budget, appending an ellipsis when content is removed.
     *
     * @param text source label
     * @param maximumWidth available width in pixels
     * @param measure function returning the rendered width of a string
     * @return the original label, a shortened label, or an empty string when even an ellipsis cannot fit
     */
    public static String fit(String text, int maximumWidth, ToIntFunction<String> measure) {
        Objects.requireNonNull(text, "text");
        Objects.requireNonNull(measure, "measure");
        if (maximumWidth <= 0) {
            return "";
        }
        if (measure.applyAsInt(text) <= maximumWidth) {
            return text;
        }
        int ellipsisWidth = measure.applyAsInt(ELLIPSIS);
        if (ellipsisWidth > maximumWidth) {
            return "";
        }
        int low = 0;
        int high = text.codePointCount(0, text.length());
        while (low < high) {
            int middle = (low + high + 1) >>> 1;
            String candidate = text.substring(0, text.offsetByCodePoints(0, middle)) + ELLIPSIS;
            if (measure.applyAsInt(candidate) <= maximumWidth) {
                low = middle;
            } else {
                high = middle - 1;
            }
        }
        return text.substring(0, text.offsetByCodePoints(0, low)) + ELLIPSIS;
    }
}
