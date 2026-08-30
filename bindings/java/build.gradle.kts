plugins {
    `java-library`
    `maven-publish`
}

group = "fr.vriege.beyondthestar"
version = "0.2.0-SNAPSHOT"

java {
    toolchain {
        languageVersion = JavaLanguageVersion.of(22)
    }
    withJavadocJar()
    withSourcesJar()
}

tasks.withType<JavaCompile>().configureEach {
    options.release = 22
    options.encoding = "UTF-8"
    options.compilerArgs.addAll(listOf("-Xlint:all", "-Werror"))
}

tasks.withType<Javadoc>().configureEach {
    exclude("fr/vriege/beyondthestar/internal/**")
    (options as StandardJavadocDocletOptions).apply {
        addBooleanOption("public", true)
        addBooleanOption("Xdoclint:all", true)
    }
}

val nativeTest by tasks.registering(JavaExec::class) {
    group = "verification"
    description = "Runs the Java binding against a built BeyondTheStars native library."
    dependsOn(tasks.testClasses)
    classpath = sourceSets.test.get().runtimeClasspath
    mainClass = "fr.vriege.beyondthestar.JavaBindingSmokeTest"
    jvmArgs("--enable-native-access=ALL-UNNAMED")
    systemProperty(
        "beyondthestars.native.library",
        providers.systemProperty("beyondthestars.native.library").orNull ?: ""
    )
}

tasks.check {
    dependsOn(tasks.javadoc)
}

publishing {
    publications {
        create<MavenPublication>("java") {
            from(components["java"])
            artifactId = "navigation"
        }
    }
}
