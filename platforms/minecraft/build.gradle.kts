import fr.vriege.beyondthestar.buildlogic.SpotlessSerializationService
import fr.vriege.beyondthestar.buildlogic.VerifyMinecraftArchitecture

plugins {
    base
    id("com.diffplug.spotless") version "8.10.0" apply false
    id("net.fabricmc.fabric-loom-remap") version "1.17.20" apply false
}

group = "fr.vriege.beyondthestar.platform.minecraft"
version = providers.gradleProperty("mod_version").get()

val spotlessSerialization = gradle.sharedServices.registerIfAbsent(
    "spotlessSerialization",
    SpotlessSerializationService::class
) {
    maxParallelUsages.set(1)
}

// Gradle does not order `clean` before other requested tasks by default when parallel execution is enabled.
// Keep each project's outputs stable for conventional invocations such as `clean check`.
allprojects {
    val localClean = tasks.matching { it.name == "clean" }
    tasks.matching { it.name != "clean" }.configureEach {
        mustRunAfter(localClean)
    }
}

subprojects {
    group = rootProject.group
    version = rootProject.version

    pluginManager.withPlugin("java") {
        pluginManager.apply("com.diffplug.spotless")

        extensions.configure<JavaPluginExtension> {
            withSourcesJar()
        }

        extensions.configure<com.diffplug.gradle.spotless.SpotlessExtension> {
            lineEndings = com.diffplug.spotless.LineEnding.UNIX

            java {
                palantirJavaFormat("2.97.0").formatJavadoc(false)
                removeUnusedImports()
                forbidWildcardImports()
                formatAnnotations()
            }
        }

        tasks.withType<JavaCompile>().configureEach {
            options.release = 22
            options.encoding = "UTF-8"
            options.compilerArgs.addAll(listOf("-Xlint:all", "-Werror"))
        }

        tasks.withType<Test>().configureEach {
            useJUnitPlatform()
        }

        tasks.matching { it.name.startsWith("spotless") }.configureEach {
            usesService(spotlessSerialization)
        }
    }
}

val verifyArchitectureTask = tasks.register<VerifyMinecraftArchitecture>("verifyArchitecture") {
    group = "verification"
    description = "Verifies Minecraft platform module and package boundaries."

    sourceFiles.from(fileTree(layout.projectDirectory) {
        include("common/**/*.java", "common/**/*.gradle.kts", "fabric-1.21.11/**/*.java")
        exclude("**/build/**", "**/.gradle/**")
    })
    sourceRoot.set(layout.projectDirectory.asFile.absolutePath)
}

tasks.named("check") {
    dependsOn(verifyArchitectureTask)
}
