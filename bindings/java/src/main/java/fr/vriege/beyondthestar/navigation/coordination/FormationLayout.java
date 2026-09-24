package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import java.util.List;
import java.util.Objects;

/** Native generated targets before terrain routing; not an accessibility certificate.
 * @param status generation outcome
 * @param shape effective layout after width adaptation
 * @param columns effective grid width
 * @param evaluations native work consumed
 * @param narrowed whether width forced a different layout
 * @param slots immutable candidate targets in native order
 */
public record FormationLayout(
        PathResultStatus status,
        FormationShape shape,
        long columns,
        long evaluations,
        boolean narrowed,
        List<FormationSlot> slots) {
    /** Creates a result with an immutable snapshot of the generated targets. */
    public FormationLayout {
        Objects.requireNonNull(status);
        Objects.requireNonNull(shape);
        slots = List.copyOf(slots);
    }
}
