// Generated from C++ input; do not edit.
package rgn.internal.jni.navigation.regional;
import java.util.Objects;
import java.util.Optional;
import rgn.navigation.search.SearchSpace;
public record RegionalRouteLink(SearchSpace.Availability status, Optional<RegionalPort> port) {
    public RegionalRouteLink {
        Objects.requireNonNull(status);
        Objects.requireNonNull(port);
    }
}
