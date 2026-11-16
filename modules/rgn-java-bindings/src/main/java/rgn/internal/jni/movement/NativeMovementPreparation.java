// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement;
import rgn.movement.MovementValidator;
import rgn.movement.MovementWorld;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.movement.preparation.PreparedMovement;
import rgn.navigation.NavigationPlan;
import rgn.navigation.search.SampledSearchRequest;

/** Public preparation service over the native movement and plan owners. */
public final class NativeMovementPreparation implements MovementPreparation {
    @Override
    public PreparedMovement.Result prepare(PreparedMovement.Request request, MovementWorld world) {
        return BoundPrepared.prepare(request, world);
    }
    @Override
    public NavigationPlan prepare(MovementSequenceRequest request, MovementValidator validator) {
        return NativeDeclaredPreparation.prepare(request, validator);
    }
    @Override
    public NavigationPlan open(SampledSearchRequest request, MovementValidator validator) {
        return NativeSampledSearch.open(request, validator);
    }
}
