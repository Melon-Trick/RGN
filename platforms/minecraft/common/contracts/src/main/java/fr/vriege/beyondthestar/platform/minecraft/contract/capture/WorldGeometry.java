package fr.vriege.beyondthestar.platform.minecraft.contract.capture;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;

public final class WorldGeometry {
    private final WorldVector minimum;
    private final WorldVector maximum;
    private final WorldVector planningTarget;
    private final boolean finalTarget;
    private final float[] triangles;

    public WorldGeometry(
            WorldVector minimum,
            WorldVector maximum,
            WorldVector planningTarget,
            boolean finalTarget,
            float[] triangles) {
        this.minimum = Objects.requireNonNull(minimum, "minimum");
        this.maximum = Objects.requireNonNull(maximum, "maximum");
        this.planningTarget = Objects.requireNonNull(planningTarget, "planningTarget");
        this.finalTarget = finalTarget;
        Objects.requireNonNull(triangles, "triangles");
        if (triangles.length == 0 || triangles.length % 9 != 0) {
            throw new IllegalArgumentException("geometry must contain complete triangles");
        }
        this.triangles = triangles.clone();
    }

    public WorldVector minimum() {
        return minimum;
    }

    public WorldVector maximum() {
        return maximum;
    }

    public WorldVector planningTarget() {
        return planningTarget;
    }

    public boolean finalTarget() {
        return finalTarget;
    }

    public int triangleCount() {
        return triangles.length / 9;
    }

    public float[] triangles() {
        return triangles.clone();
    }
}
