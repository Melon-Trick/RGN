package fr.vriege.beyondthestar.platform.minecraft.world.coordinate;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.VectorComponentValidation;

public record NavigationVector(double x, double y, double z) {
    public NavigationVector {
        VectorComponentValidation.requireFinite(x, y, z);
    }
}
