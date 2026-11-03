# Socle Gradle/CMake — réalisation T03

## Contexte et décisions

L’utilisateur a approuvé l’organisation C++/Gradle puis demandé la reprise du
Studio de test. Ce premier lot rétablit le graphe de build sans restaurer l’ancien
moteur, créer de solveur factice ou sélectionner prématurément un binding.

- Gradle compose les produits ; CMake possède seul les sources/cibles natives.
  Le premier sous-projet est `rgn-kernel`. Java et Studio seront inclus avec
  leur premier contenu fonctionnel, sans projets vides. Sources S15/S16/S17.
- Un adaptateur natif commun vit dans `gradle/native.gradle.kts`. Il réutilise
  `CMAKE_COMMAND`, le générateur et le compilateur du cache ; les surcharges
  explicites servent à l’initialisation ou à une migration volontaire.
- C++20 est propagé par `RGN::Kernel`. À T03, la cible était une interface
  de build et de headers. [Depuis T06](kernel.md), elle compile la géométrie
  commune, sans encore livrer de navigation. Son consommateur
  utilise `std::span` sans demander lui-même le standard. Sources S18/S31/S32.
- L’identité privée initiale `0.1.0` appartient au projet CMake ; `version.h` est
  généré depuis cette unique déclaration. Aucun réglage de navigation n’est ajouté.
- Gradle 9.7.1 et JDK 25.0.1 étaient déjà installés. Le wrapper a été généré depuis
  cette distribution, avec SHA-256 officiel épinglé ; aucune seconde distribution
  n’a été téléchargée. Il s’agit d’outillage, pas d’une dépendance de production.
- Le code original nouveau sous `modules/` porte son avis de droits privé ;
  les licences historiques et tierces restent intactes. Une distribution future
  et ses conditions ne sont pas décidées par ce lot.

Les alternatives et la portée de l’accord sont dans
[l’architecture approuvée](architecture.md), les sources dans
[le dossier de recherche](research/refoundation_sources.md).

## Utilisation ciblée

```text
./gradlew :rgn-kernel:check
./gradlew check
```

Sous Windows, utiliser `gradlew.bat`. Le premier configure/build/test ne cherche
pas les compilateurs dans d’autres projets. Choisir si nécessaire les propriétés
`rgn.cmake`, `rgn.makeProgram`, `rgn.cxxCompiler`, `rgn.generator`, `rgn.jobs` et
`rgn.configuration` ; citer les arguments `-Prgn.…` dans PowerShell.
Après initialisation, les outils du cache sont réutilisés sans ces surcharges.
`rgn.ctest` et `rgn.python` peuvent sélectionner explicitement les outils associés.

Le SDK CMake se configure directement avec `cmake -S modules/rgn-kernel -B <arbre>`.
Une installation est explicite : `:rgn-kernel:installNative` requiert
`-Prgn.installPrefix=<destination possédée>`. Le package expose `RGN::Kernel`
via `find_package(RGNKernel CONFIG REQUIRED)` ; aucune récupération GitHub.

Pour les produits du dépôt, `rgn-kernel` expose aussi l’artifact Gradle
`nativePackage`, construit par `buildNative`. Il pointe vers le package CMake
exporté dans son arbre configuré : pas de SDK installé/copier entre produits.
Un consommateur CMake a été recompilé contre cet export sous Windows et retourne
la même identité. L’adaptateur expose les ports typés `nativeDirectory` et
`nativeDefinitions` ; les produits câblent leurs dépendances par artifacts.

## Ownership et échecs

Racine Gradle : `build/gradle/root`. Produit :
`build/gradle/products/rgn-kernel`, avec un cache natif distinct par OS.
`clean` ne supprime que ces sorties, jamais tout `build/`, un worktree ou un SDK
externe. Les échecs ne déclenchent aucune suppression ou copie de sources.
La configuration, la compilation et CTest partagent l’environnement runtime du
compilateur : nécessaire aux outils enfants et binaires MinGW sous Windows.
L'adaptateur conserve une seule entrée de chemin, y compris quand Windows
fournit `Path` au lieu de `PATH` ; [refus puis validation ciblée](kernel.md#validation-ciblée).

## Sélection ciblée des tests natifs

`rgn.testRegex` transmet une expression CTest au seul sous-projet demandé :
`./gradlew :rgn-kernel:check "-Prgn.testRegex=^rgn[.]kernel-build-contract$"`.
Sous Windows, utiliser `gradlew.bat` et citer l'argument complet. Le filtre ne
change pas le graphe de compilation ; il sélectionne les tests exécutés.
Une expression vide ou ne sélectionnant aucun test est refusée. Ne pas utiliser
un filtre de composant sur un `check` racine regroupant d'autres produits.

## Validation T03 — cinq catégories

1. Graphe Gradle à un sous-projet utile ; consommateur C++20 compilé et CTest
   réussi sous Windows/GCC 13.1 et Linux/GCC 13.3.
2. Package installé et consommateur CMake externe compilé/exécuté sur les deux OS,
   sans Gradle ni réglage manuel du standard C++ dans ce consommateur.
3. Même cache réutilisé sans propriétés de toolchain : Ninja annonce aucun travail.
4. Outil explicitement invalide refusé ; cache et binaire valides gardent leurs SHA.
5. Clean borné : sentinelle et package/consommateur hors propriétaires conservés ;
   les seuls dossiers de sortie possédés disparaissent et le build est restauré.

Le refus initial MinGW est retenu : le répertoire du compilateur manquait dans
l’environnement de la configuration/build. Le correctif propage le même contexte
aux trois étapes ; le cache refusé a été réutilisé. Un premier lancement PowerShell
avait aussi découpé une propriété non citée, avant toute compilation native.

Les journaux et identités des sources sont conservés dans
[l’archive de preuves](evidence/build-foundation.zip). Le relevé local après les
premiers essais comptait moins de 1 Mo d’objets/caches kernel et environ 0,5 Mo
de validation avant installation Linux ; ce n’est pas un plafond de produit.

## Limites

Ce lot ne livre aucune recherche, mouvement, avoidance, ABI C, Java ou Studio.
Il ne qualifie ni la mémoire d’un futur solveur ni ses performances. Le cache
de configuration Gradle et les plateformes non exécutées ne sont pas qualifiés.
La CI est câblée pour ce même contrat ; son existence ne prouve pas son passage.
