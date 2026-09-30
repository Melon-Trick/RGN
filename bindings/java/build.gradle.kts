plugins {
    `java-library`
    `maven-publish`
    id("com.diffplug.spotless") version "8.10.0"
}

group = "fr.vriege.beyondthestar"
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
    exclude("fr/vriege/beyondthestar/internal/**")
    (options as StandardJavadocDocletOptions).apply {
        addBooleanOption("public", true)
        addBooleanOption("Xdoclint:all", true)
        addBooleanOption("Werror", true)
        addStringOption(
            "-patch-module",
            "fr.vriege.beyondthestar=${sourceSets.main.get().output.classesDirs.asPath}"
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
    mainClass = "fr.vriege.beyondthestar.JavaBindingContractTest"
}

val verifyArchitecture = tasks.register("verifyArchitecture") {
    group = "verification"
    description = "Verifies that the engine-neutral binding does not depend on host platforms."
    val javaSources = fileTree("src/main/java") { include("**/*.java") }
    val bindingRoot = layout.projectDirectory.asFile
    inputs.files(javaSources)
    doLast {
        val violations = javaSources.files.sortedBy(File::getPath).filter { source ->
            source.readText().contains("import fr.vriege.beyondthestar.platform.")
        }
        check(violations.isEmpty()) {
            "Java binding must remain host-neutral; platform imports found in: " +
                violations.joinToString { it.relativeTo(bindingRoot).invariantSeparatorsPath }
        }
    }
}

val nativeTest = tasks.register<JavaExec>("nativeTest") {
    group = "verification"
    description = "Runs the Java binding against a built BeyondTheStars native library."
    dependsOn(tasks.testClasses)
    classpath = sourceSets.test.get().runtimeClasspath
    mainClass = "fr.vriege.beyondthestar.JavaBindingTestSuite"
    jvmArgs("--enable-native-access=ALL-UNNAMED")
    systemProperty(
        "beyondthestars.native.library",
        providers.systemProperty("beyondthestars.native.library").orNull ?: ""
    )
    systemProperty(
        "beyondthestars.native.abi.layout.tool",
        providers.systemProperty("beyondthestars.native.abi.layout.tool").orNull ?: ""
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
                name = "BeyondTheStars Navigation SDK"
                description =
                    "Engine-agnostic Java SDK for the BeyondTheStars native navigation stack."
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
            .resolve("fr/vriege/beyondthestar/navigation/$version")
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
