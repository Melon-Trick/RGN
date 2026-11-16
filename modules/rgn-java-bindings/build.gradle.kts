import java.io.IOException
import java.nio.charset.Charset
import java.nio.file.FileVisitResult
import java.nio.file.Path
import java.nio.file.SimpleFileVisitor
import java.nio.file.attribute.BasicFileAttributes
import java.nio.file.Files
import java.nio.file.LinkOption
import java.nio.file.StandardCopyOption
import java.util.Base64
import java.util.concurrent.TimeUnit
import org.gradle.api.tasks.compile.JavaCompile

plugins { `java-library` }
apply(from = rootProject.file("gradle/native.gradle.kts"))
apply(from = "gradle/jni-foundation.gradle.kts")

java { toolchain.languageVersion.set(JavaLanguageVersion.of(25)) }
@Suppress("UNCHECKED_CAST")
val nativeProductTargets = extensions.getByName("nativeProductTargets") as ListProperty<String>
nativeProductTargets.set(listOf("rgn_java"))

val kernelPackage = configurations.create("kernelPackage") {
    isCanBeConsumed = false
    isCanBeResolved = true
}
dependencies.add(kernelPackage.name,
    dependencies.project(mapOf("path" to ":rgn-kernel", "configuration" to "nativePackage")))
@Suppress("UNCHECKED_CAST")
val nativeDefinitions = extensions.getByName("nativeDefinitions") as MapProperty<String, String>
nativeDefinitions.put("RGNKernel_DIR", providers.provider { kernelPackage.singleFile.absolutePath })
tasks.named("configureNative") { inputs.files(kernelPackage) }

val windows = System.getProperty("os.name").startsWith("Windows")
val platform = when {
    windows -> "Windows"
    System.getProperty("os.name") == "Linux" -> "Linux"
    else -> "Unsupported"
}
// Generated sources are versioned, bounded and checked against their actual
// C++ inputs. Normal consumers need no Clang/SWIG installation or source download.
val generatedChanges = layout.projectDirectory.dir("src/generated/changes")
val generatedSearch = layout.projectDirectory.dir("src/generated/search")
val generatedIncremental = layout.projectDirectory.dir("src/generated/incremental")
val generatedControls = layout.projectDirectory.dir("src/generated/controls")
val generatedRaw = layout.projectDirectory.dir("src/generated/raw")
val bindingPython = providers.gradleProperty("rgn.python").orElse(if (windows) "python" else "python3")
val verifyGeneratedChanges = tasks.register<Exec>("verifyGeneratedChanges") {
    workingDir(rootProject.projectDir)
    commandLine(bindingPython.get(), "-B", "tools/bindings/changes.py", "--verify")
}
val verifyGeneratedSearch = tasks.register<Exec>("verifyGeneratedSearch") {
    workingDir(rootProject.projectDir)
    commandLine(bindingPython.get(), "-B", "tools/bindings/search.py", "--verify")
}
val verifyGeneratedIncremental = tasks.register<Exec>("verifyGeneratedIncremental") {
    workingDir(rootProject.projectDir)
    commandLine(bindingPython.get(), "-B", "tools/bindings/incremental.py", "--verify")
}
val verifyGeneratedRaw = tasks.register<Exec>("verifyGeneratedRaw") {
    workingDir(rootProject.projectDir)
    commandLine(bindingPython.get(), "-B", "tools/bindings/raw.py", "--verify")
}
tasks.register<Exec>("generateControlBindings") {
    workingDir(rootProject.projectDir)
    commandLine(bindingPython.get(), "-B", "tools/bindings/controls.py")
    doFirst {
        val frontendJava = providers.gradleProperty("rgn.bindingClangJavaHome").orNull
        val wsl = providers.gradleProperty("rgn.bindingClangWsl").orElse("false").get().toBoolean()
        if (frontendJava != null) args("--clang-java-home", frontendJava)
        if (wsl) args("--wsl")
    }
}
val verifyGeneratedControls = tasks.register<Exec>("verifyGeneratedControls") {
    workingDir(rootProject.projectDir)
    commandLine(bindingPython.get(), "-B", "tools/bindings/controls.py", "--verify")
}
for ((label, family) in listOf("Search" to "search", "Changes" to "changes", "Incremental" to "incremental", "Raw" to "raw")) {
    tasks.register<Exec>("generate${label}Bindings") {
        workingDir(rootProject.projectDir)
        doFirst {
            val swig = providers.gradleProperty("rgn.swig").orNull
                ?: throw GradleException("Set -Prgn.swig=<local SWIG4.5.1 executable>")
            val wsl = providers.gradleProperty("rgn.bindingClangWsl").orElse("false").get().toBoolean()
            val frontendJava = providers.gradleProperty("rgn.bindingClangJavaHome").orNull
                ?: if (wsl) throw GradleException("Set -Prgn.bindingClangJavaHome=<JDK path inside WSL>")
                   else javaToolchains.compilerFor(java.toolchain).get().metadata.installationPath.asFile.absolutePath
            val arguments = mutableListOf(bindingPython.get(), "-B", "tools/bindings/$family.py",
                "--swig", swig, "--clang", providers.gradleProperty("rgn.bindingClang").orElse("clang++-22").get(),
                "--clang-java-home", frontendJava)
            if (wsl) arguments.add("--wsl")
            commandLine(arguments)
        }
    }
}
tasks.named("compileJava") {
    dependsOn(verifyGeneratedChanges, verifyGeneratedSearch, verifyGeneratedIncremental, verifyGeneratedRaw, verifyGeneratedControls)
}
val architecture = System.getProperty("os.arch").lowercase()
val generated = layout.buildDirectory.dir("generated/ffm/$platform")
val temporary = layout.buildDirectory.dir("tmp/jextract/$platform")
val header = layout.projectDirectory.file("src/main/cpp/transport/navigation.h")
val jniHeaders = layout.buildDirectory.dir("generated/jni/$platform")
val compileJava = tasks.named<JavaCompile>("compileJava") {
    options.headerOutputDirectory.set(layout.buildDirectory.dir("generated/jni-compiler/$platform"))
}
val compilerJniHeaders = compileJava.flatMap { it.options.headerOutputDirectory }
val publishJniHeaders = tasks.register("publishJniHeaders") {
    dependsOn(compileJava)
    inputs.files(fileTree(compilerJniHeaders)).withPathSensitivity(PathSensitivity.RELATIVE)
    outputs.dir(jniHeaders)
    doLast {
        val source = compilerJniHeaders.get().asFile.toPath().toAbsolutePath().normalize()
        val target = jniHeaders.get().asFile.toPath().toAbsolutePath().normalize()
        val generatedRoot = target.parent.parent
        require(generatedRoot.toRealPath() == generatedRoot) { "Redirected JNI output root: $generatedRoot" }
        for (directory in listOf(target.parent, target)) {
            if (Files.notExists(directory, LinkOption.NOFOLLOW_LINKS)) Files.createDirectory(directory)
            require(Files.isDirectory(directory, LinkOption.NOFOLLOW_LINKS) && directory.toRealPath() == directory) {
                "Redirected JNI output directory: $directory"
            }
        }
        fun headers(directory: Path): List<Path> {
            if (Files.notExists(directory, LinkOption.NOFOLLOW_LINKS)) return emptyList()
            require(directory.toRealPath() == directory) { "Redirected JNI header directory: $directory" }
            return Files.list(directory).use { files ->
                files.toList().onEach { file ->
                    require(Files.isRegularFile(file, LinkOption.NOFOLLOW_LINKS) &&
                        file.fileName.toString().endsWith(".h") &&
                        Files.newBufferedReader(file).use { it.readLine() } ==
                            "/* DO NOT EDIT THIS FILE - it is machine generated */") {
                        "Unexpected file in JNI header inventory: $file"
                    }
                }
            }
        }
        val published = headers(target)
        val emitted = headers(source).associateBy { it.fileName }
        // N emitted headers, M published headers and B bytes compared or copied:
        // O(N + M + B) publication time and O(N + M) paths, excluding javac and
        // filesystem buffers. Byte-identical headers preserve their mtime.
        for ((name, input) in emitted) {
            val output = target.resolve(name)
            if (!Files.exists(output) || Files.mismatch(input, output) != -1L) {
                Files.copy(input, output, StandardCopyOption.REPLACE_EXISTING)
            }
        }
        for (output in published) {
            if (output.fileName !in emitted) Files.delete(output)
        }
    }
}
val compatibilitySources = layout.buildDirectory.dir("generated/compatibility/$platform")
val generateNativeCompatibility = tasks.register("generateNativeCompatibility") {
    inputs.file(header)
    outputs.dir(compatibilitySources)
    doLast {
        val values = Regex("""(?m)^\s*rgnAbiCurrent\s*=\s*(\d+)\s*$""")
            .findAll(header.asFile.readText()).toList()
        require(values.size == 1) { "Expected one native ABI declaration" }
        val output = compatibilitySources.get().file("rgn/internal/jni/support/NativeCompatibility.java").asFile
        require(output.parentFile.isDirectory || output.parentFile.mkdirs()) { "Cannot create JNI version output" }
        output.writeText("package rgn.internal.jni.support;\n" +
            "public final class NativeCompatibility {\n" +
            "  private NativeCompatibility() {}\n" +
            "  public static final int ABI = ${values.single().groupValues[1]};\n}\n")
    }
}
nativeDefinitions.put("RGN_JNI_HEADERS", jniHeaders.map { it.asFile.absolutePath })
nativeDefinitions.put("RGN_JAVA_HOME", javaToolchains.compilerFor(java.toolchain)
    .map { it.metadata.installationPath.asFile.absolutePath })
tasks.named("configureNative") { dependsOn(publishJniHeaders) }
val extractHome = providers.gradleProperty("rgn.jextract")
val maximumArgumentBytes = providers.gradleProperty("rgn.jextractArgumentBytes").map(String::toLong)
    .orElse(64L * 1024)
