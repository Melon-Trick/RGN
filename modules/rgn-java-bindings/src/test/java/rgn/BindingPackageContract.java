// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.jar.JarFile;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.volume.VolumePlanner;

/** Exercise an installed pair before running the normal consumer contracts. */
public final class BindingPackageContract {
    private BindingPackageContract() {}

    public static void main(String[] args) throws Exception {
        verifyPackage(args);
        var library = Path.of(args[0]);
        GroundContract.main(new String[] {library.toString()});
        GroundSessionContract.main(new String[] {library.toString()});
        VolumeContract.main(new String[] {library.toString()});
        GroupContract.main(new String[] {library.toString()});
        RegionalRouteContract.main(new String[] {library.toString()});
        SteeringContract.main(new String[] {library.toString()});
        System.out.println("PASS installed binding with isolated library search");
    }

    static void verifyPackage(String[] args) throws Exception {
        var library = Path.of(args[0]);
        var jar = Path.of(args[1]);
        var directory = library.getParent().getParent();
        for (String required :
             new String[] {"READY", "README.txt", "licenses/RGN.txt", "licenses/Recast.txt",
                           "licenses/Recast.provenance.json"}) {
            if (!Files.isRegularFile(directory.resolve(required))) {
                throw new AssertionError("Missing package file " + required);
            }
        }
        var loadedJar = Path.of(
            GroundPlanner.class.getProtectionDomain().getCodeSource().getLocation().toURI());
        if (!Files.isSameFile(loadedJar, jar)) {
            throw new AssertionError("Binding loaded outside package " + loadedJar);
        }
        try (var contents = new JarFile(jar.toFile())) {
            if (contents.stream().anyMatch(
                    entry -> entry.getName().startsWith("rgn/internal/ffm/")))
                throw new AssertionError("FFM fixture packaged in the binding JAR");
        }
        if (BindingPackageContract.class.getClassLoader().getResource(
                "rgn/internal/ffm/RgnNative.class") != null)
            throw new AssertionError("FFM fixture visible on the installed contract classpath");
        var missing = library.resolveSibling(library.getFileName() + ".missing");
        try {
            GroundPlanner.load(missing);
            throw new AssertionError("Missing native path accepted");
        } catch (IOException expected) {
            if (!expected.getMessage().contains(missing.toString())) {
                throw new AssertionError("Missing native path omitted from error", expected);
            }
        }
        rejectBinary(jar);
        if (args.length > 2) {
            rejectBinary(Path.of(args[2]));
        }
    }

    private static void rejectBinary(Path path) throws IOException {
        try {
            VolumePlanner.load(path);
            throw new AssertionError("Invalid native binary accepted: " + path);
        } catch (UnsatisfiedLinkError expected) {
            if (!expected.getMessage().contains(path.toString())) {
                throw new AssertionError("Native binary path omitted from loader error", expected);
            }
        }
    }
}
