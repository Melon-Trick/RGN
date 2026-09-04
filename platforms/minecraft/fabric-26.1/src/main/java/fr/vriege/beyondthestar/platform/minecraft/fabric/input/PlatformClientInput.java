package fr.vriege.beyondthestar.platform.minecraft.fabric.input;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementKeyChord;
import fr.vriege.beyondthestar.platform.minecraft.fabric.actuation.FabricMovementActuator;
import net.minecraft.client.player.ClientInput;
import net.minecraft.world.entity.player.Input;
import net.minecraft.world.phys.Vec2;

public final class PlatformClientInput extends ClientInput {
    private final ClientInput delegate;
    private final FabricMovementActuator actuator;

    public PlatformClientInput(ClientInput delegate, FabricMovementActuator actuator) {
        this.delegate = delegate;
        this.actuator = actuator;
    }

    @Override
    public void tick() {
        delegate.tick();
        MovementActuation command = actuator.latest();
        if (!command.active()) {
            keyPresses = delegate.keyPresses;
            moveVector = delegate.getMoveVector();
            return;
        }

        MovementKeyChord chord = actuator.latestChord();
        // Minecraft's digital key chord is the sole movement authority.  The continuous
        // actuation axes describe native guidance and are intentionally not injected into
        // vanilla physics: doing so would make the HUD report ZQSD while the player actually
        // moved through a weaker, camera-relative analogue vector.
        Vec2 requestedDirection = new Vec2(-chord.strafe(), chord.forward());
        moveVector = requestedDirection.lengthSquared() > 1.0F ? requestedDirection.normalized() : requestedDirection;
        keyPresses = new Input(
                chord.forward() > 0,
                chord.forward() < 0,
                chord.strafe() < 0,
                chord.strafe() > 0,
                command.jump(),
                command.crouch(),
                command.sprint());
    }

    public ClientInput delegate() {
        return delegate;
    }
}
