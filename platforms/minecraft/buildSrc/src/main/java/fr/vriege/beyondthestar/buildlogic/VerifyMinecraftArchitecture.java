package fr.vriege.beyondthestar.buildlogic;

import java.io.File;
import java.util.ArrayList;
import java.util.Comparator;
import java.util.List;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import org.gradle.api.DefaultTask;
import org.gradle.api.file.ConfigurableFileCollection;
import org.gradle.api.provider.Property;
import org.gradle.api.tasks.Input;
import org.gradle.api.tasks.InputFiles;
import org.gradle.api.tasks.PathSensitive;
import org.gradle.api.tasks.PathSensitivity;
import org.gradle.api.tasks.TaskAction;

/** Configuration-cache-safe structural checks for the Minecraft platform. */
public abstract class VerifyMinecraftArchitecture extends DefaultTask {
    private static final List<String> LEGACY_NAMES = List.of(
            "command-framework",
            "world-mapping",
            "movement-control",
            "camera-control",
            "native-runtime",
            "nativebridge",
            "failure-reporting",
            "debug-visualization");
    private static final Pattern PACKAGE = Pattern.compile("(?m)^package\\s+([a-zA-Z0-9_.]+);");
    private static final Pattern FORBIDDEN_COMMON_IMPORT =
            Pattern.compile("(?m)^import\\s+(net\\.minecraft|net\\.fabricmc)\\.");
    private static final Pattern FORBIDDEN_SDK_INTERNAL_IMPORT =
            Pattern.compile("(?m)^import\\s+fr\\.vriege\\.beyondthestar\\.internal\\.");
    private static final Pattern PUBLIC_SDK_IMPORT = Pattern.compile(
            "(?m)^import\\s+fr\\.vriege\\.beyondthestar\\.(?!platform\\.)");
    private static final Pattern SHORT_PROJECT_PATH = Pattern.compile(
            "project\\(\":(contracts|runtime|commands|world|movement|camera|navigation|diagnostics|replay|presentation|testkit)\"\\s*\\)");

    @InputFiles
    @PathSensitive(PathSensitivity.RELATIVE)
    public abstract ConfigurableFileCollection getSourceFiles();

    @Input
    public abstract Property<String> getSourceRoot();

    @TaskAction
    public void verify() throws java.io.IOException {
        List<String> violations = new ArrayList<>();
        File root = new File(getSourceRoot().get());
        List<File> sources = new ArrayList<>(getSourceFiles().getFiles());
        sources.sort(Comparator.comparing(File::getPath));
        for (File source : sources) {
            String relative = root.toPath().relativize(source.toPath()).toString().replace(File.separatorChar, '/');
            String content = java.nio.file.Files.readString(source.toPath());
            for (String legacy : LEGACY_NAMES) {
                if (content.contains(legacy)) {
                    violations.add(relative + " references legacy architecture name '" + legacy + "'");
                }
            }
            if (relative.startsWith("common/") && FORBIDDEN_COMMON_IMPORT.matcher(content).find()) {
                violations.add(relative + " imports a Minecraft or Fabric implementation type");
            }
            if (FORBIDDEN_SDK_INTERNAL_IMPORT.matcher(content).find()) {
                violations.add(relative + " bypasses the public Java binding API");
            }
            boolean sdkBoundary = relative.startsWith("common/navigation/")
                    || relative.startsWith("common/replay/")
                    || relative.equals(
                            "fabric-26.1/src/main/java/fr/vriege/beyondthestar/platform/minecraft/fabric/bootstrap/BeyondTheStarsMinecraftClient.java");
            if (!sdkBoundary && PUBLIC_SDK_IMPORT.matcher(content).find()) {
                violations.add(relative + " imports the Java binding outside a navigation adapter boundary");
            }
            if (SHORT_PROJECT_PATH.matcher(content).find()) {
                violations.add(relative + " uses a flat Gradle project path instead of :common:<module>");
            }
            if (relative.endsWith(".java") && relative.contains("/java/")) {
                Matcher packageMatcher = PACKAGE.matcher(content);
                String declaredPackage = packageMatcher.find() ? packageMatcher.group(1) : null;
                String sourcePath = relative.substring(relative.indexOf("/java/") + 6);
                String expectedPackage = sourcePath.substring(0, sourcePath.lastIndexOf('/')).replace('/', '.');
                if (!expectedPackage.equals(declaredPackage)) {
                    violations.add(relative + " declares '" + declaredPackage
                            + "' but its path requires '" + expectedPackage + "'");
                }
            }
        }
        if (!violations.isEmpty()) {
            throw new IllegalStateException(
                    "Minecraft architecture violations:\n - " + String.join("\n - ", violations));
        }
    }
}
