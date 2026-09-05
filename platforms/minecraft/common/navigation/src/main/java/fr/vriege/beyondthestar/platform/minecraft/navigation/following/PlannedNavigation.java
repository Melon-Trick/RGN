package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgent;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import java.util.Objects;

/**
 * Single-owner handoff from the planning worker to the game tick. Closing an abandoned result
 * releases both its route capture and its agent. Taking the agent transfers only that ownership;
 * the persistent session continues to own the Engine, which must outlive the follower.
 */
public final class PlannedNavigation implements AutoCloseable {
    private NavigationEngineAgent agent;
    private final NavigationPath path;

    public PlannedNavigation(NavigationEngineAgent agent, NavigationPath path) {
        this.agent = Objects.requireNonNull(agent, "agent");
        this.path = Objects.requireNonNull(path, "path");
    }

    public NavigationPath path() {
        return path;
    }

    public NavigationEngineAgent agent() {
        return Objects.requireNonNull(agent, "agent ownership already transferred");
    }

    public NavigationEngineAgent takeAgent() {
        NavigationEngineAgent result = agent();
        agent = null;
        return result;
    }

    @Override
    public void close() {
        try {
            path.close();
        } finally {
            if (agent != null) {
                agent.close();
                agent = null;
            }
        }
    }
}
