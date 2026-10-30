# Rétention de la vérification Maven — 30 octobre 2026

ARCH-001/PUB-001. Référence source `6a5877f0`, checkout partagé Windows/Ubuntu,
JDK25 et wrapper Gradle9.7.1 existants. Unité limitée au writer de vérification ;
aucun changement SDK, ABI, algorithme, défaut ou budget de navigation.

## Défaut et contrat

L’ancien dépôt ajoutait un jeu horodaté à chaque publication SNAPSHOT ; sa
vérification par suffixes pouvait accepter un artefact d’une tentative précédente.
Les inventaires avant/après gardent notamment les anciens dépôts Windows
(3835 fichiers/1343709203 octets) et Linux (2835/994073314) intacts. Ils ne sont
pas adoptés ni supprimés par le nouveau writer : ce correctif borne ses futures
sorties, il ne constitue pas un nettoyage général de `build/`.

Le conteneur est choisi par `-Prgn.java.verificationDir`, sinon
`<build Java>/verification-publication`. Un résultat validé et un candidat sont
retenus ; `previous` est un état transitoire de renommage/récupération. La nouvelle
invocation explicite remplace le candidat précédent, même échoué : l’archiver
avant reprise si son diagnostic reste utile. Aucun retry implicite. La taille
des artefacts reste celle du SDK produit, sans plafond numérique ajouté.

## Propriétaires et revue SOLID

`PublicationRepository` expose préparation, commit, fermeture, causes typées et
visibilité UNPUBLISHED/PUBLISHED/UNKNOWN. `LocalPublicationRepository` possède
verrou, chemins, récupération et retrait. Son port de renommage impose une
opération atomique entre répertoires frères ; une exception peut suivre une
mutation effective. Les chemins observés décident alors de la restauration ;
une erreur de retrait après publication conserve le fait PUBLISHED.
`MavenPublicationLayout` ne fait que lire/vérifier le format et comparer les cinq
payloads courants. `VerificationPublicationService` suit la durée de vie Gradle ;
le script Java compose cette implémentation pour le seul dépôt `verification`.
Les autres publishers et MavenLocal ne sont pas raccordés à ce propriétaire.

La substitution de renommage couvre les échecs avant et après mutation ; les
contrats réels de stockage vérifient ouverture/fermeture, concurrence et reprise.
Les candidats restent privés jusqu’à validation puis renommage. Aucun bus,
service ou autorité de navigation parallèle. Le registre JVM ne conserve que
les propriétaires actifs et est retiré à la fermeture. Aucun gain CPU revendiqué.
Le tri de retrait du répertoire coûte O(n log n) et O(n) mémoire pour n entrées ;
il évite seulement l’accumulation de générations, sans changer cet algorithme.

## Cinq catégories qualifiées

| Catégorie | Contrôle conservé |
| --- | --- |
| Rétention et cycle | Répétitions SNAPSHOT et release, ordre d’appel, candidat remplacé uniquement à l’invocation explicite ; trois publications Gradle réelles par OS, toujours37 fichiers. |
| Validation courante | Candidat incomplet/corrompu, mauvaises coordonnées, génération mixte, métadonnées manquantes et DTD refusés ; cinq payloads comparés octet pour octet aux sorties Gradle. |
| Mutation et reprise | Refus avant renommage, erreurs après parking/après publication, reprise interrompue, vrai refus de retrait par permissions et récupération suivante ; visibilité du résultat conservée. |
| Ownership et concurrence | Racine étrangère/fichier inconnu refusés ; concurrent JVM puis vraie JVM enfant, lien Linux et jonction Windows ; données étrangères intactes. |
| Consommateurs Gradle | Défaut et emplacement choisi avec espaces passent ; racine étrangère et redirection du dépôt refusées avant publisher ; jonction Windows refusée. Classes/JAR et anciens dépôts inchangés. |

Les comptes finaux sont dans [metrics.json](metrics.json) :44 contrôles Windows/45 Linux,
un seul module Python
via `tools/test/development.py --scope tools --python-test test_publication_storage.py`
avec chemins explicites `buildSrc`, `modules/rgn-java/build.gradle.kts` et
`tools/test/test_publication_storage.py`. Celui-ci invoque uniquement
`:buildSrc:publicationContractTest`. Aucune campagne Native/FFM/Studio/CBS.
Les essais réels utilisent les builds/cache Java déjà configurés par OS,
`:rgn-java:verifyPublication`, `rgn.java.buildDir` et `--project-cache-dir` explicites.
Les commandes et sorties complètes sont dans l’archive.

Trois publications initiales par OS restent à37 fichiers chacune :8858933 octets
Windows/8851541 Linux. Les1159 classes et les trois JAR par OS sont identiques
avant/après ; dépôts historiques intacts. Les deux fichiers temporaires du
publisher Windows sont nommés et remplacés (331/1419 octets à l’observation),
sans nouvelle série horodatée dans son `tmp/`.

## Diagnostics originaux et limites

L’essai Linux initial détecte la perte d’exclusion interprocessus après fermeture
d’un concurrent local refusé : le second canal relâchait les verrous POSIX du
premier. L’exclusion JVM précède maintenant toute ouverture d’un second canal.
Cette dépendance est documentée par [Java FileLock](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/nio/channels/FileLock.html) ;
les verrous système restent coopératifs et nécessitent un canal propriétaire unique.
Le contrat suppose un système de fichiers local compatible et aucune mutation
externe dans le conteneur. Pas de qualification réseau, crash disque/power loss,
ensemble arbitraire de plugins Gradle ou exhaustivité des fautes I/O.

L’échec Windows initial du wrapper était une lecture CRLF du compteur, corrigée
sans changer les assertions métier. Le premier driver Windows s’arrêtait au
nettoyage de sa jonction par PowerShell5 : ses cinq résultats restent conservés,
jonction seule retirée avec PowerShell7 et empreintes revérifiées sans retry du
publisher. Le driver corrigé est ensuite passé intégralement. Les essais de
configuration du formatter hors module échoués restent dans l’archive ; le
formatter Palantir existant a finalement traité les seules cinq nouvelles classes
par copie temporaire interne, retirée après copie retour. Garde des imports limité
à ces cinq fichiers passant. Ces diagnostics ne sont pas comptés comme passes.

[Entrées qualifiées](inputs.json), [archive et empreintes](archive.json),
[preuves compactées](evidence.tar.xz). La rétention `contracts-*` du garde headless
reste le prochain lot distinct. ARCH-001/PUB-001 et l’objectif général restent
ouverts ; compteur128/222,11 tickets actifs. Aucun résultat global déduit.

Références de format : [Gradle Maven Publish](https://docs.gradle.org/current/userguide/publishing_maven.html),
[layout Maven](https://maven.apache.org/repository/layout.html) et
[modèle des métadonnées](https://svn.apache.org/repos/infra/websites/production/maven-repository-metadata/repository-metadata.html).
