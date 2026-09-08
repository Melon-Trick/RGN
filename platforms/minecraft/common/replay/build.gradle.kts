import fr.vriege.beyondthestar.buildlogic.NativeLibraryJvmArgument
import fr.vriege.beyondthestar.buildlogic.NavigationReplayArguments
import fr.vriege.beyondthestar.buildlogic.NavigationReplayCorpusArguments
import org.gradle.api.tasks.JavaExec

plugins {
    `java-library`
}

dependencies {
    implementation(project(":common:contracts"))
    implementation(project(":common:diagnostics"))
    implementation(project(":common:navigation"))
    implementation(project(":common:movement"))
    implementation(project(":common:world"))
    implementation("fr.vriege.beyondthestar:navigation:0.2.0-SNAPSHOT")
    testImplementation(platform("org.junit:junit-bom:5.13.4"))
    testImplementation("org.junit.jupiter:junit-jupiter")
    testRuntimeOnly("org.junit.platform:junit-platform-launcher")
}

val selectedReplayCase = providers.gradleProperty("replayCase")
val selectedReplayCorpus = providers.gradleProperty("replayCorpus")
val selectedReplayRepetitions = providers.gradleProperty("replayRepetitions")
val selectedNativeLibrary = providers.gradleProperty("nativeLibrary")
    .orElse(providers.environmentVariable("BEYOND_THE_STARS_MINECRAFT_NATIVE_LIBRARY"))

tasks.register<JavaExec>("runCase") {
    group = "verification"
    description = "Replays one captured .btscase against the native navigation engine."
    classpath = sourceSets.main.get().runtimeClasspath
    mainClass.set("fr.vriege.beyondthestar.platform.minecraft.replay.NavigationReplayCommand")
    jvmArgs("--enable-native-access=ALL-UNNAMED")
    argumentProviders.add(objects.newInstance(NavigationReplayArguments::class.java).apply {
        getReplayCase().set(selectedReplayCase)
        getRepetitions().set(selectedReplayRepetitions.orElse("1"))
    })
    jvmArgumentProviders.add(objects.newInstance(NativeLibraryJvmArgument::class.java).apply {
        getLibraryPath().set(selectedNativeLibrary)
    })
}

tasks.register<JavaExec>("runCorpus") {
    group = "verification"
    description = "Replays every captured .btscase through native planning; does not simulate host physics."
    classpath = sourceSets.main.get().runtimeClasspath
    mainClass.set("fr.vriege.beyondthestar.platform.minecraft.replay.NavigationReplayCorpusCommand")
    jvmArgs("--enable-native-access=ALL-UNNAMED")
    argumentProviders.add(objects.newInstance(NavigationReplayCorpusArguments::class.java).apply {
        getReplayCorpus().set(selectedReplayCorpus)
    })
    jvmArgumentProviders.add(objects.newInstance(NativeLibraryJvmArgument::class.java).apply {
        getLibraryPath().set(selectedNativeLibrary)
    })
}

tasks.named<Test>("test") {
    useJUnitPlatform { excludeTags("native") }
}

tasks.register<Test>("nativeIntegrationTest") {
    group = "verification"
    description = "Checks replay refinement and isolated metrics against the real native engine."
    testClassesDirs = sourceSets.test.get().output.classesDirs
    classpath = sourceSets.test.get().runtimeClasspath
    useJUnitPlatform { includeTags("native") }
    inputs.file(selectedNativeLibrary)
        .withPropertyName("nativeLibraryBinary")
        .withPathSensitivity(PathSensitivity.NONE)
    jvmArgs("--enable-native-access=ALL-UNNAMED")
    jvmArgumentProviders.add(objects.newInstance(NativeLibraryJvmArgument::class.java).apply {
        getLibraryPath().set(selectedNativeLibrary)
    })
}
