import org.gradle.api.tasks.JavaExec
import org.gradle.api.file.RegularFileProperty
import org.gradle.api.services.BuildService
import org.gradle.api.services.BuildServiceParameters
import java.nio.channels.FileChannel
import java.nio.channels.FileLock
import java.nio.file.Files
import java.nio.file.StandardOpenOption

abstract class ManagedNativeRuntimeLock :
    BuildService<ManagedNativeRuntimeLock.Parameters>,
    AutoCloseable {
    interface Parameters : BuildServiceParameters {
        val lockFile: RegularFileProperty
    }

    private val channel: FileChannel
    private val lock: FileLock

    init {
        val path = parameters.lockFile.get().asFile.toPath()
        Files.createDirectories(path.parent)
        channel = FileChannel.open(path, StandardOpenOption.CREATE, StandardOpenOption.WRITE)
        lock = channel.lock()
    }

    override fun close() {
        lock.release()
        channel.close()
    }
}

plugins {
    id("net.fabricmc.fabric-loom")
}

val repositoryRoot = rootProject.layout.projectDirectory.dir("../..")
val hostOperatingSystem = System.getProperty("os.name").lowercase()
val windowsHost = hostOperatingSystem.contains("windows")
val macHost = hostOperatingSystem.contains("mac")
val hostBuildName = when {
    windowsHost -> "Windows"
    macHost -> "macOS"
    else -> "Linux"
}
val managedNativeBuildDirectory = repositoryRoot.dir("build/$hostBuildName/minecraft-runtime")
val managedNativeLibrary = managedNativeBuildDirectory.file(when {
    windowsHost -> "native/RelWithDebInfo/beyond_the_stars_c.dll"
    macHost -> "native/libbeyond_the_stars_c.dylib"
    else -> "native/libbeyond_the_stars_c.so"
}).asFile
val managedNativeRuntimeLock = gradle.sharedServices.registerIfAbsent(
    "beyondTheStarsManagedNativeRuntimeLock",
    ManagedNativeRuntimeLock::class
) {
    parameters.lockFile.set(repositoryRoot.file("build/$hostBuildName/.minecraft-native-runtime.lock"))
    maxParallelUsages.set(1)
}
val explicitNativeLibrary = providers.gradleProperty("nativeLibrary")
    .orElse(providers.environmentVariable("BEYOND_THE_STARS_MINECRAFT_NATIVE_LIBRARY"))
val managedNativeBuildEnabled = !explicitNativeLibrary.isPresent
val nativeLibrary = explicitNativeLibrary.orElse(providers.provider { managedNativeLibrary.absolutePath })
val configureManagedNativeArguments = mutableListOf(
    "cmake",
    "-S", repositoryRoot.asFile.absolutePath,
    "-B", managedNativeBuildDirectory.asFile.absolutePath,
    "-DBEYONDTHESTARS_NATIVE_BUILD_BENCHMARKS=OFF",
    "-DBEYONDTHESTARS_NATIVE_BUILD_TESTS=OFF",
    "-DBEYONDTHESTARS_NATIVE_BUILD_TOOLS=OFF",
    "-DBEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE=ON",
    "-DBEYONDTHESTARS_NATIVE_ENABLE_GROUND=ON",
    "-DBEYONDTHESTARS_NATIVE_INSTALL=OFF"
).apply {
    if (windowsHost) {
        addAll(listOf("-G", "Visual Studio 17 2022"))
    } else {
        add("-DCMAKE_BUILD_TYPE=RelWithDebInfo")
    }
}
val buildManagedNativeArguments = mutableListOf(
    "cmake", "--build", managedNativeBuildDirectory.asFile.absolutePath
).apply {
    if (windowsHost) {
        addAll(listOf("--config", "RelWithDebInfo"))
    }
    addAll(listOf("--target", "beyond_the_stars_c", "--parallel", "2"))
}
val configureManagedNativeLibrary = tasks.register<Exec>("configureManagedNativeLibrary") {
    group = "beyond the stars"
    description = "Configures the ABI-matched native runtime used by the Minecraft client."
    enabled = managedNativeBuildEnabled
    workingDir(repositoryRoot.asFile)
    commandLine(configureManagedNativeArguments)
    usesService(managedNativeRuntimeLock)
}
val buildManagedNativeLibrary = tasks.register<Exec>("buildManagedNativeLibrary") {
    group = "beyond the stars"
    description = "Builds the ABI-matched native runtime used by the Minecraft client."
    dependsOn(configureManagedNativeLibrary)
    enabled = managedNativeBuildEnabled
    workingDir(repositoryRoot.asFile)
    commandLine(buildManagedNativeArguments)
    usesService(managedNativeRuntimeLock)
    outputs.file(managedNativeLibrary)
    outputs.upToDateWhen { false }
}
val verifyNativeLibrary = tasks.register("verifyNativeLibrary") {
    group = "verification"
    description = "Verifies the native library selected for the Minecraft client."
    dependsOn(buildManagedNativeLibrary)
    inputs.property("nativeLibrary", nativeLibrary)
    doLast {
        val library = inputs.properties["nativeLibrary"]
            ?.toString()
            ?.takeIf(String::isNotBlank)
            ?: error(
                "BeyondTheStars native library was not found. " +
                    "Run platforms/minecraft/run_client.ps1 once to build it."
            )
        check(File(library).isFile) {
            "BeyondTheStars native library does not exist: $library"
        }
        logger.lifecycle("BeyondTheStars native library: $library")
    }
}

