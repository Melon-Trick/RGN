// Generated from C++ input; do not edit.
package rgn.internal.jni.navigation.regional;
import java.util.Objects;
import rgn.support.Revision;
public record RegionalAnchor(Revision region, long local) {
    public RegionalAnchor { Objects.requireNonNull(region); }
}
