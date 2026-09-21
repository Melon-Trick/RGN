package fr.vriege.beyondthestar.navigation.world;
/** Native consecutive-segment check; a singleton has no segments to test.
 * @param valid whether native segment validation succeeded
 * @param validationSamples native sample count */
public record PathValidation(boolean valid, long validationSamples) {}
