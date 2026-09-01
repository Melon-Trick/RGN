plugins {
    `java-library`
}

dependencies {
    api(project(":common:contracts"))
    implementation(project(":common:runtime"))
}
