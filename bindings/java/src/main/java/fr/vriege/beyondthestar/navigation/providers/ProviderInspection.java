package fr.vriege.beyondthestar.navigation.providers;

import fr.vriege.beyondthestar.navigation.inspection.InspectionConfig;
import fr.vriege.beyondthestar.navigation.inspection.NavigationInspection;

/** Thread-safe optional provider service. */
@FunctionalInterface
public interface ProviderInspection {
    /** Returns owned debug geometry within the supplied budgets.
     * @param settings owned callback input
     * @return service result */
    NavigationInspection inspect(InspectionConfig settings);
}
