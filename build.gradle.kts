plugins { base }

// The parent build/ also owns retained evidence and Git worktrees.
layout.buildDirectory = layout.projectDirectory.dir("build/gradle/root")

tasks.register<Exec>("verifySources") {
    group = "verification"
    val python = providers.gradleProperty("rgn.python").orElse(
        if (System.getProperty("os.name").startsWith("Windows")) "python" else "python3")
    commandLine(python.get(), "tools/test/development.py", "--scope", "foundation")
}

tasks.named("assemble") { dependsOn(":rgn-kernel:assemble", ":rgn-studio:assemble") }
tasks.named("check") { dependsOn("verifySources", ":rgn-kernel:check", ":rgn-studio:check") }
tasks.named("clean") { dependsOn(":rgn-kernel:clean", ":rgn-studio:clean") }
