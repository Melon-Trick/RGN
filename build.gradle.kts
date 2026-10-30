plugins {
    base
}

// The repository build/ also owns CMake trees and retained Git references.
// Gradle clean may remove only its own lifecycle output, never that parent.
layout.buildDirectory = layout.projectDirectory.dir("build/gradle/root")

tasks.assemble {
    dependsOn(":rgn-engine:assemble", ":rgn-java:assemble", ":rgn-studio:assemble")
}

tasks.check {
    dependsOn(":rgn-engine:check", ":rgn-java:check", ":rgn-studio:check")
}

tasks.clean {
    dependsOn(":rgn-engine:clean", ":rgn-java:clean", ":rgn-studio:clean")
}
