// Shared native adapter: CMake alone owns source discovery and incremental objects.
apply(plugin = "base")

layout.buildDirectory = rootProject.layout.projectDirectory.dir("build/gradle/products/${project.name}")
val hostSystem = when {
    System.getProperty("os.name").startsWith("Windows") -> "Windows"
    System.getProperty("os.name").startsWith("Mac") -> "Darwin"
    System.getProperty("os.name") == "Linux" -> "Linux"
    else -> throw GradleException("Unsupported native platform: ${System.getProperty("os.name")}")
}
val hostArchitecture = when (System.getProperty("os.arch").lowercase()) {
    "amd64", "x86_64", "x64" -> "x64"
    "aarch64", "arm64" -> "arm64"
    else -> throw GradleException("Unsupported native architecture: ${System.getProperty("os.arch")}")
}
// Keep the established x64 paths and isolate native outputs from another ABI.
val nativeVariant = if (hostArchitecture == "x64") hostSystem else "$hostSystem-$hostArchitecture"
val nativeDirectory = layout.buildDirectory.dir("native/$nativeVariant")
val previousNativeSource = objects.directoryProperty()
// Typed wiring ports: products supply definitions and expose this directory
// as an artifact, without copying an SDK or guessing another product's path.
val nativeDefinitions = objects.mapProperty(String::class.java, String::class.java)
extensions.add("nativeDefinitions", nativeDefinitions)
extensions.add("nativeDirectory", nativeDirectory)
extensions.add("previousNativeSource", previousNativeSource)
extensions.add("nativePlatform", hostSystem)
extensions.add("nativeArchitecture", hostArchitecture)
extensions.add("nativeVariant", nativeVariant)
val nativeProductTargets = objects.listProperty(String::class.java)
nativeProductTargets.convention(emptyList())
extensions.add("nativeProductTargets", nativeProductTargets)
val configuration = providers.gradleProperty("rgn.configuration").orElse("Debug")

fun cached(key: String): String? {
    val cache = nativeDirectory.get().file("CMakeCache.txt").asFile
    if (!cache.isFile) return null
    return cache.useLines { lines ->
        lines.firstOrNull { it.startsWith("$key:") }?.substringAfter('=')
    }
}

fun cmake(): String = providers.gradleProperty("rgn.cmake").orNull
    ?: cached("CMAKE_COMMAND") ?: "cmake"

extensions.add("nativeCmakeCommand", providers.provider { cmake() })

fun ctest(): String = providers.gradleProperty("rgn.ctest").orNull ?: run {
    val command = java.io.File(cmake())
    if (command.parentFile == null) "ctest" else java.io.File(command.parentFile,
        if (System.getProperty("os.name").startsWith("Windows")) "ctest.exe" else "ctest").path
}

fun Exec.useCompilerRuntime() {
    // The compiler driver, its child tools and the produced test binary must
    // see the same toolchain runtime (not only CTest on Windows/MinGW).
    val compiler = providers.gradleProperty("rgn.cxxCompiler").orNull ?: cached("CMAKE_CXX_COMPILER")
    compiler?.let {
        // Windows can inherit "Path" while Gradle adds "PATH". Keep one entry:
        // duplicate case variants can make a child retain the unmodified path.
        val inherited = environment.toMutableMap()
        val pathKeys = inherited.keys.filter { key ->
            key == "PATH" || (hostSystem == "Windows" && key.equals("PATH", ignoreCase = true))
        }
        val pathKey = pathKeys.firstOrNull() ?: "PATH"
        val previousPath = inherited[pathKey]?.toString().orEmpty()
        pathKeys.forEach { key -> inherited.remove(key) }
        inherited[pathKey] = java.io.File(it).parent + java.io.File.pathSeparator + previousPath
        setEnvironment(inherited)
    }
}

extensions.add("nativeCompilerRuntime", Action<Exec> { useCompilerRuntime() })

