rootProject.name = "RGN"

include("rgn-kernel")
project(":rgn-kernel").projectDir = file("modules/rgn-kernel")
include("rgn-java-bindings")
project(":rgn-java-bindings").projectDir = file("modules/rgn-java-bindings")
include("rgn-studio")
project(":rgn-studio").projectDir = file("modules/rgn-studio")
