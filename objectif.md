# Objectif RGN

## Tâche courante — Qualification du SDK sur six plateformes

U30 demande les produits C++, C et JNI sur Windows, Linux et macOS,
en x64 et ARM64. La validation s'exécute depuis les paquets installés
sans compiler le desktop Studio.

Préparer un paquet natif par couple système et architecture, avec
correspondance entre JVM et cible compilée. Garder les chemins locaux
x64 et isoler les arbres ARM64. Le format universel macOS ajouterait
un assemblage et un périmètre de contrôle des deux tranches à chaque
paquet. Les jobs natifs vérifient le chargement et les callbacks.
Un simple build croisé vérifie le format produit sans exécuter son ABI.
Sous Windows, préserver MinGW/GCC et ajouter la voie MSVC utilisée par
la matrice x64 et ARM64. Les paquets MSVC utilisent le runtime système.
[CMake, architecture macOS](https://cmake.org/cmake/help/latest/variable/CMAKE_OSX_ARCHITECTURES.html) ·
[Microsoft, outils C++ natifs](https://learn.microsoft.com/en-us/cpp/build/building-on-the-command-line?view=msvc-170) ·
[Oracle, chargement et résolution JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html) ·
[GitHub, runners par architecture](https://docs.github.com/en/actions/reference/runners/github-hosted-runners).

Fournir Clang 22 sur les runners de qualification pour la génération C.
Le Clang 18 proposé par Ubuntu 24.04 échoue au contrôle AST existant.
Le provisionnement garde ce contrôle et choisit des paquets binaires
propres à chaque runner, avec les sources et les limites détaillées dans
[la matrice native](docs/build.md#native-platform-matrix). La CI utilise
les binaires Intel de MacPorts puisque la formule Homebrew ne distribue
le binaire Sequoia que pour Apple Silicon. Les builds de production
restent indépendants de ce provisionnement CI.

Vérifier le consommateur C++ installé, le chemin C avec callbacks,
le paquet JNI en JVM native et les inventaires d'exports C et JNI.
Conserver le dossier de validation appartenant au couple testé pour
les reprises. Consigner le statut réel de chaque cible dans
[la matrice native](docs/build.md#native-platform-matrix).

Les trois produits x64 passent leurs contrôles locaux. Les quatre
exécutions restantes couvrent Windows ARM64, Linux ARM64 et macOS
sur les deux architectures. Le [run GitHub](https://github.com/Melon-Trick/RGN/actions/runs/44273190243)
a créé les six jobs, puis la facturation du compte a bloqué leur
démarrage. Rejouer la matrice dès que des runners natifs sont
disponibles et conserver la preuve par cible.
