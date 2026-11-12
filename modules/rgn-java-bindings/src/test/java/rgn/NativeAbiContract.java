// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.charset.StandardCharsets;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.FutureTask;
import rgn.internal.ffm.RgnHostMovementRequest;
import rgn.internal.ffm.RgnMovementWorldHost;
import rgn.internal.ffm.RgnMovementPreparationInput;
import rgn.internal.ffm.RgnMovementPreparationReport;
import rgn.internal.ffm.RgnMovementSamplingReport;
import rgn.internal.ffm.RgnMovementSequenceInput;
import rgn.internal.ffm.RgnMovementSequencePhase;
import rgn.internal.ffm.RgnMovementEndpointContext;
import rgn.internal.ffm.RgnMovementEndpointResult;
import rgn.internal.ffm.RgnMovementEndpointHost;
import rgn.internal.ffm.RgnMovementSequenceReport;
import rgn.internal.ffm.RgnMovementModelReport;
import rgn.internal.ffm.RgnHostMovementPrediction;
import rgn.internal.ffm.RgnHostMovementCandidate;
import rgn.internal.ffm.RgnHostMovementCubicReference;
import rgn.internal.ffm.RgnHostMovementSample;
import rgn.internal.ffm.RgnHostMovementDefinition;
import rgn.internal.ffm.RgnProfileHostMovement;
import rgn.internal.ffm.RgnProfileMovementExtensions;
import rgn.internal.ffm.RgnMovementTransfer;
import rgn.internal.ffm.RgnMovementDescription;
import rgn.internal.ffm.RgnMovementDefinition;
import rgn.internal.ffm.RgnMovementCatalogueRow;
import rgn.internal.ffm.RgnMovementCatalogueInput;
import rgn.internal.ffm.RgnMovementCatalogueReport;
import rgn.internal.ffm.RgnMovementCatalogueEntry;
import rgn.internal.ffm.RgnMovementProfileOverride;
import rgn.internal.ffm.RgnMovementCatalogueUse;
import rgn.internal.ffm.RgnDestinationTableInput;
import rgn.internal.ffm.RgnDestinationTableReport;
import rgn.internal.ffm.RgnMovementNodeResult;
import rgn.internal.ffm.RgnMovementTransition;
import rgn.internal.ffm.RgnMovementLookup;
import rgn.internal.ffm.RgnMovementSourceCallbacks;
import rgn.internal.ffm.RgnVelocityInterval;
import rgn.internal.ffm.RgnProfileGravityTransfer;
import rgn.internal.ffm.RgnPhase;
import rgn.internal.ffm.RgnSmoothingPhase;
import rgn.internal.ffm.RgnExecutionCommand;
import rgn.internal.ffm.RgnExecutionProposalDetails;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnPlanarControlSelection;
import rgn.internal.ffm.RgnRotationInput;
import rgn.internal.ffm.RgnPlacementRotation;
import rgn.internal.ffm.RgnGroundMeshBuildInput;
import rgn.internal.ffm.RgnGroundMeshStatistics;
import rgn.internal.ffm.RgnGroundMeshBuildReport;
import rgn.internal.ffm.RgnGroundMeshSettings;
import rgn.internal.ffm.RgnGroundMeshInfo;
import rgn.internal.ffm.RgnGroundPolygon;
import rgn.internal.ffm.RgnGroundCorner;
import rgn.internal.ffm.RgnVolumeBuildInput;
import rgn.internal.ffm.RgnVolumeStatistics;
import rgn.internal.ffm.RgnVolumeBuildReport;
import rgn.internal.ffm.RgnVolumeInfo;
import rgn.internal.ffm.RgnVolumeHostResult;
import rgn.internal.ffm.RgnVectorResult;
import rgn.internal.ffm.RgnEngagementInfo;
import rgn.internal.ffm.RgnEngagementBoundsReport;
import rgn.internal.ffm.RgnTrajectoryInfo;
import rgn.internal.ffm.RgnAnchorBoundary;
import rgn.internal.ffm.RgnMovementCheck;
import rgn.internal.ffm.RgnBoundsResult;
import rgn.internal.ffm.RgnVolumeHostDefinition;
import rgn.internal.ffm.RgnVolumeCellRef;
import rgn.internal.ffm.RgnVolumeCell;
import rgn.internal.ffm.RgnVolumeQueryLimits;
import rgn.internal.ffm.RgnVolumeQueryReport;
import rgn.internal.ffm.RgnVolumeCellResult;
import rgn.internal.ffm.RgnVolumeRegionResult;
import rgn.internal.ffm.RgnVolumeSourceLimits;
import rgn.internal.ffm.RgnGroundSamplingProvider;
import rgn.internal.ffm.RgnGroundMeshImportInput;
import rgn.internal.ffm.RgnGroundMeshImportReport;
import rgn.internal.ffm.RgnGroundMeshSource;
import rgn.internal.ffm.RgnVolumeGeometryInput;
import rgn.internal.ffm.RgnVolumeGeometrySource;
import rgn.internal.ffm.RgnNavigationGroundDomain;
import rgn.internal.ffm.RgnNavigationVolumeDomain;
import rgn.internal.ffm.RgnNavigationSourcePort;
import rgn.internal.ffm.RgnNavigationSourceTransfer;
import rgn.internal.ffm.RgnNavigationSourceCompositionLimits;
import rgn.internal.ffm.RgnNavigationSourceComposition;
import rgn.internal.ffm.RgnNavigationSourceCompositionReport;
import rgn.internal.ffm.RgnSessionSourcePortsReport;
import rgn.internal.ffm.RgnNavigationProfileAssembly;
import rgn.internal.ffm.RgnNavigationStopInfo;
import rgn.internal.ffm.RgnNavigationStopConnector;
import rgn.internal.ffm.RgnNavigationStopSetupLimits;
import rgn.internal.ffm.RgnNavigationStopSetupReport;
import rgn.internal.ffm.RgnNavigationRecovery;
import rgn.internal.ffm.RgnNavigationExecution;
import rgn.internal.ffm.RgnExecutionRecoveryReport;
import rgn.internal.ffm.RgnExecutionReport;
import rgn.internal.ffm.RgnNavigationContextLimits;
import rgn.internal.ffm.RgnGroundGeometryInput;
import rgn.internal.ffm.RgnNavigationContextReport;
import rgn.internal.ffm.RgnAgentWorldInput;
import rgn.internal.ffm.RgnAgentWorldBindings;
import rgn.internal.ffm.RgnNavigationCaptureLimits;
import rgn.internal.ffm.RgnNavigationCompositionLimits;
import rgn.internal.ffm.RgnNavigationSearchSelection;
import rgn.internal.ffm.RgnNavigationRepairSelection;
import rgn.internal.ffm.RgnNavigationSmoothingSelection;
import rgn.internal.ffm.RgnNavigationProfileComposition;
import rgn.internal.ffm.RgnNavigationCompositionReport;
import rgn.internal.ffm.RgnNavigationProfileOptions;
import rgn.internal.ffm.RgnNavigationProfileSections;
import rgn.internal.ffm.RgnNavigationSectionInfo;
import rgn.internal.ffm.RgnNavigationSections;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.execution.MovementExecution.CommandKind;

