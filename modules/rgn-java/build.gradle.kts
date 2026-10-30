plugins {
    `java-library`
    `maven-publish`
    id("com.diffplug.spotless") version "8.10.0"
}

// Source relocation must not create another generated tree inside the module.
// A caller's explicit layout override (including the development runner) wins.
layout.buildDirectory.convention(
    providers.gradleProperty("rgn.java.buildDir")
        .map { rootProject.layout.projectDirectory.dir(it) }
        .orElse(rootProject.layout.projectDirectory.dir("build/gradle/rgn-java"))
)

group = "fr.vriege.rgn"
version = "0.2.0-SNAPSHOT"

base {
    archivesName = "navigation"
}

java {
    withJavadocJar()
    withSourcesJar()
}

spotless {
    lineEndings = com.diffplug.spotless.LineEnding.UNIX

    java {
        targetExclude("**/internal/configuration/NavigationDefaults.java")
        palantirJavaFormat("2.97.0").formatJavadoc(false)
        removeUnusedImports()
        forbidWildcardImports()
        formatAnnotations()
    }
}

tasks.withType<JavaCompile>().configureEach {
    options.release = 25
    options.encoding = "UTF-8"
    options.compilerArgs.addAll(listOf("-Xlint:all", "-Werror"))
}

tasks.withType<Javadoc>().configureEach {
    dependsOn(tasks.classes)
    exclude("fr/vriege/rgn/internal/**")
    (options as StandardJavadocDocletOptions).apply {
        addBooleanOption("public", true)
        addBooleanOption("Xdoclint:all", true)
        addBooleanOption("Werror", true)
        addStringOption(
            "-patch-module",
            "fr.vriege.rgn=${sourceSets.main.get().output.classesDirs.asPath}"
        )
    }
}

tasks.test {
    enabled = false
}

val contractTest = tasks.register<JavaExec>("contractTest") {
    group = "verification"
    description = "Runs dependency-free Java API contract checks."
    dependsOn(tasks.testClasses)
    classpath = sourceSets.test.get().runtimeClasspath
    mainClass = "fr.vriege.rgn.JavaBindingContractTest"
}

val verifyArchitecture = tasks.register("verifyArchitecture") {
    group = "verification"
    description = "Verifies that the engine-neutral binding does not depend on host platforms."
    val javaSources = fileTree("src/main/java") { include("**/*.java") }
    val bindingRoot = layout.projectDirectory.asFile
    inputs.files(javaSources)
    doLast {
        val violations = javaSources.files.sortedBy(File::getPath).filter { source ->
            source.readText().contains("import fr.vriege.rgn.platform.")
        }
        check(violations.isEmpty()) {
            "Java binding must remain host-neutral; platform imports found in: " +
                violations.joinToString { it.relativeTo(bindingRoot).invariantSeparatorsPath }
        }
    }
}

val nativeTest = tasks.register<JavaExec>("nativeTest") {
    group = "verification"
    description = "Runs the Java binding against a built RGN native library."
    dependsOn(tasks.testClasses)
    classpath = sourceSets.test.get().runtimeClasspath
    // A component fixture reuses Gradle's classes without running unrelated consumers.
    // Omission preserves the complete default suite.
    mainClass = providers.gradleProperty("nativeTestMain")
        .orElse("fr.vriege.rgn.JavaBindingTestSuite").get()
    jvmArgs("--enable-native-access=ALL-UNNAMED")
    systemProperty(
        "rgn.native.library",
        providers.systemProperty("rgn.native.library").orNull ?: ""
    )
    systemProperty(
        "rgn.native.abi.layout.tool",
        providers.systemProperty("rgn.native.abi.layout.tool").orNull ?: ""
    )
}

tasks.check {
    dependsOn(tasks.javadoc)
    dependsOn(contractTest)
    dependsOn(verifyArchitecture)
}

val verificationRepository = layout.buildDirectory.dir("repository")

publishing {
    publications {
        create<MavenPublication>("java") {
            from(components["java"])
            artifactId = "navigation"
            pom {
                name = "RGN Navigation SDK"
                url = "https://github.com/Melon-Trick/RGN"
                scm {
                    url = "https://github.com/Melon-Trick/RGN"
                    connection = "scm:git:https://github.com/Melon-Trick/RGN.git"
                    developerConnection = "scm:git:ssh://git@github.com/Melon-Trick/RGN.git"
                }
                description =
                    "Engine-agnostic Java SDK for the RGN native navigation stack."
                licenses {
                    license {
                        name = "MIT License"
                        url = "https://opensource.org/license/mit"
                        distribution = "repo"
                    }
                }
            }
        }
    }
    repositories {
        maven {
            name = "verification"
            url = uri(verificationRepository)
        }
    }
}

val verifyPublication = tasks.register("verifyPublication") {
    group = "verification"
    description = "Publishes the SDK locally and verifies its complete Maven artifact set."
    dependsOn(tasks.named("publishJavaPublicationToVerificationRepository"))

    doLast {
        val artifactDirectory = verificationRepository.get().asFile
            .resolve("fr/vriege/rgn/navigation/$version")
        val publishedArtifacts = artifactDirectory.listFiles()
            ?.filter(File::isFile)
            ?.map(File::getName)
            .orEmpty()
        val requiredArtifacts = mapOf<String, (String) -> Boolean>(
            "binary JAR" to {
                it.endsWith(".jar") &&
                    !it.endsWith("-sources.jar") &&
                    !it.endsWith("-javadoc.jar")
            },
            "sources JAR" to { it.endsWith("-sources.jar") },
            "Javadoc JAR" to { it.endsWith("-javadoc.jar") },
            "Maven POM" to { it.endsWith(".pom") },
            "Gradle module metadata" to { it.endsWith(".module") }
        )
        val missingArtifacts = requiredArtifacts.filterValues { predicate ->
            publishedArtifacts.none(predicate)
        }.keys
        check(artifactDirectory.isDirectory && missingArtifacts.isEmpty()) {
            "Incomplete Maven publication; missing: ${missingArtifacts.joinToString()}"
        }
    }
}
