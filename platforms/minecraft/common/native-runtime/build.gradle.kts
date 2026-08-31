plugins {
    `java-library`
}

dependencies {
    api(project(":contracts"))
    implementation(project(":runtime"))
    implementation(project(":world-mapping"))
    implementation(project(":movement-control"))
    implementation("fr.vriege.beyondthestar:navigation:0.2.0-SNAPSHOT")

    testImplementation(platform("org.junit:junit-bom:5.13.4"))
    testImplementation("org.junit.jupiter:junit-jupiter")
    testRuntimeOnly("org.junit.platform:junit-platform-launcher")
}
