# Objectif RGN

## Tâche courante — Isoler Studio comme outil de développement

L'utilisateur demande de déplacer Studio dans `tools/` et de qualifier
le SDK et les bindings sur les six couples Windows, Linux et macOS en
x64 et ARM64. L'interface Studio garde son périmètre de test interne.

Déplacer Studio dans `tools/studio` et garder son sous-projet Gradle
explicite. Les tâches racine du produit retirent la dépendance au
desktop. Les bancs natifs conservent leurs fixtures sans compiler
Sokol ou ImGui. Les lanceurs construisent la seule cible desktop.
L'alternative d'un projet séparé du graphe Gradle demanderait un SDK
installé intermédiaire à chaque modification. Réutiliser les arbres
existants en libérant la seule entrée CMake de source lorsque le
cache désigne exactement l'ancien emplacement. Un nouvel arbre
dupliquerait les binaires et leurs objets.
[Gradle, sous-projets](https://docs.gradle.org/current/userguide/multi_project_builds.html) ·
[CMake, activation des tests](https://cmake.org/cmake/help/latest/module/CTest.html) ·
[CMake, configuration et cache](https://cmake.org/cmake/help/latest/manual/cmake.1.html).

Vérifier le démarrage du desktop, ses contrats ciblés, les fixtures
partagées du noyau et les tâches racine sans dépendance à Studio.
