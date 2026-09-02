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

val commonModules = listOf(
    "contracts",
    "runtime",
    "commands",
    "world",
    "movement",
    "camera",
    "navigation",
    "diagnostics",
    "replay",
    "presentation",
    "testkit"
)
commonModules.forEach { module -> include("common:$module") }

include("fabric-1.21.11")

includeBuild("../../bindings/java") {
    dependencySubstitution {
        substitute(module("fr.vriege.beyondthestar:navigation"))
            .using(project(":"))
    }
}
