import org.gradle.api.tasks.SourceSetContainer
import org.gradle.api.tasks.compile.JavaCompile
import org.gradle.jvm.toolchain.JavaLanguageVersion
import org.gradle.jvm.toolchain.JavaToolchainService

// Opt-in component proof. Public values/dispatch/support come from main, without
// recompiling parallel Java owners. No dependency from assemble/check/package.
val windows = System.getProperty("os.name").startsWith("Windows")
val platform = if (windows) "Windows" else "Linux"
val sourceSets = extensions.getByType<SourceSetContainer>()
val proof = sourceSets.create("jniFoundation") {
    java.setSrcDirs(listOf("src/test/jni/java"))
    compileClasspath += sourceSets.getByName("main").output
    runtimeClasspath += sourceSets.getByName("main").output
    resources.setSrcDirs(emptyList<String>())
}
val toolchains = extensions.getByType<JavaToolchainService>()
val compiler = toolchains.compilerFor { languageVersion.set(JavaLanguageVersion.of(25)) }
val launcher = toolchains.launcherFor { languageVersion.set(JavaLanguageVersion.of(25)) }
val headers = layout.buildDirectory.dir("generated/jni-foundation/$platform")
val compilation = tasks.named<JavaCompile>(proof.compileJavaTaskName) {
    javaCompiler.set(compiler)
    options.headerOutputDirectory.set(headers)
}
@Suppress("UNCHECKED_CAST")
val cmake = extensions.getByName("nativeCmakeCommand") as Provider<String>
@Suppress("UNCHECKED_CAST")
val baseNative = extensions.getByName("nativeDirectory") as Provider<Directory>
val kernelDirectory = providers.provider { configurations.getByName("kernelPackage").singleFile }
val directory = layout.buildDirectory.dir("jni-foundation/$platform")
fun cached(key: String): String? {
    val cache = baseNative.get().file("CMakeCache.txt").asFile
    return if (cache.isFile) cache.useLines { lines ->
        lines.firstOrNull { it.startsWith("$key:") }?.substringAfter('=')
    } else null
}
val kernel = tasks.register<Exec>("buildJniFoundationKernel") {
    dependsOn(":rgn-kernel:configureNative")
    doFirst {
        commandLine(cmake.get(), "--build", kernelDirectory.get().absolutePath,
            "--target", "rgn_kernel", "--parallel", providers.gradleProperty("rgn.jobs").orElse("2").get())
    }
}
val configure = tasks.register<Exec>("configureJniFoundation") {
    dependsOn(compilation, kernel)
    doFirst {
        val arguments = mutableListOf(cmake.get(), "-S", file("src/test/cpp/jni").absolutePath,
            "-B", directory.get().asFile.absolutePath,
            "-G", cached("CMAKE_GENERATOR") ?: "Ninja",
            "-DRGNKernel_DIR=${kernelDirectory.get().absolutePath}",
            "-DRGN_JAVA_HOME=${compiler.get().metadata.installationPath.asFile.absolutePath}",
            "-DRGN_JNI_HEADERS=${headers.get().asFile.absolutePath}",
            "-DRGN_MAIN_JNI_HEADERS=${tasks.named<JavaCompile>("compileJava").get().options.headerOutputDirectory.get().asFile.absolutePath}",
            "-DCMAKE_BUILD_TYPE=${cached("CMAKE_BUILD_TYPE") ?: "Debug"}",
            "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON")
        for (key in listOf("CMAKE_CXX_COMPILER", "CMAKE_MAKE_PROGRAM"))
            cached(key)?.let { arguments.add("-D$key=$it") }
        commandLine(arguments)
    }
}
val native = tasks.register<Exec>("buildJniFoundation") {
    dependsOn(configure)
    doFirst {
        commandLine(cmake.get(), "--build", directory.get().asFile.absolutePath,
            "--target", "rgn_jni_foundation", "--parallel", providers.gradleProperty("rgn.jobs").orElse("2").get())
    }
}
val categories = listOf("values", "ownership", "errors", "resources", "scopes")
val checks = categories.map { category ->
    tasks.register<JavaExec>("testJniFoundation${category.replaceFirstChar { it.uppercase() }}") {
        group = "verification"
        dependsOn(native)
        javaLauncher.set(launcher)
        classpath = proof.runtimeClasspath
        mainClass.set("rgn.jni.FoundationContract")
        args(category)
        jvmArgs("-Xcheck:jni", "--enable-native-access=ALL-UNNAMED")
        systemProperty("rgn.jni.library", directory.get().file(
            if (windows) "rgn_jni_foundation.dll" else "librgn_jni_foundation.so").asFile.absolutePath)
    }
}
tasks.register("testJniFoundation") {
    group = "verification"
    dependsOn(checks)
}
