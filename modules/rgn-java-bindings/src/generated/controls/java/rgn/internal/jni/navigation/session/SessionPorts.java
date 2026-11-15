// Generated from C++ values; do not edit.
package rgn.internal.jni.navigation.session;
import java.util.Objects;
import rgn.navigation.mixed.MixedSession;
import rgn.support.Revision;
public record
    SessionPorts(Revision source, MixedSession.Crossing departure, MixedSession.Crossing arrival) {
    public SessionPorts {
        Objects.requireNonNull(source);
        Objects.requireNonNull(departure);
        Objects.requireNonNull(arrival);
    }
}
