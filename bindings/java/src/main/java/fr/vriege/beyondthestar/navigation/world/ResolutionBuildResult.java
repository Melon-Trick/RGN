package fr.vriege.beyondthestar.navigation.world;
/** Native build result. builtRegions follows the native diagnostic progress counter; on rejection
 * no partial generation is published.
 * @param status build outcome
 * @param builtRegions native progress counter
 * @param message diagnostic */
public record ResolutionBuildResult(ResolutionBuildStatus status, long builtRegions, String message) {
    /** Whether a generation was published.
     * @return success */
    public boolean succeeded() {
        return status == ResolutionBuildStatus.SUCCESS;
    }
}
