pluginManagement {
    repositories {
        maven("https://maven.fabricmc.net")
        gradlePluginPortal()
        mavenCentral()
    }
}

dependencyResolutionManagement {
    repositories {
        maven("https://maven.fabricmc.net")
        mavenCentral()
    }
}

rootProject.name = "beyond-the-stars-minecraft"

val reusableModules = listOf(
    "contracts",
    "runtime",
    "command-framework",
    "world-mapping",
    "movement-control",
    "camera-control",
    "native-runtime",
    "failure-reporting",
    "debug-visualization",
    "testkit"
)
include(reusableModules)
reusableModules.forEach { module ->
    project(":$module").projectDir = file("common/$module")
}

include("fabric-1.21.11")

includeBuild("../../bindings/java") {
    dependencySubstitution {
        substitute(module("fr.vriege.beyondthestar:navigation"))
            .using(project(":"))
    }
}
