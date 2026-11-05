plugins { base }

// The parent build/ also owns retained evidence and Git worktrees.
layout.buildDirectory = layout.projectDirectory.dir("build/gradle/root")

tasks.register<Exec>("verifySources") {
    group = "verification"
    val python = providers.gradleProperty("rgn.python").orElse(
        if (System.getProperty("os.name").startsWith("Windows")) "python" else "python3")
    commandLine(python.get(), "tools/test/development.py", "--scope", "foundation")
}

for ((taskName, mode) in mapOf("formatCpp" to "--write", "checkCppFormat" to "--check")) {
    tasks.register<Exec>(taskName) {
        group = if (mode == "--write") "formatting" else "verification"
        description = "Run the pinned C++ formatter on RGN sources only."
        val python = providers.gradleProperty("rgn.python").orElse(
            if (System.getProperty("os.name").startsWith("Windows")) "python" else "python3")
        doFirst {
            val arguments = mutableListOf(python.get(), "tools/format_cpp.py", mode)
            providers.gradleProperty("rgn.clangFormat").orNull?.let {
                arguments.addAll(listOf("--formatter", it))
            }
            commandLine(arguments)
        }
    }
}

tasks.named("assemble") { dependsOn(":rgn-kernel:assemble", ":rgn-studio:assemble") }
tasks.named("check") { dependsOn("verifySources", ":rgn-kernel:check", ":rgn-studio:check") }
tasks.named("clean") { dependsOn(":rgn-kernel:clean", ":rgn-studio:clean") }
