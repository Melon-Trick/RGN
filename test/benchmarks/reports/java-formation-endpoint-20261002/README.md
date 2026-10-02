# Place de formation Java — 2 octobre 2026

Le test Java d’actions passait la destination demandée à la formation. Ground
projette cette destination sur sa surface capturée ; la place stricte ne doit
pas ajouter cet écart de projection à la tolérance d’arrivée du contrôleur.
Le consommateur Studio du corpus Recast appliquait déjà ce contrat.

La reproduction Linux refuse la place `(2, 0, 0)` : le terminal prévu est
`(1.86083, -0.191363, 0.1)`, soit plus de 0,25 m de cette place. La formation
retourne `noPath`, comme attendu par son contrôle strict ; la navigation ordinaire
vers le point projeté réussit. Le test utilise désormais l’extrémité obtenue depuis
le plan natif, ferme ses captures et conserve les assertions de publication et
d’exception du prédicteur. Aucun algorithme, tolérance ni budget modifié.

[Reproduction et validation](evidence.zip) : avant, suite Java FFM refusée ; après,
scope `identity-boundaries` via `tools/test/development.py`, **12/12** contrats
CTest, outillage (119 exécutés, trois ignorés), toute la suite Java FFM et
Gradle check/Javadoc/format/publication passent sous Clang 22/JDK 25 Linux.
Windows JDK 25 : check/build/publication locale passent également.

Les trois replays Studio refusés dans la campagne native complète restent ouverts ;
ce correctif de consommateur ne qualifie ni les mouvements externes ni la physique
hôte. [État de la migration](../rgn-identity-20261002/README.md).
