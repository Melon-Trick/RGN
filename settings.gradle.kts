rootProject.name = "RGN"

include("rgn-kernel")
project(":rgn-kernel").projectDir = file("modules/rgn-kernel")
include("rgn-java")
project(":rgn-java").projectDir = file("modules/rgn-java")
include("rgn-studio")
project(":rgn-studio").projectDir = file("modules/rgn-studio")
