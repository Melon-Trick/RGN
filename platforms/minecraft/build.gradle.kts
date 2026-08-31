plugins {
    base
    id("net.fabricmc.fabric-loom-remap") version "1.17.20" apply false
    id("org.sonarqube") version "7.2.3.7755"
}

group = "fr.vriege.beyondthestar.platform.minecraft"
version = providers.gradleProperty("mod_version").get()

subprojects {
    group = rootProject.group
    version = rootProject.version

    pluginManager.withPlugin("java") {
        extensions.configure<JavaPluginExtension> {
            withSourcesJar()
        }

        tasks.withType<JavaCompile>().configureEach {
            options.release = 22
            options.encoding = "UTF-8"
            options.compilerArgs.addAll(listOf("-Xlint:all", "-Werror"))
        }

        tasks.withType<Test>().configureEach {
            useJUnitPlatform()
        }
    }
}

sonar {
    properties {
        property(
            "sonar.projectKey",
            providers.gradleProperty("sonarProjectKey")
                .getOrElse("beyond-the-stars-minecraft")
        )
        property("sonar.projectName", "BeyondTheStars Minecraft Platform")
        property("sonar.sourceEncoding", "UTF-8")
        property("sonar.java.source", "22")
        property("sonar.exclusions", "**/run/**")
    }
}
