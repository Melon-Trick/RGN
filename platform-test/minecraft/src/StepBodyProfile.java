// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import org.bukkit.attribute.Attribute;
import org.bukkit.entity.Player;

/** Configures the fixture's scale and waits for an actual Paper box. */
final class StepBodyProfile {
    private record Size(double width, double height) {
        static Size of(Player player) {
            var box = player.getBoundingBox();
            return new Size(box.getWidthX(), box.getHeight());
        }
    }

    private final double small = Double.parseDouble(System.getProperty("rgn.minecraft.player.step-profile-small"));
    private final double enlarged = Double.parseDouble(System.getProperty("rgn.minecraft.player.step-profile-enlarged"));
    private final int ceiling = Integer.getInteger("rgn.minecraft.player.step-profile-ceiling", 0);
    private final int settleTicks = Integer.getInteger("rgn.minecraft.player.step-profile-settle", 0);
    private final boolean reduced;
    private Player candidate;
    private Size ordinary;
    private Size prepared;
    private int clientTicks;
    private boolean resizing;

    StepBodyProfile(boolean reduced) {
        require(Double.isFinite(small) && Double.isFinite(enlarged) && small > 0 && small < enlarged
            && enlarged <= Attribute.SCALE.getDefaultValue() && ceiling > 0 && settleTicks > 0,
            "Invalid step body profile");
        this.reduced = reduced;
    }

    boolean prepare(Player player) {
        if (candidate != player) {
            candidate = player;
            ordinary = Size.of(player);
            clientTicks = 0;
            if (reduced) {
                setScale(player, small);
            }
            return false;
        }
        var actual = Size.of(player);
        if (clientTicks < settleTicks || reduced && !(actual.width < ordinary.width && actual.height < ordinary.height)) {
            return false;
        }
        prepared = actual;
        return true;
    }

    boolean enlarge(Player player) {
        if (!resizing) {
            resizing = true;
            clientTicks = 0;
            setScale(player, enlarged);
            return false;
        }
        var actual = Size.of(player);
        return clientTicks >= settleTicks && actual.width > prepared.width && actual.height > prepared.height;
    }

    void clientTick(Player player) {
        if (candidate == player && clientTicks < settleTicks) {
            ++clientTicks;
        }
    }

    int ceiling() { return ceiling; }

    String evidence(Player player) {
        var actual = Size.of(player);
        return " width=" + actual.width + " height=" + actual.height + " clearance=" + ceiling
            + (resizing ? " preparedHeight=" + prepared.height : "");
    }

    private static void setScale(Player player, double scale) {
        var attribute = player.getAttribute(Attribute.SCALE);
        require(attribute != null, "Missing Paper scale attribute");
        attribute.setBaseValue(scale);
        require(attribute.getValue() == scale, "Paper did not apply the fixture scale");
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}
