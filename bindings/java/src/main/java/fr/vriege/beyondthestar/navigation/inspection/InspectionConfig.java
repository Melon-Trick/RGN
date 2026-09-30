package fr.vriege.beyondthestar.navigation.inspection;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.Set;
import java.util.function.Consumer;

/**
 * Inspection selection and output budget. Zero capacity reads availability only.
 * @param layers requested semantic layers
 * @param maximumPrimitives maximum copied primitives
 * @param maximumWorkItems native work admission
 * @param maximumScratchBytes temporary dynamic storage admission
 */
public record InspectionConfig(
        Set<InspectionLayer> layers, int maximumPrimitives, long maximumWorkItems, long maximumScratchBytes) {
    /** Preserves the legacy constructor with generated work/scratch defaults.
     * @param layers requested layers
     * @param maximumPrimitives output limit
     */
    public InspectionConfig(Set<InspectionLayer> layers, int maximumPrimitives) {
        this(
                layers,
                maximumPrimitives,
                NavigationDefaults.Inspection.Capture.MAXIMUM_WORK_ITEMS,
                NavigationDefaults.Inspection.Capture.MAXIMUM_SCRATCH_BYTES);
    }
    /** Validates the output budget and copies the layer selection. */
    public InspectionConfig {
        layers = Set.copyOf(layers);
        if (maximumPrimitives < 0 || maximumWorkItems < 0 || maximumScratchBytes < 0)
            throw new IllegalArgumentException("negative primitive budget");
    }
    /** Returns the shared native defaults.
     * @return all known layers with the native default output budget
     */
    public static InspectionConfig defaults() {
        return new InspectionConfig(
                Set.of(InspectionLayer.values()),
                Math.toIntExact(NavigationDefaults.Inspection.Capture.MAXIMUM_PRIMITIVES));
    }
    /**
     * Applies configuration directly, without a terminal build operation.
     * @param configure changes to the defaults
     * @return the validated immutable request
     */
    public static InspectionConfig configure(Consumer<InspectionSetup> configure) {
        InspectionSetup setup = new InspectionSetup();
        Objects.requireNonNull(configure, "configure").accept(setup);
        return setup.snapshot();
    }
}