fun quoteJavaArgument(value: String): String {
    require(value.all { it.code in 1..127 }) { "Invalid ASCII argfile token (non-ASCII or NUL)" }
    // N tokens/B characters: O(B+N) time/output memory. Simple ASCII tokens need
    // no surrounding quotes; all other tokens keep the original JVM escaping.
    // Saves two bytes per simple token, with no API filtering or runtime change.
    if (value.isNotEmpty() && value.all {
        it in 'a'..'z' || it in 'A'..'Z' || it in '0'..'9' || it in "_./:=-"
    }) return value
    return buildString {
        append('"')
        for (character in value) {
            when (character) {
                '\\' -> append("\\\\")
                '"' -> append("\\\"")
                '\n' -> append("\\n")
                '\r' -> append("\\r")
                '\t' -> append("\\t")
                '\u000C' -> append("\\f")
                else -> append(character)
            }
        }
        append('"')
    }
}
fun verifiedJextractScratch(): Path {
    val scratch = temporary.get().asFile
    val owner = layout.buildDirectory.get().asFile.toPath().toAbsolutePath().normalize()
    val scratchPath = scratch.toPath().toAbsolutePath().normalize()
    require(scratchPath.startsWith(owner)) { "Invalid jextract output directory: $scratch" }
    for (folder in listOf(owner, owner.resolve("tmp"), owner.resolve("tmp/jextract"), scratchPath)) {
        if (Files.exists(folder, LinkOption.NOFOLLOW_LINKS))
            require(folder.toRealPath() == folder) { "Redirected jextract output directory: $folder" }
    }
    require(scratch.isDirectory || scratch.mkdirs()) { "Cannot create $scratch" }
    return scratchPath
}
fun requireNativeLauncherArguments(values: List<String>) {
    val encoding = Charset.forName(System.getProperty("native.encoding"))
    require(values.all { '\u0000' !in it && encoding.newEncoder().canEncode(it) }) {
        "JDK launcher arguments cannot be represented by native.encoding=${encoding.name()}"
    }
}
val generateFfm = tasks.register<Exec>("generateFfm") {
    inputs.file(header)
    inputs.property("maximumArgumentBytes", maximumArgumentBytes)
    inputs.property("jextractHome", extractHome.orElse(""))
    outputs.dir(generated)
    doFirst {
        require(platform != "Unsupported" && architecture in setOf("amd64", "x86_64")) {
            "RGN Java currently targets Windows and Linux x64"
        }
        val home = extractHome.orNull
            ?: throw GradleException("Set -Prgn.jextract=<local jextract 25 distribution>")
        val executable = file(home).resolve(if (windows) "runtime/bin/java.exe" else "runtime/bin/java")
        require(executable.isFile) { "jextract runtime not found: $executable" }
        val scratchPath = verifiedJextractScratch()
        val scratch = scratchPath.toFile()
        val owner = layout.buildDirectory.get().asFile.toPath().toAbsolutePath().normalize()
        val generatedPath = generated.get().asFile.toPath().toAbsolutePath().normalize()
        val generatedParent = owner.resolve("generated").resolve("ffm")
        requireNativeLauncherArguments(listOf(executable.absolutePath, scratchPath.toString(),
            generated.get().asFile.absolutePath, header.asFile.absolutePath))
        require(generatedPath.startsWith(generatedParent) && generatedPath != generatedParent) { "Invalid FFM output: $generatedPath" }
        for (folder in listOf(owner, owner.resolve("generated"), generatedParent, generatedPath)) {
            if (Files.exists(folder, LinkOption.NOFOLLOW_LINKS))
                require(folder.toRealPath() == folder) { "Redirected FFM output: $folder" }
        }
        // Only catalogue/options enter the ASCII argfile. Dynamic paths stay on
        // the fixed-size direct command, preserving Unicode on Windows launchers.
        val arguments = mutableListOf("-m", "org.openjdk.jextract/org.openjdk.jextract.JextractTool",
            "--header-class-name", "RgnNative", "--target-package", "rgn.internal.ffm")
        for (name in listOf("rgnAbiVersion", "rgnRotationInspect", "rgnRotationApply", "rgnSelectPlanarControls", "rgnSelectPlanarControlsDetailed", "rgnSteeringEvaluate", "rgnSteeringCompose",
            "rgnSteeringRegistryCreate", "rgnSteeringRegistryAdd", "rgnSteeringRegistryInspect", "rgnSteeringRegistryDestroy",
            "rgnSteeringAlgorithmRemaining", "rgnSteeringAlgorithmConsume", "rgnSteeringAlgorithmAllocate",
            "rgnSteeringRegistryEvaluate", "rgnSteeringRegistryCompose", "rgnSteeringRecipeCreateWithRegistry",
            "rgnSteeringRegistryComposeRecipe", "rgnSteeringRegistryComposeProgram", "rgnFollowingAdmitWithRegistry",
            "rgnSteeringPrepareRegisteredPhase", "rgnNavigationProfilePrepareRegisteredSteeringPhase",
            "rgnSteeringContinueRegisteredPhase", "rgnSteeringContinueRegisteredProfilePhase",
            "rgnSteeringComposeExtended", "rgnSteeringComposeSelection", "rgnSteeringComposeGuardSelection",
            "rgnSteeringEvaluateWithSpring", "rgnSteeringComposeWithSpring", "rgnSteeringPreparePhaseWithSpring",
            "rgnSteeringPredictLead", "rgnSteeringPredictInterception", "rgnSteeringResolveOffset", "rgnSteeringResolvePose",
            "rgnSteeringResolveKeepSide", "rgnSteeringResolvePassingSide",
            "rgnSteeringFollowLane", "rgnSteeringCenterLane", "rgnSteeringFollowCorridor",
            "rgnSteeringEvaluateOvertake", "rgnSteeringEvaluateMerge",
            "rgnSteeringRecipePreparePhase", "rgnNavigationProfilePrepareSteeringRecipePhase",
            "rgnSteeringRecipeContinuePhase", "rgnSteeringRecipeContinueProfilePhase",
            "rgnSteeringRecipeShare", "rgnNavigationBuiltinKey", "rgnSteeringRecipeCreate", "rgnSteeringRecipeInspect", "rgnSteeringRecipeDestroy", "rgnSteeringRecipeCompose",
             "rgnNavigationProfileResolveSectionsWithChoice", "rgnNavigationProfileInspectSectionsWithChoice",
             "rgnNavigationProfileResolveSectionsWithPolicies", "rgnNavigationProfileFollowingProgram",
            "rgnSteeringProgramPrepareSourcePhase", "rgnNavigationProfilePrepareSteeringProgramSourcePhase", "rgnSteeringProgramContinueSourcePhase", "rgnSteeringProgramContinueSourceProfilePhase",
            "rgnSteeringProgramPreparePhase", "rgnNavigationProfilePrepareSteeringProgramPhase", "rgnSteeringProgramContinuePhase", "rgnSteeringProgramContinueProfilePhase",
            "rgnSteeringProgramComposeSource", "rgnSteeringProgramCreate", "rgnSteeringProgramInspect", "rgnSteeringProgramChoice", "rgnSteeringProgramGuard", "rgnSteeringProgramShare", "rgnSteeringProgramDestroy", "rgnSteeringProgramCompose",
            "rgnSteeringFollowVectorField", "rgnSteeringFollowSurfaceFlow", "rgnSteeringFollowSurface",
            "rgnSteeringFollowTerrain", "rgnSteeringClimbDirection",
            "rgnDestinationFieldGround", "rgnDestinationFieldVolume", "rgnDestinationFieldShare",
            "rgnDestinationFieldDestroy", "rgnDestinationFieldLookup", "rgnDestinationFieldState",
            "rgnDestinationFieldFollow",
            "rgnSteeringResolveTrail", "rgnSteeringResolveRegion", "rgnSteeringProposeWander", "rgnSteeringSelectRandomPoint",
            "rgnSteeringEvaluateQueue", "rgnSteeringEvaluateYield", "rgnSteeringEvaluateFlock", "rgnSteeringResolveFormationCenter",
            "rgnSteeringSelectFormationSlot", "rgnSteeringResolveAssignedFormationMember",
            "rgnSteeringPreparePhase", "rgnSteeringPrepareSelectedPhase", "rgnSteeringPrepareRetainedPhase",
            "rgnSteeringReadFrontier", "rgnSteeringContinuePhase", "rgnSteeringPrepareGuardPhase", "rgnSteeringContinueGuardPhase",
            "rgnSteeringPublishWorld",
            "rgnSteeringTrajectorySample", "rgnSteeringTrajectoryBounds",
            "rgnGroundPlanWithAvoidingFollowing", "rgnVolumePlanWithAvoidingFollowing",
            "rgnGroundSessionWithAvoidingFollowing", "rgnVolumeSessionWithAvoidingFollowing",
            "rgnFollowingGuide", "rgnFollowingAdmit", "rgnFollowingAdmitWithProgramSource",
            "rgnAvoidanceSnapshotBuild", "rgnAvoidanceSnapshotDestroy",
            "rgnGroundProfileCreate", "rgnGroundProfileOpen", "rgnGroundProfileDestroy",
            "rgnNavigationProfileResolveSections", "rgnNavigationProfileInspectSections",
            "rgnNavigationProfileSmoothingKey", "rgnNavigationProfilePrepareSteeringPhase",
            "rgnSteeringContinueProfilePhase",
            "rgnNavigationProfileResolveMovementRequest",
            "rgnNavigationProfileAssemble", "rgnNavigationProfileAssembleWithGravityTransfers",
            "rgnNavigationProfileAssembleWithMovementModels", "rgnHostMovementModelCreate", "rgnMovementModelDestroy", "rgnNavigationProfileResolveRequest",
            "rgnNavigationProfileAssembleWithRoutingDomains", "rgnNavigationProfileRoutingDomains",
            "rgnNavigationProfileAssembleWithPolicies",
            "rgnNavigationContextGround", "rgnNavigationContextVolume", "rgnNavigationContextDestroy",
            "rgnNavigationContextComposition", "rgnPlanSourceComposition", "rgnSessionSourcePorts",
            "rgnExecutionCaptureStop", "rgnNavigationStopDestroy", "rgnAgentRequestAfterStop", "rgnNavigationContextAgent", "rgnAgentRequestUsingProfile", "rgnAgentRequestBindWorld",
            "rgnAgentRequestFrom", "rgnAgentRequestGoal",
            "rgnAgentRequestFromDomain", "rgnAgentRequestGoalDomain",
            "rgnAgentRequestOpen", "rgnAgentRequestOpenSession", "rgnAgentRequestDestroy",
            "rgnNavigationProfileDestroy", "rgnNavigationProfileOpenGround",
            "rgnNavigationProfileOpenGroundSessionWithOrientation", "rgnNavigationProfileOpenVolumeSessionWithOrientation",
            "rgnNavigationProfileOpenGroundWithOrientation",
            "rgnNavigationProfileOpenVolumeWithOrientation",
            "rgnNavigationProfileOpenVolume", "rgnNavigationProfileOpenMixedWithOrientation", "rgnNavigationProfileOpenMixedSession",
            "rgnPrepareGroundSequence",
            "rgnSessionReport", "rgnSessionAdmit", "rgnSessionCanonicalRange", "rgnSessionPublishWorld",
            "rgnSessionRepairWithPose",
            "rgnSessionCopyPath", "rgnSessionReanchor",
            "rgnSessionCopyPathSteps", "rgnSessionReanchorFromStop",
            "rgnPrepareGroundSequenceWithSamples", "rgnOpenSampledSearch", "rgnPlanAdvance", "rgnPlanCancel", "rgnPlanPhase",
            "rgnPlanDestroy", "rgnExecutionAdmit", "rgnExecutionPropose", "rgnExecutionProposeAvoiding",
            "rgnExecutionProposeWithBoundary", "rgnExecutionAcknowledgeWithBoundary",
            "rgnPermitProtectionCreate", "rgnPermitProtectionDestroy", "rgnPermitProtectionRead",
            "rgnPermitProtectionOffer", "rgnPermitProtectionRevoke", "rgnPermitProtectionCommit",
            "rgnPermitProtectionComplete", "rgnPermitProtectionCompleteVerifiedStop",
            "rgnExecutionAcknowledge", "rgnExecutionInterrupt", "rgnExecutionSample", "rgnVerifyGroupStart",
            "rgnVerifyGroupStop", "rgnVerifyGroupStartWithSnapshot", "rgnVerifyGroupStopWithSnapshot",
            "rgnVerifyAvoidanceTrace", "rgnVerifyAvoidanceTraceWithSnapshot",
            "rgnPlanSmoothingRevision", "rgnPlanSmooth",
            "rgnSessionSmoothingRevision", "rgnSessionSmooth",
            "rgnPlanSmoothWithHost", "rgnSessionSmoothWithHost", "rgnSmoothingPassRead",
            "rgnRegionalRouteOpen", "rgnRegionalRouteAdvance", "rgnRegionalRouteCopy",
            "rgnRegionalRouteResolve", "rgnRegionalRouteRefine", "rgnRegionalRoutePublishRevision", "rgnRegionalRouteDestroy",
            "rgnRegionalWorldCreate", "rgnRegionalWorldDestroy", "rgnRegionalRouteRefineInWorld",
            "rgnRegionalRouteRefineGeometry",
            "rgnRegionalExecutionStage", "rgnRegionalExecutionResidentBytes",
            "rgnRegionalExecutionFrontier", "rgnRegionalExecutionProposeContinuation",
            "rgnRegionalExecutionStopped", "rgnRegionalRouteRefineFromStop", "rgnRegionalRouteRefineGeometryFromStop",
            "rgnRegionalRepairOpen", "rgnRegionalRepairRestart", "rgnRegionalRepairExclude", "rgnRegionalRepairRefine",
            "rgnSmoothingRegistryCreate", "rgnSmoothingRegistryAdd", "rgnSmoothingRegistryInspect", "rgnSmoothingRegistryDestroy",
            "rgnPlanSmoothWithRegistry", "rgnSessionSmoothWithRegistry", "rgnSmoothingPassSettings", "rgnSmoothingPassKey",
            "rgnSmoothingPassPhase", "rgnSmoothingPassKeep", "rgnSmoothingPassShortcut", "rgnSmoothingPassReshape", "rgnSmoothingPassReshapeConstrained"))
            arguments.addAll(listOf("--include-function", name))
        // R record tags: O(R) setup/argument storage; one selector per tag.
        // Same-named typedef selectors add no classes with the pinned jextract.
        // Distinct aliases, callbacks and opaque typedefs remain explicit below.
        // Compare the complete generated surface when changing this inventory;
        // this reduction does not bound Clang parsing or FFM runtime costs.
        for (name in listOf("RgnVec3", "RgnPlanarControlInput", "RgnPlanarControlAxes", "RgnPlanarControlSelection", "RgnBounds", "RgnTriangle", "RgnRevision", "RgnState",
            "RgnSteeringRegistryInput", "RgnSteeringRegistryReport", "RgnSteeringAlgorithmDefinition",
            "RgnSteeringAlgorithmPlane", "RgnSteeringAlgorithmDrive", "RgnSteeringAlgorithmInput",
            "RgnSteeringAlgorithmSettings", "RgnSteeringAlgorithmResult",
            "RgnSteeringPhaseIntent",
            "RgnSteeringRecipeInput", "RgnSteeringRecipeReport", "RgnSteeringRecipeInfo",
            "RgnSteeringChoice", "RgnNavigationProfileAssembly",
            "RgnSteeringDataSource", "RgnSteeringResponseSettings", "RgnSteeringProgramInput",
            "RgnSteeringProgramReport", "RgnSteeringProgramInfo", "RgnSteeringProgramObservations",
            "RgnSteeringKey", "RgnSteeringEpoch", "RgnSteeringTargetMotion", "RgnSteeringTarget",
            "RgnSteeringTerm", "RgnSteeringPredictionSettings", "RgnSteeringRangeSettings", "RgnSteeringFacingSettings",
            "RgnSteeringInput", "RgnSteeringFacingObservation", "RgnSteeringDisplacement", "RgnSteeringFacing",
            "RgnSteeringComposition", "RgnSteeringReport",
            "RgnSteeringDirection", "RgnSteeringDirectedAcceleration", "RgnSteeringDrive",
            "RgnSteeringPlaneCorrection", "RgnSteeringNormalVelocity", "RgnSteeringAngularVelocity",
            "RgnSteeringRadiusProgram", "RgnSteeringEllipse", "RgnSteeringFrame", "RgnSteeringLead",
            "RgnSteeringExtendedComposition", "RgnSteeringExtendedReport",
            "RgnSteeringCondition", "RgnSteeringSelection", "RgnSteeringSelectionReport",
            "RgnSteeringGuardNode", "RgnSteeringGuardSelection",
            "RgnSteeringSpringSettings", "RgnSteeringSpringRequest",
            "RgnSteeringTargetLimits", "RgnSteeringTargetDiagnostics", "RgnSteeringOwnedTarget", "RgnSteeringTargetReport",
            "RgnQueueSettings", "RgnQueueInput", "RgnQueueReport", "RgnFlockInfluence", "RgnFlockInput", "RgnFlockReport",
            "RgnYieldInput", "RgnYieldReport",
            "RgnSteeringSideGuide", "RgnSteeringPassingInput", "RgnSteeringSideReport",
            "RgnSteeringLaneSection", "RgnSteeringCorridorSection", "RgnSteeringSectionQuery", "RgnSteeringSectionReport",
            "RgnTrafficInput", "RgnOvertakeInput", "RgnMergeInput", "RgnTrafficReport",
            "RgnSteeringFieldObservation", "RgnSteeringVectorSample", "RgnSteeringSurfaceSample",
            "RgnSteeringSurfaceReference", "RgnSteeringClimbSupport", "RgnSteeringTerrainSettings",
            "RgnSteeringSampleReport",
            "RgnDestinationFieldReport", "RgnDestinationLookupReport", "RgnDestinationStateReport",
            "RgnFormationCenterInput", "RgnFormationSlot", "RgnFormationInput", "RgnFormationPlacementReport",
            "RgnSteeringLeadReport", "RgnSteeringInterceptionReport", "RgnSteeringLocalPose", "RgnSteeringPoseReport",
            "RgnSteeringTrailSample", "RgnSteeringTrailInput", "RgnSteeringRegionInput", "RgnSteeringExplorationSample",
            "RgnSteeringWanderInput", "RgnSteeringWanderReport", "RgnSteeringDestinationInput", "RgnSteeringRandomPointReport",
            "RgnSteeringPhaseInput", "RgnSteeringLocomotion", "RgnSteeringPhaseProof", "RgnSteeringPhaseHost",
            "RgnSteeringFrontier", "RgnSteeringNextPhase",
            "RgnProfileSteeringPhaseInput", "RgnProfileSteeringNextPhase",
            "RgnSteeringPhaseReport", "RgnSteeringSelectedPhaseReport", "RgnSteeringBoundary",
            "RgnFollowingSettings", "RgnNavigationOptions", "RgnFollowingGuide", "RgnFollowingAdmissionInput",
            "RgnFollowingAdmissionReport", "RgnOrientedFollowingOptions", "RgnOrientedFollowingAxes",
            "RgnFollowingProgramQuery", "RgnFollowingProgramObservation", "RgnFollowingProgramSource",
            "RgnOrientedFollowingHost", "RgnFollowingObservation", "RgnFollowingPoseRequest",
            "RgnMove", "RgnGroundInput", "RgnVolumeInput", "RgnVolumeMove", "RgnVolumeVariant",
            "RgnGroundProfileInput", "RgnGroundProfileRequest", "RgnNamedGroundMove",
            "RgnNavigationChecks", "RgnNavigationSequence", "RgnNavigationExecution",
            "RgnNavigationIncremental", "RgnNavigationSteering", "RgnNavigationAvoidance",
            "RgnNavigationFollowingAxes", "RgnNavigationFollowing", "RgnNavigationSections",
            "RgnNavigationProfilePolicies",
            "RgnNavigationProfileSections",
            "RgnNavigationSectionLimits", "RgnFollowingConfigurationReport",
            "RgnNavigationSectionOrigins", "RgnNavigationSectionReport",
            "RgnNavigationSteeringInfo", "RgnNavigationSmoothingInfo",
            "RgnNavigationFollowingInfo", "RgnNavigationSectionInfo",
            "RgnMovementRequestPolicy", "RgnMovementObjective", "RgnMovementGeneration", "RgnMovementOverride",
            "RgnMovementRequest", "RgnMovementResolutionLimits", "RgnMovementConfigurationReport", "RgnMovementRequestReport",
            "RgnNavigationCaptureLimits", "RgnNavigationCompositionLimits",
            "RgnNavigationSearchSelection", "RgnNavigationRepairSelection",
            "RgnNavigationContextLimits", "RgnGroundGeometryInput", "RgnNavigationContextReport", "RgnAgentWorldInput", "RgnAgentWorldBindings",
            "RgnVelocityInterval", "RgnProfileGravityTransfer",
            "RgnHostMovementDefinition", "RgnHostMovementRequest", "RgnHostMovementCandidate", "RgnHostMovementPrediction",
            "RgnHostMovementSample", "RgnHostMovementCubicReference", "RgnProfileHostMovement", "RgnProfileMovementExtensions", "RgnGroundSamplingProvider", "RgnNavigationGroundDomain", "RgnNavigationVolumeDomain",
            "RgnGroundMeshSource", "RgnVolumeGeometryInput", "RgnVolumeGeometrySource",
            "RgnGroundMeshImportInput", "RgnGroundMeshImportReport",
            "RgnNavigationSourcePort", "RgnNavigationSourceTransfer", "RgnNavigationSourceCompositionLimits",
            "RgnNavigationSourceComposition", "RgnNavigationSourceCompositionReport", "RgnSessionSourcePortsReport",
            "RgnNavigationStopInfo", "RgnNavigationStopConnector", "RgnNavigationStopSetupLimits", "RgnNavigationStopSetupReport",
            "RgnNavigationSmoothingSelection", "RgnNavigationProfileComposition",
            "RgnNavigationCompositionReport", "RgnNavigationProfileOptions", "RgnNavigationRequest", "RgnNavigationResolutionLimits",
            "RgnNavigationConfigurationInfo", "RgnNavigationRequestReport", "RgnNavigationProfileInput", "RgnGroundProfileSource", "RgnVolumeProfileRequest", "RgnNamedNavigationMove",
            "RgnNavigationRepairSettings", "RgnSessionRevisions",
            "RgnNamedProfileMove", "RgnProfileOrientation",
            "RgnProfileSessionOrientation", "RgnSnapshotPoseHost",
            "RgnVolumeRegionInput", "RgnMixedPort", "RgnMixedInput", "RgnMixedHost", "RgnRotationInput", "RgnPlacementRotation", "RgnMixedSessionPorts",
            "RgnMixedProfilePort", "RgnMixedProfileRequest",
            "RgnGroundSessionInput", "RgnSessionReport", "RgnSessionCanonicalRange", "RgnGroundChange", "RgnRepairReport",
            "RgnVolumeSessionInput",
            "RgnSessionPath", "RgnSessionDeparture",
            "RgnSessionPathStep", "RgnSessionStoppedDeparture",
            "RgnSessionAdmissionReport",
            "RgnDeclaredPhase", "RgnSampledMove", "RgnSampledStep", "RgnSampledNode", "RgnSampledEdge",
            "RgnPhase", "RgnPlanReport", "RgnGroundHost", "RgnVolumeHost",
            "RgnObservation", "RgnExecutionCommand", "RgnExecutionReceipt", "RgnExecutionReport", "RgnExecutionRecoveryReport", "RgnNavigationRecovery", "RgnRegionalExecutionFrontier",
            "RgnRegionalStopped", "RgnRegionalStoppedInput",
            "RgnReferenceSample", "RgnExecutionSamples", "RgnGroupStartActor", "RgnGroupStartMember",
            "RgnGroupStartInput", "RgnGroupProofInput", "RgnGroupStartReport", "RgnGroupStopMember",
            "RgnAvoidanceTrace",
            "RgnAvoidanceSnapshotInput", "RgnAvoidanceSnapshotReport", "RgnAvoidingFollowingOptions",
            "RgnFollowingAvoidanceSettings",
            "RgnAvoidanceVelocityPlane",
            "RgnAvoidanceAttempt", "RgnPhasePermitPeer", "RgnPhasePermitInput", "RgnExecutionProposalDetails",
            "RgnPermitProtectionReport", "RgnPermitEffectKey",
            "RgnSmoothingCurveConstraints", "RgnSmoothingSettings", "RgnSmoothingInput", "RgnSmoothingReport", "RgnSessionSmoothingRevision",
            "RgnSmoothingRegistryInput", "RgnSmoothingRegistryReport", "RgnSmoothingPassInfo", "RgnSmoothingPhase", "RgnSmoothingKnot", "RgnSmoothingTrial",
            "RgnRegionalRouteInput", "RgnRegionalRouteEdge", "RgnRegionalAnchor", "RgnRegionalPort",
            "RgnRegionalRouteReport", "RgnRegionalRouteStep", "RgnRegionalRouteHost", "RgnRegionalPlanInput",
            "RgnRegionalLocalNode", "RgnRegionalLocalEdge", "RgnRegionalLocalView", "RgnRegionalPlanReport",
            "RgnRegionalGroundView", "RgnRegionalVolumeView", "RgnRegionalNativeView", "RgnRegionalRepairInput")) {
            arguments.addAll(listOf("--include-struct", name))
        }
        for (name in listOf("RgnAcquireSteeringData", "RgnAcquireSteeringObservation",
            "RgnFollowingProgramFrame", "RgnAcquireFollowingProgram", "RgnHostMovementPredict",
            "RgnHostMovementEvaluate", "RgnHostMovementEnclose", "RgnHostMovementAdvance",
            "RgnSteeringAlgorithm",
            "RgnHostMovementCubic", "RgnHostMovementRetarget", "RgnBorrowHostMovementCallbacks",
            "RgnAcquireGroundSampling", "RgnSampleGroundStates", "RgnGroundSample", "RgnVolumeClassify", "RgnValidatePhase", "RgnGroupStopBounds",
            "RgnValidateGroundAnchor", "RgnSmoothingCallback", "RgnRegionalEvaluate", "RgnRegionalExpand",
            "RgnRegionalLookupAnchor", "RgnRegionalLookupPort", "RgnRegionalLoad", "RgnRegionalNativeLoad",
            "RgnResolveSteeringPhase", "RgnValidateSteeringPhase", "RgnValidateSteeringBoundary", "RgnObserveFollowing",
            "RgnResolveFollowingPhase", "RgnSampleFollowingPose"))
            arguments.addAll(listOf("--include-typedef", name))
        for (name in listOf("RotationCardinal", "RotationQuaternion", "AxisPositiveX", "AxisNegativeX", "AxisPositiveY", "AxisNegativeY", "AxisPositiveZ", "AxisNegativeZ", "PlanarUnavailable", "PlanarReady", "PlanarNeutral", "PlanarInvalidView", "PlanarInvalidInput", "PlanarInvalidSettings", "AlgorithmSearch", "AlgorithmIncremental", "AlgorithmSmoothing", "ProfileRequestStrategy", "ProfileRequestChecks",
            "SteeringAxisLinear", "SteeringAxisRadial", "SteeringAxisTangential", "SteeringAxisAngular", "SteeringAxisNormal", "SteeringAxisDrive",
            "ProfileRequestSequence", "ProfileRequestExecution", "ProfileRequestIncremental",
            "ProfileRequestSteering", "ProfileRequestSmoothing", "ProfileRequestFollowing",
            "ProfileRequestSteeringAvoidance", "ProfileRequestSteeringRecipe", "ProfileRequestAll", "NavigationSteeringFlee",
            "NavigationSteeringPrediction", "NavigationSteeringTargetAcceleration",
            "NavigationSteeringRange", "NavigationSteeringTangential", "NavigationSteeringFacing",
            "NavigationSteeringPlane", "NavigationSteeringRendezvous", "NavigationSteeringSpring",
            "NavigationSteeringSpringDistance", "NavigationFollowingAxes",
            "NavigationFollowingTangentNormal", "NavigationFollowingFacingNormal",
            "NavigationFollowingReversalAxis",
            "MovementIssueNone", "MovementIssueInvalid", "MovementIssueDuplicateKey", "MovementIssueUnknownKey",
            "MovementIssueRevisionConflict", "MovementIssueStale", "MovementIssueUnsupported", "MovementIssueEntryLimit",
            "MovementIssueKeyLimit", "MovementIssueDurationLimit", "MovementIssueWorkLimit", "MovementIssueMemoryLimit",
            "MovementIssueAllocationFailure", "ProfileRequestSearch", "ProfileRequestPath", "OriginCommon", "OriginProfile", "OriginRequest",
            "SourceGround", "SourceVolume", "RoutingGround", "RoutingVolume", "RoutingBoth", "AbiCurrent", "AgentCurrentWorld", "AgentPlanningWorld", "SmoothGreedyShortcut", "SmoothCatmullRom", "SmoothGradientDescent", "SmoothHost", "SmoothNaturalCubic",
            "FollowingFaceTranslation", "FollowingFaceIndependent",
            "SteeringLinearTarget", "SteeringInstantaneousTarget", "SteeringNoIssue", "SteeringInvalidInput",
            "SteeringInvalidSettings", "SteeringUnknownStrategy", "SteeringTermLimit", "SteeringMissingTargetMotion",
            "SteeringStaleTarget", "SteeringIncompatibleFrame", "SteeringIncompatibleInterval",
            "SteeringUndefinedDirection", "SteeringMissingPlane", "SteeringMissingFacingObservation",
            "SteeringSupportAny", "SteeringSupportPresent", "SteeringSupportAbsent",
            "SteeringGuardPredicate", "SteeringGuardAll", "SteeringGuardAny", "SteeringGuardNot",
            "SteeringStaleFacing", "SteeringIncompatibleAxis", "SteeringMissingDisplacement", "SteeringStaleDisplacement",
            "SteeringPredictionHorizonExceeded", "SteeringOtherIssue",
            "SteeringDriveDirection", "SteeringDriveVelocity", "SteeringDriveDirectedAcceleration",
            "SteeringDriveAcceleration", "SteeringDriveBrake", "SteeringDriveCoast",
            "SteeringNoInterception", "SteeringTrailSampleLimit", "SteeringDiscontinuousTrail", "SteeringInsufficientTrail",
            "SteeringMissingRegionCandidate", "SteeringRegionInside", "SteeringRegionOutside",
            "SteeringMissingFieldSample",
            "SteeringEndpointsOnly", "SteeringWholeMovement",
            "YieldModeApproach", "YieldModeGiveWay", "YieldModeUntilClear",
            "YieldActionApproach", "YieldActionGiveWay", "YieldActionHold", "YieldActionResume",
            "YieldGuidanceNone", "YieldGuidanceArrive", "YieldGuidanceStop",
            "SteeringSideLeft", "SteeringSideRight",
            "TrafficShiftToPass", "TrafficPass", "TrafficReturnToLane", "TrafficMatchFlow", "TrafficJoinFlow",
            "PermitIdle", "PermitOffered", "PermitCommitted", "PermitRetiring",
            "Ready", "Planning", "NoPath", "Invalid", "Unsupported", "WorkLimit",
            "MemoryLimit", "Stale", "CallbackFailure", "AllocationFailure", "NativeFailure",
            "WrongThread", "Reentrant", "Refused", "Absent", "Collision", "MissingData",
            "NumericRange", "AuthorityUnresolved", "Cancelled", "PositiveX", "PositiveY", "PositiveZ", "NegativeX", "NegativeY",
            "NegativeZ", "AStar", "Dijkstra", "LpaStar", "DStarLite", "DStar", "Spatial", "GravityPlane", "ContinuousSupport",
            "RepairAccepted", "RepairBusy", "RepairTerminal", "RepairInvalid", "RepairRestartRequired",
            "RepairRefused",
            "EndpointSupport", "TakeoffAndLanding", "SupportAny", "SupportRequired", "SupportForbidden",
            "VolumeFree", "VolumeBlocked", "VolumeMixed", "VolumeUnknown", "VolumeMixedUnknown",
            "FollowingProgramCommon", "FollowingProgramProfile", "FollowingProgramComposition",
            "ExecReady", "ExecActive", "ExecAwaitingReceipt", "ExecNeedsInterruption", "ExecCompleted",
            "ExecInterrupted", "ExecFailed", "AuthorityFree", "AuthorityOwned", "AuthorityUnknown",
            "RecoveryStop", "RecoveryReplan", "RecoveryWaitForObservation",
            "RecoveryRejoinPath", "RecoveryActionStop", "RecoveryStopThenReplan", "RecoveryActionWaitForObservation",
            "CommandBegin", "CommandAdvance", "CommandInterrupt", "CommandTransition", "CommandRetarget",
            "ReceiptApplied", "ReceiptDeclined", "ReceiptUnknown", "IssueNone", "IssueInvalidSettings",
            "IssueInvalidInput", "IssueStaleObservation", "IssueDeviation", "IssueOwnership",
            "IssueOutcomeUnknown", "IssueInvalidReceipt", "IssueMovementFailure", "IssueDeclined",
            "EventNone", "EventCommandReady", "EventAwaitingReceipt", "EventBegan", "EventAdvanced",
            "EventCompleted", "EventInterruptionRequested", "EventInterrupted", "EventDeclined",
            "EventFailed", "EventIgnored"))
            arguments.addAll(listOf("--include-constant", "rgn$name"))
        arguments.addAll(listOf("--include-union", "RgnSteeringDriveValue", "--include-typedef", "RgnSteeringDriveValue"))
        arguments.addAll(listOf("--include-union", "RgnSteeringSampleValue", "--include-typedef", "RgnSteeringSampleValue"))
        for (name in listOf("rgnSearchOpen", "rgnSearchQueryRead", "rgnSearchQueryAdvance", "rgnSearchQueryCancel",
            "rgnSearchQueryCopyPath", "rgnSearchQueryDestroy", "rgnSearchEmit", "rgnSearchRemaining",
            "rgnSearchConsume", "rgnSearchScratchAllocate", "rgnSearchRegistryCreate", "rgnSearchRegistryAdd",
            "rgnSearchRegistryInspect", "rgnSearchRegistryDestroy", "rgnSearchOpenWithRegistry",
            "rgnSearchSourceEvaluate", "rgnSearchSourceExpand", "rgnSearchSourceExhaustion", "rgnSearchWorkspaceAllocate",
            "rgnNavigationContextGroundWithSearchRegistry", "rgnNavigationContextVolumeWithSearchRegistry",
            "rgnNavigationContextCompositionWithSearchRegistry", "rgnNavigationProfileAssembleWithSearchKeys",
            "rgnNavigationProfileResolveSectionsWithSearchKey", "rgnSearchRegistryCreateWithDelegation",
            "rgnSearchDelegateCreate", "rgnSearchDelegateRead", "rgnSearchDelegateAdvance",
            "rgnSearchDelegateCancel", "rgnSearchDelegateCopyPath"))
            arguments.addAll(listOf("--include-function", name))
        for (name in listOf("RgnSearchKey", "RgnSearchLimits", "RgnSearchStatistics", "RgnSearchReport",
            "RgnSearchEvaluation", "RgnSearchTransition", "RgnSearchPathStep", "RgnSearchSpace", "RgnSearchOpenInput",
            "RgnSearchRegistryInput", "RgnSearchRegistryReport", "RgnSearchFactoryInput", "RgnSearchAlgorithmDefinition",
            "RgnNavigationProfileSearchKeys", "RgnSearchDelegationLimits"))
            arguments.addAll(listOf("--include-struct", name))
        for (name in listOf("RgnSearchRevision", "RgnSearchEvaluate", "RgnSearchExpand", "RgnSearchExhaustion",
            "RgnSearchCreateAlgorithm", "RgnSearchAdvanceAlgorithm", "RgnSearchCopyAlgorithm", "RgnSearchCancelAlgorithm",
            "RgnSearchDestroyAlgorithm", "RgnSearchTransitionConsumer"))
            arguments.addAll(listOf("--include-typedef", name))
        for (name in listOf("InProgress", "Found", "NoPath", "WorkLimit", "MemoryLimit", "StateLimit", "FrontierLimit",
            "MissingData", "Stale", "Unsupported", "InvalidSource", "Cancelled", "AllocationFailure", "CallbackFailure",
            "NumericRange", "SourceReady", "SourceMissingData", "SourceUnsupported", "SourceInvalid", "SourceWorkLimit",
            "SourceMemoryLimit", "SourceStateLimit", "SourceStale", "SourceAllocationFailure", "SourceCallbackFailure",
            "SourceNumericRange"))
            arguments.addAll(listOf("--include-constant", "rgnSearch$name"))
        // Incremental transport: the C header remains the single ABI authority.
        for (name in listOf("rgnSearchChangesCreate",
            "rgnSearchChangesInspect",
            "rgnSearchChangesDestroy",
            "rgnIncrementalOpen",
            "rgnIncrementalRead",
            "rgnIncrementalAdvance",
            "rgnIncrementalUpdate",
            "rgnIncrementalReanchor",
            "rgnIncrementalRefresh",
            "rgnIncrementalCancel",
            "rgnIncrementalCopyPath",
            "rgnIncrementalDestroy",
            "rgnSearchArcEmit",
            "rgnIncrementalRegistryCreate",
            "rgnIncrementalRegistryAdd",
            "rgnIncrementalRegistryInspect",
            "rgnIncrementalRegistryDestroy",
            "rgnIncrementalOpenWithRegistry",
            "rgnIncrementalGraphPresence",
            "rgnIncrementalGraphEstimate",
            "rgnIncrementalGraphArcs",
            "rgnIncrementalChangedState",
            "rgnIncrementalRemainingSteps",
            "rgnIncrementalDelegateCreate",
            "rgnIncrementalDelegateRead",
            "rgnIncrementalDelegateAdvance",
            "rgnIncrementalDelegateMutate",
            "rgnIncrementalDelegateCopy",
            "rgnIncrementalDelegateRelease",
            "rgnIncrementalDelegateCancel",
            "rgnNavigationContextGroundWithRegistries",
            "rgnNavigationContextVolumeWithRegistries",
            "rgnNavigationContextCompositionWithRegistries",
            "rgnNavigationProfileAssembleWithRepairLayers",
            "rgnNavigationProfileResolveSectionsWithStrategies",
            "rgnNavigationProfileInspectRepairChoice"))
            arguments.addAll(listOf("--include-function", name))
        for (name in listOf("RgnSearchPresence",
            "RgnSearchBound",
            "RgnSearchArc",
            "RgnRevisableGraph",
            "RgnIncrementalLimits",
            "RgnIncrementalRequest",
            "RgnIncrementalOpenInput",
            "RgnIncrementalReport",
            "RgnIncrementalUpdateReport",
            "RgnSearchChangesInput",
            "RgnSearchChangesReport",
            "RgnIncrementalFactoryInput",
            "RgnIncrementalMutationInput",
            "RgnIncrementalAlgorithmSnapshot",
            "RgnIncrementalAlgorithmUpdate",
            "RgnIncrementalAlgorithmDefinition",
            "RgnNavigationRegistries",
            "RgnNavigationRepairLayers",
            "RgnNavigationRepairOverride",
            "RgnNavigationRepairProvenance"))
            arguments.addAll(listOf("--include-struct", name))
        for (name in listOf("RgnGraphPresence",
            "RgnGraphArcs",
            "RgnGraphEstimate",
            "RgnSearchArcConsumer",
            "RgnIncrementalCreateAlgorithm",
            "RgnIncrementalAdvanceAlgorithm",
            "RgnIncrementalMutateAlgorithm"))
            arguments.addAll(listOf("--include-typedef", name))
        for (name in listOf("rgnSearchOutgoing",
            "rgnSearchIncoming",
            "rgnIncrementalAccepted",
            "rgnIncrementalBusy",
            "rgnIncrementalTerminal",
            "rgnIncrementalInvalidUpdate",
            "rgnIncrementalRequiresRestart",
            "rgnIncrementalRefused",
            "rgnIncrementalMovingStart",
            "rgnIncrementalCanRefresh",
            "rgnIncrementalUpdateOperation",
            "rgnIncrementalReanchorOperation",
            "rgnIncrementalRefreshOperation",
            "rgnSearchChangesReady",
            "rgnSearchChangesInvalidRevision",
            "rgnSearchChangesStateLimit",
            "rgnSearchChangesWorkLimit",
            "rgnSearchChangesMemoryLimit",
            "rgnSearchChangesAllocationFailure",
            "rgnSearchChangesResourceFailure"))
            arguments.addAll(listOf("--include-constant", name))
        for (name in listOf("rgnMovementCatalogueCreate", "rgnMovementCatalogueShare",
            "rgnMovementCatalogueInspect", "rgnMovementCatalogueEntry", "rgnMovementCatalogueFind",
            "rgnMovementCatalogueDestroy", "rgnNavigationProfileAssembleWithCatalogue",
            "rgnNavigationProfileInspectMovements"))
            arguments.addAll(listOf("--include-function", name))
        for (name in listOf("RgnMovementTransfer", "RgnMovementDescription",
            "RgnMovementDefinition", "RgnMovementCatalogueRow", "RgnMovementCatalogueInput",
            "RgnMovementCatalogueReport", "RgnMovementCatalogueEntry",
            "RgnMovementProfileOverride", "RgnMovementCatalogueUse"))
            arguments.addAll(listOf("--include-struct", name))
        for (name in listOf("rgnDestinationTableBuild", "rgnDestinationTableInspect"))
            arguments.addAll(listOf("--include-function", name))
        for (name in listOf("RgnDestinationTableInput", "RgnDestinationTableReport"))
            arguments.addAll(listOf("--include-struct", name))
        for (name in listOf("rgnNavigationProfileAssembleForSource", "rgnNavigationContextSource",
            "rgnMovementSourceEmit"))
            arguments.addAll(listOf("--include-function", name))
        for (name in listOf("RgnMovementNodeResult", "RgnMovementTransition", "RgnMovementLookup",
            "RgnMovementSourceCallbacks"))
            arguments.addAll(listOf("--include-struct", name))
        for (name in listOf("RgnMovementSourceState", "RgnMovementSourceExpand", "RgnMovementSourceDescribe"))
            arguments.addAll(listOf("--include-typedef", name))
        // One bounded file per platform, overwritten on each opted-in generation.
        // A argument units: O(A) encoding/file bytes. The Java launcher expands it;
        // native command length stays independent of the selected API's size.
        for (name in listOf("rgnGroundMeshImport", "rgnGroundMeshBuild", "rgnGroundMeshInspect", "rgnGroundMeshVertices",
            "rgnGroundMeshPolygons", "rgnGroundMeshCorners", "rgnGroundMeshDestroy",
            "rgnVolumeHostCreate", "rgnVolumeHostOffer", "rgnVolumeBuild", "rgnVolumeInspect", "rgnVolumeLocate", "rgnVolumeCellRead",
            "rgnVolumeClassifyRegion", "rgnVolumeVisit", "rgnVolumeDestroy",
            "rgnNavigationContextGroundMesh", "rgnNavigationContextVolumeResource"))
            arguments.addAll(listOf("--include-function", name))
        for (name in listOf("RgnGroundMeshBuildInput", "RgnGroundMeshStatistics",
            "RgnGroundMeshBuildReport", "RgnGroundMeshSettings", "RgnGroundMeshInfo",
            "RgnGroundPolygon", "RgnGroundCorner", "RgnVolumeBuildInput", "RgnVolumeStatistics",
            "RgnVolumeBuildReport", "RgnVolumeInfo", "RgnVolumeCellRef", "RgnVolumeCell",
            "RgnVolumeQueryLimits", "RgnVolumeQueryReport", "RgnVolumeCellResult",
            "RgnVolumeRegionResult", "RgnVolumeSourceLimits", "RgnVolumeHostResult", "RgnVolumeHostDefinition"))
            arguments.addAll(listOf("--include-struct", name))
        for (name in listOf("RgnGroundMesh", "RgnVolume", "RgnVolumeCellVisitor", "RgnVolumeHostRevision",
            "RgnVolumeHostLocate", "RgnVolumeHostCell", "RgnVolumeHostRegionQuery"))
            arguments.addAll(listOf("--include-typedef", name))
        for (name in listOf("rgnVolumeStorageNative", "rgnVolumeStorageExternal", "rgnGeometryConstruct", "rgnGeometryResident", "rgnGeometryFree", "rgnGeometryBlocked", "rgnGeometryMixed",
            "rgnGeometryUnknown", "rgnGeometryMixedUnknown", "rgnMeshUnavailable", "rgnMeshBuilt",
            "rgnMeshEmpty", "rgnMeshInvalidInput", "rgnMeshInvalidSettings",
            "rgnMeshPrecisionLoss", "rgnMeshNumericRange", "rgnMeshWorkLimit", "rgnMeshCellLimit",
            "rgnMeshTemporaryMemoryLimit", "rgnMeshRetainedMemoryLimit",
            "rgnMeshAllocationFailure", "rgnMeshResourceFailure", "rgnMeshBackendFailure",
            "rgnMeshReentrant", "rgnVolumeUnavailable", "rgnVolumeReady", "rgnVolumeOutside",
            "rgnVolumeInvalidInput", "rgnVolumeInvalidSettings", "rgnVolumeNumericRange",
            "rgnVolumeWorkLimit", "rgnVolumeCellLimit", "rgnVolumeTemporaryMemoryLimit",
            "rgnVolumeRetainedMemoryLimit", "rgnVolumeAllocationFailure",
            "rgnVolumeResourceFailure", "rgnVolumeCallbackFailure", "rgnVolumeStale",
            "rgnVolumeStopped", "rgnVolumeMissingData", "rgnVolumeUnsupported",
            "rgnMeshImportUnavailable", "rgnMeshImportImported", "rgnMeshImportEmpty",
            "rgnMeshImportInvalidInput", "rgnMeshImportInvalidSettings", "rgnMeshImportPrecisionLoss",
            "rgnMeshImportNumericRange", "rgnMeshImportWorkLimit", "rgnMeshImportVertexLimit",
            "rgnMeshImportPolygonLimit", "rgnMeshImportCornerLimit", "rgnMeshImportRetainedMemoryLimit",
            "rgnMeshImportAllocationFailure", "rgnMeshImportResourceFailure", "rgnMeshImportIssueNone",
            "rgnMeshImportIssueRevision", "rgnMeshImportIssueFrame", "rgnMeshImportIssueSettings",
            "rgnMeshImportIssueVertex", "rgnMeshImportIssuePolygon", "rgnMeshImportIssueCorner",
            "rgnMeshImportIssueEdge"))
            arguments.addAll(listOf("--include-constant", name))
        for (name in listOf("RgnVectorResult", "RgnBoundsResult"))
            arguments.addAll(listOf("--include-struct", name))
        for (name in listOf("rgnTrajectoryInspect", "rgnTrajectorySample", "rgnTrajectoryBounds",
            "rgnTrajectoryCheckBoundary"))
            arguments.addAll(listOf("--include-function", name))
        for (name in listOf("RgnTrajectoryInfo", "RgnAnchorBoundary", "RgnMovementCheck"))
            arguments.addAll(listOf("--include-struct", name))
        for (name in listOf("rgnTrajectoryUnavailable", "rgnTrajectoryReady", "rgnTrajectoryRefused", "rgnTrajectoryUnsupported", "rgnTrajectoryInvalidInput", "rgnTrajectoryInvalidSettings", "rgnTrajectoryStale", "rgnTrajectoryWorkLimit", "rgnTrajectoryMemoryLimit", "rgnTrajectoryAllocationFailure", "rgnTrajectoryCallbackFailure", "rgnTrajectoryNumericRange", "rgnTrajectoryMissingData", "rgnTrajectoryPhaseLimit", "rgnMovementRefusalNone", "rgnMovementRefusalDuration", "rgnMovementRefusalRange", "rgnMovementRefusalVelocity", "rgnMovementRefusalAcceleration", "rgnMovementRefusalLaunch", "rgnMovementRefusalLanding", "rgnMovementRefusalSupport", "rgnMovementRefusalCollision", "rgnMovementRefusalCapability", "rgnMovementRefusalCoverage", "rgnMovementRefusalEndpoint", "rgnMovementEndpoints", "rgnMovementWhole"))
            arguments.addAll(listOf("--include-constant", name))
        for (name in listOf("rgnMovementModelInspect", "rgnMovementModelBorrowCallbacks",
            "rgnMovementCatalogueCaptureModel", "rgnSampledMovementModelCreate",
            "rgnExecutionEngagementCapture", "rgnEngagementInspect",
            "rgnEngagementBounds", "rgnEngagementDestroy", "rgnEngagementBorrowCallbacks"))
            arguments.addAll(listOf("--include-function", name))
        for (name in listOf("rgnMovementModelWorld", "rgnMovementModelPose", "rgnMovementCatalogueBorrowModelCallbacks", "rgnNavigationProfileModelCount", "rgnNavigationProfileBorrowModelCallbacks", "rgnPrepareMovement", "rgnPreparedMovementInspect", "rgnPreparedMovementSample", "rgnPreparedMovementBorrowCallbacks", "rgnPreparedMovementDestroy", "rgnPrepareMovementSequence", "rgnPlanMovementPreparation"))
            arguments.addAll(listOf("--include-function", name))
        for (name in listOf("rgnMovementGoal", "rgnMovementEndpoint", "rgnMovementQuery"))
            arguments.addAll(listOf("--include-constant", name))
        for (name in listOf("RgnReadMovementWorld", "RgnValidateMovement", "RgnMovementEndpointRevision", "RgnResolveMovementEndpoint"))
            arguments.addAll(listOf("--include-typedef", name))
        for (name in listOf("RgnMovementWorldHost", "RgnMovementPreparationInput", "RgnMovementPreparationReport", "RgnMovementSamplingReport", "RgnMovementSequenceInput", "RgnMovementSequencePhase", "RgnMovementEndpointContext", "RgnMovementEndpointResult", "RgnMovementEndpointHost", "RgnMovementSequenceReport"))
            arguments.addAll(listOf("--include-struct", name))
        for (name in listOf("RgnMovementModelReport", "RgnEngagementInfo", "RgnEngagementBoundsReport"))
            arguments.addAll(listOf("--include-struct", name))
        val encoded = arguments.joinToString("\n", postfix = "\n", transform = ::quoteJavaArgument)
            .toByteArray(Charsets.UTF_8)
        require(maximumArgumentBytes.get() > 0 && encoded.size.toLong() <= maximumArgumentBytes.get()) {
            "jextract argument file exceeds rgn.jextractArgumentBytes=" + maximumArgumentBytes.get()
        }
        val argumentFile = scratchPath.resolve("arguments.txt")
        if (Files.exists(argumentFile, LinkOption.NOFOLLOW_LINKS))
            require(Files.isRegularFile(argumentFile, LinkOption.NOFOLLOW_LINKS)) {
                "Invalid jextract argument file: $argumentFile"
            }
        Files.write(argumentFile, encoded)
        // Quota, native path encoding and argument-file type are checked before
        // retiring the prior generation. Later tool failures are not transactional.
        // F generated entries, depth D: O(F) tool-only visits, O(D) traversal state.
        // Verify directories before descent, including Windows junctions; never
        // follow descendant redirects. A symbolic link itself may be deleted.
        // No runtime IO, allocator/host cost claim or other product tree.
        if (Files.exists(generatedPath, LinkOption.NOFOLLOW_LINKS)) {
            Files.walkFileTree(generatedPath, object : SimpleFileVisitor<Path>() {
                override fun preVisitDirectory(directory: Path, attributes: BasicFileAttributes): FileVisitResult {
                    require(directory.toAbsolutePath().normalize().startsWith(generatedPath))
                    require(directory.toRealPath() == directory.toAbsolutePath().normalize()) { "Redirected FFM directory: $directory" }
                    return FileVisitResult.CONTINUE
                }
                override fun visitFile(entry: Path, attributes: BasicFileAttributes): FileVisitResult {
                    require(entry.toAbsolutePath().normalize().startsWith(generatedPath))
                    if (!attributes.isSymbolicLink)
                        require(entry.toRealPath() == entry.toAbsolutePath().normalize()) { "Redirected FFM file: $entry" }
                    Files.delete(entry)
                    return FileVisitResult.CONTINUE
                }
                override fun postVisitDirectory(directory: Path, failure: IOException?): FileVisitResult {
                    if (failure != null) throw failure
                    require(directory.toRealPath() == directory.toAbsolutePath().normalize())
                    Files.delete(directory)
                    return FileVisitResult.CONTINUE
                }
            })
        }
        // libclang uses native Windows TEMP/TMP, independently of java.io.tmpdir.
        // Keep those opted-in tool files in the same canonical owned scratch.
        if (windows) environment(mapOf("TEMP" to scratchPath.toString(), "TMP" to scratchPath.toString()))
        commandLine(executable.absolutePath, "-Djava.io.tmpdir=${scratch.absolutePath}",
            "@" + argumentFile.toString(), "--output", generated.get().asFile.absolutePath,
            header.asFile.absolutePath)
    }
}
val testJextractArguments = tasks.register("testJextractArguments") {
    val probe = rootProject.file("tools/test/java/JavaArgumentProbe.java")
    inputs.file(probe)
    doLast {
        val scratch = verifiedJextractScratch()
        val argumentFile = scratch.resolve("arguments-probe.txt")
        val compiled = scratch.resolve("JavaArgumentProbe.class")
        require(!Files.exists(argumentFile, LinkOption.NOFOLLOW_LINKS) ||
            Files.isRegularFile(argumentFile, LinkOption.NOFOLLOW_LINKS)) {
            "Invalid argument probe output: $argumentFile"
        }
        require(!Files.exists(compiled, LinkOption.NOFOLLOW_LINKS) ||
            Files.isRegularFile(compiled, LinkOption.NOFOLLOW_LINKS)) { "Invalid argument probe class: $compiled" }
        val samples = listOf("--include-function", "rgnRotationApply", "_./:=-AZaz09",
            "", "two words", " leading and trailing ", "quote\"single'", "C:\\Program Files\\RGN\\",
            "#literal", "@literal", "line\nnext", "carriage\rreturn", "tab\there", "form\u000Cfeed",
            "one\\two\"three#four")
        val unicode = listOf("g\u00e9om\u00e9trie", "\u6d4b\u8bd5")
        for (value in unicode + listOf("\u0000")) {
            require(runCatching { quoteJavaArgument(value) }.exceptionOrNull() is IllegalArgumentException) {
                "Non-ASCII/NUL token was admitted to the ASCII catalogue file"
            }
        }
        for (value in listOf("\u0000", "\uD800")) {
            require(runCatching { requireNativeLauncherArguments(listOf(value)) }.exceptionOrNull() is IllegalArgumentException) {
                "NUL/malformed Unicode was admitted to the native launcher"
            }
        }
        val encoding = Charset.forName(System.getProperty("native.encoding"))
        val direct = unicode.filter { encoding.newEncoder().canEncode(it) }
        for (value in unicode - direct.toSet()) {
            val refusal = runCatching { requireNativeLauncherArguments(listOf(value)) }.exceptionOrNull()
            require(refusal is IllegalArgumentException && refusal.message!!.contains("native.encoding=")) {
                "Unrepresentable native argument was not refused explicitly"
            }
        }
        val encoded = (listOf("JavaArgumentProbe") + samples)
            .joinToString("\n", postfix = "\n", transform = ::quoteJavaArgument).toByteArray(Charsets.UTF_8)
        require(encoded.size <= 64 * 1024) { "Argument probe exceeds its fixed test payload cap" }
        val java = file(System.getProperty("java.home")).resolve(if (windows) "bin/java.exe" else "bin/java")
        val javac = file(System.getProperty("java.home")).resolve(if (windows) "bin/javac.exe" else "bin/javac")
        requireNativeLauncherArguments(listOf(java.absolutePath, javac.absolutePath,
            scratch.toString(), probe.absolutePath) + direct)
        try {
            val compiler = ProcessBuilder(javac.absolutePath, "-encoding", "UTF-8", "-d", scratch.toString(), probe.absolutePath)
                .inheritIO().start()
            try {
                require(compiler.waitFor(30, TimeUnit.SECONDS) && compiler.exitValue() == 0) { "Argument probe compilation failed" }
            } finally {
                if (compiler.isAlive) compiler.destroyForcibly().waitFor(30, TimeUnit.SECONDS)
            }
            Files.write(argumentFile, encoded)
            val process = ProcessBuilder(listOf(java.absolutePath, "--class-path", scratch.toString(), "@$argumentFile") + direct)
                .redirectError(ProcessBuilder.Redirect.INHERIT).start()
            try {
                require(process.waitFor(30, TimeUnit.SECONDS)) { "Argument launcher probe timed out" }
                val output = process.inputStream.readNBytes(64 * 1024)
                require(process.exitValue() == 0 && output.size < 64 * 1024) { "Argument launcher probe failed" }
                val expected = (samples + direct).joinToString("\n", postfix = "\n") {
                    Base64.getEncoder().encodeToString(it.toByteArray(Charsets.UTF_8))
                }
                val actual = output.toString(Charsets.UTF_8).replace("\r\n", "\n")
                require(actual == expected) {
                    "JVM argument round-trip changed token indices: " +
                        (samples + direct).indices.filter { actual.lines().getOrNull(it) != expected.lines()[it] }
                }
            } finally {
                if (process.isAlive) process.destroyForcibly().waitFor(30, TimeUnit.SECONDS)
            }
        } finally {
            Files.deleteIfExists(argumentFile)
            Files.deleteIfExists(compiled)
        }
        logger.lifecycle("PASS JVM arguments: ${samples.size} ASCII, ${direct.size} native Unicode, ${unicode.size - direct.size} explicit refusals")
    }
}
sourceSets.main {
    java.srcDir(generatedChanges.dir("java"))
    java.srcDir(generatedControls.dir("java"))
    java.srcDir(generatedSearch.dir("java"))
    java.srcDir(generatedIncremental.dir("java"))
    java.srcDir(generatedRaw.dir("java"))
    java.srcDir(generateFfm)
    java.srcDir(generateNativeCompatibility)
    java.destinationDirectory.set(layout.buildDirectory.dir("classes/java/main/$platform"))
}
// One declared family/category catalogue also supplies the contract source inventory.
// Missing entries must not silently fall into the ordinary test source set.
val jniBehaviorCategories = listOf("composition", "contracts", "ownership", "resources", "consumers")
val jniContractFamilies = mapOf(
    "JniPublicPlan" to jniBehaviorCategories,
    "JniPublicPhase" to jniBehaviorCategories,
    "JniPublicChoice" to jniBehaviorCategories,
    "JniPublicSession" to jniBehaviorCategories,
    "JniPublicProfileRequest" to jniBehaviorCategories,
    "JniPublicMovementRequest" to jniBehaviorCategories,
    "JniPublicSectionsRequest" to jniBehaviorCategories,
    "JniPublicAgentRequest" to jniBehaviorCategories,
    "JniPublicContext" to jniBehaviorCategories,
    "JniProfileFacade" to jniBehaviorCategories,
    "JniProfileBuilder" to jniBehaviorCategories,
    "JniPublicPrepared" to jniBehaviorCategories,
    "JniDeclaredPreparation" to jniBehaviorCategories,
    "JniSampledSearch" to jniBehaviorCategories,
    "JniPermitProtection" to jniBehaviorCategories,
    "JniGroupStart" to jniBehaviorCategories,
    "JniGroupStop" to jniBehaviorCategories,
    "JniPublicProfile" to jniBehaviorCategories,
    "JniRegionalPlan" to jniBehaviorCategories,
    "JniPublicExecutionSnapshots" to jniBehaviorCategories,
    "JniAvoidingExecution" to jniBehaviorCategories,
    "JniPublicSteeringHost" to jniBehaviorCategories,
    "JniChoiceComposition" to jniBehaviorCategories,
    "JniStandaloneSteering" to jniBehaviorCategories,
    "JniSteeringAttempt" to jniBehaviorCategories,
    "JniProfileSetup" to jniBehaviorCategories,
    "JniProfileSmoothing" to jniBehaviorCategories,
    "JniPublicCatalogue" to jniBehaviorCategories,
    "JniProfileAlgorithm" to listOf("values", "contracts", "ownership", "resources", "consumers")
)
val contractSources = jniContractFamilies.keys.map { "rgn/${it}Contract.java" } + listOf("rgn/JniPublicModelContract.java", "rgn/JniPublicVolumeContract.java", "rgn/JniPublicGroundContract.java", "rgn/JniRegistrySelectionContract.java", "rgn/JniRawQueryContract.java", "rgn/JniIncrementalFactoriesContract.java", "rgn/JniSearchFactoriesContract.java", "rgn/JniChangesContract.java", "rgn/JniCoordinatedContract.java", "rgn/JniPopulationContract.java", "rgn/JniSteeringExecutionContract.java", "rgn/JniStaticExecutionContract.java", "rgn/JniFollowingContract.java", "rgn/JniSteeringContract.java", "rgn/JniSmoothingContract.java", "rgn/JniStopRecoveryContract.java", "rgn/JniExecutionContract.java", "rgn/JniSessionContract.java", "rgn/JniMovementSourceContract.java", "rgn/JniExternalVolumeContract.java", "rgn/JniCompositionContract.java", "rgn/JniGroundContract.java", "rgn/JniContextContract.java", "rgn/JniVolumeContract.java", "rgn/JniProfileContract.java", "rgn/JniChoiceContract.java", "rgn/JniSelectionContract.java", "rgn/JniCompatibilityContract.java", "rgn/JniCatalogueContract.java", "rgn/JniModelOwnersContract.java", "rgn/JniValueIsolationContract.java") + listOf("rgn/PreparedMovementContract.java", "rgn/GenericPreparationContract.java", "rgn/EngagementContract.java", "rgn/TrajectoryContract.java", "rgn/GeometryValuesContract.java", "rgn/PlanarControlsContract.java", "rgn/GroundContract.java", "rgn/GroundParityContract.java", "rgn/GroundExecutionContract.java", "rgn/ExecutionDriver.java",
    "rgn/MovementCatalogueFfmContract.java",
    "rgn/VolumeProviderContract.java", "rgn/GroundImportContract.java", "rgn/SharedGeometryContract.java", "rgn/GeometryResourceContract.java", "rgn/MovementSourceFfmContract.java",
    "rgn/MovementSourceContract.java",
    "rgn/SourceProfileContract.java",
    "rgn/MovementCatalogueContract.java",
    "rgn/DestinationTableContract.java",
    "rgn/SmoothingRegistryContract.java", "rgn/RepairLayerContract.java", "rgn/IncrementalContextContract.java", "rgn/IncrementalRegistryContract.java", "rgn/IncrementalQueryContract.java", "rgn/IncrementalFfmContract.java", "rgn/SearchFfmContract.java", "rgn/SearchQueryContract.java", "rgn/SearchRegistryContract.java", "rgn/SearchContextContract.java", "rgn/SearchDelegationContract.java", "rgn/SearchLayerContract.java",
    "rgn/VolumeParityContract.java", "rgn/MixedParityContract.java", "rgn/ParityTrace.java", "rgn/SessionParity.java",
    "rgn/RotationContract.java", "rgn/SampledSearchContract.java", "rgn/NaturalCubicContract.java", "rgn/NativeAbiContract.java", "rgn/BindingRuntimeContract.java", "rgn/SteeringRegistryFfmContract.java", "rgn/SteeringRegistryContract.java", "rgn/FollowingRegistryContract.java", "rgn/SteeringPhaseRegistryContract.java", "rgn/NavigationContextContract.java", "rgn/SourceCompositionContract.java", "rgn/StopRestartContract.java", "rgn/ProfileCommonContract.java", "rgn/OrientedContextContract.java",
    "rgn/VolumeContract.java", "rgn/MixedContract.java", "rgn/GroupContract.java", "rgn/DimensionContract.java",
    "rgn/GroundSessionContract.java", "rgn/RegionalRouteContract.java", "rgn/RegionalRestartContract.java",
    "rgn/RegionalRepairContract.java", "rgn/JniRegionalRepairContract.java",
    "rgn/SteeringContract.java", "rgn/SteeringTargetsContract.java",
    "rgn/ProfileOwnerContract.java", "rgn/CoordinationContract.java", "rgn/OwnerAccessContract.java", "rgn/FollowingOwnersContract.java", "rgn/SteeringModesContract.java", "rgn/SteeringCompositionContract.java", "rgn/SteeringRecipePhaseContract.java", "rgn/SteeringRecipeContract.java", "rgn/SteeringProgramContract.java", "rgn/SteeringProgramPhaseContract.java", "rgn/SteeringPhaseContract.java", "rgn/FormationGroupContract.java", "rgn/FlockBatchContract.java",
    "rgn/FollowingContract.java", "rgn/OrientedFollowingContract.java",
    "rgn/DestinationFieldContract.java", "rgn/ProfileRequestContract.java",
    "rgn/MovementRequestContract.java", "rgn/SectionRequestContract.java", "rgn/ProfileSteeringContract.java", "rgn/ProfileCompositionContract.java", "rgn/ProfileProgramContract.java", "rgn/BindingPackageContract.java")
