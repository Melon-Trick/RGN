// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.regional;

import java.util.Objects;
import rgn.support.Revision;

/** Host-declared catalogue key and expected revision of its resolved model. */
public record RegionalMovementReference(String key, Revision model) {
    public RegionalMovementReference {
        if (Objects.requireNonNull(key).isEmpty())
            throw new IllegalArgumentException("Empty regional movement key");
        Objects.requireNonNull(model);
    }
}
