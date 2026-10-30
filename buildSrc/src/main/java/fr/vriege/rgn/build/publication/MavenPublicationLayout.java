package fr.vriege.rgn.build.publication;

import fr.vriege.rgn.build.publication.PublicationRepository.Artifact;
import fr.vriege.rgn.build.publication.PublicationRepository.Failure;
import fr.vriege.rgn.build.publication.PublicationRepository.Reason;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.Path;
import java.util.List;
import java.util.regex.Pattern;
import javax.xml.XMLConstants;
import javax.xml.parsers.DocumentBuilderFactory;
import org.w3c.dom.Element;

/** Read-only Maven wire/payload contract; no output mutation or retained resources. */
record MavenPublicationLayout(String group, String artifact, String version) {
    MavenPublicationLayout {
        group = part(group);
        artifact = part(artifact);
        version = part(version);
        for (String component : group.split("\\.", -1)) part(component);
    }

    String identity() {
        return "RGN verification/v1\n" + group + ":" + artifact + "\n";
    }

    void validateSources(List<Artifact> sources) throws IOException {
        if (sources.isEmpty()) throw failure(Reason.INVALID_PUBLICATION, "No expected artifacts");
        for (Artifact source : sources) {
            part(source.extension());
            if (!source.classifier().isEmpty()) part(source.classifier());
        }
    }

    boolean owns(Path relative, boolean directory) {
        if (relative.toString().isEmpty()) return true;
        Path coordinate = Path.of(group.replace('.', '/')).resolve(artifact);
        if (directory) {
            boolean versionDirectory = coordinate.equals(relative.getParent());
            if (versionDirectory) part(relative.getFileName().toString());
            return coordinate.startsWith(relative) || versionDirectory;
        }
        boolean versionFile = relative.getParent() != null
                && coordinate.equals(relative.getParent().getParent());
        String name = relative.getFileName().toString();
        String checksums = "(?:\\.(?:md5|sha1|sha256|sha512))?";
        boolean metadata = name.matches("maven-metadata\\.xml" + checksums);
        boolean payload = name.matches(Pattern.quote(artifact) + "-[^/\\\\]+\\.(?:jar|pom|module)" + checksums);
        return (coordinate.equals(relative.getParent()) || versionFile) && (metadata || versionFile && payload);
    }

    void verify(Path candidate, List<Artifact> sources) throws IOException {
        Path directory =
                candidate.resolve(group.replace('.', '/')).resolve(artifact).resolve(version);
        String published = publishedVersion(directory, sources);
        for (Artifact expected : sources) {
            String classifier = expected.classifier().isEmpty() ? "" : "-" + expected.classifier();
            Path file = directory.resolve(artifact + "-" + published + classifier + "." + expected.extension());
            if (!Files.isRegularFile(file, LinkOption.NOFOLLOW_LINKS)
                    || Files.mismatch(file, expected.source()) != -1) {
                throw failure(Reason.INVALID_PUBLICATION, "Missing or changed publication artifact: " + file);
            }
        }
    }

    private static Failure failure(Reason reason, String message) {
        return new Failure(reason, message, null);
    }

    private static String part(String value) {
        if (value.isBlank()
                || value.equals(".")
                || value.equals("..")
                || value.contains("/")
                || value.contains("\\")
                || value.contains(":")) {
            throw new IllegalArgumentException("Invalid Maven coordinate component");
        }
        return value;
    }

    private String publishedVersion(Path directory, List<Artifact> sources) throws IOException {
        if (!version.endsWith("-SNAPSHOT")) return version;
        try {
            var factory = DocumentBuilderFactory.newInstance();
            factory.setFeature(XMLConstants.FEATURE_SECURE_PROCESSING, true);
            factory.setFeature("http://apache.org/xml/features/disallow-doctype-decl", true);
            factory.setAttribute(XMLConstants.ACCESS_EXTERNAL_DTD, "");
            factory.setAttribute(XMLConstants.ACCESS_EXTERNAL_SCHEMA, "");
            factory.setExpandEntityReferences(false);
            factory.setNamespaceAware(true);
            var document = factory.newDocumentBuilder()
                    .parse(directory.resolve("maven-metadata.xml").toFile());
            for (String field : List.of("groupId", "artifactId", "version")) {
                var nodes = document.getElementsByTagNameNS("*", field);
                String expected = field.equals("groupId") ? group : field.equals("artifactId") ? artifact : version;
                if (nodes.getLength() != 1 || !nodes.item(0).getTextContent().equals(expected)) {
                    throw failure(Reason.INVALID_PUBLICATION, "Wrong Maven metadata coordinate");
                }
            }
            var values = document.getElementsByTagNameNS("*", "snapshotVersion");
            for (Artifact expected : sources) {
                int matches = 0;
                for (int index = 0; index < values.getLength(); ++index) {
                    Element entry = (Element) values.item(index);
                    var classifiers = entry.getElementsByTagNameNS("*", "classifier");
                    String classifier = classifiers.getLength() == 0
                            ? ""
                            : classifiers.item(0).getTextContent();
                    if (classifier.equals(expected.classifier())
                            && entry.getElementsByTagNameNS("*", "extension")
                                    .item(0)
                                    .getTextContent()
                                    .equals(expected.extension())) ++matches;
                }
                if (matches != 1)
                    throw failure(Reason.INVALID_PUBLICATION, "Missing or duplicate snapshot artifact metadata");
            }
            String selected = null;
            for (int index = 0; index < values.getLength(); ++index) {
                Element element = (Element) values.item(index);
                String value =
                        element.getElementsByTagNameNS("*", "value").item(0).getTextContent();
                if (selected != null && !selected.equals(value))
                    throw failure(Reason.INVALID_PUBLICATION, "Mixed snapshot generations");
                selected = value;
            }
            // Digits describe Maven's timestamp/build-number wire format, not a work budget.
            String prefix = version.substring(0, version.length() - "SNAPSHOT".length());
            if (selected == null || !selected.matches(Pattern.quote(prefix) + "[0-9]{8}\\.[0-9]{6}-[0-9]+")) {
                throw failure(Reason.INVALID_PUBLICATION, "Missing or invalid snapshot metadata");
            }
            return selected;
        } catch (IOException failure) {
            throw failure;
        } catch (Exception malformed) {
            throw new Failure(Reason.INVALID_PUBLICATION, "Invalid snapshot metadata", malformed);
        }
    }
}
