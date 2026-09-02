import fr.vriege.beyondthestar.buildlogic.NativeLibraryJvmArgument
import fr.vriege.beyondthestar.buildlogic.NavigationReplayArguments
import org.gradle.api.tasks.JavaExec

plugins {
    `java-library`
}

dependencies {
    implementation(project(":common:contracts"))
    implementation(project(":common:diagnostics"))
    implementation(project(":common:navigation"))
    implementation(project(":common:world"))
    implementation("fr.vriege.beyondthestar:navigation:0.2.0-SNAPSHOT")
}

val selectedReplayCase = providers.gradleProperty("replayCase")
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