sourceSets.test {
    java.exclude(contractSources)
    java.destinationDirectory.set(layout.buildDirectory.dir("classes/java/test/$platform"))
}
val bindingContract = sourceSets.create("bindingContract") {
    java.srcDir("src/test/java")
    java.include(contractSources)
    java.destinationDirectory.set(layout.buildDirectory.dir("classes/java/bindingContract/$platform"))
    compileClasspath += sourceSets.main.get().output
}

// Treat a new JNI contract as a build input even before someone registers it.
// Otherwise an omitted fixture can stay outside this source set and its checks.
val jniContractInventory = fileTree("src/test/java") { include("rgn/Jni*Contract.java") }
tasks.named<JavaCompile>(bindingContract.compileJavaTaskName) {
    inputs.files(jniContractInventory).withPropertyName("jniContractInventory")
    doFirst {
        val declared = contractSources.toSet()
        val sourceRoot = file("src/test/java")
        val missing = jniContractInventory.files.map { it.relativeTo(sourceRoot).invariantSeparatorsPath }
            .filterNot { it in declared }.sorted()
        require(missing.isEmpty()) { "JNI contracts missing from bindingContract inventory: $missing" }
    }
}

val platformClassifier = "${platform.lowercase()}-x64"
val javaJar = tasks.named<Jar>("jar") {
    archiveClassifier.set(platformClassifier)
    from(rootProject.file("modules/LICENSE")) { into("META-INF") }
}