/** A separate VM is required: loading an incompatible library never authorizes navigation. */
public final class NativeAbiContract {
    private NativeAbiContract() {}
    private static byte[] probe(Path binary, int maximumBytes) throws Exception {
        var process = new ProcessBuilder(binary.toString()).redirectErrorStream(true).start();
        long deadline = System.nanoTime() + TimeUnit.SECONDS.toNanos(30);
        var capture = new FutureTask<byte[]>(() -> {
            // Drain while the child runs: its bounded pipe can otherwise block waitFor.
            // O(B) bytes/time for structural bound B, one reader, no report on disk.
            var bytes = process.getInputStream().readNBytes(Math.addExact(maximumBytes, 1));
            if (bytes.length > maximumBytes)
                process.destroyForcibly();
            return bytes;
        });
        Thread.ofVirtual().start(capture);
        try {
            if (!process.waitFor(30, TimeUnit.SECONDS))
                throw new AssertionError("ABI layout probe timeout");
            long remaining = deadline - System.nanoTime();
            if (remaining <= 0)
                throw new AssertionError("ABI layout probe timeout");
            var bytes = capture.get(remaining, TimeUnit.NANOSECONDS);
            if (process.exitValue() != 0)
                throw new AssertionError("ABI layout probe failed: " +
                                         new String(bytes, StandardCharsets.UTF_8));
            return bytes;
        } finally {
            if (process.isAlive())
                process.destroyForcibly();
            capture.cancel(true);
            process.getInputStream().close();
            process.getErrorStream().close();
            process.getOutputStream().close();
        }
    }
    private static void layout(Path directory) throws Exception {
        var binary = directory.resolve(System.getProperty("os.name").startsWith("Windows")
                                           ? "rgn_java_profile_layout.exe"
                                           : "rgn_java_profile_layout");
        String[] names = {"RgnMovementWorldHost",
                          "RgnMovementPreparationInput",
                          "RgnMovementPreparationReport",
                          "RgnMovementSamplingReport",
                          "RgnMovementSequenceInput",
                          "RgnMovementSequencePhase",
                          "RgnMovementEndpointContext",
                          "RgnMovementEndpointResult",
                          "RgnMovementEndpointHost",
                          "RgnMovementSequenceReport",
                          "RgnMovementModelReport",
                          "RgnNavigationCaptureLimits",
                          "RgnNavigationCompositionLimits",
                          "RgnNavigationSearchSelection",
                          "RgnNavigationRepairSelection",
                          "RgnNavigationSmoothingSelection",
                          "RgnNavigationProfileComposition",
                          "RgnNavigationCompositionReport",
                          "RgnNavigationContextLimits",
                          "RgnGroundGeometryInput",
                          "RgnNavigationContextReport",
                          "RgnAgentWorldInput",
                          "RgnAgentWorldBindings",
                          "RgnNavigationRecovery",
                          "RgnNavigationExecution",
                          "RgnExecutionRecoveryReport",
                          "RgnExecutionReport",
                          "RgnNavigationStopInfo",
                          "RgnNavigationStopConnector",
                          "RgnNavigationStopSetupLimits",
                          "RgnNavigationStopSetupReport",
                          "RgnNavigationProfileAssembly",
                          "RgnGroundSamplingProvider",
                          "RgnNavigationGroundDomain",
                          "RgnNavigationVolumeDomain",
                          "RgnNavigationSourcePort",
                          "RgnNavigationSourceTransfer",
                          "RgnNavigationSourceCompositionLimits",
                          "RgnNavigationSourceComposition",
                          "RgnNavigationSourceCompositionReport",
                          "RgnSessionSourcePortsReport",
                          "RgnVelocityInterval",
                          "RgnProfileGravityTransfer",
                          "RgnPhase",
                          "RgnSmoothingPhase",
                          "RgnExecutionCommand",
                          "RgnExecutionProposalDetails",
                          "RgnHostMovementRequest",
                          "RgnHostMovementPrediction",
                          "RgnHostMovementCandidate",
                          "RgnHostMovementSample",
                          "RgnHostMovementCubicReference",
                          "RgnHostMovementDefinition",
                          "RgnProfileHostMovement",
                          "RgnProfileMovementExtensions",
                          "RgnMovementTransfer",
                          "RgnMovementDescription",
                          "RgnMovementDefinition",
                          "RgnMovementCatalogueRow",
                          "RgnMovementCatalogueInput",
                          "RgnMovementCatalogueReport",
                          "RgnMovementCatalogueEntry",
                          "RgnMovementProfileOverride",
                          "RgnMovementCatalogueUse",
                          "RgnDestinationTableInput",
                          "RgnDestinationTableReport",
                          "RgnMovementNodeResult",
                          "RgnMovementTransition",
                          "RgnMovementLookup",
                          "RgnMovementSourceCallbacks",
                          "RgnPlanarControlSelection",
                          "RgnRotationInput",
                          "RgnPlacementRotation",
                          "RgnGroundMeshBuildInput",
                          "RgnGroundMeshStatistics",
                          "RgnGroundMeshBuildReport",
                          "RgnGroundMeshSettings",
                          "RgnGroundMeshInfo",
                          "RgnGroundPolygon",
                          "RgnGroundCorner",
                          "RgnVolumeBuildInput",
                          "RgnVolumeStatistics",
                          "RgnVolumeBuildReport",
                          "RgnVolumeInfo",
                          "RgnVolumeCellRef",
                          "RgnVolumeCell",
                          "RgnVolumeQueryLimits",
                          "RgnVolumeQueryReport",
                          "RgnVolumeCellResult",
                          "RgnVolumeRegionResult",
                          "RgnVolumeSourceLimits",
                          "RgnGroundMeshSource",
                          "RgnVolumeGeometryInput",
                          "RgnVolumeGeometrySource",
                          "RgnGroundMeshImportInput",
                          "RgnGroundMeshImportReport",
                          "RgnVolumeHostResult",
                          "RgnVolumeHostDefinition",
                          "RgnEngagementInfo",
                          "RgnEngagementBoundsReport",
                          "RgnTrajectoryInfo",
                          "RgnAnchorBoundary",
                          "RgnMovementCheck",
                          "RgnVectorResult",
                          "RgnBoundsResult"};
        long[] expected = {RgnNative.rgnAbiCurrent(),
                           RgnNavigationProfileOptions.sizeof(),
                           RgnNavigationProfileOptions.layout().byteAlignment(),
                           RgnNavigationProfileOptions.configuration$offset(),
                           RgnNavigationSections.sizeof(),
                           RgnNavigationSections.layout().byteAlignment(),
                           RgnNavigationSections.steeringRecipe$offset(),
                           RgnNavigationProfileSections.sizeof(),
                           RgnNavigationProfileSections.layout().byteAlignment(),
                           RgnNavigationProfileSections.maximumKeyBytes$offset(),
                           RgnNavigationProfileSections.maximumFollowingCandidates$offset(),
                           RgnNavigationProfileSections.maximumFollowingBytes$offset(),
                           RgnNavigationSectionInfo.sizeof(),
                           RgnNavigationSectionInfo.layout().byteAlignment(),
                           RgnNavigationSectionInfo.steeringRecipe$offset()};
        long[][] composition = {
            {RgnMovementWorldHost.sizeof(), RgnMovementWorldHost.layout().byteAlignment(),
             RgnMovementWorldHost.user$offset(), RgnMovementWorldHost.read$offset(),
             RgnMovementWorldHost.validate$offset(), RgnMovementWorldHost.pose$offset()},
            {RgnMovementPreparationInput.sizeof(),
             RgnMovementPreparationInput.layout().byteAlignment(),
             RgnMovementPreparationInput.model$offset(),
             RgnMovementPreparationInput.request$offset(),
             RgnMovementPreparationInput.positionError$offset(),
             RgnMovementPreparationInput.velocityError$offset(),
             RgnMovementPreparationInput.work$offset(),
             RgnMovementPreparationInput.scratchBytes$offset(),
             RgnMovementPreparationInput.maximumHandleBytes$offset()},
            {RgnMovementPreparationReport.sizeof(),
             RgnMovementPreparationReport.layout().byteAlignment(),
             RgnMovementPreparationReport.candidate$offset(),
             RgnMovementPreparationReport.bodyCheck$offset(),
             RgnMovementPreparationReport.work$offset(),
             RgnMovementPreparationReport.peakBytes$offset(),
             RgnMovementPreparationReport.handleBytes$offset(),
             RgnMovementPreparationReport.detail$offset(),
             RgnMovementPreparationReport.refusal$offset(),
             RgnMovementPreparationReport.hasCandidate$offset(),
             RgnMovementPreparationReport.reserved$offset()},
            {RgnMovementSamplingReport.sizeof(), RgnMovementSamplingReport.layout().byteAlignment(),
             RgnMovementSamplingReport.sample$offset(), RgnMovementSamplingReport.work$offset(),
             RgnMovementSamplingReport.peakBytes$offset(),
             RgnMovementSamplingReport.detail$offset(),
             RgnMovementSamplingReport.hasSample$offset()},
            {RgnMovementSequenceInput.sizeof(),
             RgnMovementSequenceInput.layout().byteAlignment(),
             RgnMovementSequenceInput.world$offset(),
             RgnMovementSequenceInput.request$offset(),
             RgnMovementSequenceInput.initial$offset(),
             RgnMovementSequenceInput.terminal$offset(),
             RgnMovementSequenceInput.gravity$offset(),
             RgnMovementSequenceInput.body$offset(),
             RgnMovementSequenceInput.positionError$offset(),
             RgnMovementSequenceInput.velocityError$offset(),
             RgnMovementSequenceInput.timeError$offset(),
             RgnMovementSequenceInput.maximumStep$offset(),
             RgnMovementSequenceInput.work$offset(),
             RgnMovementSequenceInput.conversionBytes$offset(),
             RgnMovementSequenceInput.checkBytes$offset(),
             RgnMovementSequenceInput.maximumPhases$offset(),
             RgnMovementSequenceInput.sequenceScratchBytes$offset(),
             RgnMovementSequenceInput.sequenceBytes$offset(),
             RgnMovementSequenceInput.samplingBytes$offset(),
             RgnMovementSequenceInput.maximumPlanBytes$offset(),
             RgnMovementSequenceInput.pose$offset()},
            {RgnMovementSequencePhase.sizeof(), RgnMovementSequencePhase.layout().byteAlignment(),
             RgnMovementSequencePhase.model$offset(), RgnMovementSequencePhase.endpoint$offset(),
             RgnMovementSequencePhase.duration$offset(), RgnMovementSequencePhase.query$offset(),
             RgnMovementSequencePhase.target$offset(), RgnMovementSequencePhase.reserved$offset()},
            {RgnMovementEndpointContext.sizeof(),
             RgnMovementEndpointContext.layout().byteAlignment(),
             RgnMovementEndpointContext.start$offset(), RgnMovementEndpointContext.goal$offset(),
             RgnMovementEndpointContext.initial$offset(), RgnMovementEndpointContext.body$offset(),
             RgnMovementEndpointContext.phase$offset(), RgnMovementEndpointContext.elapsed$offset(),
             RgnMovementEndpointContext.duration$offset()},
            {RgnMovementEndpointResult.sizeof(), RgnMovementEndpointResult.layout().byteAlignment(),
             RgnMovementEndpointResult.state$offset(), RgnMovementEndpointResult.detail$offset(),
             RgnMovementEndpointResult.refusal$offset(),
             RgnMovementEndpointResult.hasState$offset(),
             RgnMovementEndpointResult.reserved$offset()},
            {RgnMovementEndpointHost.sizeof(), RgnMovementEndpointHost.layout().byteAlignment(),
             RgnMovementEndpointHost.user$offset(), RgnMovementEndpointHost.revision$offset(),
             RgnMovementEndpointHost.resolve$offset()},
            {RgnMovementSequenceReport.sizeof(),
             RgnMovementSequenceReport.layout().byteAlignment(),
             RgnMovementSequenceReport.request$offset(),
             RgnMovementSequenceReport.source$offset(),
             RgnMovementSequenceReport.queries$offset(),
             RgnMovementSequenceReport.totalWork$offset(),
             RgnMovementSequenceReport.work$offset(),
             RgnMovementSequenceReport.preparedPhases$offset(),
             RgnMovementSequenceReport.peakScratchBytes$offset(),
             RgnMovementSequenceReport.residentBytes$offset(),
             RgnMovementSequenceReport.peakRetainedBytes$offset(),
             RgnMovementSequenceReport.controlBytes$offset(),
             RgnMovementSequenceReport.conversionPeakBytes$offset(),
             RgnMovementSequenceReport.planBytes$offset(),
             RgnMovementSequenceReport.duration$offset(),
             RgnMovementSequenceReport.cost$offset(),
             RgnMovementSequenceReport.detail$offset(),
             RgnMovementSequenceReport.refusal$offset(),
             RgnMovementSequenceReport.hasSequence$offset(),
             RgnMovementSequenceReport.hasQueries$offset()},
            {RgnMovementModelReport.sizeof(), RgnMovementModelReport.layout().byteAlignment(),
             RgnMovementModelReport.model$offset(), RgnMovementModelReport.work$offset(),
             RgnMovementModelReport.conversionPeakBytes$offset(),
             RgnMovementModelReport.handleBytes$offset(), RgnMovementModelReport.detail$offset(),
             RgnMovementModelReport.reserved$offset()},
            {RgnNavigationCaptureLimits.sizeof(),
             RgnNavigationCaptureLimits.layout().byteAlignment(),
             RgnNavigationCaptureLimits.maximumBytes$offset()},
            {RgnNavigationCompositionLimits.sizeof(),
             RgnNavigationCompositionLimits.layout().byteAlignment(),
             RgnNavigationCompositionLimits.maximumBytes$offset()},
            {RgnNavigationSearchSelection.sizeof(),
             RgnNavigationSearchSelection.layout().byteAlignment(),
             RgnNavigationSearchSelection.maximumBytes$offset()},
            {RgnNavigationRepairSelection.sizeof(),
             RgnNavigationRepairSelection.layout().byteAlignment(),
             RgnNavigationRepairSelection.maximumChangedStates$offset()},
            {RgnNavigationSmoothingSelection.sizeof(),
             RgnNavigationSmoothingSelection.layout().byteAlignment(),
             RgnNavigationSmoothingSelection.passCount$offset()},
            {RgnNavigationProfileComposition.sizeof(),
             RgnNavigationProfileComposition.layout().byteAlignment(),
             RgnNavigationProfileComposition.search$offset()},
            {RgnNavigationCompositionReport.sizeof(),
             RgnNavigationCompositionReport.layout().byteAlignment(),
             RgnNavigationCompositionReport.status$offset()},
            {RgnNavigationContextLimits.sizeof(),
             RgnNavigationContextLimits.layout().byteAlignment(),
             RgnNavigationContextLimits.inputBytes$offset()},
            {RgnGroundGeometryInput.sizeof(), RgnGroundGeometryInput.layout().byteAlignment(),
             RgnGroundGeometryInput.cells$offset()},
            {RgnNavigationContextReport.sizeof(),
             RgnNavigationContextReport.layout().byteAlignment(),
             RgnNavigationContextReport.status$offset()},
            {RgnAgentWorldInput.sizeof(), RgnAgentWorldInput.layout().byteAlignment(),
             RgnAgentWorldInput.user$offset()},
            {RgnAgentWorldBindings.sizeof(), RgnAgentWorldBindings.layout().byteAlignment(),
             RgnAgentWorldBindings.snapshotPose$offset()},
            {RgnNavigationRecovery.sizeof(), RgnNavigationRecovery.layout().byteAlignment(),
             RgnNavigationRecovery.maximumVelocityError$offset()},
            {RgnNavigationExecution.sizeof(), RgnNavigationExecution.layout().byteAlignment(),
             RgnNavigationExecution.recovery$offset()},
            {RgnExecutionRecoveryReport.sizeof(),
             RgnExecutionRecoveryReport.layout().byteAlignment(),
             RgnExecutionRecoveryReport.stopObserved$offset()},
            {RgnExecutionReport.sizeof(), RgnExecutionReport.layout().byteAlignment(),
             RgnExecutionReport.recovery$offset()},
            {RgnNavigationStopInfo.sizeof(), RgnNavigationStopInfo.layout().byteAlignment(),
             RgnNavigationStopInfo.retainedBytes$offset()},
            {RgnNavigationStopConnector.sizeof(),
             RgnNavigationStopConnector.layout().byteAlignment(),
             RgnNavigationStopConnector.duration$offset()},
            {RgnNavigationStopSetupLimits.sizeof(),
             RgnNavigationStopSetupLimits.layout().byteAlignment(),
             RgnNavigationStopSetupLimits.maximumKeyBytes$offset()},
            {RgnNavigationStopSetupReport.sizeof(),
             RgnNavigationStopSetupReport.layout().byteAlignment(),
             RgnNavigationStopSetupReport.status$offset()},
            {RgnNavigationProfileAssembly.sizeof(),
             RgnNavigationProfileAssembly.layout().byteAlignment(),
             RgnNavigationProfileAssembly.maximumFollowingBytes$offset()},
            {RgnGroundSamplingProvider.sizeof(), RgnGroundSamplingProvider.layout().byteAlignment(),
             RgnGroundSamplingProvider.maximumConversionBytes$offset()},
            {RgnNavigationGroundDomain.sizeof(), RgnNavigationGroundDomain.layout().byteAlignment(),
             RgnNavigationGroundDomain.geometry$offset(), RgnNavigationGroundDomain.source$offset(),
             RgnNavigationGroundDomain.sampling$offset(),
             RgnNavigationGroundDomain.movements$offset(),
             RgnNavigationGroundDomain.movementCount$offset()},
            {RgnNavigationVolumeDomain.sizeof(), RgnNavigationVolumeDomain.layout().byteAlignment(),
             RgnNavigationVolumeDomain.geometry$offset(), RgnNavigationVolumeDomain.source$offset(),
             RgnNavigationVolumeDomain.variants$offset(),
             RgnNavigationVolumeDomain.variantCount$offset(),
             RgnNavigationVolumeDomain.movements$offset(),
             RgnNavigationVolumeDomain.movementCount$offset(),
             RgnNavigationVolumeDomain.translation$offset(),
             RgnNavigationVolumeDomain.frame$offset()},
            {RgnNavigationSourcePort.sizeof(), RgnNavigationSourcePort.layout().byteAlignment(),
             RgnNavigationSourcePort.state$offset()},
            {RgnNavigationSourceTransfer.sizeof(),
             RgnNavigationSourceTransfer.layout().byteAlignment(),
             RgnNavigationSourceTransfer.duration$offset()},
            {RgnNavigationSourceCompositionLimits.sizeof(),
             RgnNavigationSourceCompositionLimits.layout().byteAlignment(),
             RgnNavigationSourceCompositionLimits.maximumScratchBytes$offset()},
            {RgnNavigationSourceComposition.sizeof(),
             RgnNavigationSourceComposition.layout().byteAlignment(),
             RgnNavigationSourceComposition.limits$offset()},
            {RgnNavigationSourceCompositionReport.sizeof(),
             RgnNavigationSourceCompositionReport.layout().byteAlignment(),
             RgnNavigationSourceCompositionReport.status$offset()},
            {RgnSessionSourcePortsReport.sizeof(),
             RgnSessionSourcePortsReport.layout().byteAlignment(),
             RgnSessionSourcePortsReport.status$offset()},
            {RgnVelocityInterval.sizeof(), RgnVelocityInterval.layout().byteAlignment(),
             RgnVelocityInterval.maximum$offset()},
            {RgnProfileGravityTransfer.sizeof(), RgnProfileGravityTransfer.layout().byteAlignment(),
             RgnProfileGravityTransfer.terminalChange$offset()},
            {RgnPhase.sizeof(), RgnPhase.layout().byteAlignment(), RgnPhase.extension$offset()},
            {RgnSmoothingPhase.sizeof(), RgnSmoothingPhase.layout().byteAlignment(),
             RgnSmoothingPhase.begin$offset()},
            {RgnExecutionCommand.sizeof(), RgnExecutionCommand.layout().byteAlignment(),
             RgnExecutionCommand.execution$offset()},
            {RgnExecutionProposalDetails.sizeof(),
             RgnExecutionProposalDetails.layout().byteAlignment(),
             RgnExecutionProposalDetails.coordination$offset()},
            {RgnHostMovementRequest.sizeof(), RgnHostMovementRequest.layout().byteAlignment(),
             RgnHostMovementRequest.duration$offset()},
            {RgnHostMovementPrediction.sizeof(), RgnHostMovementPrediction.layout().byteAlignment(),
             RgnHostMovementPrediction.extension$offset()},
            {RgnHostMovementCandidate.sizeof(), RgnHostMovementCandidate.layout().byteAlignment(),
             RgnHostMovementCandidate.priority$offset()},
            {RgnHostMovementSample.sizeof(), RgnHostMovementSample.layout().byteAlignment(),
             RgnHostMovementSample.hasContact$offset()},
            {RgnHostMovementCubicReference.sizeof(),
             RgnHostMovementCubicReference.layout().byteAlignment(),
             RgnHostMovementCubicReference.controls$offset()},
            {RgnHostMovementDefinition.sizeof(), RgnHostMovementDefinition.layout().byteAlignment(),
             RgnHostMovementDefinition.model$offset(), RgnHostMovementDefinition.predict$offset(),
             RgnHostMovementDefinition.evaluate$offset(),
             RgnHostMovementDefinition.enclose$offset(), RgnHostMovementDefinition.advance$offset(),
             RgnHostMovementDefinition.user$offset(),
             RgnHostMovementDefinition.passiveTranslation$offset(),
             RgnHostMovementDefinition.reserved$offset(), RgnHostMovementDefinition.cubic$offset(),
             RgnHostMovementDefinition.retarget$offset(),
             RgnHostMovementDefinition.borrowCallbacks$offset(),
             RgnHostMovementDefinition.evaluateInWorld$offset()},
            {RgnProfileHostMovement.sizeof(), RgnProfileHostMovement.layout().byteAlignment(),
             RgnProfileHostMovement.duration$offset()},
            {RgnProfileMovementExtensions.sizeof(),
             RgnProfileMovementExtensions.layout().byteAlignment(),
             RgnProfileMovementExtensions.modelCount$offset()},
            {RgnMovementTransfer.sizeof(), RgnMovementTransfer.layout().byteAlignment(),
             RgnMovementTransfer.terminalChange$offset()},
            {RgnMovementDescription.sizeof(), RgnMovementDescription.layout().byteAlignment(),
             RgnMovementDescription.transfer$offset()},
            {RgnMovementDefinition.sizeof(), RgnMovementDefinition.layout().byteAlignment(),
             RgnMovementDefinition.hosted$offset()},
            {RgnMovementCatalogueRow.sizeof(), RgnMovementCatalogueRow.layout().byteAlignment(),
             RgnMovementCatalogueRow.generation$offset()},
            {RgnMovementCatalogueInput.sizeof(), RgnMovementCatalogueInput.layout().byteAlignment(),
             RgnMovementCatalogueInput.work$offset()},
            {RgnMovementCatalogueReport.sizeof(),
             RgnMovementCatalogueReport.layout().byteAlignment(),
             RgnMovementCatalogueReport.movementIssue$offset()},
            {RgnMovementCatalogueEntry.sizeof(), RgnMovementCatalogueEntry.layout().byteAlignment(),
             RgnMovementCatalogueEntry.transfer$offset()},
            {RgnMovementProfileOverride.sizeof(),
             RgnMovementProfileOverride.layout().byteAlignment(),
             RgnMovementProfileOverride.definition$offset()},
            {RgnMovementCatalogueUse.sizeof(), RgnMovementCatalogueUse.layout().byteAlignment(),
             RgnMovementCatalogueUse.maximumSelectedDurations$offset()},
            {RgnDestinationTableInput.sizeof(), RgnDestinationTableInput.layout().byteAlignment(),
             RgnDestinationTableInput.work$offset()},
            {RgnDestinationTableReport.sizeof(), RgnDestinationTableReport.layout().byteAlignment(),
             RgnDestinationTableReport.problem$offset()},
            {RgnMovementNodeResult.sizeof(), RgnMovementNodeResult.layout().byteAlignment(),
             RgnMovementNodeResult.status$offset(), RgnMovementNodeResult.hasState$offset(),
             RgnMovementNodeResult.state$offset()},
            {RgnMovementTransition.sizeof(), RgnMovementTransition.layout().byteAlignment(),
             RgnMovementTransition.from$offset(), RgnMovementTransition.target$offset(),
             RgnMovementTransition.action$offset(), RgnMovementTransition.model$offset(),
             RgnMovementTransition.request$offset()},
            {RgnMovementLookup.sizeof(), RgnMovementLookup.layout().byteAlignment(),
             RgnMovementLookup.status$offset(), RgnMovementLookup.hasTransition$offset(),
             RgnMovementLookup.transition$offset()},
            {RgnMovementSourceCallbacks.sizeof(),
             RgnMovementSourceCallbacks.layout().byteAlignment(),
             RgnMovementSourceCallbacks.user$offset(), RgnMovementSourceCallbacks.revision$offset(),
             RgnMovementSourceCallbacks.state$offset(), RgnMovementSourceCallbacks.expand$offset(),
             RgnMovementSourceCallbacks.describe$offset(),
             RgnMovementSourceCallbacks.presence$offset(),
             RgnMovementSourceCallbacks.incoming$offset(),
             RgnMovementSourceCallbacks.exhaustion$offset()},
            {RgnPlanarControlSelection.sizeof(), RgnPlanarControlSelection.layout().byteAlignment(),
             RgnPlanarControlSelection.selection$offset(), RgnPlanarControlSelection.axes$offset(),
             RgnPlanarControlSelection.forward$offset(), RgnPlanarControlSelection.right$offset()},
            {RgnRotationInput.sizeof(), RgnRotationInput.layout().byteAlignment(),
             RgnRotationInput.kind$offset(), RgnRotationInput.x$offset(),
             RgnRotationInput.y$offset(), RgnRotationInput.z$offset(),
             RgnRotationInput.scalar$offset(), RgnRotationInput.vector$offset()},
            {RgnPlacementRotation.sizeof(), RgnPlacementRotation.layout().byteAlignment(),
             RgnPlacementRotation.rotation$offset(),
             RgnPlacementRotation.maximumPositionError$offset(),
             RgnPlacementRotation.maximumVelocityError$offset()},
            {RgnGroundMeshBuildInput.sizeof(), RgnGroundMeshBuildInput.layout().byteAlignment(),
             RgnGroundMeshBuildInput.geometry$offset(), RgnGroundMeshBuildInput.triangles$offset(),
             RgnGroundMeshBuildInput.triangleCount$offset(), RgnGroundMeshBuildInput.work$offset(),
             RgnGroundMeshBuildInput.inputBytes$offset(), RgnGroundMeshBuildInput.resident$offset(),
             RgnGroundMeshBuildInput.topologyReuse$offset(),
             RgnGroundMeshBuildInput.reserved$offset()},
            {RgnGroundMeshStatistics.sizeof(), RgnGroundMeshStatistics.layout().byteAlignment(),
             RgnGroundMeshStatistics.work$offset(),
             RgnGroundMeshStatistics.peakTemporaryBytes$offset(),
             RgnGroundMeshStatistics.retainedBytes$offset(),
             RgnGroundMeshStatistics.peakRetainedBytes$offset(),
             RgnGroundMeshStatistics.controlBytes$offset(), RgnGroundMeshStatistics.cellsX$offset(),
             RgnGroundMeshStatistics.cellsZ$offset(), RgnGroundMeshStatistics.heightVoxels$offset(),
             RgnGroundMeshStatistics.radiusVoxels$offset(),
             RgnGroundMeshStatistics.climbVoxels$offset(),
             RgnGroundMeshStatistics.topologyReused$offset()},
            {RgnGroundMeshBuildReport.sizeof(), RgnGroundMeshBuildReport.layout().byteAlignment(),
             RgnGroundMeshBuildReport.status$offset(), RgnGroundMeshBuildReport.detail$offset(),
             RgnGroundMeshBuildReport.work$offset(), RgnGroundMeshBuildReport.statistics$offset(),
             RgnGroundMeshBuildReport.conversionBytes$offset(),
             RgnGroundMeshBuildReport.transportControlBytes$offset()},
            {RgnGroundMeshSettings.sizeof(), RgnGroundMeshSettings.layout().byteAlignment(),
             RgnGroundMeshSettings.cellSize$offset(), RgnGroundMeshSettings.cellHeight$offset(),
             RgnGroundMeshSettings.bodyHeight$offset(), RgnGroundMeshSettings.bodyRadius$offset(),
             RgnGroundMeshSettings.climb$offset(), RgnGroundMeshSettings.inputError$offset(),
             RgnGroundMeshSettings.slopeDegrees$offset(),
             RgnGroundMeshSettings.contourErrorCells$offset(),
             RgnGroundMeshSettings.edgeLengthCells$offset(),
             RgnGroundMeshSettings.minimumRegionCells$offset(),
             RgnGroundMeshSettings.mergeRegionCells$offset(),
             RgnGroundMeshSettings.verticesPerPolygon$offset()},
            {RgnGroundMeshInfo.sizeof(), RgnGroundMeshInfo.layout().byteAlignment(),
             RgnGroundMeshInfo.revision$offset(), RgnGroundMeshInfo.origin$offset(),
             RgnGroundMeshInfo.up$offset(), RgnGroundMeshInfo.reserved$offset(),
             RgnGroundMeshInfo.settings$offset(), RgnGroundMeshInfo.statistics$offset(),
             RgnGroundMeshInfo.vertices$offset(), RgnGroundMeshInfo.polygons$offset(),
             RgnGroundMeshInfo.corners$offset()},
            {RgnGroundPolygon.sizeof(), RgnGroundPolygon.layout().byteAlignment(),
             RgnGroundPolygon.firstCorner$offset(), RgnGroundPolygon.cornerCount$offset(),
             RgnGroundPolygon.center$offset()},
            {RgnGroundCorner.sizeof(), RgnGroundCorner.layout().byteAlignment(),
             RgnGroundCorner.vertex$offset(), RgnGroundCorner.neighbor$offset(),
             RgnGroundCorner.hasNeighbor$offset(), RgnGroundCorner.reserved$offset()},
            {RgnVolumeBuildInput.sizeof(), RgnVolumeBuildInput.layout().byteAlignment(),
             RgnVolumeBuildInput.revision$offset(), RgnVolumeBuildInput.origin$offset(),
             RgnVolumeBuildInput.localBounds$offset(), RgnVolumeBuildInput.maximumDepth$offset(),
             RgnVolumeBuildInput.reserved$offset(), RgnVolumeBuildInput.temporaryBytes$offset(),
             RgnVolumeBuildInput.retainedBytes$offset(), RgnVolumeBuildInput.cells$offset(),
             RgnVolumeBuildInput.work$offset()},
            {RgnVolumeStatistics.sizeof(), RgnVolumeStatistics.layout().byteAlignment(),
             RgnVolumeStatistics.work$offset(), RgnVolumeStatistics.classifications$offset(),
             RgnVolumeStatistics.cells$offset(), RgnVolumeStatistics.branches$offset(),
             RgnVolumeStatistics.leaves$offset(), RgnVolumeStatistics.freeLeaves$offset(),
             RgnVolumeStatistics.blockedLeaves$offset(), RgnVolumeStatistics.mixedLeaves$offset(),
             RgnVolumeStatistics.unknownLeaves$offset(),
             RgnVolumeStatistics.peakTemporaryBytes$offset(),
             RgnVolumeStatistics.retainedBytes$offset(),
             RgnVolumeStatistics.peakRetainedBytes$offset(),
             RgnVolumeStatistics.controlBytes$offset(),
             RgnVolumeStatistics.descriptorBytes$offset(), RgnVolumeStatistics.deepestLeaf$offset(),
             RgnVolumeStatistics.reserved$offset()},
            {RgnVolumeBuildReport.sizeof(), RgnVolumeBuildReport.layout().byteAlignment(),
             RgnVolumeBuildReport.status$offset(), RgnVolumeBuildReport.detail$offset(),
             RgnVolumeBuildReport.work$offset(), RgnVolumeBuildReport.statistics$offset(),
             RgnVolumeBuildReport.transportControlBytes$offset()},
            {RgnVolumeInfo.sizeof(), RgnVolumeInfo.layout().byteAlignment(),
             RgnVolumeInfo.revision$offset(), RgnVolumeInfo.origin$offset(),
             RgnVolumeInfo.localBounds$offset(), RgnVolumeInfo.maximumDepth$offset(),
             RgnVolumeInfo.fullyKnown$offset(), RgnVolumeInfo.statistics$offset(),
             RgnVolumeInfo.storageKind$offset(), RgnVolumeInfo.reserved$offset(),
             RgnVolumeInfo.declaredExternalBytes$offset()},
            {RgnVolumeCellRef.sizeof(), RgnVolumeCellRef.layout().byteAlignment(),
             RgnVolumeCellRef.revision$offset(), RgnVolumeCellRef.value$offset(),
             RgnVolumeCellRef.reserved$offset()},
            {RgnVolumeCell.sizeof(), RgnVolumeCell.layout().byteAlignment(),
             RgnVolumeCell.reference$offset(), RgnVolumeCell.bounds$offset(),
             RgnVolumeCell.region$offset(), RgnVolumeCell.depth$offset(),
             RgnVolumeCell.leaf$offset(), RgnVolumeCell.reserved$offset()},
            {RgnVolumeQueryLimits.sizeof(), RgnVolumeQueryLimits.layout().byteAlignment(),
             RgnVolumeQueryLimits.work$offset(), RgnVolumeQueryLimits.scratchBytes$offset()},
            {RgnVolumeQueryReport.sizeof(), RgnVolumeQueryReport.layout().byteAlignment(),
             RgnVolumeQueryReport.revision$offset(), RgnVolumeQueryReport.status$offset(),
             RgnVolumeQueryReport.detail$offset(), RgnVolumeQueryReport.work$offset(),
             RgnVolumeQueryReport.peakTemporaryBytes$offset(),
             RgnVolumeQueryReport.visitedCells$offset(), RgnVolumeQueryReport.offeredCells$offset(),
             RgnVolumeQueryReport.callbackStatus$offset(), RgnVolumeQueryReport.reserved$offset()},
            {RgnVolumeCellResult.sizeof(), RgnVolumeCellResult.layout().byteAlignment(),
             RgnVolumeCellResult.report$offset(), RgnVolumeCellResult.cell$offset(),
             RgnVolumeCellResult.hasCell$offset(), RgnVolumeCellResult.reserved$offset()},
            {RgnVolumeRegionResult.sizeof(), RgnVolumeRegionResult.layout().byteAlignment(),
             RgnVolumeRegionResult.report$offset(), RgnVolumeRegionResult.region$offset(),
             RgnVolumeRegionResult.hasRegion$offset()},
            {RgnVolumeSourceLimits.sizeof(), RgnVolumeSourceLimits.layout().byteAlignment(),
             RgnVolumeSourceLimits.bytes$offset(), RgnVolumeSourceLimits.scratchBytes$offset(),
             RgnVolumeSourceLimits.proposalsPerState$offset()},
            {RgnGroundMeshSource.sizeof(), RgnGroundMeshSource.layout().byteAlignment(),
             RgnGroundMeshSource.kind$offset(), RgnGroundMeshSource.reserved$offset(),
             RgnGroundMeshSource.build$offset(), RgnGroundMeshSource.triangles$offset(),
             RgnGroundMeshSource.triangleCount$offset(), RgnGroundMeshSource.resident$offset()},
            {RgnVolumeGeometryInput.sizeof(), RgnVolumeGeometryInput.layout().byteAlignment(),
             RgnVolumeGeometryInput.revision$offset(), RgnVolumeGeometryInput.origin$offset(),
             RgnVolumeGeometryInput.localBounds$offset(),
             RgnVolumeGeometryInput.maximumDepth$offset(), RgnVolumeGeometryInput.reserved$offset(),
             RgnVolumeGeometryInput.temporaryBytes$offset(),
             RgnVolumeGeometryInput.retainedBytes$offset(), RgnVolumeGeometryInput.cells$offset()},
            {RgnVolumeGeometrySource.sizeof(), RgnVolumeGeometrySource.layout().byteAlignment(),
             RgnVolumeGeometrySource.kind$offset(), RgnVolumeGeometrySource.reserved$offset(),
             RgnVolumeGeometrySource.build$offset(), RgnVolumeGeometrySource.classify$offset(),
             RgnVolumeGeometrySource.user$offset(), RgnVolumeGeometrySource.resident$offset()},
            {RgnGroundMeshImportInput.sizeof(), RgnGroundMeshImportInput.layout().byteAlignment(),
             RgnGroundMeshImportInput.revision$offset(), RgnGroundMeshImportInput.origin$offset(),
             RgnGroundMeshImportInput.up$offset(), RgnGroundMeshImportInput.reserved$offset(),
             RgnGroundMeshImportInput.settings$offset(), RgnGroundMeshImportInput.vertices$offset(),
             RgnGroundMeshImportInput.polygons$offset(), RgnGroundMeshImportInput.corners$offset(),
             RgnGroundMeshImportInput.vertexCount$offset(),
             RgnGroundMeshImportInput.polygonCount$offset(),
             RgnGroundMeshImportInput.cornerCount$offset(), RgnGroundMeshImportInput.work$offset(),
             RgnGroundMeshImportInput.inputBytes$offset(),
             RgnGroundMeshImportInput.retainedBytes$offset(),
             RgnGroundMeshImportInput.maximumVertices$offset(),
             RgnGroundMeshImportInput.maximumPolygons$offset(),
             RgnGroundMeshImportInput.maximumCorners$offset()},
            {RgnGroundMeshImportReport.sizeof(), RgnGroundMeshImportReport.layout().byteAlignment(),
             RgnGroundMeshImportReport.status$offset(), RgnGroundMeshImportReport.detail$offset(),
             RgnGroundMeshImportReport.issue$offset(),
             RgnGroundMeshImportReport.hasElement$offset(),
             RgnGroundMeshImportReport.element$offset(), RgnGroundMeshImportReport.work$offset(),
             RgnGroundMeshImportReport.retainedBytes$offset(),
             RgnGroundMeshImportReport.peakRetainedBytes$offset(),
             RgnGroundMeshImportReport.controlBytes$offset(),
             RgnGroundMeshImportReport.conversionBytes$offset(),
             RgnGroundMeshImportReport.transportControlBytes$offset()},
            {RgnVolumeHostResult.sizeof(), RgnVolumeHostResult.layout().byteAlignment(),
             RgnVolumeHostResult.detail$offset(), RgnVolumeHostResult.hasCell$offset(),
             RgnVolumeHostResult.region$offset(), RgnVolumeHostResult.reserved$offset(),
             RgnVolumeHostResult.cell$offset(), RgnVolumeHostResult.visitedCells$offset()},
            {RgnVolumeHostDefinition.sizeof(), RgnVolumeHostDefinition.layout().byteAlignment(),
             RgnVolumeHostDefinition.metadata$offset(),
             RgnVolumeHostDefinition.maximumScratchBytes$offset(),
             RgnVolumeHostDefinition.user$offset(), RgnVolumeHostDefinition.revision$offset(),
             RgnVolumeHostDefinition.locate$offset(), RgnVolumeHostDefinition.cell$offset(),
             RgnVolumeHostDefinition.classify$offset(), RgnVolumeHostDefinition.visit$offset()},
            {RgnEngagementInfo.sizeof(), RgnEngagementInfo.layout().byteAlignment(),
             RgnEngagementInfo.observation$offset(), RgnEngagementInfo.receiptSequence$offset(),
             RgnEngagementInfo.remaining$offset(), RgnEngagementInfo.retainedBytes$offset()},
            {RgnEngagementBoundsReport.sizeof(), RgnEngagementBoundsReport.layout().byteAlignment(),
             RgnEngagementBoundsReport.bounds$offset(), RgnEngagementBoundsReport.work$offset(),
             RgnEngagementBoundsReport.peakBytes$offset(),
             RgnEngagementBoundsReport.detail$offset(),
             RgnEngagementBoundsReport.hasBounds$offset()},
            {RgnTrajectoryInfo.sizeof(), RgnTrajectoryInfo.layout().byteAlignment(),
             RgnTrajectoryInfo.source$offset(), RgnTrajectoryInfo.model$offset(),
             RgnTrajectoryInfo.body$offset(), RgnTrajectoryInfo.duration$offset()},
            {RgnAnchorBoundary.sizeof(), RgnAnchorBoundary.layout().byteAlignment(),
             RgnAnchorBoundary.center$offset(), RgnAnchorBoundary.radius$offset(),
             RgnAnchorBoundary.maximumSubdivision$offset(), RgnAnchorBoundary.source$offset()},
            {RgnMovementCheck.sizeof(), RgnMovementCheck.layout().byteAlignment(),
             RgnMovementCheck.source$offset(), RgnMovementCheck.detail$offset(),
             RgnMovementCheck.refusal$offset(), RgnMovementCheck.coverage$offset(),
             RgnMovementCheck.hasCheck$offset()},
            {RgnVectorResult.sizeof(), RgnVectorResult.layout().byteAlignment(),
             RgnVectorResult.vector$offset(), RgnVectorResult.scalar$offset(),
             RgnVectorResult.hasValue$offset(), RgnVectorResult.value$offset()},
            {RgnBoundsResult.sizeof(), RgnBoundsResult.layout().byteAlignment(),
             RgnBoundsResult.bounds$offset(), RgnBoundsResult.point$offset(),
             RgnBoundsResult.hasValue$offset(), RgnBoundsResult.value$offset()}};
        // N known records/F numeric fields: O(N+F) size calculation, bounded ASCII
        // payload only. uint64 decimal width and each platform newline derive the
        // structural maximum; no runtime quota or unbounded diagnostic stream.
        int numericBytes = Long.toUnsignedString(-1L).length() + 1;
        int newlineBytes = System.lineSeparator().length();
        int maximumBytes =
            Math.addExact(Math.multiplyExact(expected.length, numericBytes), newlineBytes);
        for (int index = 0; index < names.length; ++index) {
            maximumBytes = Math.addExact(
                maximumBytes,
                Math.addExact(
                    names[index].length() + 1,
                    Math.addExact(Math.multiplyExact(composition[index].length, numericBytes),
                                  newlineBytes)));
        }
        var bytes = probe(binary, maximumBytes);
        var output = new String(bytes, StandardCharsets.UTF_8).trim();
        if (bytes.length > maximumBytes)
            throw new AssertionError("ABI layout probe failed: " + output);
        String[] lines = output.split("\\R");
        if (lines.length != names.length + 1)
            throw new AssertionError("Unexpected C layout records: " + output);
        long[] actual = Arrays.stream(lines[0].split("\\s+")).mapToLong(Long::parseLong).toArray();
        if (!Arrays.equals(actual, expected))
            throw new AssertionError("C/FFM profile layout mismatch: " + output + " expected " +
                                     Arrays.toString(expected));
        for (int index = 0; index < names.length; ++index) {
            String[] fields = lines[index + 1].split("\\s+");
            if (fields.length != composition[index].length + 1 || !fields[0].equals(names[index]))
                throw new AssertionError("Unexpected composition layout: " + lines[index + 1]);
            long[] row =
                Arrays.stream(fields, 1, fields.length).mapToLong(Long::parseLong).toArray();
            if (!Arrays.equals(row, composition[index]))
                throw new AssertionError("C/FFM composition layout mismatch: " + lines[index + 1] +
                                         " expected " + Arrays.toString(composition[index]));
        }
        System.out.println("PASS native C/FFM profile layouts: ABI, sizes, alignment and offsets");
    }
    public static void main(String[] args) throws Exception {
        if (CommandKind.RETARGET.ordinal() != RgnNative.rgnCommandRetarget())
            throw new AssertionError("C/Java retarget command tag mismatch");
        var directory = Path.of(args[0]).getParent();
        layout(directory);
        var wrong = directory.resolve(System.getProperty("os.name").startsWith("Windows")
                                          ? "rgn_java_abi_mismatch.dll"
                                          : "librgn_java_abi_mismatch.so");
        try {
            GroundPlanner.load(wrong);
            throw new AssertionError("Incompatible native layouts were accepted");
        } catch (LinkageError expected) {
            if (!"Unsupported RGN native ABI".equals(expected.getMessage()))
                throw expected;
        }
        System.out.println("PASS incompatible ABI rejected before navigation");
    }
}
