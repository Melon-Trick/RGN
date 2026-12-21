import java.io.IOException
import java.io.OutputStream
import java.nio.file.FileVisitResult
import java.nio.file.Path
import java.nio.file.SimpleFileVisitor
import java.nio.file.attribute.BasicFileAttributes
import java.nio.file.Files
import java.nio.file.LinkOption
import java.nio.file.StandardCopyOption
import java.security.DigestOutputStream
import java.security.MessageDigest
import java.util.HexFormat
import org.gradle.api.tasks.compile.JavaCompile

plugins {
    `java-library`
    `maven-publish`
}
apply(from = rootProject.file("gradle/native.gradle.kts"))
apply(from = rootProject.file("dsl/java/build.gradle.kts"))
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

val nativePlatform = extensions.getByName("nativePlatform") as String
val architecture = extensions.getByName("nativeArchitecture") as String
val platform = extensions.getByName("nativeVariant") as String
val windows = nativePlatform == "Windows"
val macos = nativePlatform == "Darwin"
nativeDefinitions.put("RGN_JNI_ARCHITECTURE", architecture)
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
val jniHeaders = layout.buildDirectory.dir("generated/jni/$platform")

// F entries, depth D. O(F) build-only visits and O(D) traversal state.
// Reject redirected directories before descent, including Windows junctions.
fun resetDerivedOutput(root: Path) {
    if (Files.notExists(root, LinkOption.NOFOLLOW_LINKS)) return
    require(Files.isDirectory(root, LinkOption.NOFOLLOW_LINKS) && root.toRealPath() == root) {
        "Redirected generated output directory: $root"
    }
    Files.walkFileTree(root, object : SimpleFileVisitor<Path>() {
        override fun preVisitDirectory(directory: Path, attributes: BasicFileAttributes): FileVisitResult {
            require(directory.startsWith(root) && directory.toRealPath() == directory) {
                "Redirected generated directory: $directory"
            }
            return FileVisitResult.CONTINUE
        }
        override fun visitFile(entry: Path, attributes: BasicFileAttributes): FileVisitResult {
            require(entry.startsWith(root)) { "Generated entry outside its output: $entry" }
            if (!attributes.isSymbolicLink)
                require(entry.toRealPath() == entry) { "Redirected generated file: $entry" }
            Files.delete(entry)
            return FileVisitResult.CONTINUE
        }
        override fun postVisitDirectory(directory: Path, failure: IOException?): FileVisitResult {
            if (failure != null) throw failure
            require(directory.toRealPath() == directory)
            Files.delete(directory)
            return FileVisitResult.CONTINUE
        }
    })
}

fun JavaCompile.replacePreviousClasses(expected: Provider<Directory>) {
    // Rebuild this owned destination when sources change so retired or moved
    // classes leave the JAR and the previous contract classpath.
    options.isIncremental = false
    doFirst {
        val output = destinationDirectory.get().asFile.toPath().toAbsolutePath().normalize()
        require(output == expected.get().asFile.toPath().toAbsolutePath().normalize()) {
            "Unexpected Java class output directory: $output"
        }
        resetDerivedOutput(output)
    }
}
val javaClasses = layout.buildDirectory.dir("classes/java/main/$platform")
val jniCompilerOutput = layout.buildDirectory.dir("generated/jni-compiler/$platform")

