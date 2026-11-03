apply(from = rootProject.file("gradle/native.gradle.kts"))

val kernelPackage = configurations.create("kernelPackage") {
    isCanBeConsumed = false
    isCanBeResolved = true
}
dependencies.add(kernelPackage.name,
    dependencies.project(mapOf("path" to ":rgn-kernel", "configuration" to "nativePackage")))
@Suppress("UNCHECKED_CAST")
val definitions = extensions.getByName("nativeDefinitions") as MapProperty<String, String>
definitions.put("RGNKernel_DIR", providers.provider { kernelPackage.singleFile.absolutePath })
tasks.named("configureNative") { inputs.files(kernelPackage) }
