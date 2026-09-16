package fr.vriege.beyondthestar.navigation.inspection;

import java.util.function.Consumer;

/** Shared inspection contract for standalone navigation sources. */
public interface InspectableNavigation {
    /**
     * Captures this source using the shared request.
     * @param config layer selection and output limit
     * @return owned native evidence
     */
    NavigationInspection inspect(InspectionConfig config);
    /** Captures this source with defaults.
     * @return inspection with native default limits
     */
    default NavigationInspection inspect() {
        return inspect(InspectionConfig.defaults());
    }
    /**
     * Configures and captures this source in one operation.
     * @param configure callback-local configuration
     * @return owned native evidence
     */
    default NavigationInspection inspect(Consumer<InspectionSetup> configure) {
        return inspect(InspectionConfig.configure(configure));
    }
}