fun jniHeaderInventory(directory: Path): List<Path> {
    if (Files.notExists(directory, LinkOption.NOFOLLOW_LINKS)) return emptyList()
    require(Files.isDirectory(directory, LinkOption.NOFOLLOW_LINKS) && directory.toRealPath() == directory) {
        "Redirected JNI header directory: $directory"
    }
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

val compileJava = tasks.named<JavaCompile>("compileJava") {
    replacePreviousClasses(javaClasses)
    options.headerOutputDirectory.set(jniCompilerOutput)
    doFirst {
        val output = options.headerOutputDirectory.get().asFile.toPath().toAbsolutePath().normalize()
        require(output == jniCompilerOutput.get().asFile.toPath().toAbsolutePath().normalize()) {
            "Unexpected JNI compiler output directory: $output"
        }
        // javac -h emits current declarations without pruning retired classes.
        // H old headers: O(H) checks/deletions and O(H) paths before compilation.
        // Retain the published directory so identical headers keep their mtime.
        jniHeaderInventory(output).forEach { Files.delete(it) }
    }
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
        val published = jniHeaderInventory(target)
        val emitted = jniHeaderInventory(source).associateBy { it.fileName }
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
nativeDefinitions.put("RGN_JNI_HEADERS", jniHeaders.map { it.asFile.absolutePath })
nativeDefinitions.put("RGN_JAVA_HOME", javaToolchains.compilerFor(java.toolchain)
    .map { it.metadata.installationPath.asFile.absolutePath })
tasks.named("configureNative") { dependsOn(publishJniHeaders) }
sourceSets.main {
    java.srcDir(generatedChanges.dir("java"))
    java.srcDir(generatedControls.dir("java"))
    java.srcDir(generatedSearch.dir("java"))
    java.srcDir(generatedIncremental.dir("java"))
    java.srcDir(generatedRaw.dir("java"))
    java.destinationDirectory.set(javaClasses)
}
// One declared family/category catalogue also supplies the contract source inventory.
// Missing entries must not silently fall into the ordinary test source set.
val jniBehaviorCategories = listOf("composition", "contracts", "ownership", "resources", "consumers")
val worldContractFamilies = mapOf(
    "JniPublicContext" to jniBehaviorCategories,
    "JniPublicGround" to listOf("topology", "resources", "ownership", "contracts", "consumers"),
    "JniPublicVolume" to listOf("geometry", "contracts", "resources", "ownership", "consumers"),
    "JniExternalVolume" to listOf("geometry", "contracts", "ownership", "resources", "consumers")
)
val jniContractFamilies = mapOf(
    "JniMissionDecision" to listOf("logic", "order", "branches", "resources", "ownership"),
    "JniMissionMachine" to listOf("schema", "transitions", "hierarchy", "resources", "ownership"),
    "JniMissionAction" to listOf("schemas", "receipts", "composition", "bindings", "mounts"),
    "JniCalibration" to listOf("estimates", "validation", "evidence", "limits", "journey"),
    "JniRegionalRobot" to listOf("windows", "permissions", "recovery", "resources", "registry", "source", "stream"),
    "JniDifferentialJourney" to listOf("journey"),
    "JniDiscreteJourney" to listOf("journey"),
    "JniMixedJourney" to listOf("journey"),
    "JniDrone" to listOf("ceiling", "shared"),
    "JniMissionRobot" to listOf("journey", "interruption", "following", "resources", "isolation",
                               "standard", "standardStop", "standardReceipts", "standardResources",
                               "standardIsolation", "controlLoss", "traceRoundTrip", "traceLimits",
                               "traceFaults", "traceLifecycle"),
    "JniPublicPlan" to jniBehaviorCategories,
    "JniPublicPhase" to jniBehaviorCategories,
    "JniPublicChoice" to jniBehaviorCategories,
    "JniPublicSession" to jniBehaviorCategories,
    "JniPublicProfileRequest" to jniBehaviorCategories,
    "JniPublicMovementRequest" to jniBehaviorCategories,
    "JniPublicSectionsRequest" to jniBehaviorCategories,
    "JniPublicAgentRequest" to jniBehaviorCategories,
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
    "JniHostNeighbor" to jniBehaviorCategories,
    "JniCoordinationSchedule" to jniBehaviorCategories,
    "JniCoordinationReplay" to jniBehaviorCategories,
    "JniPublicSteeringHost" to jniBehaviorCategories,
    "JniChoiceComposition" to jniBehaviorCategories,
    "JniStandaloneSteering" to jniBehaviorCategories,
    "JniSteeringAttempt" to jniBehaviorCategories,
    "JniProfileSetup" to jniBehaviorCategories,
    "JniProfileSmoothing" to jniBehaviorCategories,
    "JniPublicCatalogue" to jniBehaviorCategories,
    "JniProfileAlgorithm" to listOf("values", "contracts", "ownership", "resources", "consumers")
) + worldContractFamilies
val contractSources = jniContractFamilies.keys.map { "rgn/${it}Contract.java" } + listOf("rgn/JniPublicModelContract.java", "rgn/JniRegistrySelectionContract.java", "rgn/JniRawQueryContract.java", "rgn/JniIncrementalFactoriesContract.java", "rgn/JniSearchFactoriesContract.java", "rgn/JniChangesContract.java", "rgn/JniCoordinatedContract.java", "rgn/JniPopulationContract.java", "rgn/JniSteeringExecutionContract.java", "rgn/JniStaticExecutionContract.java", "rgn/JniFollowingContract.java", "rgn/JniSteeringContract.java", "rgn/JniSmoothingContract.java", "rgn/JniStopRecoveryContract.java", "rgn/JniExecutionContract.java", "rgn/JniSessionContract.java", "rgn/JniMovementSourceContract.java", "rgn/JniCompositionContract.java", "rgn/JniGroundContract.java", "rgn/JniContextContract.java", "rgn/JniVolumeContract.java", "rgn/JniProfileContract.java", "rgn/JniChoiceContract.java", "rgn/JniSelectionContract.java", "rgn/JniCompatibilityContract.java", "rgn/JniCatalogueContract.java", "rgn/JniModelOwnersContract.java", "rgn/JniValueIsolationContract.java") + listOf("rgn/PreparedMovementContract.java", "rgn/GenericPreparationContract.java", "rgn/EngagementContract.java", "rgn/TrajectoryContract.java", "rgn/GeometryValuesContract.java", "rgn/PlanarControlsContract.java", "rgn/GroundContract.java", "rgn/GroundParityContract.java", "rgn/GroundExecutionContract.java", "rgn/ExecutionDriver.java",
    "rgn/ExternalVolumeFixture.java", "rgn/DelegatingSearchFixture.java",
    "rgn/JourneyPilot.java", "rgn/VolumeProviderContract.java", "rgn/GroundImportContract.java", "rgn/SharedGeometryContract.java", "rgn/GeometryResourceContract.java",
    "rgn/MovementSourceContract.java", "rgn/MovementBoundaryBenchmark.java", "rgn/PlanarDriveCases.java",
    "rgn/SourceProfileContract.java",
    "rgn/MovementCatalogueContract.java",
    "rgn/DestinationTableContract.java",
    "rgn/SmoothingRegistryContract.java", "rgn/RepairLayerContract.java", "rgn/IncrementalContextContract.java", "rgn/IncrementalRegistryContract.java", "rgn/IncrementalQueryContract.java", "rgn/SearchQueryContract.java", "rgn/SearchRegistryContract.java", "rgn/SearchContextContract.java", "rgn/SearchDelegationContract.java", "rgn/SearchLayerContract.java",
    "rgn/VolumeParityContract.java", "rgn/MixedParityContract.java", "rgn/ParityTrace.java", "rgn/SessionParity.java",
    "rgn/RotationContract.java", "rgn/SampledSearchContract.java", "rgn/NaturalCubicContract.java", "rgn/BindingRuntimeContract.java", "rgn/SteeringRegistryContract.java", "rgn/FollowingRegistryContract.java", "rgn/SteeringPhaseRegistryContract.java", "rgn/NavigationContextContract.java", "rgn/SourceCompositionContract.java", "rgn/StopRestartContract.java", "rgn/ProfileCommonContract.java", "rgn/OrientedContextContract.java",
    "rgn/VolumeContract.java", "rgn/MixedContract.java", "rgn/GroupContract.java", "rgn/DimensionContract.java",
    "rgn/GroundSessionContract.java", "rgn/RegionalRouteContract.java", "rgn/RegionalRestartContract.java",
    "rgn/SharedFlightContract.java",
    "rgn/RegionalStreamContract.java",
    "rgn/RegionalRepairContract.java", "rgn/RegionalCatalogueContract.java", "rgn/JniRegionalRepairContract.java",
    "rgn/RegionalPeerTransferContract.java",
    "rgn/RegionalStreamingContract.java",
    "rgn/SteeringContract.java", "rgn/SteeringTargetsContract.java",
    "rgn/ProfileOwnerContract.java", "rgn/CoordinationContract.java", "rgn/OwnerAccessContract.java", "rgn/FollowingOwnersContract.java", "rgn/SteeringModesContract.java", "rgn/SteeringCompositionContract.java", "rgn/SteeringRecipePhaseContract.java", "rgn/SteeringRecipeContract.java", "rgn/SteeringProgramContract.java", "rgn/SteeringProgramPhaseContract.java", "rgn/SteeringPhaseContract.java", "rgn/FormationGroupContract.java", "rgn/FlockBatchContract.java",
    "rgn/FollowingContract.java", "rgn/OrientedFollowingContract.java",
    "rgn/DestinationFieldContract.java", "rgn/ProfileRequestContract.java",
    "rgn/MovementRequestContract.java", "rgn/SectionRequestContract.java", "rgn/ProfileSteeringContract.java", "rgn/ProfileCompositionContract.java", "rgn/ProfileProgramContract.java", "rgn/BindingPackageContract.java", "rgn/PlatformBindingContract.java", "rgn/BundledBindingContract.java", "rgn/PartialNavigationContract.java")
sourceSets.test {
    java.exclude(contractSources)
    java.destinationDirectory.set(layout.buildDirectory.dir("classes/java/test/$platform"))
}
val bindingContractClasses = layout.buildDirectory.dir("classes/java/bindingContract/$platform")
val bindingContract = sourceSets.create("bindingContract") {
    java.srcDir("src/test/java")
    java.include(contractSources)
    java.destinationDirectory.set(bindingContractClasses)
    compileClasspath += sourceSets.main.get().output
}
// Treat a new JNI contract as a build input even before someone registers it.
// Otherwise an omitted fixture can stay outside this source set and its checks.
val jniContractInventory = fileTree("src/test/java") { include("rgn/Jni*Contract.java") }
tasks.named<JavaCompile>(bindingContract.compileJavaTaskName) {
    replacePreviousClasses(bindingContractClasses)
    inputs.files(jniContractInventory).withPropertyName("jniContractInventory")
    doFirst {
        val declared = contractSources.toSet()
        val sourceRoot = file("src/test/java")
        val missing = jniContractInventory.files.map { it.relativeTo(sourceRoot).invariantSeparatorsPath }
            .filterNot { it in declared }.sorted()
        require(missing.isEmpty()) { "JNI contracts missing from bindingContract inventory: $missing" }
    }
}

val osClassifier = if (macos) "macos" else nativePlatform.lowercase()
val platformClassifier = "$osClassifier-$architecture"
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
val packageInputs = bindingPackage.map { it.file("BINDING_INPUTS") }
val configuration = providers.gradleProperty("rgn.configuration").orElse("Debug")
fun libraryFileName(target: String) = when {
    windows -> "$target.dll"
    macos -> "lib$target.dylib"
    else -> "lib$target.so"
}
val libraryName = libraryFileName("rgn_java")
val bindingSources = rootProject.fileTree(rootProject.projectDir) {
    include("modules/rgn-kernel/CMakeLists.txt", "modules/rgn-kernel/include/**", "modules/rgn-kernel/src/**",
        "modules/rgn-java-bindings/CMakeLists.txt", "modules/rgn-java-bindings/src/main/**",
        "modules/rgn-java-bindings/src/generated/**", "dsl/java/src/main/**",
        "dsl/java/build.gradle.kts", "modules/cmake/**", "modules/LICENSE")
    exclude("**/README.txt", "**/License.txt")
}

fun bindingInputDigest(): String {
    val digest = MessageDigest.getInstance("SHA-256")
    val root = rootProject.projectDir
    val sources = bindingSources.files.sortedBy { it.relativeTo(root).invariantSeparatorsPath }
    // Hash exact build inputs in O(total source bytes) time using one stream buffer.
    // Names and lengths frame each input and exclude host paths and timestamps.
    DigestOutputStream(OutputStream.nullOutputStream(), digest).use { output ->
        for (source in sources) {
            val name = source.relativeTo(root).invariantSeparatorsPath
            output.write("$name\u0000${source.length()}\u0000".toByteArray(Charsets.UTF_8))
            source.inputStream().use { it.transferTo(output) }
        }
    }
    return HexFormat.of().formatHex(digest.digest())
}
val missingRevision = libraryFileName("rgn_java_jni_missing_revision")
@Suppress("UNCHECKED_CAST")
val nativeCompilerRuntime = extensions.getByName("nativeCompilerRuntime") as Action<Exec>
fun nativeProbe(taskName: String, targets: List<String>) = tasks.register<Exec>(taskName) {
    val probe = this
    dependsOn("configureNative")
    doFirst {
        nativeCompilerRuntime.execute(probe)
        val arguments = mutableListOf(cmakeCommand.get(), "--build",
            nativeDirectory.get().asFile.absolutePath, "--config", configuration.get(), "--target")
        arguments.addAll(targets)
        providers.gradleProperty("rgn.jobs").orNull?.let { arguments.addAll(listOf("--parallel", it)) }
        commandLine(arguments)
    }
}
val jniCompatibilityProbe = nativeProbe("buildJniCompatibilityProbe", listOf("rgn_java_jni_mismatch", "rgn_java_jni_missing_revision"))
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
        val tree = nativeDirectory.get()
        val arguments = mutableListOf(cmakeCommand.get(), "--install", tree.asFile.absolutePath,
            "--config", configuration.get(), "--prefix", bindingPackage.get().asFile.absolutePath,
            "--component", "rgnJavaPackage")
        val strip = tree.file("CMakeCache.txt").asFile.useLines { lines ->
            lines.firstOrNull { it.startsWith("CMAKE_STRIP:") }?.substringAfter('=')
        }
        if (strip != null && file(strip).isFile) arguments.add("--strip")
        commandLine(arguments)
    }
}

