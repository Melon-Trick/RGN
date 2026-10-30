dependencyResolutionManagement {
    repositories {
        mavenCentral()
    }
}

rootProject.name = "RGN"

include("rgn-engine", "rgn-java", "rgn-studio")
project(":rgn-engine").projectDir = file("native")
project(":rgn-java").projectDir = file("modules/rgn-java")
project(":rgn-studio").projectDir = file("tools/editor")