@Suppress("UNCHECKED_CAST")
val nativeDirectory = extensions.getByName("nativeDirectory") as Provider<Directory>
@Suppress("UNCHECKED_CAST")
val cmakeCommand = extensions.getByName("nativeCmakeCommand") as Provider<String>
val bindingPackage = layout.buildDirectory.dir("package/$platformClassifier")
val packageReady = bindingPackage.map { it.file("READY") }
val configuration = providers.gradleProperty("rgn.configuration").orElse("Debug")
val libraryName = if (windows) "rgn_java.dll" else "librgn_java.so"
fun nativeProbe(taskName: String, targets: List<String>) = tasks.register<Exec>(taskName) {
    dependsOn("configureNative")
    doFirst {
        val arguments = mutableListOf(cmakeCommand.get(), "--build",
            nativeDirectory.get().asFile.absolutePath, "--config", configuration.get(), "--target")
        arguments.addAll(targets)
        providers.gradleProperty("rgn.jobs").orNull?.let { arguments.addAll(listOf("--parallel", it)) }
        commandLine(arguments)
    }
}
val abiProbes = nativeProbe("buildAbiProbes", listOf("rgn_java_profile_layout", "rgn_java_abi_mismatch"))
val jniCompatibilityProbe = nativeProbe("buildJniCompatibilityProbe", listOf("rgn_java_abi_mismatch"))
val parityProbes = listOf("ground", "volume", "mixed").associateWith { domain ->
    nativeProbe("build${domain.replaceFirstChar { it.uppercase() }}ParityProbe", listOf("rgn_java_${domain}_parity"))
}

