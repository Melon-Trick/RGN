package fr.vriege.beyondthestar.navigation.query;

import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import java.util.Collections;
import java.util.Objects;
import java.util.Set;

/**
 * Immutable declaration from one native provider. Adapted means documented backend-specific
 * semantics; it does not mean equivalent algorithms or complete resource admission.
 * @param nativeAlgorithms algorithms implemented by this backend
 * @param adaptedAlgorithms selections mapped to a backend algorithm
 * @param supported features honored within their documented applicability conditions
 * @param adapted features with backend-specific or partial semantics
 * @param unavailable features not implemented by this backend
 */
public record QueryCapabilities(
        Set<SearchAlgorithm> nativeAlgorithms,
        Set<SearchAlgorithm> adaptedAlgorithms,
        Set<QueryFeature> supported,
        Set<QueryFeature> adapted,
        Set<QueryFeature> unavailable) {
    /** Copies and validates disjoint declarations. Empty sets declare unknown support. */
    public QueryCapabilities {
        nativeAlgorithms = Set.copyOf(nativeAlgorithms);
        adaptedAlgorithms = Set.copyOf(adaptedAlgorithms);
        supported = Set.copyOf(supported);
        adapted = Set.copyOf(adapted);
        unavailable = Set.copyOf(unavailable);
        if (!Collections.disjoint(nativeAlgorithms, adaptedAlgorithms)
                || !Collections.disjoint(supported, adapted)
                || !Collections.disjoint(supported, unavailable)
                || !Collections.disjoint(adapted, unavailable))
            throw new IllegalArgumentException("overlapping capability declarations");
    }

    /** Classification shared by query features and algorithm selections. */
    public enum Support {
        /** No declaration is available. */
        UNKNOWN,
        /** Implemented within the provider's documented conditions. */
        SUPPORTED,
        /** Implemented with documented backend-specific semantics. */
        ADAPTED,
        /** Not implemented by this provider. */
        UNAVAILABLE
    }

    /**
     * Looks up one feature without inferring support from an empty result.
     * @param feature requested feature
     * @return declared applicability
     */
    public Support support(QueryFeature feature) {
        Objects.requireNonNull(feature, "feature");
        if (supported.contains(feature)) return Support.SUPPORTED;
        if (adapted.contains(feature)) return Support.ADAPTED;
        if (unavailable.contains(feature)) return Support.UNAVAILABLE;
        return Support.UNKNOWN;
    }

    /**
     * Looks up one algorithm selection.
     * @param algorithm requested algorithm
     * @return declared applicability
     */
    public Support support(SearchAlgorithm algorithm) {
        Objects.requireNonNull(algorithm, "algorithm");
        if (nativeAlgorithms.contains(algorithm)) return Support.SUPPORTED;
        if (adaptedAlgorithms.contains(algorithm)) return Support.ADAPTED;
        return nativeAlgorithms.isEmpty() && adaptedAlgorithms.isEmpty() ? Support.UNKNOWN : Support.UNAVAILABLE;
    }
}
