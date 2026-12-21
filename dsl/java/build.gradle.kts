import org.gradle.api.tasks.SourceSetContainer

// Applied to the bindings project. One publication owns the rgn.dsl package.
extensions.getByType<SourceSetContainer>().named("main") {
    java.srcDir(rootProject.file("dsl/java/src/main/java"))
}
