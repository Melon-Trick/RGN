plugins {
    `java-library`
}

dependencies {
    api(project(":contracts"))
    implementation(project(":runtime"))
    implementation(project(":world-mapping"))
    implementation("fr.vriege.beyondthestar:navigation:0.2.0-SNAPSHOT")
}
