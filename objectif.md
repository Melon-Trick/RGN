# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T68 — Qualifier un paquet local du binding Java x64

### Contexte et exigences

U18 et U21 demandent une intégration vérifiable et un binding généré
sur le noyau unifié. Les [bancs Ground et Volume](docs/build.md#java-volume-execution)
utilisent actuellement le JAR de la plateforme et la bibliothèque du
répertoire de build. Un consommateur local doit pouvoir les obtenir et
les utiliser ensemble depuis un emplacement explicite. La phase de
refonte reste hors publication.

### P01 — Auditer le chargement et fermer le paquet local

Conserver le chargement explicite de la bibliothèque et les layouts
générés propres à la plateforme. Étudier un paquet Gradle local
opt-in, comprenant le JAR, la bibliothèque et les notices applicables.
Distinguer les bibliothèques système et les dépendances privées
avant de décider leur mode de livraison. L'import Windows actuel
requiert libstdc++, libgcc_s_seh et libwinpthread, en plus des DLL
système. L'ELF Linux dépend de libstdc++, libgcc_s et du runtime
GNU/Linux. Vérifier les versions de symboles et la recherche effective.

Un JAR auto-extractible introduirait des écritures implicites et une
politique de rétention en production. Le chargement par chemin
permet au consommateur de placer le paquet lui-même. Windows résout
aussi les dépendances de la DLL, même quand la DLL principale a
un chemin absolu. Comparer le lien statique du runtime et des
dépendances dynamiques explicites selon leur coût et leur provenance.
[Gradle, archives et fichiers](https://docs.gradle.org/current/userguide/working_with_files.html) ·
[Oracle, System.load](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/System.html#load(java.lang.String)) ·
[Microsoft, recherche de DLL](https://learn.microsoft.com/en-us/windows/win32/dlls/dynamic-link-library-search-order)

### P02 — Un répertoire installé et un runtime Windows lié statiquement

Qualifier un répertoire local opt-in par plateforme. Gradle place
le JAR dans son sous-répertoire ; CMake installe la bibliothèque
sans les symboles de débogage, les notices et le mode d'emploi.
Les binaires du build restent disponibles pour le profilage.
Le répertoire fixe est réutilisé et son nettoyage est ciblé.
Une archive supplémentaire créerait une seconde copie locale.

Sur MinGW/GNU, lier statiquement les runtimes C++ et threads dans
la DLL du transport. La frontière C ne transfère ni objet C++
ni allocation à libérer dans le JVM. Vérifier les imports obtenus
et fournir les notices de la toolchain utilisée. Une installation
des DLL dynamiques privées demanderait à l'hôte de contrôler leur
recherche et de séparer les versions. Sous Linux, conserver les
bibliothèques système du runtime GNU. Le binaire Debug audité
requiert GLIBC_2.35, GLIBCXX_3.4.29, CXXABI_1.3.9 et GCC_3.4.
[GCC, options de liaison](https://gcc.gnu.org/onlinedocs/gcc/Link-Options.html) ·
[CMake, installation et composants](https://cmake.org/cmake/help/latest/command/install.html) ·
[Microsoft, dépendances de DLL](https://learn.microsoft.com/en-us/windows/win32/dlls/dynamic-link-library-search-order) ·
[FSF, exception des bibliothèques GCC](https://www.gnu.org/licenses/gcc-exception-3.1.html)

### Critères de fin

1. Produire un paquet local par plateforme à partir des sorties
   existantes, avec les notices et prérequis vérifiés.
2. Utiliser le paquet depuis un consommateur Java 25 séparé du build,
   en validant Ground et Volume sur Windows et Linux x64.
3. Exercer les échecs de chemin, de plateforme ou de dépendance
   selon le contrat retenu, avec des diagnostics exploitables.
4. Vérifier que la création et le nettoyage restent bornés aux
   sorties opt-in du module, et documenter taille et limitations.

### Prochaine action

Relever les ABI minimales et les licences des dépendances natives,
puis comparer les options de livraison dans le module Gradle actuel.
