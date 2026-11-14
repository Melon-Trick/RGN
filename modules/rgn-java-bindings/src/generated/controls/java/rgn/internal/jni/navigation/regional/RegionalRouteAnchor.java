// Generated from C++ input; do not edit.
package rgn.internal.jni.navigation.regional;
import java.util.Objects;
import java.util.Optional;
import rgn.navigation.search.SearchSpace;
public record
    RegionalRouteAnchor(SearchSpace.Availability status, Optional<RegionalAnchor> anchor) {
    public RegionalRouteAnchor {
        Objects.requireNonNull(status);
        Objects.requireNonNull(anchor);
    }
}