val configureNative = tasks.register<Exec>("configureNative") {
    group = "build"
    description = "Configure this product's retained native tree; never copy its sources."
    doFirst {
        useCompilerRuntime()
        val arguments = mutableListOf(cmake(), "-S", projectDir.absolutePath,
            "-B", nativeDirectory.get().asFile.absolutePath,
            "-DCMAKE_BUILD_TYPE=${configuration.get()}", "-DBUILD_TESTING=ON")
        val generator = providers.gradleProperty("rgn.generator").orNull
            ?: cached("CMAKE_GENERATOR") ?: "Ninja"
        arguments.addAll(listOf("-G", generator))
        if (hostSystem == "Darwin") {
            val architecture = if (hostArchitecture == "x64") "x86_64" else "arm64"
            arguments.add("-DCMAKE_OSX_ARCHITECTURES=$architecture")
        }
        val previousSource = previousNativeSource.orNull?.asFile?.canonicalFile
        if (previousSource != null &&
            cached("CMAKE_HOME_DIRECTORY")?.let { file(it).canonicalFile } == previousSource) {
            // Relocating a source directory invalidates CMake's source pointer.
            // Keep the compiler, generator and object paths in the same build tree.
            arguments.addAll(listOf("-U", "CMAKE_HOME_DIRECTORY"))
        }
        for ((property, setting) in mapOf(
            "rgn.makeProgram" to "CMAKE_MAKE_PROGRAM",
            "rgn.cxxCompiler" to "CMAKE_CXX_COMPILER")) {
            providers.gradleProperty(property).orNull?.let { arguments.add("-D$setting=$it") }
        }
        nativeDefinitions.getOrElse(emptyMap()).toSortedMap().forEach { (key, value) ->
            require(key.matches(Regex("[A-Za-z_][A-Za-z0-9_]*"))) { "Invalid CMake definition name: $key" }
            arguments.add("-D$key=$value")
        }
        commandLine(arguments)
    }
}

val buildNative = tasks.register<Exec>("buildNative") {
    group = "build"
    dependsOn(configureNative)
    doFirst {
        useCompilerRuntime()
        val arguments = mutableListOf(cmake(), "--build", nativeDirectory.get().asFile.absolutePath,
            "--config", configuration.get())
        providers.gradleProperty("rgn.jobs").orNull?.let {
            require(it.toIntOrNull()?.let { count -> count > 0 } == true) { "rgn.jobs must be positive" }
            arguments.addAll(listOf("--parallel", it))
        }
        commandLine(arguments)
    }
}

val buildProduct = tasks.register<Exec>("buildProduct") {
    group = "build"
    description = "Build declared product targets without recreating inactive test binaries."
    dependsOn(configureNative)
    doFirst {
        useCompilerRuntime()
        val targets = nativeProductTargets.get()
        require(targets.isNotEmpty() && targets.all { it.matches(Regex("[A-Za-z0-9_.+-]+")) }) {
            "This product must declare nativeProductTargets"
        }
        val arguments = mutableListOf(cmake(), "--build", nativeDirectory.get().asFile.absolutePath,
            "--config", configuration.get(), "--target")
        arguments.addAll(targets)
        providers.gradleProperty("rgn.jobs").orNull?.let {
            require(it.toIntOrNull()?.let { count -> count > 0 } == true) { "rgn.jobs must be positive" }
            arguments.addAll(listOf("--parallel", it))
        }
        commandLine(arguments)
    }
}
val selectedProduct = providers.provider {
    if (nativeProductTargets.get().isEmpty()) buildNative else buildProduct
}
val testNative = tasks.register<Exec>("testNative") {
    group = "verification"
    dependsOn(buildNative)
    doFirst {
        useCompilerRuntime()
        val arguments = mutableListOf(ctest(), "--test-dir", nativeDirectory.get().asFile.absolutePath,
            "-C", configuration.get(), "--output-on-failure", "--no-tests=error")
        providers.gradleProperty("rgn.testRegex").orNull?.let {
            require(it.isNotBlank()) { "rgn.testRegex must be nonempty" }
            arguments.addAll(listOf("--tests-regex", it))
        }
        commandLine(arguments)
    }
}

tasks.register<Exec>("installNative") {
    group = "distribution"
    dependsOn(selectedProduct)
    doFirst {
        val prefix = providers.gradleProperty("rgn.installPrefix").orNull
            ?: throw GradleException("installNative requires an explicit -Prgn.installPrefix=<owned location>")
        commandLine(cmake(), "--install", nativeDirectory.get().asFile.absolutePath,
            "--config", configuration.get(), "--prefix", file(prefix).absolutePath)
    }
}

tasks.named("assemble") { dependsOn(selectedProduct) }
tasks.named("check") { dependsOn(testNative) }
