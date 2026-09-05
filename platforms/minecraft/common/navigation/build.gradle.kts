import fr.vriege.beyondthestar.buildlogic.NativeLibraryJvmArgument

plugins {
    `java-library`
}

tasks.named<Test>("test") {
    useJUnitPlatform { excludeTags("native") }
}

tasks.register<Test>("nativeIntegrationTest") {
    group = "verification"
    description = "Exercises the Minecraft Engine follower against a real native library with simulated observations."
    testClassesDirs = sourceSets.test.get().output.classesDirs
    classpath = sourceSets.test.get().runtimeClasspath
    useJUnitPlatform { includeTags("native") }
    jvmArgs("--enable-native-access=ALL-UNNAMED")
    jvmArgumentProviders.add(objects.newInstance(NativeLibraryJvmArgument::class.java).apply {
        getLibraryPath().set(providers.gradleProperty("nativeLibrary"))
    })
}

dependencies {
    api(project(":common:contracts"))
    implementation(project(":common:runtime"))
    implementation(project(":common:world"))
    implementation(project(":common:movement"))
    implementation("fr.vriege.beyondthestar:navigation:0.2.0-SNAPSHOT")

    testImplementation(platform("org.junit:junit-bom:5.13.4"))
    testImplementation("org.junit.jupiter:junit-jupiter")
    testRuntimeOnly("org.junit.platform:junit-platform-launcher")
}
