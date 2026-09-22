package fr.vriege.beyondthestar.navigation.coordination;
/** Fluent native CBS limits. */
public final class MapfSetup {
    /** Creates settings with shared defaults. */
    public MapfSetup() {}

    private long maximumAgents = MapfConfig.defaults().maximumAgents();
    private long maximumNodes = MapfConfig.defaults().maximumNodes();
    private long maximumPortals = MapfConfig.defaults().maximumPortals();
    private long maximumTimeSteps = MapfConfig.defaults().maximumTimeSteps();
    private long maximumHighLevelNodes = MapfConfig.defaults().maximumHighLevelNodes();
    private long maximumLowLevelStates = MapfConfig.defaults().maximumLowLevelStates();
    private long maximumExpansions = MapfConfig.defaults().maximumExpansions();
    private long maximumRetainedSteps = MapfConfig.defaults().maximumRetainedSteps();
    private double timeStepSeconds = MapfConfig.defaults().timeStepSeconds();
    /** @param value native limit @return this setup */
    public MapfSetup maximumAgents(long value) {
        maximumAgents = value;
        return this;
    }
    /** @param value native limit @return this setup */
    public MapfSetup maximumNodes(long value) {
        maximumNodes = value;
        return this;
    }
    /** @param value native limit @return this setup */
    public MapfSetup maximumPortals(long value) {
        maximumPortals = value;
        return this;
    }
    /** @param value native limit @return this setup */
    public MapfSetup maximumTimeSteps(long value) {
        maximumTimeSteps = value;
        return this;
    }
    /** @param value native limit @return this setup */
    public MapfSetup maximumHighLevelNodes(long value) {
        maximumHighLevelNodes = value;
        return this;
    }
    /** @param value native limit @return this setup */
    public MapfSetup maximumLowLevelStates(long value) {
        maximumLowLevelStates = value;
        return this;
    }
    /** @param value native limit @return this setup */
    public MapfSetup maximumExpansions(long value) {
        maximumExpansions = value;
        return this;
    }
    /** @param value native limit @return this setup */
    public MapfSetup maximumRetainedSteps(long value) {
        maximumRetainedSteps = value;
        return this;
    }
    /** @param value native limit @return this setup */
    public MapfSetup timeStepSeconds(double value) {
        timeStepSeconds = value;
        return this;
    }
    /** @return immutable settings */
    public MapfConfig settings() {
        return new MapfConfig(
                maximumAgents,
                maximumNodes,
                maximumPortals,
                maximumTimeSteps,
                maximumHighLevelNodes,
                maximumLowLevelStates,
                maximumExpansions,
                maximumRetainedSteps,
                timeStepSeconds);
    }
}