val packageBinding = tasks.register<Copy>("packageBinding") {
    group = "distribution"
    description = "Install the local Java binding and stripped native library for this platform."
    dependsOn(installBindingNative)
    from(javaJar.flatMap { it.archiveFile })
    into(bindingPackage.map { it.dir("lib") })
    inputs.files(bindingSources).withPathSensitivity(PathSensitivity.RELATIVE)
    outputs.file(packageReady)
    outputs.file(packageInputs)
    doFirst { requireOwnedPackage() }
    doLast {
        packageInputs.get().asFile.writeText(bindingInputDigest())
        Files.createFile(packageReady.get().asFile.toPath())
    }
}

val localBindingVersion = "1.0.0"
val platformLibraries = mapOf("windows" to "rgn_java.dll", "linux" to "librgn_java.so",
    "macos" to "librgn_java.dylib")
val supportedBindingPlatforms = platformLibraries.keys.flatMap { os ->
    listOf("$os-x64", "$os-arm64")
}
val bundledPlatforms = providers.gradleProperty("rgn.bindingPlatforms").map { selection ->
    selection.split(',').map { it.trim() }.also { targets ->
        require(targets.size == targets.toSet().size && targets.all { it in supportedBindingPlatforms }) {
            "Invalid rgn.bindingPlatforms: $selection. Supported values: $supportedBindingPlatforms"
        }
    }.sorted()
}.orElse(emptyList())