fun requireOwnedPackage() {
    val owner = layout.buildDirectory.get().asFile.toPath().toAbsolutePath().normalize()
    val destination = bindingPackage.get().asFile.toPath().toAbsolutePath().normalize()
    require(destination.parent == owner.resolve("package")) { "Invalid RGN package directory: $destination" }
    for (folder in listOf(owner, destination.parent, destination, destination.resolve("lib"),
        destination.resolve("native"), destination.resolve("licenses"),
        destination.resolve("licenses/gcc"), destination.resolve("licenses/winpthreads"),
        destination.resolve("licenses/mingw-crt"))) {
        if (Files.exists(folder, LinkOption.NOFOLLOW_LINKS)) {
            require(folder.toRealPath() == folder) { "Redirected RGN package directory: $folder" }
        }
    }
}

val installBindingNative = tasks.register<Exec>("installBindingNative") {
    dependsOn("buildProduct")
    doFirst {
        requireOwnedPackage()
        Files.deleteIfExists(packageReady.get().asFile.toPath())
        commandLine(cmakeCommand.get(), "--install", nativeDirectory.get().asFile.absolutePath,
            "--config", configuration.get(), "--prefix", bindingPackage.get().asFile.absolutePath,
            "--component", "rgnJavaPackage", "--strip")
    }
}

