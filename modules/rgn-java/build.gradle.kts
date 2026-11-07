plugins { `java-library` }
apply(from = rootProject.file("gradle/native.gradle.kts"))

java { toolchain.languageVersion.set(JavaLanguageVersion.of(25)) }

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
val architecture = System.getProperty("os.arch").lowercase()
val generated = layout.buildDirectory.dir("generated/ffm/$platform")
val temporary = layout.buildDirectory.dir("tmp/jextract/$platform")
val header = layout.projectDirectory.file("src/main/cpp/transport/navigation.h")
val extractHome = providers.gradleProperty("rgn.jextract")
val generateFfm = tasks.register<Exec>("generateFfm") {
    inputs.file(header)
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
        val scratch = temporary.get().asFile
        require(scratch.isDirectory || scratch.mkdirs()) { "Cannot create $scratch" }
        val arguments = mutableListOf(executable.absolutePath, "-Djava.io.tmpdir=${scratch.absolutePath}",
            "-m", "org.openjdk.jextract/org.openjdk.jextract.JextractTool",
            "--header-class-name", "RgnNative", "--target-package", "rgn.internal.ffm",
            "--output", generated.get().asFile.absolutePath)
        for (name in listOf("rgnAbiVersion", "rgnSelectPlanarControls", "rgnGroundPlan", "rgnVolumePlan", "rgnPrepareGroundSequence",
            "rgnPrepareGroundSequenceWithSamples", "rgnPlanAdvance", "rgnPlanPhase",
            "rgnPlanDestroy", "rgnExecutionAdmit", "rgnExecutionPropose",
            "rgnExecutionAcknowledge", "rgnExecutionInterrupt", "rgnExecutionSample"))
            arguments.addAll(listOf("--include-function", name))
        for (name in listOf("RgnVec3", "RgnPlanarControlInput", "RgnPlanarControlAxes", "RgnBounds", "RgnTriangle", "RgnRevision", "RgnState",
            "RgnMove", "RgnGroundInput", "RgnVolumeInput", "RgnVolumeMove", "RgnVolumeVariant",
            "RgnDeclaredPhase", "RgnSampledMove", "RgnSampledStep", "RgnPhase", "RgnPlanReport", "RgnGroundHost", "RgnVolumeHost",
            "RgnObservation", "RgnExecutionCommand", "RgnExecutionReceipt", "RgnExecutionReport",
            "RgnReferenceSample", "RgnExecutionSamples")) {
            arguments.addAll(listOf("--include-struct", name, "--include-typedef", name))
        }
        for (name in listOf("RgnGroundSample", "RgnVolumeClassify", "RgnValidatePhase"))
            arguments.addAll(listOf("--include-typedef", name))
        for (name in listOf("Ready", "Planning", "NoPath", "Invalid", "Unsupported", "WorkLimit",
            "MemoryLimit", "Stale", "CallbackFailure", "AllocationFailure", "NativeFailure",
            "WrongThread", "Reentrant", "Refused", "Absent", "Collision", "MissingData",
            "NumericRange", "AuthorityUnresolved", "PositiveX", "PositiveY", "PositiveZ", "NegativeX", "NegativeY",
            "NegativeZ", "AStar", "Dijkstra", "Spatial", "GravityPlane", "ContinuousSupport",
            "EndpointSupport", "TakeoffAndLanding", "SupportAny", "SupportRequired", "SupportForbidden",
            "VolumeFree", "VolumeBlocked", "VolumeMixed", "VolumeUnknown", "VolumeMixedUnknown",
            "ExecReady", "ExecActive", "ExecAwaitingReceipt", "ExecNeedsInterruption", "ExecCompleted",
            "ExecInterrupted", "ExecFailed", "AuthorityFree", "AuthorityOwned", "AuthorityUnknown",
            "CommandBegin", "CommandAdvance", "CommandInterrupt", "CommandTransition",
            "ReceiptApplied", "ReceiptDeclined", "ReceiptUnknown", "IssueNone", "IssueInvalidSettings",
            "IssueInvalidInput", "IssueStaleObservation", "IssueDeviation", "IssueOwnership",
            "IssueOutcomeUnknown", "IssueInvalidReceipt", "IssueMovementFailure", "IssueDeclined",
            "EventNone", "EventCommandReady", "EventAwaitingReceipt", "EventBegan", "EventAdvanced",
            "EventCompleted", "EventInterruptionRequested", "EventInterrupted", "EventDeclined",
            "EventFailed", "EventIgnored"))
            arguments.addAll(listOf("--include-constant", "rgn$name"))
        arguments.add(header.asFile.absolutePath)
        commandLine(arguments)
    }
}
sourceSets.main {
    java.srcDir(generateFfm)
    java.destinationDirectory.set(layout.buildDirectory.dir("classes/java/main/$platform"))
}
val contractSources = listOf("rgn/GroundContract.java", "rgn/GroundExecutionContract.java", "rgn/ExecutionDriver.java",
    "rgn/VolumeContract.java")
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

val javaJar = tasks.named<Jar>("jar") {
    archiveClassifier.set("${platform.lowercase()}-x64")
    from(rootProject.file("modules/LICENSE")) { into("META-INF") }
}

@Suppress("UNCHECKED_CAST")
val nativeDirectory = extensions.getByName("nativeDirectory") as Provider<Directory>
fun bindingTest(taskName: String, entryPoint: String, measure: Provider<String>? = null) =
    tasks.register<JavaExec>(taskName) {
        dependsOn(bindingContract.classesTaskName, "buildNative", javaJar)
        group = "verification"
        mainClass.set(entryPoint)
        javaLauncher.set(javaToolchains.launcherFor(java.toolchain))
        classpath = bindingContract.output + files(javaJar.flatMap { it.archiveFile })
        jvmArgs("--enable-native-access=ALL-UNNAMED")
        doFirst {
            val name = if (windows) "rgn_java.dll" else "librgn_java.so"
            val root = nativeDirectory.get().asFile
            val configuration = providers.gradleProperty("rgn.configuration").getOrElse("Debug")
            val library = root.resolve(name).takeIf { it.isFile } ?: root.resolve("$configuration/$name")
            require(library.isFile) { "Native library not found: $library" }
            args(library.absolutePath)
            if (measure?.orNull == "true") {
                args("measure")
            }
        }
    }
val testGroundJava = bindingTest("testGroundJava", "rgn.GroundContract",
    providers.gradleProperty("rgn.measureGround"))
val testVolumeJava = bindingTest("testVolumeJava", "rgn.VolumeContract")
tasks.named("check") { dependsOn(testGroundJava, testVolumeJava) }
