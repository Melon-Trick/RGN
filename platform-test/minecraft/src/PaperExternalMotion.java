// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.Optional;
import rgn.GroundRequest.Vec3;
import rgn.minecraft.probe.TickJourney.Body;
import rgn.minecraft.probe.TickJourney.Reading;

import static rgn.minecraft.probe.Fixture.POSITION_ERROR;
import static rgn.minecraft.probe.TickJourney.length;
import static rgn.minecraft.probe.TickJourney.subtract;

/** Independent actuator for the flat, isolated Paper fixture. It has no navigation owner. */
final class PaperExternalMotion {
    record Step(Reading before, Vec3 delta) {}

    private final Body body;
    private final Vec3 delta;

    PaperExternalMotion(Body body, Vec3 delta) {
        this.body = body;
        this.delta = delta;
    }

    Reading read() {
        var reading = body.read();
        if (!reading.valid() || !reading.supported()) {
            throw new IllegalStateException("external fixture body lost coverage");
        }
        return reading;
    }

    Optional<Step> stage(double travelLimit) {
        var before = read();
        // The fixture writes one horizontal velocity on flat support. Bound
        // the upcoming displacement plus tracking margin, rather than using
        // the residual velocity measured after the previous server tick.
        return length(delta) + POSITION_ERROR <= travelLimit
            ? Optional.of(new Step(before, delta)) : Optional.empty();
    }

    void publish(Step step) {
        if (!read().equals(step.before())) {
            throw new IllegalStateException("external actuator input changed before publication");
        }
        body.drive(step.delta());
    }

    double observe(Step step) {
        var after = read();
        var displacement = subtract(after.position(), step.before().position());
        if (after.identity() != step.before().identity()
            || !after.shape().equals(step.before().shape())
            || length(subtract(displacement, step.delta())) > POSITION_ERROR) {
            throw new IllegalStateException("external step departed from its declared envelope: " + displacement);
        }
        return length(displacement);
    }
}
