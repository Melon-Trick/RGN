plugins {
    `java-library`
}

dependencies {
    api(project(":contracts"))
    implementation(project(":runtime"))
}
