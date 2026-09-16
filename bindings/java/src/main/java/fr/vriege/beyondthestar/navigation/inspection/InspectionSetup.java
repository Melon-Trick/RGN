package fr.vriege.beyondthestar.navigation.inspection;

import java.util.Set;

/** Callback-local configuration shared by every inspectable source. */
public final class InspectionSetup {
    private Set<InspectionLayer> layers = InspectionConfig.defaults().layers();
    private int maximumPrimitives = InspectionConfig.defaults().maximumPrimitives();
    private long maximumWorkItems = InspectionConfig.defaults().maximumWorkItems();
    private long maximumScratchBytes = InspectionConfig.defaults().maximumScratchBytes();
    /** Creates the native default request. */
    public InspectionSetup() {}
    /**
     * Selects semantic layers to capture.
     * @param value requested layers
     * @return this configuration
     */
    public InspectionSetup layers(Set<InspectionLayer> value) {
        layers = Set.copyOf(value);
        return this;
    }
    /**
     * Limits the size of the returned geometry.
     * @param value output limit; zero reads capabilities only
     * @return this configuration
     */
    public InspectionSetup maximumPrimitives(int value) {
        maximumPrimitives = value;
        return this;
    }

    /** Limits native items visited.
     * @param value work limit
     * @return this configuration
     */
    public InspectionSetup maximumWorkItems(long value) {
        maximumWorkItems = value;
        return this;
    }
    /** Limits temporary dynamic storage.
     * @param value byte limit
     * @return this configuration
     */
    public InspectionSetup maximumScratchBytes(long value) {
        maximumScratchBytes = value;
        return this;
    }

    InspectionConfig snapshot() {
        return new InspectionConfig(layers, maximumPrimitives, maximumWorkItems, maximumScratchBytes);
    }
}
