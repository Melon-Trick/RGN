package fr.vriege.rgn.build.publication;

import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.nio.file.attribute.PosixFilePermission;
import java.util.Comparator;
import java.util.List;
import java.util.Set;
import java.util.concurrent.TimeUnit;

/** Real filesystem transactions with injected rename refusal; no SDK/native build. */
public final class PublicationRepositoryContractTest {
    private static int checks;

    private static void require(boolean condition, String message) {
        ++checks;
        if (!condition) throw new AssertionError(message);
    }

    private static List<PublicationRepository.Artifact> sources(Path root) throws IOException {
        Path source = Files.createDirectories(root.resolve("sources"));
        for (String name : List.of("binary", "sources", "javadoc", "pom", "module")) {
            Files.writeString(source.resolve(name), name);
        }
        return List.of(
                new PublicationRepository.Artifact("", "jar", source.resolve("binary")),
                new PublicationRepository.Artifact("sources", "jar", source.resolve("sources")),
                new PublicationRepository.Artifact("javadoc", "jar", source.resolve("javadoc")),
                new PublicationRepository.Artifact("", "pom", source.resolve("pom")),
                new PublicationRepository.Artifact("", "module", source.resolve("module")));
    }

    private static void candidate(
            Path root, List<PublicationRepository.Artifact> sources, String version, boolean complete)
            throws IOException {
        boolean snapshot = version.endsWith("-SNAPSHOT");
        String published = snapshot ? "1.0-20261030.120000-1" : version;
        Path target = Files.createDirectories(root.resolve("candidate/fr/example/nav/" + version));
        StringBuilder metadata =
                new StringBuilder("<metadata><groupId>fr.example</groupId><artifactId>nav</artifactId><version>"
                        + version + "</version><versioning><snapshotVersions>");
        for (PublicationRepository.Artifact source : sources) {
            String classifier = source.classifier().isEmpty() ? "" : "-" + source.classifier();
            if (complete || !source.classifier().equals("javadoc")) {
                Files.copy(source.source(), target.resolve("nav-" + published + classifier + "." + source.extension()));
            }
            metadata.append("<snapshotVersion><classifier>")
                    .append(source.classifier())
                    .append("</classifier><extension>")
                    .append(source.extension())
                    .append("</extension><value>")
                    .append(published)
                    .append("</value></snapshotVersion>");
        }
        metadata.append("</snapshotVersions></versioning></metadata>");
        if (snapshot) Files.writeString(target.resolve("maven-metadata.xml"), metadata.toString());
    }

    private static LocalPublicationRepository repository(Path root, String version) {
        return new LocalPublicationRepository(root, "fr.example", "nav", version);
    }

    private static void refused(PublicationRepository.Reason reason, Throwing action) throws Exception {
        try {
            action.run();
            throw new AssertionError("Expected refusal: " + reason);
        } catch (PublicationRepository.Failure refusal) {
            require(refusal.reason() == reason, "Wrong typed refusal");
        }
    }

    @FunctionalInterface
    private interface Throwing {
        void run() throws Exception;
    }

