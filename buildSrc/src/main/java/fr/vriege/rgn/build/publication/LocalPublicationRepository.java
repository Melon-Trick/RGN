package fr.vriege.rgn.build.publication;

import java.io.IOException;
import java.nio.channels.FileChannel;
import java.nio.channels.FileLock;
import java.nio.channels.OverlappingFileLockException;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.NoSuchFileException;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.nio.file.StandardOpenOption;
import java.nio.file.attribute.BasicFileAttributes;
import java.util.Comparator;
import java.util.List;
import java.util.Set;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.ConcurrentMap;

/** Local same-filesystem implementation; callers must exclude external filesystem mutation. */
public final class LocalPublicationRepository implements PublicationRepository {
    @FunctionalInterface
    public interface AtomicMove {
        /** Atomic sibling-directory rename; no copy/follow/overwrite. Failure may follow mutation. */
        void move(Path source, Path destination) throws IOException;
    }

    private static final String MARKER = ".rgn-verification-owner";
    private static final Set<String> ROOT_ENTRIES = Set.of(MARKER, ".lock", "candidate", "repository", "previous");
    // POSIX may release a process's locks when any channel for the same file
    // closes. Reject a local competitor before opening another channel, so its
    // close cannot unlock the current owner. Entries live only until close;
    // the filesystem lock remains responsible for other JVMs/processes.
    private static final ConcurrentMap<Path, LocalPublicationRepository> OWNERS = new ConcurrentHashMap<>();
    private final Path root;
    private final MavenPublicationLayout layout;
    private final AtomicMove move;
    private FileChannel channel;
    private FileLock lock;
    private List<Artifact> sources;

    public LocalPublicationRepository(Path root, String group, String artifact, String version) {
        this(
                root,
                group,
                artifact,
                version,
                (source, destination) -> Files.move(source, destination, StandardCopyOption.ATOMIC_MOVE));
    }

    /** The move port permits filesystem-failure qualification without changing transaction policy. */
    public LocalPublicationRepository(Path root, String group, String artifact, String version, AtomicMove move) {
        this.root = root.toAbsolutePath().normalize();
        this.layout = new MavenPublicationLayout(group, artifact, version);
        this.move = move;
    }

    private static Failure failure(Reason reason, String message) {
        return new Failure(reason, message, null);
    }

    private static void noAliases(Path path) throws IOException {
        for (Path probe = path; probe != null; probe = probe.getParent()) {
            if (Files.exists(probe, LinkOption.NOFOLLOW_LINKS)
                    && (Files.isSymbolicLink(probe) || !probe.toRealPath().equals(probe))) {
                throw failure(Reason.OWNERSHIP, "Aliased verification output: " + probe);
            }
        }
    }

    private void inspect() throws IOException {
        noAliases(root);
        for (String slot : List.of("candidate", "repository", "previous")) {
            Path directory = root.resolve(slot);
            if (Files.exists(directory, LinkOption.NOFOLLOW_LINKS)
                    && !Files.isDirectory(directory, LinkOption.NOFOLLOW_LINKS)) {
                throw failure(Reason.OWNERSHIP, "Verification slot is not a directory: " + directory);
            }
        }
        try (var entries = Files.list(root)) {
            if (entries.anyMatch(
                    path -> !ROOT_ENTRIES.contains(path.getFileName().toString()))) {
                throw failure(Reason.OWNERSHIP, "Unexpected file in exclusive verification output: " + root);
            }
        }
        noAliases(root.resolve(MARKER));
        noAliases(root.resolve(".lock"));
        for (String slot : List.of("candidate", "repository", "previous")) {
            Path directory = root.resolve(slot);
            if (Files.exists(directory)) inspectRepository(directory, directory);
        }
    }

    private void inspectRepository(Path repository, Path path) throws IOException {
        // Validate each directory before enumerating its children: junctions must
        // never be traversed merely to discover that they point outside this owner.
        noAliases(path);
        Path relative = repository.relativize(path);
        if (!layout.owns(relative, Files.isDirectory(path, LinkOption.NOFOLLOW_LINKS))) {
            throw failure(Reason.OWNERSHIP, "Unowned Maven path: " + path);
        }
        if (Files.isDirectory(path, LinkOption.NOFOLLOW_LINKS)) {
            try (var children = Files.list(path)) {
                for (Path child : children.toList()) inspectRepository(repository, child);
            }
        }
    }

