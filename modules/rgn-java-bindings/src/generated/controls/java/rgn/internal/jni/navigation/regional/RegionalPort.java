// Generated from C++ input; do not edit.
package rgn.internal.jni.navigation.regional;
import java.util.Objects;
import rgn.movement.MovementModel;
public record RegionalPort(long departure, long arrival, MovementModel model, double duration) {
    public RegionalPort { Objects.requireNonNull(model); }
}
