plugins {
    id("net.fabricmc.fabric-loom-remap")
}

base {
    archivesName = "beyond-the-stars-minecraft-fabric-1.21.11"
}

dependencies {
    minecraft("com.mojang:minecraft:${property("minecraft_version")}")
    mappings(loom.officialMojangMappings())
    modImplementation("net.fabricmc:fabric-loader:${property("fabric_loader_version")}")
    modImplementation("net.fabricmc.fabric-api:fabric-api:${property("fabric_api_version")}")

    implementation(project(":contracts"))
    implementation(project(":runtime"))
    implementation(project(":world-mapping"))
    implementation(project(":movement-control"))
    implementation(project(":camera-control"))
    implementation(project(":native-runtime"))
    implementation("fr.vriege.beyondthestar:navigation:0.2.0-SNAPSHOT")

    include(project(":contracts"))
    include(project(":runtime"))
    include(project(":world-mapping"))
    include(project(":movement-control"))
    include(project(":camera-control"))
    include(project(":native-runtime"))
    include("fr.vriege.beyondthestar:navigation:0.2.0-SNAPSHOT")

    testImplementation(platform("org.junit:junit-bom:5.13.4"))
    testImplementation("org.junit.jupiter:junit-jupiter")
    testRuntimeOnly("org.junit.platform:junit-platform-launcher")
}

loom {
    runs {
        named("client") {
            jvmArguments.add("--enable-native-access=ALL-UNNAMED")
            runDirectory.set(layout.projectDirectory.dir("run"))
            providers.gradleProperty("nativeLibrary").orNull?.let { library ->
                systemProperties.put("beyondthestars.minecraft.native.library", library)
            }
        }
    }
}

tasks.processResources {
    val resourceProperties = mapOf(
        "version" to project.providers.gradleProperty("mod_version").get()
    )
    inputs.properties(resourceProperties)
    filesMatching("fabric.mod.json") {
        expand(resourceProperties)
    }
}
