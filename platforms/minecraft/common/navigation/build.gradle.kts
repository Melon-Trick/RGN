plugins {
    `java-library`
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
