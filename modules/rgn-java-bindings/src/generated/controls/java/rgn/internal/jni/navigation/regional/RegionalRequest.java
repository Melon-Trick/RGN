// Generated from C++ input; do not edit.
package rgn.internal.jni.navigation.regional;
import java.util.Objects;
import java.util.Optional;
import rgn.support.Revision;
public record RegionalRequest(RegionalAnchor initial, RegionalAnchor terminal,
                              Optional<RegionalPort> port, long body, Revision revision) {
    public RegionalRequest {
        Objects.requireNonNull(initial);
        Objects.requireNonNull(terminal);
        Objects.requireNonNull(port);
        Objects.requireNonNull(revision);
    }
}