val packageBinding = tasks.register<Copy>("packageBinding") {
    group = "distribution"
    description = "Install the local Java binding and stripped native library for this platform."
    dependsOn(installBindingNative)
    from(javaJar.flatMap { it.archiveFile })
    into(bindingPackage.map { it.dir("lib") })
    outputs.file(packageReady)
    doFirst { requireOwnedPackage() }
    doLast { Files.createFile(packageReady.get().asFile.toPath()) }
}

tasks.register<Delete>("cleanBindingPackage") {
    group = "distribution"
    description = "Remove only this platform's local binding package."
    delete(bindingPackage)
    doFirst { requireOwnedPackage() }
}

fun bindingTest(taskName: String, entryPoint: String, measure: Provider<String>? = null,
                packaged: Boolean = false, parityDomain: String? = null, category: String? = null) =
    tasks.register<JavaExec>(taskName) {
        dependsOn(bindingContract.classesTaskName, if (packaged) packageBinding else "buildProduct", javaJar)
        if (parityDomain != null) dependsOn(parityProbes.getValue(parityDomain))
        if (taskName == "testNativeAbiJava") dependsOn(abiProbes)
        group = "verification"
        mainClass.set(entryPoint)
        javaLauncher.set(javaToolchains.launcherFor(java.toolchain))
        classpath = bindingContract.output + files(javaJar.flatMap { it.archiveFile })
        jvmArgs("--enable-native-access=ALL-UNNAMED", "-Xcheck:jni")
        doFirst {
            val library = if (packaged) {
                val directory = bindingPackage.get()
                val jar = directory.file("lib/${javaJar.get().archiveFileName.get()}").asFile
                classpath = bindingContract.output + files(jar)
                workingDir(directory.asFile)
                val isolated = environment.toMutableMap()
                if (windows) {
                    isolated.keys.removeIf { it.equals("PATH", ignoreCase = true) }
                    val systemRoot = requireNotNull(System.getenv("SystemRoot")) { "SystemRoot is required" }
                    isolated["PATH"] = file(systemRoot).resolve("System32").absolutePath
                } else {
                    isolated.remove("LD_LIBRARY_PATH")
                    isolated.remove("LD_PRELOAD")
                }
                setEnvironment(isolated)
                args(directory.file("native/$libraryName").asFile.absolutePath, jar.absolutePath)
                directory.file("native/$libraryName").asFile
            } else {
                val root = nativeDirectory.get().asFile
                root.resolve("${configuration.get()}/$libraryName").takeIf { it.isFile }
                    ?: root.resolve(libraryName)
            }
            require(library.isFile) { "Native library not found: $library" }
            if (!packaged) args(library.absolutePath)
            if (parityDomain != null) {
                val executable = library.parentFile.resolve("rgn_java_${parityDomain}_parity" + if (windows) ".exe" else "")
                require(executable.isFile) { "Native parity probe not found: $executable" }
                args(executable.absolutePath, file("src/test/fixtures/${parityDomain}_parity.tsv").absolutePath)
            }
            if (category != null) args(category)
            if (measure?.orNull == "true") {
                args("measure")
            }
        }
    }
