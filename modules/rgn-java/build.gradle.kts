import fr.vriege.rgn.build.publication.PublicationRepository.Artifact
import fr.vriege.rgn.build.publication.VerificationPublicationService
import java.nio.file.Path
import org.gradle.api.publish.maven.tasks.GenerateMavenPom
import org.gradle.api.publish.maven.tasks.PublishToMavenRepository
import org.gradle.api.publish.tasks.GenerateModuleMetadata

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

// An exclusive output owner, never an existing Maven repository. Its two slots
// are lifecycle states (candidate/last verified result), not a history quota.
val verificationOutput = providers.gradleProperty("rgn.java.verificationDir")
    .map { rootProject.layout.projectDirectory.dir(it) }
    .orElse(layout.buildDirectory.dir("verification-publication"))
val verificationService = gradle.sharedServices.registerIfAbsent(
    "rgnJavaVerificationPublication", VerificationPublicationService::class
) {
    parameters.outputDirectory.set(verificationOutput)
    parameters.groupId.set(provider { (publishing.publications.getByName("java") as MavenPublication).groupId })
    parameters.artifactId.set(provider { (publishing.publications.getByName("java") as MavenPublication).artifactId })
    parameters.version.set(provider { (publishing.publications.getByName("java") as MavenPublication).version })
    maxParallelUsages.set(1)
}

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
            url = uri(verificationOutput.map { it.dir("candidate") })
        }
    }
}

tasks.named<PublishToMavenRepository>("publishJavaPublicationToVerificationRepository") {
    usesService(verificationService)
    doFirst {
        check(repository.url.scheme == "file" && Path.of(repository.url).toAbsolutePath().normalize() ==
            verificationOutput.get().dir("candidate").asFile.toPath().toAbsolutePath().normalize()) {
            "Verification publication requires its dedicated candidate; use -Prgn.java.verificationDir"
        }
        verificationService.get().prepare(listOf(
            Artifact("", "jar", tasks.named<Jar>("jar").get().archiveFile.get().asFile.toPath()),
            Artifact("sources", "jar", tasks.named<Jar>("sourcesJar").get().archiveFile.get().asFile.toPath()),
            Artifact("javadoc", "jar", tasks.named<Jar>("javadocJar").get().archiveFile.get().asFile.toPath()),
            Artifact("", "pom", tasks.named<GenerateMavenPom>("generatePomFileForJavaPublication").get().destinationFile.get().asFile.toPath()),
            Artifact("", "module", tasks.named<GenerateModuleMetadata>("generateMetadataFileForJavaPublication").get().outputFile.get().asFile.toPath())
        ))
    }
    doLast { verificationService.get().commit() }
}

val verifyPublication = tasks.register("verifyPublication") {
    group = "verification"
    description = "Publishes the SDK locally and verifies its complete Maven artifact set."
    dependsOn(tasks.named("publishJavaPublicationToVerificationRepository"))

}
