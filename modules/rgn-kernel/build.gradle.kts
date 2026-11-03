apply(from = rootProject.file("gradle/native.gradle.kts"))

// Products consume this exact configured package; no SDK installation/copy.
val nativePackage = configurations.create("nativePackage") {
    isCanBeConsumed = true
    isCanBeResolved = false
}
@Suppress("UNCHECKED_CAST")
val packageDirectory = extensions.getByName("nativeDirectory") as Provider<Directory>
artifacts.add(nativePackage.name, packageDirectory) { builtBy("buildNative") }