for ((family, categories) in jniContractFamilies) {
    for (category in categories) {
        bindingTest("test${family}${category.replaceFirstChar { it.uppercase() }}Java",
            "rgn.${family}Contract", category = category)
    }
}
for (category in listOf("composition", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniCoordinated"+category.replaceFirstChar { it.uppercase() }+"Java",
        "rgn.JniCoordinatedContract", category = category)
}
for (category in listOf("composition", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniPopulation"+category.replaceFirstChar { it.uppercase() }+"Java",
        "rgn.JniPopulationContract", category = category)
}
for (category in listOf("composition", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniSteeringExecution"+category.replaceFirstChar { it.uppercase() }+"Java",
        "rgn.JniSteeringExecutionContract", category = category)
}
for (category in listOf("composition", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniStaticExecution"+category.replaceFirstChar { it.uppercase() }+"Java",
        "rgn.JniStaticExecutionContract", category = category)
}
for (category in listOf("composition", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniFollowing${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniFollowingContract", category = category)
}
for (category in listOf("composition", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniSteering${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniSteeringContract", category = category)
}
for (category in listOf("composition", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniSmoothing${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniSmoothingContract", category = category)
}
val testGroundJava = bindingTest("testGroundJava", "rgn.GroundContract",
    providers.gradleProperty("rgn.measureGround"))
val testGroundParityJava = bindingTest("testGroundParityJava", "rgn.GroundParityContract", parityDomain = "ground")
val testVolumeJava = bindingTest("testVolumeJava", "rgn.VolumeContract")
for (category in listOf("composition", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniStopRecovery${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniStopRecoveryContract", category = category)
}

for (category in listOf("composition", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniExecution${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniExecutionContract", category = category)
}

for (category in listOf("composition", "ownership", "resources", "failures", "mutations")) {
    bindingTest("testJniRawQuery${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniRawQueryContract", category = category)
}

for (category in listOf("composition", "ownership", "resources", "failures", "mutations")) {
    bindingTest("testJniIncrementalFactories${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniIncrementalFactoriesContract", category = category)
}

for (category in listOf("creation", "ownership", "resources", "diagnostics", "consumers")) {
    bindingTest("testJniPublicModel${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniPublicModelContract", category = category)
}

for (category in listOf("geometry", "contracts", "resources", "ownership", "consumers")) {
    bindingTest("testJniPublicVolume${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniPublicVolumeContract", category = category)
}

for (category in listOf("topology", "resources", "ownership", "contracts", "consumers")) {
    bindingTest("testJniPublicGround${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniPublicGroundContract", category = category)
}

for (category in listOf("composition", "ownership", "resources", "failures", "consumers")) {
    bindingTest("testJniRegistrySelection${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniRegistrySelectionContract", category = category)
}

for (category in listOf("composition", "ownership", "resources", "failures", "delegation")) {
    bindingTest("testJniSearchFactories${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniSearchFactoriesContract", category = category)
}

for (category in listOf("generation", "collections", "ownership", "resources", "consumers")) {
    bindingTest("testJniChanges${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniChangesContract", category = category)
}

for (category in listOf("composition", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniSession${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniSessionContract", category = category)
}

for (category in listOf("composition", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniMovementSource${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniMovementSourceContract", category = category)
}

for (category in listOf("geometry", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniExternalVolume${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniExternalVolumeContract", category = category)
}

for (category in listOf("composition", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniComposition${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniCompositionContract", category = category)
}

for (category in listOf("geometry", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniGround${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniGroundContract", category = category)
}

for (category in listOf("composition", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniContext${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniContextContract", category = category)
}

for (category in listOf("geometry", "contracts", "ownership", "resources", "callbacks")) {
    bindingTest("testJniVolume${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniVolumeContract", category = category)
}

for (category in listOf("composition", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniCatalogue${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniCatalogueContract", category = category)
}

for (category in listOf("composition", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniSelection${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniSelectionContract", category = category)
}

for (category in listOf("composition", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniChoice${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniChoiceContract", category = category)
}

for (category in listOf("composition", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniProfile${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniProfileContract", category = category)
}

for (category in listOf("creation", "captures", "physics", "resources", "diagnostics")) {
    bindingTest("testJniModelOwners${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniModelOwnersContract", category = category)
}

bindingTest("testNaturalCubicJava", "rgn.NaturalCubicContract")
bindingTest("testNaturalCubicPackage", "rgn.NaturalCubicContract", packaged = true)
bindingTest("testJniValueIsolationJava", "rgn.JniValueIsolationContract")
bindingTest("testJniCompatibilityJava", "rgn.JniCompatibilityContract").configure {
    dependsOn(jniCompatibilityProbe)
    args(nativeDirectory.get().file(if (windows) "rgn_java_abi_mismatch.dll" else "librgn_java_abi_mismatch.so").asFile.absolutePath)
}

val testBindingRuntimeJava = bindingTest("testBindingRuntimeJava", "rgn.BindingRuntimeContract")
bindingTest("testBindingRuntimePackage", "rgn.BindingRuntimeContract", packaged = true)
val testNativeAbiJava = bindingTest("testNativeAbiJava", "rgn.NativeAbiContract")
val testSampledSearchJava = bindingTest("testSampledSearchJava", "rgn.SampledSearchContract")
val searchFfmContracts = listOf("search", "contracts", "resources", "ownership", "publication").map { category ->
    bindingTest("testSearchFfm${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.SearchFfmContract", category = category)
}
val incrementalFfmContracts = listOf("search", "contracts", "resources", "ownership", "publication").map { category ->
    bindingTest("testIncrementalFfm${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.IncrementalFfmContract", category = category)
}
val movementCatalogueFfmContracts = listOf("composition", "contracts", "resources", "ownership", "publication").map { category ->
    bindingTest("testMovementCatalogueFfm${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.MovementCatalogueFfmContract", category = category)
}
val movementSourceFfmContracts = listOf("composition", "resources", "ownership").map { category ->
    bindingTest("testMovementSourceFfm${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.MovementSourceFfmContract", category = category)
}
val planarControlsContracts = listOf("frames", "diagnostics", "wire").map { category ->
    bindingTest("testPlanarControls${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.PlanarControlsContract", category = category)
}
val rotationContracts = listOf("axes", "values", "wire", "placements").map { category ->
    bindingTest("testRotation${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.RotationContract", category = category)
}
val movementSourceContracts = listOf("composition", "contracts", "resources", "ownership", "publication").map { category ->
    bindingTest("testMovementSource${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.MovementSourceContract", category = category)
}
val sourceProfileContracts = listOf("composition", "contracts", "resources", "ownership", "publication").map { category ->
    bindingTest("testSourceProfile${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.SourceProfileContract", category = category)
}
val movementCatalogueContracts = listOf("composition", "contracts", "resources", "ownership", "publication").map { category ->
    bindingTest("testMovementCatalogue${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.MovementCatalogueContract", category = category)
}
val destinationTableContracts = listOf("composition", "contracts", "resources", "ownership", "publication").map { category ->
    bindingTest("testDestinationTable${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.DestinationTableContract", category = category)
}
val incrementalQueryContracts = listOf("search", "contracts", "resources", "ownership", "publication").map { category ->
    bindingTest("testIncrementalQuery${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.IncrementalQueryContract", category = category)
}
val incrementalRegistryContracts = listOf("composition", "contracts", "resources", "ownership", "publication").map { category ->
    bindingTest("testIncrementalRegistry${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.IncrementalRegistryContract", category = category)
}
val incrementalContextContracts = listOf("journeys", "contracts", "resources", "ownership", "publication").map { category ->
    bindingTest("testIncrementalContext${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.IncrementalContextContract", category = category)
}
val searchQueryContracts = listOf("search", "contracts", "resources", "ownership", "publication").map { category ->
    bindingTest("testSearchQuery${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.SearchQueryContract", category = category)
}
val searchRegistryContracts = listOf("composition", "contracts", "resources", "ownership", "publication").map { category ->
    bindingTest("testSearchRegistry${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.SearchRegistryContract", category = category)
}
val searchContextContracts = listOf("journeys", "contracts", "resources", "ownership", "publication").map { category ->
    bindingTest("testSearchContext${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.SearchContextContract", category = category)
}
val searchDelegationContracts = listOf("composition", "contracts", "resources", "ownership", "publication").map { category ->
    bindingTest("testSearchDelegation${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.SearchDelegationContract", category = category)
}

val smoothingRegistryContracts = listOf("composition", "contracts", "resources", "ownership", "publication").map { category ->
    bindingTest("testSmoothingRegistry${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.SmoothingRegistryContract", category = category)
}

val repairLayerContracts = listOf("composition", "contracts", "resources", "ownership", "publication").map { category ->
    bindingTest("testRepairLayer${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.RepairLayerContract", category = category)
}

val searchLayerContracts = listOf("composition", "contracts", "resources", "ownership", "publication").map { category ->
    bindingTest("testSearchLayer${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.SearchLayerContract", category = category)
}

val steeringRegistryFfmContracts = listOf("composition", "contracts", "resources", "ownership").map { category ->
    bindingTest("testSteeringRegistryFfm${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.SteeringRegistryFfmContract", category = category)
}
val steeringRegistryContracts = listOf("composition", "metadata", "contracts", "resources", "ownership").map { category ->
    bindingTest("testSteeringRegistry${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.SteeringRegistryContract", category = category)
}
val followingRegistryContracts = listOf("journeys", "admission", "callbacks", "resources", "ownership").map { category ->
    bindingTest("testFollowingRegistry${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.FollowingRegistryContract", category = category)
}
val steeringPhaseRegistryContracts = listOf("realization", "validity", "callbacks", "resources", "continuation").map { category ->
    bindingTest("testSteeringPhaseRegistry${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.SteeringPhaseRegistryContract", category = category)
}
val sourceCompositionContracts = listOf("journeys", "ownership", "resources", "frames", "repair", "domains", "gravity", "gravityRefusals", "hostJourney", "hostRefusals", "chain").map { category ->
    bindingTest("testSourceComposition${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.SourceCompositionContract", category = category)
}
val contextContracts = listOf("values", "ownership", "journeys", "resources", "epochs", "programSource").map { category ->
    bindingTest("testNavigationContext${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.NavigationContextContract", category = category)
}
val preparedMovementContracts = listOf("values", "contracts", "resources", "ownership", "consumers").map { category ->
    bindingTest("testPreparedMovement${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.PreparedMovementContract", category = category)
}
val jniGenericPreparationContracts = listOf("values", "contracts", "resources", "ownership", "consumers").map { category ->
    bindingTest("testJniGenericPreparation${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.GenericPreparationContract", category = "jni:$category")
}
val genericPreparationContracts = listOf("values", "contracts", "resources", "ownership", "consumers").map { category ->
    bindingTest("testGenericPreparation${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.GenericPreparationContract", category = category)
}
val engagementContracts = listOf("values", "contracts", "resources", "ownership", "consumers").map { category ->
    bindingTest("testEngagement${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.EngagementContract", category = category)
}
val trajectoryContracts = listOf("values", "boundaries", "contracts", "resources", "consumers").map { category ->
    bindingTest("testTrajectory${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.TrajectoryContract", category = category)
}
val geometryValueContracts = listOf("vectors", "bounds", "frames", "contracts", "consumers").map { category ->
    bindingTest("testGeometryValues${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.GeometryValuesContract", category = category)
}
val geometryResourceContracts = listOf("topology", "volume", "resources", "ownership", "consumers").map { category ->
    bindingTest("testGeometry${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.GeometryResourceContract", category = category)
}
val sharedGeometryContracts = listOf("assembly", "ownership", "journeys", "resources", "frames").map { category ->
    bindingTest("testSharedGeometry${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.SharedGeometryContract", category = category)
}
val groundImportContracts = listOf("values", "contracts", "resources", "ownership", "consumers").map { category ->
    bindingTest("testGroundImport${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.GroundImportContract", category = category)
}
val volumeProviderContracts = listOf("values", "contracts", "resources", "ownership", "consumers").map { category ->
    bindingTest("testVolumeProvider${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.VolumeProviderContract", category = category)
}


val profileRecoveryContracts = listOf("values", "ownership", "journeys", "resources", "epochs").map { category ->
    bindingTest("testProfileRecovery${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.NavigationContextContract", category = "chain-$category")
}

val stopRestartContracts = listOf("proof", "ownership", "journeys", "resources", "epochs").map { category ->
    bindingTest("testStopRestart${category.replaceFirstChar { it.uppercase() }}Java", "rgn.StopRestartContract", category = category)
}

val profileCommonContracts = listOf("values", "permissions", "ownership", "resources", "physics").map { category ->
    bindingTest("testProfileCommon${category.replaceFirstChar { it.uppercase() }}Java", "rgn.ProfileCommonContract", category = category)
}

val orientedContextContracts = listOf("values", "ownership", "resources", "journeys", "epochs", "program-facing").map { category ->
    val suffix = category.split('-').joinToString("") { part -> part.replaceFirstChar { it.uppercase() } }
    bindingTest("testOrientedContext${suffix}Java", "rgn.OrientedContextContract", category = category)
}

val testVolumeParityJava = bindingTest("testVolumeParityJava", "rgn.VolumeParityContract", parityDomain = "volume")
val testMixedJava = bindingTest("testMixedJava", "rgn.MixedContract")
val testMixedParityJava = bindingTest("testMixedParityJava", "rgn.MixedParityContract", parityDomain = "mixed")
val testGroupJava = bindingTest("testGroupJava", "rgn.GroupContract")
bindingTest("testGroupPackage", "rgn.GroupContract", packaged = true)
val testCoordinationJava = bindingTest("testCoordinationJava", "rgn.CoordinationContract")
bindingTest("testCoordinationPackage", "rgn.CoordinationContract", packaged = true)
val testDimensionJava = bindingTest("testDimensionJava", "rgn.DimensionContract")
val testGroundSessionJava = bindingTest("testGroundSessionJava", "rgn.GroundSessionContract")
val testRegionalRouteJava = bindingTest("testRegionalRouteJava", "rgn.RegionalRouteContract")
val testJniRegionalRouteQueryJava =
    bindingTest("testJniRegionalRouteQueryJava", "rgn.RegionalRouteContract", category = "jni-query")
bindingTest("testRegionalRoutePackage", "rgn.RegionalRouteContract", packaged = true)
val testSteeringRecipePhaseJava = bindingTest("testSteeringRecipePhaseJava", "rgn.SteeringRecipePhaseContract")
bindingTest("testSteeringRecipePhasePackage", "rgn.SteeringRecipePhaseContract", packaged = true)
bindingTest("testSteeringProgramPhaseJava", "rgn.SteeringProgramPhaseContract")
bindingTest("testSteeringProgramPhasePackage", "rgn.SteeringProgramPhaseContract", packaged = true)
val testSteeringProgramJava = bindingTest("testSteeringProgramJava", "rgn.SteeringProgramContract")
bindingTest("testSteeringProgramPackage", "rgn.SteeringProgramContract", packaged = true)
val testSteeringRecipeJava = bindingTest("testSteeringRecipeJava", "rgn.SteeringRecipeContract")
bindingTest("testSteeringRecipePackage", "rgn.SteeringRecipeContract", packaged = true)
val testSteeringJava = bindingTest("testSteeringJava", "rgn.SteeringContract")
bindingTest("testSteeringPhaseJava", "rgn.SteeringContract", category = "phase")
bindingTest("testSteeringCompositionJava", "rgn.SteeringCompositionContract")
bindingTest("testSteeringCompositionPackage", "rgn.SteeringCompositionContract", packaged = true)
bindingTest("testSteeringModesJava", "rgn.SteeringModesContract")
bindingTest("testSteeringModesPackage", "rgn.SteeringModesContract", packaged = true)
bindingTest("testOwnerAccessJava", "rgn.OwnerAccessContract")
bindingTest("testOwnerAccessPackage", "rgn.OwnerAccessContract", packaged = true)
val testProfileOwnerJava = bindingTest("testProfileOwnerJava", "rgn.ProfileOwnerContract")
bindingTest("testProfileOwnerPackage", "rgn.ProfileOwnerContract", packaged = true)
bindingTest("testFollowingOwnersJava", "rgn.FollowingOwnersContract")
bindingTest("testFollowingOwnersPackage", "rgn.FollowingOwnersContract", packaged = true)
val testProfileSteeringJava = bindingTest("testProfileSteeringJava", "rgn.ProfileSteeringContract")
bindingTest("testProfileSteeringPackage", "rgn.ProfileSteeringContract", packaged = true)
val testSectionRequestJava = bindingTest("testSectionRequestJava", "rgn.SectionRequestContract")
bindingTest("testSectionRequestPackage", "rgn.SectionRequestContract", packaged = true)
val testProfileProgramJava = bindingTest("testProfileProgramJava", "rgn.ProfileProgramContract")
bindingTest("testProfileProgramPackage", "rgn.ProfileProgramContract", packaged = true)
val testProfileCompositionJava = bindingTest("testProfileCompositionJava", "rgn.ProfileCompositionContract")
bindingTest("testProfileCompositionPackage", "rgn.ProfileCompositionContract", packaged = true)
val testMovementRequestJava = bindingTest("testMovementRequestJava", "rgn.MovementRequestContract")
bindingTest("testMovementRequestPackage", "rgn.MovementRequestContract", packaged = true)
val testProfileRequestJava = bindingTest("testProfileRequestJava", "rgn.ProfileRequestContract")
bindingTest("testProfileRequestPackage", "rgn.ProfileRequestContract", packaged = true)
val testDestinationFieldJava = bindingTest("testDestinationFieldJava", "rgn.DestinationFieldContract")
bindingTest("testDestinationFieldPackage", "rgn.DestinationFieldContract", packaged = true)
bindingTest("testBindingPackage", "rgn.BindingPackageContract", packaged = true)
tasks.named("check") {
    dependsOn(testJextractArguments)
    dependsOn(movementCatalogueFfmContracts)
    dependsOn(movementSourceFfmContracts)
    dependsOn(movementSourceContracts)
    dependsOn(preparedMovementContracts)
    dependsOn(genericPreparationContracts)
    dependsOn(jniGenericPreparationContracts)
    dependsOn(engagementContracts)
    dependsOn(trajectoryContracts)
    dependsOn(geometryValueContracts)
    dependsOn(planarControlsContracts)
    dependsOn(rotationContracts)
    dependsOn(geometryResourceContracts)
    dependsOn(sharedGeometryContracts)
    dependsOn(groundImportContracts)
    dependsOn(volumeProviderContracts)
    dependsOn(sourceProfileContracts)
    dependsOn(movementCatalogueContracts)
    dependsOn(destinationTableContracts)
    dependsOn(smoothingRegistryContracts, repairLayerContracts, searchFfmContracts, incrementalFfmContracts, incrementalQueryContracts, incrementalRegistryContracts, incrementalContextContracts, searchQueryContracts, searchRegistryContracts, searchContextContracts, searchDelegationContracts, searchLayerContracts, testSampledSearchJava)
    dependsOn(steeringRegistryFfmContracts, steeringRegistryContracts, followingRegistryContracts, steeringPhaseRegistryContracts)
    dependsOn(sourceCompositionContracts, contextContracts, profileRecoveryContracts, stopRestartContracts, profileCommonContracts, orientedContextContracts, testNativeAbiJava)
    dependsOn(testGroundJava, testGroundParityJava, testVolumeJava, testVolumeParityJava, testMixedJava, testMixedParityJava, testGroupJava, testCoordinationJava, testDimensionJava,
        testGroundSessionJava, testRegionalRouteJava, testJniRegionalRouteQueryJava,
        testSteeringJava, testDestinationFieldJava,
        testProfileOwnerJava, testProfileRequestJava, testMovementRequestJava, testSectionRequestJava, testProfileSteeringJava, testProfileCompositionJava, testProfileProgramJava,
        testSteeringRecipeJava, testSteeringProgramJava, testSteeringRecipePhaseJava, testBindingRuntimeJava)
}
