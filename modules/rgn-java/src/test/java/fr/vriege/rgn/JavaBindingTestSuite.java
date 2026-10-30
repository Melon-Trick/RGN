package fr.vriege.rgn;

import fr.vriege.rgn.internal.NativeAbiLayoutTest;
import fr.vriege.rgn.runtime.NativeVersion;

/** Runs the dependency-free Java contract, ABI and native integration tests. */
public final class JavaBindingTestSuite {
    private JavaBindingTestSuite() {}

    static boolean groundAvailable(RGN sdk) {
        return sdk.version().capabilities().contains(NativeVersion.Capability.GROUND_NAVIGATION);
    }

    public static void main(String[] arguments) {
        JavaBindingContractTest.run();
        NativeAbiLayoutTest.run();
        JavaInspectionTest.run();
        JavaBindingSmokeTest.run();
        JavaEngineCacheTest.run();
        JavaArrivalLayoutTest.run();
        JavaRestedArrivalTest.run();
        JavaStationaryGroundTest.run();
        JavaStationaryCohortTest.run();
        JavaArrivalLayoutCorpus.run();
        if (groundAvailable(RGN.loadDefault())) {
            JavaGroundStreamingStateTest.run();
            JavaGroundLodTest.run();
            JavaArrivalSubregionsTest.run();
            JavaCapsuleReservationsTest.run();
            JavaCorridorTest.run();
            JavaGroundDetailSamplingTest.run();
            JavaGroundErosionTest.run();
            JavaGroundBuildConfigurationTest.run();
            JavaGroundReplacementTest.run();
            JavaGroundStraightCapacityTest.run();
            JavaGroundZeroBoundsTest.runNative();
            JavaGroundDomainBoundsTest.runNative();
            JavaGroundCompactCapacityTest.run();
            JavaGroundRasterEncodingTest.run();
            JavaGroundRasterClippingTest.run();
            JavaGroundDetailEdgeCountTest.run();
            JavaGroundHeightSamplingTest.run();
        } else {
            System.out.println(
                    "Ground disabled: Ground-only fixtures skipped; unsupported-module rejection remains checked by smoke tests");
        }
        JavaGuidedLinkTest.run();
        JavaSetupTest.run();
        JavaSteeringTest.run();
        JavaAvoidanceTest.run();
        JavaIntentPreparationTest.run();
        JavaEngineMemoryTest.run();
        JavaMotionPlanTest.run();
        JavaSurfaceCorridorTest.run();
        JavaVolumeCorridorTest.run();
        JavaQuerySourceTest.run();
        JavaQueryPolicyTest.run();
        JavaCoordinationTest.run();
        JavaPreparedReservationsTest.run();
        JavaIncrementalTest.run();
        JavaComputeTest.run();
        JavaMapfTest.run();
        JavaFormationTest.run();
        JavaMovingFormationTest.run();
        JavaSmoothingStrategyTest.run();
        JavaMotionModelTest.run();
        JavaDrivenMotionTest.run();
        JavaDrivenReceiptTest.run();
        JavaEngineDrivenTest.run();
        JavaActionTrajectoryTest.run();
        JavaGroundJumpJourneyTest.run();
        JavaGroundActionPublicationTest.run();
        JavaProviderTest.run();
        JavaPlannerTest.run();
        JavaQueryServicesTest.run();
        JavaPathTransferTest.run();
        JavaQueryObserverTest.run();
        JavaQueryPipelineTest.run();
        JavaEventsTest.run();
        JavaTraversalCostsTest.run();
        JavaPathDataTest.run();
        JavaStreamingTest.run();
        JavaResidencyTest.run();
        JavaPathBatchTest.run();
        JavaSurfaceStreamingTest.run();
        JavaImmutableProviderTest.run();
        JavaResolutionTest.run();
        JavaModifiersTest.run();
        JavaOcclusionTest.run();
        JavaProviderServicesTest.run();
        JavaTrajectorySegmentTest.run();
        JavaMovementPreparationTest.run();
        JavaMovementContinuationTest.run();
        JavaSemanticsTest.run();
        JavaSpatialQueriesTest.run();
        JavaRaycastTest.run();
        JavaReachabilityTest.run();
        JavaPostProcessTest.run();
        JavaTacticalTest.run();
        JavaTrajectoryTrackerTest.run();
        JavaNavigatorTest.run();
        JavaReplanTest.run();
        JavaQueryOwnershipTest.run();
        JavaArchiveTest.run();
        JavaConnectivityTest.run();
        System.out.println("RGN Java binding test suite passed");
    }
}