base {
    archivesName = "beyond-the-stars-minecraft-fabric-26.1"
}

dependencies {
    minecraft("com.mojang:minecraft:${property("minecraft_version")}")
    implementation("net.fabricmc:fabric-loader:${property("fabric_loader_version")}")
    implementation("net.fabricmc.fabric-api:fabric-api:${property("fabric_api_version")}")

    implementation(project(":common:contracts"))
    implementation(project(":common:runtime"))
    implementation(project(":common:commands"))
    implementation(project(":common:world"))
    implementation(project(":common:movement"))
    implementation(project(":common:camera"))
    implementation(project(":common:navigation"))
    implementation(project(":common:diagnostics"))
    implementation(project(":common:presentation"))
    implementation("fr.vriege.beyondthestar:navigation:0.2.0-SNAPSHOT")

    include(project(":common:contracts"))
    include(project(":common:runtime"))
    include(project(":common:commands"))
    include(project(":common:world"))
    include(project(":common:movement"))
    include(project(":common:camera"))
    include(project(":common:navigation"))
    include(project(":common:diagnostics"))
    include(project(":common:presentation"))
    include("fr.vriege.beyondthestar:navigation:0.2.0-SNAPSHOT")

    testImplementation(platform("org.junit:junit-bom:5.13.4"))
    testImplementation("org.junit.jupiter:junit-jupiter")
    testRuntimeOnly("org.junit.platform:junit-platform-launcher")
}

loom {
    runs {
        named("client") {
            jvmArguments.add("--enable-native-access=ALL-UNNAMED")
            runDirectory.set(layout.projectDirectory.dir("run"))
            nativeLibrary.orNull?.takeIf(String::isNotBlank)?.let { library ->
                systemProperties.put("beyondthestars.minecraft.native.library", library)
            }
        }
    }
}

tasks.named<JavaExec>("runClient") {
    dependsOn(verifyNativeLibrary)
    inputs.property("beyondTheStarsNativeLibrary", nativeLibrary)
    if (managedNativeBuildEnabled) {
        usesService(managedNativeRuntimeLock)
    }
    doFirst {
        systemProperty(
            "beyondthestars.minecraft.native.library",
            inputs.properties.getValue("beyondTheStarsNativeLibrary")
        )
    }
}

tasks.processResources {
    val resourceProperties = mapOf(
        "version" to project.providers.gradleProperty("mod_version").get()
    )
    inputs.properties(resourceProperties)
    filesMatching("fabric.mod.json") {
        expand(resourceProperties)
    }
}
