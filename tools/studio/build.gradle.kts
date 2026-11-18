apply(from = rootProject.file("gradle/native.gradle.kts"))

@Suppress("UNCHECKED_CAST")
val studioTargets = extensions.getByName("nativeProductTargets") as ListProperty<String>
studioTargets.set(listOf("rgn.studio"))
val previousSource = extensions.getByName("previousNativeSource") as DirectoryProperty
previousSource.set(rootProject.layout.projectDirectory.dir("modules/rgn-studio"))

val kernelPackage = configurations.create("kernelPackage") {
    isCanBeConsumed = false
    isCanBeResolved = true
}
dependencies.add(kernelPackage.name,
    dependencies.project(mapOf("path" to ":rgn-kernel", "configuration" to "nativePackage")))
@Suppress("UNCHECKED_CAST")
val definitions = extensions.getByName("nativeDefinitions") as MapProperty<String, String>
definitions.put("RGNKernel_DIR", providers.provider { kernelPackage.singleFile.absolutePath })
// Product launchers always restore desktop mode, even after an explicitly
// headless development validation in the same canonical CMake build tree.
definitions.put("RGN_STUDIO_BUILD_DESKTOP", "ON")
tasks.named("configureNative") { inputs.files(kernelPackage) }
