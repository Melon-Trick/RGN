# Données de reprise

Fixtures géométriques et observations conservées sans l’ancienne implémentation.
Elles ne qualifient pas un nouveau produit.

- Les maillages `recast-v1.6.0` viennent des [scènes de démonstration amont](https://github.com/recastnavigation/recastnavigation/tree/v1.6.0/RecastDemo/Bin/Meshes).
  `manifest.json` contient les chemins et SHA-256 ; `License.txt` est conservé.
  Les OBJ, leurs fins de ligne et espaces restent inchangés. Les anciennes captures
  utilisaient une conversion Y-up vers Z-up avec inversion du winding ; cela
  décrit leur ancien importeur, pas une convention imposée au futur kernel.
- `legacy-java` conserve les six CSV partagés, sans bindings ni algorithmes Java.
- `legacy-lab` conserve les scènes de l’ancien laboratoire physique.
- `legacy-benchmarks` conserve les catalogues et leur schéma de scénario.
- `legacy-studio` conserve les scènes JSON et les fixtures de l'ancien éditeur,
  à l'identique. Elles utilisent son schéma historique et servent d'entrées de
  portage. Leur provenance est la révision Git `f91aedddd`.

Les nouveaux contrats de test seront écrits pour les interfaces choisies ensemble.
Ne pas reproduire les anciens budgets/défauts à partir de ces seules fixtures.
Les guides de validation de l’ancien moteur sont retirés ; leurs explications
restent dans Git à `4cef97cbc`. Les données et les images restent conservées.
Voir [l'ancien cahier des charges](https://github.com/Melon-Trick/RGN/blob/add744c82935bff27a5f5852b4f323439969cd96/cahier_des_charges.md).
