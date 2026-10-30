plugins {
    java
}

dependencies {
    implementation(gradleApi())
}

// These dependency-free contracts exercise only the publication output owner.
val publicationTest = sourceSets.create("publicationTest") {
    compileClasspath += sourceSets.main.get().output
    runtimeClasspath += sourceSets.main.get().output
}

tasks.register<JavaExec>("publicationContractTest") {
    group = "verification"
    dependsOn(publicationTest.classesTaskName)
    classpath = publicationTest.runtimeClasspath
    mainClass = "fr.vriege.rgn.build.publication.PublicationRepositoryContractTest"
}
