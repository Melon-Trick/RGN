package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.internal.NativeAbiLayoutTest;

/** Runs the dependency-free Java contract, ABI and native integration tests. */
public final class JavaBindingTestSuite {
    private JavaBindingTestSuite() {}

    public static void main(String[] arguments) {
        JavaBindingContractTest.run();
        NativeAbiLayoutTest.run();
        JavaBindingSmokeTest.run();
        JavaEngineCacheTest.run();
        JavaGroundStreamingStateTest.run();
        JavaGroundLodTest.run();
        JavaGuidedLinkTest.run();
        JavaSetupTest.run();
        JavaEngineMemoryTest.run();
        JavaMotionPlanTest.run();
        JavaCorridorTest.run();
        JavaSurfaceCorridorTest.run();
        System.out.println("BeyondTheStars Java binding test suite passed");
    }
}
