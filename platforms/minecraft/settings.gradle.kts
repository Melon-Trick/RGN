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

include(
    "contracts",
    "runtime",
    "world-mapping",
    "movement-control",
    "camera-control",
    "native-runtime",
    "fabric-1.21.11",
    "testkit"
)

includeBuild("../../bindings/java") {
    dependencySubstitution {
        substitute(module("fr.vriege.beyondthestar:navigation"))
            .using(project(":"))
    }
}
