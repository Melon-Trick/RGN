rootProject.name = "RGN"

include("rgn-kernel")
project(":rgn-kernel").projectDir = file("modules/rgn-kernel")
include("rgn-studio")
project(":rgn-studio").projectDir = file("modules/rgn-studio")
