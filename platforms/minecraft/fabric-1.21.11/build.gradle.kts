import java.io.File

plugins {
    id("net.fabricmc.fabric-loom-remap")
}

val repositoryRoot = rootProject.layout.projectDirectory.dir("../..")
val nativeLibraryNames = listOf("beyond_the_stars_c.dll", "libbeyond_the_stars_c.dll")
val nativeLibraryDirectories = listOf(
    "build/Windows/native-dev/native",
    "build/Windows/ide-dev/native",
    "build/native-dev/native",
    "build/native-minimal/native"
)
val discoveredNativeLibrary = providers.provider {
    nativeLibraryDirectories.asSequence()
        .flatMap { directory ->
            nativeLibraryNames.asSequence().map { name ->
                repositoryRoot.file("$directory/$name").asFile
            }
        }
        .firstOrNull { it.isFile }
        ?.absolutePath
        .orEmpty()
}
val nativeLibrary = providers.gradleProperty("nativeLibrary")
    .orElse(providers.environmentVariable("BEYOND_THE_STARS_MINECRAFT_NATIVE_LIBRARY"))
    .orElse(discoveredNativeLibrary)
val verifyNativeLibrary = tasks.register("verifyNativeLibrary") {
    group = "verification"
    description = "Verifies the native library selected for the Minecraft client."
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
    archivesName = "beyond-the-stars-minecraft-fabric-1.21.11"
}

dependencies {
    minecraft("com.mojang:minecraft:${property("minecraft_version")}")
    mappings(loom.officialMojangMappings())
    modImplementation("net.fabricmc:fabric-loader:${property("fabric_loader_version")}")
    modImplementation("net.fabricmc.fabric-api:fabric-api:${property("fabric_api_version")}")

    implementation(project(":contracts"))
    implementation(project(":runtime"))
    implementation(project(":command-framework"))
    implementation(project(":world-mapping"))
    implementation(project(":movement-control"))
    implementation(project(":camera-control"))
    implementation(project(":native-runtime"))
    implementation(project(":failure-reporting"))
    implementation(project(":debug-visualization"))
    implementation("fr.vriege.beyondthestar:navigation:0.2.0-SNAPSHOT")

    include(project(":contracts"))
    include(project(":runtime"))
    include(project(":command-framework"))
    include(project(":world-mapping"))
    include(project(":movement-control"))
    include(project(":camera-control"))
    include(project(":native-runtime"))
    include(project(":failure-reporting"))
    include(project(":debug-visualization"))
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

tasks.named("runClient") {
    dependsOn(verifyNativeLibrary)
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
