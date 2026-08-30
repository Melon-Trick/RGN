package fr.vriege.beyondthestar.platform.minecraft.contract;

/** Immutable vector expressed in Minecraft world coordinates: X east, Y up and Z south. */
public record WorldVector(double x, double y, double z) {
    public static final WorldVector ZERO = new WorldVector(0.0, 0.0, 0.0);

    public WorldVector {
        if (!Double.isFinite(x) || !Double.isFinite(y) || !Double.isFinite(z)) {
            throw new IllegalArgumentException("vector components must be finite");
        }
    }

    public WorldVector add(WorldVector other) {
        return new WorldVector(x + other.x, y + other.y, z + other.z);
    }

    public WorldVector subtract(WorldVector other) {
        return new WorldVector(x - other.x, y - other.y, z - other.z);
    }

    public WorldVector multiply(double scalar) {
        if (!Double.isFinite(scalar)) {
            throw new IllegalArgumentException("scalar must be finite");
        }
        return new WorldVector(x * scalar, y * scalar, z * scalar);
    }

    public double dot(WorldVector other) {
        return x * other.x + y * other.y + z * other.z;
    }

    public double lengthSquared() {
        return dot(this);
    }

    public double horizontalLengthSquared() {
        return x * x + z * z;
    }

    public WorldVector normalized() {
        double length = Math.sqrt(lengthSquared());
        return length > 1.0E-9 ? multiply(1.0 / length) : ZERO;
    }

    public WorldVector normalizedHorizontal() {
        double length = Math.sqrt(horizontalLengthSquared());
        return length > 1.0E-9 ? new WorldVector(x / length, 0.0, z / length) : ZERO;
    }
}
