# Configuration fluide — ARCH-002 — 15 septembre 2026

Base : `e7590150`. C++20 et Java 25, Windows ARM64 Release/LLVM-MinGW,
Ubuntu ARM64 Release/GCC sous WSL. [Résumé et commandes](summary.json),
[JUnit, builds, Java et audit complet](evidence.zip).

Les points d'entrée prennent un callback de configuration local. À son retour,
l'opération existante valide et publie : agents, Ground/Surface/Volume, streams
Ground, connexions et enveloppes physiques. Pas de méthode terminale obligatoire.
La vue Java `NavigationLinkSetup` n'expose même pas `build`/`add` ; le builder
historique reste compatible. Aucun layout C ABI ni algorithme de navigation modifié.

Validation :

- 85/85 contrats natifs Windows et 85/85 Linux, tous reconstruits ; les anciens
  tests et les cas externes Recast restent actifs.
- 108 comparaisons par hôte entre façades directe et callback : trois terrains,
  deux sens, relief original et relevé de 0,125 m. 96 routes identiques point par
  point et en coût/longueur, 12 refus identiques.
- Nouveau contrat aussi compilé/exécuté dans le SDK Linux minimal sans Ground.
- Suite Java FFM/ABI complète contre la bibliothèque Linux reconstruite, avec
  compilation `-Xlint:all -Werror`. Tests des exceptions avant publication,
  snapshots indépendants, champs invalides, endpoints requis, collisions guidées
  refusées et conservation des identités de publication.
- Gradle `spotlessApply check verifyPublication` : succès, 15 tâches exécutées.
  Javadoc et architecture inclus ; ce résumé conserve le verdict observé, les
  journaux FFM complets sont dans l'archive.
- Clang-tidy : aucune alerte sur la façade, ses nouveaux headers et le test.
  Les diagnostics initiaux d'inclusions/exceptions de test sont conservés.
- Audit : 812 fichiers, couverture compilateur 96/96, 12 passes CPD au seuil
  inchangé. 29 groupes examinés (setters, mappings typés, oracles), 11 identités
  obsolètes retirées, 894 décisions vérifiées. jscpd : 601 fichiers, zéro clone
  à 12 lignes/100 tokens. Cela ne prouve pas une absence universelle de duplication.

Les snapshots collision sont synchrones et empruntés. C++ refuse leurs temporaires
à la compilation. La validation guidée couvre le modèle de collision fourni ;
la dynamique, les contacts et l'exécution physique restent au moteur hôte.
Les trois échecs historiques de l'éditeur ARM64 restent ouverts et ne sont pas
inclus dans les 85 tests de `native/tests`. Aucune amélioration de performance
ou validation macOS n'est revendiquée.
