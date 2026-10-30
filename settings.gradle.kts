dependencyResolutionManagement {
    repositories {
        mavenCentral()
    }
}

rootProject.name = "RGN"

include("rgn-engine", "rgn-java", "rgn-studio")
project(":rgn-engine").projectDir = file("modules/rgn-engine")
project(":rgn-java").projectDir = file("modules/rgn-java")
project(":rgn-studio").projectDir = file("modules/rgn-studio")