    public static void main(String[] arguments) throws Exception {
        if (arguments.length == 2 && arguments[0].equals("lock-probe")) {
            Path root = Path.of(arguments[1]);
            try (PublicationRepository competing = repository(root, "1.0")) {
                refused(
                        PublicationRepository.Reason.BUSY,
                        () -> competing.prepare(List.of(new PublicationRepository.Artifact(
                                "", "jar", root.getParent().resolve("sources/binary")))));
            }
            System.out.println("cross_process_busy=true");
            return;
        }
        Path scratch = Files.createTempDirectory("publication-contract-");
        try {
            var artifacts = sources(scratch);
            // Snapshot and release: each explicit invocation replaces a complete result.
            Path root = scratch.resolve("owned");
            for (String version : List.of("1.0-SNAPSHOT", "1.0-SNAPSHOT", "1.0", "1.0")) {
                try (PublicationRepository owner = repository(root, version)) {
                    owner.prepare(artifacts);
                    candidate(root, artifacts, version, true);
                    owner.commit();
                    require(
                            Files.isDirectory(root.resolve("repository/fr/example/nav/" + version)),
                            "No validated result");
                    require(
                            !Files.exists(root.resolve("candidate")) && !Files.exists(root.resolve("previous")),
                            "History grew");
                    refused(PublicationRepository.Reason.ORDERING, owner::commit);
                }
            }
            // Failed/partial or changed candidates cannot borrow an older Javadoc.
            Path result = root.resolve("repository/fr/example/nav/1.0/nav-1.0.jar");
            for (boolean partial : List.of(true, false)) {
                try (PublicationRepository owner = repository(root, "1.0-SNAPSHOT")) {
                    owner.prepare(artifacts);
                    candidate(root, artifacts, "1.0-SNAPSHOT", !partial);
                    if (!partial)
                        Files.writeString(
                                root.resolve("candidate/fr/example/nav/1.0-SNAPSHOT/nav-1.0-20261030.120000-1.jar"),
                                "corrupt");
                    refused(PublicationRepository.Reason.INVALID_PUBLICATION, owner::commit);
                    require(Files.readString(result).equals("binary"), "Refusal changed validated result");
                }
            }
            // Injected disk/move refusal after parking the old result must roll it back.
            try (PublicationRepository owner =
                    new LocalPublicationRepository(root, "fr.example", "nav", "1.0", (source, destination) -> {
                        if (source.endsWith("candidate")) throw new IOException("Injected disk-full/move refusal");
                        Files.move(source, destination, StandardCopyOption.ATOMIC_MOVE);
                    })) {
                owner.prepare(artifacts);
                candidate(root, artifacts, "1.0", true);
                refused(PublicationRepository.Reason.IO_FAILURE, owner::commit);
                require(Files.readString(result).equals("binary"), "Rollback lost prior result");
                require(Files.isDirectory(root.resolve("candidate")), "Failure evidence discarded");
            }
            // A port can report an I/O error after its atomic rename actually happened.
            for (String movedThenFailed : List.of("repository", "candidate")) {
                try (PublicationRepository owner =
                        new LocalPublicationRepository(root, "fr.example", "nav", "1.0", (source, destination) -> {
                            Files.move(source, destination, StandardCopyOption.ATOMIC_MOVE);
                            if (source.endsWith(movedThenFailed)) throw new IOException("Injected post-move failure");
                        })) {
                    owner.prepare(artifacts);
                    candidate(root, artifacts, "1.0", true);
                    try {
                        owner.commit();
                        throw new AssertionError("Expected post-move failure");
                    } catch (PublicationRepository.Failure failure) {
                        require(
                                failure.visibility()
                                        == (movedThenFailed.equals("candidate")
                                                ? PublicationRepository.Visibility.PUBLISHED
                                                : PublicationRepository.Visibility.UNPUBLISHED),
                                "Incorrect mutation receipt");
                        require(Files.readString(result).equals("binary"), "Visible result lost");
                    }
                }
            }
            // Metadata must describe this coordinate and all five artifacts in one generation.
            for (String mutation : List.of("coordinate", "missing", "mixed", "doctype")) {
                try (PublicationRepository owner = repository(root, "1.0-SNAPSHOT")) {
                    owner.prepare(artifacts);
                    candidate(root, artifacts, "1.0-SNAPSHOT", true);
                    Path file = root.resolve("candidate/fr/example/nav/1.0-SNAPSHOT/maven-metadata.xml");
                    String xml = Files.readString(file);
                    xml = switch (mutation) {
                        case "coordinate" -> xml.replace("fr.example", "wrong.group");
                        case "missing" -> xml.replaceFirst("<snapshotVersion>.*?</snapshotVersion>", "");
                        case "mixed" -> xml.replaceFirst("20261030.120000-1", "20261030.120000-2");
                        default -> "<!DOCTYPE metadata [<!ENTITY denied SYSTEM 'file:///nonexistent'>]>" + xml;
                    };
                    Files.writeString(file, xml);
                    refused(PublicationRepository.Reason.INVALID_PUBLICATION, owner::commit);
                    require(Files.readString(result).equals("binary"), "Metadata refusal changed result");
                }
            }
            // Interrupted rename recovery happens before a new attempt is prepared.
            Files.move(root.resolve("repository"), root.resolve("previous"), StandardCopyOption.ATOMIC_MOVE);
            try (PublicationRepository owner = repository(root, "1.0")) {
                owner.prepare(artifacts);
                require(Files.readString(result).equals("binary"), "Interrupted publication not recovered");
                try (PublicationRepository competing = repository(root, "1.0")) {
                    refused(PublicationRepository.Reason.BUSY, () -> competing.prepare(artifacts));
                }
                boolean windows = System.getProperty("os.name").startsWith("Windows");
                Process probe = new ProcessBuilder(
                                Path.of(System.getProperty("java.home"), "bin", windows ? "java.exe" : "java")
                                        .toString(),
                                "-cp",
                                System.getProperty("java.class.path"),
                                PublicationRepositoryContractTest.class.getName(),
                                "lock-probe",
                                root.toString())
                        .redirectErrorStream(true)
                        .start();
                require(probe.waitFor(30, TimeUnit.SECONDS), "Cross-process lock probe hung");
                require(
                        probe.exitValue() == 0
                                && new String(probe.getInputStream().readAllBytes())
                                        .contains("cross_process_busy=true"),
                        "Cross-process ownership not exclusive");
            }
            // Unknown roots/files and symbolic links are never adopted or traversed.
            Path foreign = Files.createDirectories(scratch.resolve("user-repository"));
            Files.writeString(foreign.resolve("keep"), "user data");
            try (PublicationRepository owner = repository(foreign, "1.0")) {
                refused(PublicationRepository.Reason.OWNERSHIP, () -> owner.prepare(artifacts));
            }
            require(Files.readString(foreign.resolve("keep")).equals("user data"), "User repository changed");
            Files.writeString(root.resolve("foreign"), "retain");
            try (PublicationRepository owner = repository(root, "1.0")) {
                refused(PublicationRepository.Reason.OWNERSHIP, () -> owner.prepare(artifacts));
            }
            Files.delete(root.resolve("foreign"));
            Files.writeString(root.resolve("candidate/user-note.txt"), "user data");
            try (PublicationRepository owner = repository(root, "1.0")) {
                refused(PublicationRepository.Reason.OWNERSHIP, () -> owner.prepare(artifacts));
            }
            require(
                    Files.readString(root.resolve("candidate/user-note.txt")).equals("user data"),
                    "Unknown candidate file erased");
            Files.delete(root.resolve("candidate/user-note.txt"));
            if (!System.getProperty("os.name").startsWith("Windows")) {
                Path link = Files.createSymbolicLink(root.resolve("candidate/link"), foreign);
                try (PublicationRepository owner = repository(root, "1.0")) {
                    refused(PublicationRepository.Reason.OWNERSHIP, () -> owner.prepare(artifacts));
                }
                Files.delete(link);
            }
            require(Files.readString(foreign.resolve("keep")).equals("user data"), "Link target changed");
            // A failure after publication reports that fact and is recovered on prepare.
            boolean windows = System.getProperty("os.name").startsWith("Windows");
            try (PublicationRepository owner =
                    new LocalPublicationRepository(root, "fr.example", "nav", "1.0", (source, destination) -> {
                        Files.move(source, destination, StandardCopyOption.ATOMIC_MOVE);
                        if (destination.endsWith("previous")) {
                            if (windows)
                                Files.setAttribute(
                                        destination.resolve("fr/example/nav/1.0/nav-1.0.jar"), "dos:readonly", true);
                            else
                                Files.setPosixFilePermissions(
                                        destination,
                                        Set.of(PosixFilePermission.OWNER_READ, PosixFilePermission.OWNER_EXECUTE));
                        }
                    })) {
                owner.prepare(artifacts);
                candidate(root, artifacts, "1.0", true);
                try {
                    owner.commit();
                    throw new AssertionError("Expected retirement failure");
                } catch (PublicationRepository.Failure failure) {
                    require(
                            failure.reason() == PublicationRepository.Reason.IO_FAILURE && failure.published(),
                            "Lost published fact");
                    require(Files.isRegularFile(result), "New result lost after retirement failure");
                } finally {
                    Path previous = root.resolve("previous");
                    if (windows)
                        Files.setAttribute(previous.resolve("fr/example/nav/1.0/nav-1.0.jar"), "dos:readonly", false);
                    else
                        Files.setPosixFilePermissions(
                                previous,
                                Set.of(
                                        PosixFilePermission.OWNER_READ,
                                        PosixFilePermission.OWNER_WRITE,
                                        PosixFilePermission.OWNER_EXECUTE));
                }
            }
            try (PublicationRepository owner = repository(root, "1.0")) {
                owner.prepare(artifacts);
                require(!Files.exists(root.resolve("previous")), "Retirement not recovered");
            }
            System.out.println("publication_contract_checks=" + checks);
        } finally {
            try (var files = Files.walk(scratch)) {
                for (Path path : files.sorted(Comparator.reverseOrder()).toList()) Files.delete(path);
            }
        }
    }
}
