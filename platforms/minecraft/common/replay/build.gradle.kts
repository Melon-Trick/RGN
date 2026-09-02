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

val replayCase = providers.gradleProperty("replayCase")
val nativeLibrary = providers.gradleProperty("nativeLibrary")
    .orElse(providers.environmentVariable("BEYOND_THE_STARS_MINECRAFT_NATIVE_LIBRARY"))

tasks.register<JavaExec>("runCase") {
    group = "verification"
    description = "Replays one captured .btscase against the native navigation engine."
    classpath = sourceSets.main.get().runtimeClasspath
    mainClass.set("fr.vriege.beyondthestar.platform.minecraft.replay.NavigationReplayCommand")
    jvmArgs("--enable-native-access=ALL-UNNAMED")
    doFirst {
        val selectedCase = replayCase.orNull
            ?: error("Provide -PreplayCase=/absolute/path/to/case.btscase")
        args(selectedCase)
        nativeLibrary.orNull?.takeIf(String::isNotBlank)?.let {
            systemProperty("beyondthestars.minecraft.native.library", it)
        }
    }
}
