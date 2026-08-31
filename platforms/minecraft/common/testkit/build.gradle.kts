plugins {
    `java-library`
}

dependencies {
    api(project(":contracts"))
    implementation(project(":runtime"))
    implementation(project(":movement-control"))
    implementation(project(":camera-control"))
    implementation(project(":world-mapping"))

    testImplementation(platform("org.junit:junit-bom:5.13.4"))
    testImplementation("org.junit.jupiter:junit-jupiter")
    testRuntimeOnly("org.junit.platform:junit-platform-launcher")
}
