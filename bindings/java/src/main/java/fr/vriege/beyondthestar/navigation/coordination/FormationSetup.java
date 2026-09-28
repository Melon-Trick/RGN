package fr.vriege.beyondthestar.navigation.coordination;

/**
 * Fluent input without a terminal build method.
 */
public final class FormationSetup {
    private final FormationConfig defaults = FormationConfig.defaults();
    private long maximumAgents = defaults.maximumAgents();
    private long maximumSlots = defaults.maximumSlots();
    private long maximumEvaluations = defaults.maximumEvaluations();
    private FormationShape shape = defaults.shape();
    private long columns = defaults.columns();
    private float spacing = defaults.spacing();
    private float corridorWidth = defaults.corridorWidth();
    private float clearanceMargin = defaults.clearanceMargin();
    private double switchPenalty = defaults.switchPenalty();
    /**
     * Creates editable settings.
     */
    public FormationSetup() {}
    /**
     * Limits the number of agents admitted by the query.
     *
     * @param value maximumAgents
     * @return this setup
     */
    public FormationSetup maximumAgents(long value) {
        maximumAgents = value;
        return this;
    }
    /**
     * Limits the number of candidate target slots.
     *
     * @param value maximumSlots
     * @return this setup
     */
    public FormationSetup maximumSlots(long value) {
        maximumSlots = value;
        return this;
    }
    /**
     * Limits validation and assignment work.
     *
     * @param value maximumEvaluations
     * @return this setup
     */
    public FormationSetup maximumEvaluations(long value) {
        maximumEvaluations = value;
        return this;
    }
    /**
     * Selects a generated layout or host-supplied target slots.
     *
     * @param value shape
     * @return this setup
     */
    public FormationSetup shape(FormationShape value) {
        shape = value;
        return this;
    }
    /**
     * Sets the preferred number of columns in a grid.
     *
     * @param value columns
     * @return this setup
     */
    public FormationSetup columns(long value) {
        columns = value;
        return this;
    }
    /**
     * Sets the preferred spacing in world units, enlarged when bodies require it.
     *
     * @param value spacing
     * @return this setup
     */
    public FormationSetup spacing(float value) {
        spacing = value;
        return this;
    }
    /**
     * Sets the available passage width in world units; zero disables this constraint.
     *
     * @param value corridorWidth
     * @return this setup
     */
    public FormationSetup corridorWidth(float value) {
        corridorWidth = value;
        return this;
    }
    /**
     * Sets the extra separation used when body size determines spacing.
     *
     * @param value clearanceMargin
     * @return this setup
     */
    public FormationSetup clearanceMargin(float value) {
        clearanceMargin = value;
        return this;
    }
    /**
     * Sets the additional cost for changing an agent’s previous slot.
     *
     * @param value switchPenalty
     * @return this setup
     */
    public FormationSetup switchPenalty(double value) {
        switchPenalty = value;
        return this;
    }

    private long maximumAssignments = defaults.maximumAssignments();

    /** Sets the candidate matching limit, including the first one.
     * @param value positive candidate quota
     * @return this setup
     */
    public FormationSetup maximumAssignments(long value) {
        maximumAssignments = value;
        return this;
    }

    FormationConfig settings() {
        return new FormationConfig(
                maximumAgents,
                maximumSlots,
                maximumEvaluations,
                shape,
                columns,
                spacing,
                corridorWidth,
                clearanceMargin,
                switchPenalty,
                maximumAssignments);
    }
}