    private static void erase(Path path) throws IOException {
        if (!Files.exists(path)) return;
        // The exclusive owner's tree was checked for links/aliases before mutation.
        try (var entries = Files.walk(path)) {
            for (Path entry : entries.sorted(Comparator.reverseOrder()).toList()) Files.delete(entry);
        }
    }

    @Override
    public void prepare(List<Artifact> artifacts) throws IOException {
        if (channel != null || OWNERS.get(root) == this)
            throw failure(Reason.ORDERING, "Verification attempt already opened");
        layout.validateSources(artifacts);
        noAliases(root);
        if (!Files.exists(root)) {
            Files.createDirectories(root.getParent());
            Files.createDirectory(root);
        }
        boolean empty;
        try (var entries = Files.list(root)) {
            empty = entries.findAny().isEmpty();
        }
        if (empty) {
            Files.writeString(root.resolve(MARKER), layout.identity(), StandardOpenOption.CREATE_NEW);
        }
        String identity = layout.identity();
        if (!Files.isRegularFile(root.resolve(MARKER), LinkOption.NOFOLLOW_LINKS)
                || !Files.readString(root.resolve(MARKER)).equals(identity)) {
            throw failure(Reason.OWNERSHIP, "Unowned verification output; choose a dedicated empty location: " + root);
        }
        inspect();
        if (OWNERS.putIfAbsent(root, this) != null)
            throw failure(Reason.BUSY, "Verification output is already in use in this JVM");
        channel = FileChannel.open(root.resolve(".lock"), StandardOpenOption.CREATE, StandardOpenOption.WRITE);
        try {
            lock = channel.tryLock();
        } catch (OverlappingFileLockException busy) {
            throw new Failure(Reason.BUSY, "Verification output is already in use", busy);
        }
        if (lock == null) throw failure(Reason.BUSY, "Verification output is already in use");
        inspect();
        Path result = root.resolve("repository"), previous = root.resolve("previous");
        if (Files.exists(previous)) {
            if (!Files.exists(result)) move.move(previous, result);
            else erase(previous);
        }
        erase(root.resolve("candidate"));
        Files.createDirectory(root.resolve("candidate"));
        sources = List.copyOf(artifacts);
    }

    @Override
    public void commit() throws IOException {
        if (sources == null) throw failure(Reason.ORDERING, "No prepared verification attempt");
        inspect();
        Path candidate = root.resolve("candidate");
        layout.verify(candidate, sources);
        Path result = root.resolve("repository"), previous = root.resolve("previous");
        boolean candidateAttempted = false;
        try {
            if (Files.exists(result)) move.move(result, previous);
            candidateAttempted = true;
            move.move(candidate, result);
        } catch (IOException refused) {
            Visibility visibility = Visibility.UNPUBLISHED;
            try {
                boolean candidatePresent = present(candidate), resultPresent = present(result);
                if (candidateAttempted) {
                    visibility = !candidatePresent && resultPresent
                            ? Visibility.PUBLISHED
                            : candidatePresent && !resultPresent ? Visibility.UNPUBLISHED : Visibility.UNKNOWN;
                }
                if (visibility == Visibility.UNPUBLISHED && !resultPresent && present(previous)) {
                    move.move(previous, result);
                }
            } catch (IOException observationOrRollback) {
                refused.addSuppressed(observationOrRollback);
                if (candidateAttempted) visibility = Visibility.UNKNOWN;
            }
            sources = null;
            throw new Failure(
                    Reason.IO_FAILURE,
                    visibility,
                    "Verification publication move failed; visibility=" + visibility,
                    refused);
        }
        sources = null;
        try {
            erase(previous);
        } catch (IOException retirement) {
            throw new Failure(
                    Reason.IO_FAILURE,
                    Visibility.PUBLISHED,
                    "Repository published; previous output retirement failed",
                    retirement);
        }
    }

    private static boolean present(Path path) throws IOException {
        try {
            return Files.readAttributes(path, BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS)
                    .isDirectory();
        } catch (NoSuchFileException absent) {
            return false;
        }
    }

    @Override
    public void close() throws IOException {
        FileLock held = lock;
        FileChannel opened = channel;
        lock = null;
        channel = null;
        sources = null;
        IOException refused = null;
        try {
            if (held != null) held.release();
        } catch (IOException failure) {
            refused = failure;
        }
        try {
            if (opened != null) opened.close();
        } catch (IOException failure) {
            if (refused == null) refused = failure;
            else refused.addSuppressed(failure);
        }
        OWNERS.remove(root, this);
        if (refused != null) throw refused;
    }
}