val bundledBinding = tasks.register<Jar>("bundleBinding") {
    group = "distribution"
    description = "Assemble one Java JAR with the explicitly selected native packages."
    dependsOn(packageBinding)
    archiveVersion.set(localBindingVersion)
    duplicatesStrategy = DuplicatesStrategy.FAIL
    isPreserveFileTimestamps = false
    isReproducibleFileOrder = true
    from(sourceSets.main.get().output)
    from(rootProject.file("modules/LICENSE")) { into("META-INF") }
    inputs.property("bindingPlatforms", bundledPlatforms)
    inputs.files(bindingSources).withPathSensitivity(PathSensitivity.RELATIVE)
    for (target in bundledPlatforms.get()) {
        val directory = layout.buildDirectory.dir("package/$target")
        val binary = platformLibraries.getValue(target.substringBefore('-'))
        from(directory.map { it.file("native/$binary") }) { into("META-INF/rgn/native/$target") }
        from(directory.map { it.dir("licenses") }) { into("META-INF/rgn/native/$target/licenses") }
        inputs.files(directory.map { listOf(it.file("READY"), it.file("BINDING_INPUTS")) })
    }
    doFirst {
        val targets = bundledPlatforms.get()
        require(targets.isNotEmpty()) { "Select the complete local package set with -Prgn.bindingPlatforms=..." }
        val fingerprint = bindingInputDigest()
        for (target in targets) {
            val directory = layout.buildDirectory.dir("package/$target").get()
            val binary = platformLibraries.getValue(target.substringBefore('-'))
            require(directory.file("READY").asFile.isFile && directory.file("native/$binary").asFile.isFile &&
                directory.file("licenses/RGN.txt").asFile.isFile &&
                directory.file("BINDING_INPUTS").asFile.takeIf { it.isFile }?.readText() == fingerprint) {
                "Build a matching package for $target with :rgn-java-bindings:packageBinding before bundling"
            }
        }
    }
}

publishing {
    publications.register<MavenPublication>("localBinding") {
        groupId = "dev.vriege.rgn"
        artifactId = "rgn-java-bindings"
        version = localBindingVersion
        artifact(bundledBinding)
    }
}

tasks.withType<PublishToMavenRepository>().configureEach {
    doFirst {
        if (repository.name == "melonTrickPublish") {
            require(bundledPlatforms.get().containsAll(listOf("windows-x64", "windows-arm64", "linux-x64"))) {
                "MelonTrick publishing requires the existing Linux x64 package and both Windows architectures"
            }
        }
    }
}

for (hasNative in listOf(true, false)) {
    tasks.register<JavaExec>(if (hasNative) "testBundledBinding" else "testMissingBundledBinding") {
        group = "verification"
        val archive = if (hasNative) bundledBinding else javaJar
        dependsOn(bindingContract.classesTaskName, archive)
        mainClass.set("rgn.BundledBindingContract")
        javaLauncher.set(javaToolchains.launcherFor(java.toolchain))
        classpath = bindingContract.output + files(archive.flatMap { it.archiveFile })
        jvmArgs("--enable-native-access=ALL-UNNAMED", "-Xcheck:jni")
        val fixture = if (hasNative) "bundle" else "missing-bundle"
        args(layout.buildDirectory.dir("validation/$fixture/$platformClassifier").get().asFile.absolutePath)
        if (hasNative) args(bindingPackage.get().file("native/$libraryName").asFile.absolutePath, platformClassifier)
    }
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
        dependsOn(bindingContract.classesTaskName, javaJar)
        if (packaged) dependsOn(packageBinding)
        else dependsOn("buildProduct")
        if (parityDomain != null) dependsOn(parityProbes.getValue(parityDomain))
        group = "verification"
        mainClass.set(entryPoint)
        javaLauncher.set(javaToolchains.launcherFor(java.toolchain))
        classpath = bindingContract.output + files(javaJar.flatMap { it.archiveFile })
        jvmArgs("--enable-native-access=ALL-UNNAMED", "-Xcheck:jni")
        doFirst {
            fun nativeLibrary(name: String): File {
                val root = nativeDirectory.get().asFile
                return root.resolve("${configuration.get()}/$name").takeIf { it.isFile }
                    ?: root.resolve(name)
            }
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
                } else if (macos) {
                    isolated.keys.removeIf { it.startsWith("DYLD_") }
                } else {
                    isolated.remove("LD_LIBRARY_PATH")
                    isolated.remove("LD_PRELOAD")
                }
                setEnvironment(isolated)
                args(directory.file("native/$libraryName").asFile.absolutePath, jar.absolutePath)
                directory.file("native/$libraryName").asFile
            } else nativeLibrary(libraryName)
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
val publicContingencyContracts = listOf("contingencyProposals", "contingencyRefusals",
    "contingencyResources", "contingencyScopes").map { category ->
    bindingTest("testJni${category.replaceFirstChar { it.uppercase() }}Package",
        "rgn.JniAvoidingExecutionContract", packaged = true, category = category)
}
for (family in listOf("JniChoiceComposition", "JniSteeringExecution", "JniCoordinated")) {
    bindingTest("test${family}ResourcesPackage", "rgn.${family}Contract", packaged = true,
        category = "resources")
}
for ((family, categories) in jniContractFamilies) {
    for (category in categories) {
        val name = "test${family}${category.replaceFirstChar { it.uppercase() }}"
        bindingTest("${name}Java", "rgn.${family}Contract", category = category)
        if (family in worldContractFamilies || family == "JniGroupStart" || family == "JniGroupStop" ||
            family == "JniPublicPhase" || family == "JniPublicSession" || family == "JniAvoidingExecution" ||
            family == "JniProfileFacade" || family == "JniRegionalPlan" || family == "JniPermitProtection" ||
            family == "JniMissionDecision" || family == "JniMissionMachine" ||
            family == "JniCalibration" || family == "JniMissionAction" || family == "JniMissionRobot" || family == "JniRegionalRobot") {
            bindingTest("${name}Package", "rgn.${family}Contract", packaged = true, category = category)
        }
    }
}
for (category in listOf("composition", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniCoordinated"+category.replaceFirstChar { it.uppercase() }+"Java",
        "rgn.JniCoordinatedContract", category = category)
}
val publicNeighborContracts = jniBehaviorCategories.map { category ->
    bindingTest("testJniPopulation${category.replaceFirstChar { it.uppercase() }}Package",
        "rgn.JniPopulationContract", packaged = true, category = category)
}
val hostNeighborContracts = jniBehaviorCategories.map { category ->
    bindingTest("testJniHostNeighbor${category.replaceFirstChar { it.uppercase() }}Package",
        "rgn.JniHostNeighborContract", packaged = true, category = category)
}
val coordinationScheduleContracts = jniBehaviorCategories.map { category ->
    bindingTest("testJniCoordinationSchedule${category.replaceFirstChar { it.uppercase() }}Package",
        "rgn.JniCoordinationScheduleContract", packaged = true, category = category)
}
val coordinationReplayContracts = jniBehaviorCategories.map { category ->
    bindingTest("testJniCoordinationReplay${category.replaceFirstChar { it.uppercase() }}Package",
        "rgn.JniCoordinationReplayContract", packaged = true, category = category)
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
bindingTest("testJniFollowingResourcesPackage", "rgn.JniFollowingContract", packaged = true,
    category = "resources")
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
for (family in listOf("JniRawQuery", "JniSearchFactories", "JniIncrementalFactories")) {
    bindingTest("test${family}ResourcesPackage", "rgn.${family}Contract", packaged = true,
        category = "resources")
}

for (category in listOf("composition", "ownership", "resources", "failures", "mutations")) {
    bindingTest("testJniIncrementalFactories${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniIncrementalFactoriesContract", category = category)
}

for (category in listOf("creation", "ownership", "resources", "diagnostics", "consumers")) {
    bindingTest("testJniPublicModel${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniPublicModelContract", category = category)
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

for (category in listOf("composition", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniComposition${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniCompositionContract", category = category)
}
for (category in listOf("resources", "consumers")) {
    bindingTest("testJniComposition${category.replaceFirstChar { it.uppercase() }}Package",
        "rgn.JniCompositionContract", packaged = true, category = category)
}

for (category in listOf("geometry", "contracts", "ownership", "resources", "consumers")) {
    bindingTest("testJniGround${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.JniGroundContract", category = category)
}
bindingTest("testJniGroundConsumersPackage", "rgn.JniGroundContract", packaged = true,
    category = "consumers")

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
bindingTest("testGroundFunnelJava", "rgn.GroundContract", category = "funnel")
bindingTest("testAdaptiveSmoothingJava", "rgn.NaturalCubicContract", category = "adaptive")
bindingTest("testNaturalCubicPackage", "rgn.NaturalCubicContract", packaged = true)
bindingTest("testJniValueIsolationJava", "rgn.JniValueIsolationContract")
val testJniCompatibilityJava = bindingTest("testJniCompatibilityJava", "rgn.JniCompatibilityContract")
testJniCompatibilityJava.configure {
    dependsOn(jniCompatibilityProbe)
    args(nativeDirectory.get().file(libraryFileName("rgn_java_jni_mismatch")).asFile.absolutePath)
    args(nativeDirectory.get().file(missingRevision).asFile.absolutePath)
}

val testBindingRuntimeJava = bindingTest("testBindingRuntimeJava", "rgn.BindingRuntimeContract")
bindingTest("testBindingRuntimePackage", "rgn.BindingRuntimeContract", packaged = true)
val testSampledSearchJava = bindingTest("testSampledSearchJava", "rgn.SampledSearchContract")
val planarControlsContracts = listOf("frames", "diagnostics", "feedback", "limits", "safety", "tracking").map { category ->
    val name = "testPlanarControls${category.replaceFirstChar { it.uppercase() }}"
    bindingTest("${name}Package", "rgn.PlanarControlsContract", packaged = true, category = category)
    bindingTest("${name}Java", "rgn.PlanarControlsContract", category = category)
}
val rotationContracts = listOf("axes", "values", "placements").map { category ->
    bindingTest("testRotation${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.RotationContract", category = category)
}
val movementSourceContracts = listOf("composition", "contracts", "resources", "ownership", "publication").map { category ->
    val name = "testMovementSource" + category.replaceFirstChar { it.uppercase() }
    bindingTest("${name}Package", "rgn.MovementSourceContract", packaged = true, category = category)
    bindingTest("${name}Java", "rgn.MovementSourceContract", category = category)
}
val sourceProfileContracts = listOf("composition", "contracts", "resources", "ownership", "publication").map { category ->
    val name = "testSourceProfile" + category.replaceFirstChar { it.uppercase() }
    bindingTest("${name}Package", "rgn.SourceProfileContract", packaged = true, category = category)
    bindingTest("${name}Java", "rgn.SourceProfileContract", category = category)
}
val movementCatalogueContracts = listOf("composition", "contracts", "resources", "ownership", "publication").map { category ->
    val name = "testMovementCatalogue${category.replaceFirstChar { it.uppercase() }}"
    bindingTest("${name}Package", "rgn.MovementCatalogueContract", packaged = true, category = category)
    bindingTest("${name}Java", "rgn.MovementCatalogueContract", category = category)
}
val destinationTableContracts = listOf("composition", "contracts", "resources", "ownership", "publication").map { category ->
    val name = "testDestinationTable" + category.replaceFirstChar { it.uppercase() }
    bindingTest("${name}Package", "rgn.DestinationTableContract", packaged = true, category = category)
    bindingTest("${name}Java", "rgn.DestinationTableContract", category = category)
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
    val name = "testSmoothingRegistry${category.replaceFirstChar { it.uppercase() }}"
    bindingTest("${name}Package", "rgn.SmoothingRegistryContract", packaged = true, category = category)
    bindingTest("${name}Java", "rgn.SmoothingRegistryContract", category = category)
}
bindingTest("testVolumeHostSmoothingPackage", "rgn.VolumeContract", packaged = true, category = "host-smoothing")
bindingTest("testVolumeProfilePackage", "rgn.VolumeContract", packaged = true, category = "profile")
bindingTest("testVolumeThetaPackage", "rgn.VolumeContract", packaged = true, category = "theta")
bindingTest("testVolumeLazyThetaPackage", "rgn.VolumeContract", packaged = true, category = "lazy-theta")
bindingTest("testVolumeIntegratedSmoothingPackage", "rgn.VolumeContract", packaged = true,
    category = "integrated-smoothing")

val repairLayerContracts = listOf("composition", "contracts", "resources", "ownership", "publication").map { category ->
    val name = "testRepairLayer${category.replaceFirstChar { it.uppercase() }}"
    bindingTest("${name}Package", "rgn.RepairLayerContract", packaged = true, category = category)
    bindingTest("${name}Java", "rgn.RepairLayerContract", category = category)
}

val searchLayerContracts = listOf("composition", "contracts", "resources", "ownership", "publication").map { category ->
    val name = "testSearchLayer${category.replaceFirstChar { it.uppercase() }}"
    bindingTest("${name}Package", "rgn.SearchLayerContract", packaged = true, category = category)
    bindingTest("${name}Java", "rgn.SearchLayerContract", category = category)
}

val steeringRegistryContracts = listOf("composition", "metadata", "contracts", "resources", "ownership").map { category ->
    bindingTest("testSteeringRegistry${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.SteeringRegistryContract", category = category)
}
for (category in listOf("contracts", "resources")) {
    bindingTest("testSteeringRegistry${category.replaceFirstChar { it.uppercase() }}Package",
        "rgn.SteeringRegistryContract", packaged = true, category = category)
}
val followingRegistryContracts = listOf("journeys", "admission", "callbacks", "resources", "ownership").map { category ->
    val name = "testFollowingRegistry${category.replaceFirstChar { it.uppercase() }}"
    bindingTest("${name}Package", "rgn.FollowingRegistryContract", packaged = true, category = category)
    bindingTest("${name}Java", "rgn.FollowingRegistryContract", category = category)
}
bindingTest("testFollowingAdaptivePackage", "rgn.FollowingRegistryContract",
    packaged = true, category = "adaptive-guide")
val steeringPhaseRegistryContracts = listOf("realization", "validity", "callbacks", "resources", "continuation").map { category ->
    val name = "testSteeringPhaseRegistry${category.replaceFirstChar { it.uppercase() }}"
    bindingTest("${name}Package", "rgn.SteeringPhaseRegistryContract", packaged = true, category = category)
    bindingTest("${name}Java", "rgn.SteeringPhaseRegistryContract", category = category)
}
val sourceCompositionContracts = listOf("journeys", "ownership", "resources", "frames", "repair", "domains", "gravity", "gravityRefusals", "hostJourney", "hostRefusals", "chain",
    "rankedJourney", "rankedOwnership", "rankedResources", "rankedCallbacks").map { category ->
    bindingTest("testSourceComposition${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.SourceCompositionContract", category = category)
}
val sourceSelectionContracts = listOf("selection", "selectionRefusals", "selectionResources", "selectionOwnership").map { category ->
    bindingTest("testSourceComposition${category.replaceFirstChar { it.uppercase() }}Package",
        "rgn.SourceCompositionContract", packaged = true, category = category)
}
val partialNavigationContracts = listOf("policy", "journey", "refusals").map { category ->
    bindingTest("testPartialNavigation${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.PartialNavigationContract", category = category)
}
val contextContracts = listOf("values", "ownership", "journeys", "resources", "epochs", "programSource").map { category ->
    bindingTest("testNavigationContext${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.NavigationContextContract", category = category)
}
val preparedMovementContracts = listOf("values", "contracts", "resources", "ownership", "consumers").map { category ->
    bindingTest("testPreparedMovement${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.PreparedMovementContract", category = category)
}
for (category in listOf("resources", "contracts", "ownership")) {
    bindingTest("testPreparedMovement${category.replaceFirstChar { it.uppercase() }}Package",
        "rgn.PreparedMovementContract", packaged = true, category = category)
}
val genericPreparationContracts = listOf("values", "contracts", "resources", "ownership", "consumers").map { category ->
    bindingTest("testGenericPreparation${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.GenericPreparationContract", category = category)
}
for (category in listOf("contracts", "resources")) {
    bindingTest("testGenericPreparation${category.replaceFirstChar { it.uppercase() }}Package",
        "rgn.GenericPreparationContract", packaged = true, category = category)
}
val engagementContracts = listOf("values", "contracts", "resources", "ownership", "consumers").map { category ->
    bindingTest("testEngagement${category.replaceFirstChar { it.uppercase() }}Java",
        "rgn.EngagementContract", category = category)
}
val trajectoryContracts = listOf("values", "boundaries", "contracts", "resources", "consumers").map { category ->
    val name = "testTrajectory${category.replaceFirstChar { it.uppercase() }}"
    bindingTest("${name}Package", "rgn.TrajectoryContract", packaged = true, category = category)
    bindingTest("${name}Java", "rgn.TrajectoryContract", category = category)
}
val packagedGeometryContracts = mapOf(
    "GeometryValues" to listOf("vectors", "bounds", "frames", "contracts", "consumers"),
    "GroundImport" to listOf("values", "contracts", "resources", "ownership", "consumers"),
    "GeometryResource" to listOf("topology", "volume", "resources", "ownership", "consumers"),
    "SharedGeometry" to listOf("assembly", "ownership", "journeys", "resources", "frames"),
    "VolumeProvider" to listOf("values", "contracts", "resources", "ownership", "consumers")
).flatMap { (family, categories) ->
    val name = if (family == "GeometryResource") "Geometry" else family
    categories.map { category ->
        val stem = "test$name${category.replaceFirstChar { it.uppercase() }}"
        bindingTest("${stem}Java", "rgn.${family}Contract", category = category)
        bindingTest("${stem}Package", "rgn.${family}Contract", packaged = true, category = category)
    }
}

val profileRecoveryContracts = listOf("values", "ownership", "journeys", "resources", "epochs").map { category ->
    val name = "testProfileRecovery${category.replaceFirstChar { it.uppercase() }}"
    bindingTest("${name}Package", "rgn.NavigationContextContract", packaged = true, category = "chain-$category")
    bindingTest("${name}Java", "rgn.NavigationContextContract", category = "chain-$category")
}

val stopRestartContracts = listOf("proof", "ownership", "journeys", "resources", "epochs").map { category ->
    bindingTest("testStopRestart${category.replaceFirstChar { it.uppercase() }}Java", "rgn.StopRestartContract", category = category)
}

val profileCommonContracts = listOf("values", "permissions", "ownership", "resources", "physics").map { category ->
    val name = "testProfileCommon${category.replaceFirstChar { it.uppercase() }}"
    bindingTest("${name}Package", "rgn.ProfileCommonContract", packaged = true, category = category)
    bindingTest("${name}Java", "rgn.ProfileCommonContract", category = category)
}

val orientedContextContracts = listOf("values", "ownership", "resources", "journeys", "epochs", "program-facing").map { category ->
    val suffix = category.split('-').joinToString("") { part -> part.replaceFirstChar { it.uppercase() } }
    val name = "testOrientedContext$suffix"
    bindingTest("${name}Package", "rgn.OrientedContextContract", packaged = true, category = category)
    bindingTest("${name}Java", "rgn.OrientedContextContract", category = category)
}

val testVolumeParityJava = bindingTest("testVolumeParityJava", "rgn.VolumeParityContract", parityDomain = "volume")
val testMixedJava = bindingTest("testMixedJava", "rgn.MixedContract")
bindingTest("testMixedOrientedPackage", "rgn.MixedContract", packaged = true, category = "oriented")
bindingTest("testMixedProfilePackage", "rgn.MixedContract", packaged = true, category = "profile")
bindingTest("testMixedIntegratedSmoothingPackage", "rgn.MixedContract", packaged = true,
    category = "integrated-smoothing")
val testMixedParityJava = bindingTest("testMixedParityJava", "rgn.MixedParityContract", parityDomain = "mixed")
val testGroupJava = bindingTest("testGroupJava", "rgn.GroupContract")
bindingTest("testGroupPackage", "rgn.GroupContract", packaged = true)
bindingTest("testGroupTraceGeometryPackage", "rgn.GroupContract", packaged = true, category = "independent-trace")
bindingTest("testGroupTraceResourcesPackage", "rgn.GroupContract", packaged = true, category = "independent-trace-resources")
bindingTest("testGroupTraceOwnershipPackage", "rgn.GroupContract", packaged = true, category = "independent-trace-ownership")
val testCoordinationJava = bindingTest("testCoordinationJava", "rgn.CoordinationContract")
bindingTest("testCoordinationPackage", "rgn.CoordinationContract", packaged = true)
val testDimensionJava = bindingTest("testDimensionJava", "rgn.DimensionContract")
val testGroundSessionJava = bindingTest("testGroundSessionJava", "rgn.GroundSessionContract")
val testRegionalRouteJava = bindingTest("testRegionalRouteJava", "rgn.RegionalRouteContract")
val testJniRegionalRouteQueryJava =
    bindingTest("testJniRegionalRouteQueryJava", "rgn.RegionalRouteContract", category = "jni-query")
bindingTest("testRegionalRoutePackage", "rgn.RegionalRouteContract", packaged = true)
for (category in listOf("frames", "revisions", "resources", "mixed")) {
    bindingTest("testRegionalStreaming"+category.replaceFirstChar { it.uppercase() }+"Package",
        "rgn.RegionalStreamingContract", packaged = true, category = category)
}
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
bindingTest("testSteeringPhasePackage", "rgn.SteeringContract", packaged = true, category = "phase")
bindingTest("testSteeringFieldPackage", "rgn.SteeringContract", packaged = true, category = "fields")
bindingTest("testSteeringGuidePackage", "rgn.SteeringContract", packaged = true, category = "guides")
for (category in listOf("prediction", "frame", "collections", "exploration")) {
    bindingTest("testSteeringTargets${category.replaceFirstChar { it.uppercase() }}Package",
        "rgn.SteeringContract", packaged = true, category = "targets-$category")
}
mapOf("Queue" to "queue", "Yield" to "yield", "Overtake" to "overtake", "Merge" to "merge",
    "TrafficAdmission" to "traffic-admission", "FlockPreferences" to "flock-preferences", "FlockBatch" to "flock",
    "FormationCenter" to "formation-center", "FormationPlacement" to "formation-placement",
    "FormationMember" to "formation-member").forEach { (name, category) ->
    bindingTest("testSteering${name}Package", "rgn.SteeringContract", packaged = true,
        category = "population-$category")
}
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
bindingTest("testSectionIntegratedSmoothingPackage", "rgn.SectionRequestContract", packaged = true,
    category = "integrated-smoothing")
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
bindingTest("testBindingPlatform", "rgn.PlatformBindingContract", packaged = true)
tasks.named("check") {
    dependsOn(testJniCompatibilityJava)
    dependsOn(movementSourceContracts)
    dependsOn(preparedMovementContracts)
    dependsOn(genericPreparationContracts)
    dependsOn(engagementContracts)
    dependsOn(trajectoryContracts)
    dependsOn(planarControlsContracts)
    dependsOn(rotationContracts)
    dependsOn(packagedGeometryContracts)
    dependsOn(sourceProfileContracts)
    dependsOn(movementCatalogueContracts)
    dependsOn(destinationTableContracts)
    dependsOn(smoothingRegistryContracts, repairLayerContracts, incrementalQueryContracts, incrementalRegistryContracts, incrementalContextContracts, searchQueryContracts, searchRegistryContracts, searchContextContracts, searchDelegationContracts, searchLayerContracts, testSampledSearchJava)
    dependsOn(steeringRegistryContracts, followingRegistryContracts, steeringPhaseRegistryContracts)
    dependsOn(sourceCompositionContracts, sourceSelectionContracts, partialNavigationContracts, publicNeighborContracts, hostNeighborContracts, coordinationScheduleContracts, coordinationReplayContracts, publicContingencyContracts, contextContracts, profileRecoveryContracts, stopRestartContracts, profileCommonContracts, orientedContextContracts)
    dependsOn(testGroundJava, testGroundParityJava, testVolumeJava, testVolumeParityJava, testMixedJava, testMixedParityJava, testGroupJava, testCoordinationJava, testDimensionJava,
        testGroundSessionJava, testRegionalRouteJava, testJniRegionalRouteQueryJava,
        testSteeringJava, testDestinationFieldJava,
        testProfileOwnerJava, testProfileRequestJava, testMovementRequestJava, testSectionRequestJava, testProfileSteeringJava, testProfileCompositionJava, testProfileProgramJava,
        testSteeringRecipeJava, testSteeringProgramJava, testSteeringRecipePhaseJava,
        testBindingRuntimeJava)
}
