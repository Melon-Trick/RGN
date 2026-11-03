# Matériaux de validation

L’ancien laboratoire, ses exécutables et ses inscriptions CMake sont retirés
avec le moteur. Aucun test de navigation du nouveau produit n’est encore livré.

- [Fixtures](fixtures/README.md) : corpus et scènes à reprendre.
- [Rapports retenus](benchmarks/README.md) : preuves négatives et mesures historiques.
- `integrations/foxglove` et `integrations/json` : snapshots indépendants, hors build.

Les futurs contrats seront ciblés sur les composants définis ensemble, avec
trois à cinq catégories pertinentes par lot. Les anciens passages ne sont pas
des validations du nouveau kernel. Voir les [scopes courants](../tools/test/DEVELOPMENT.md)
et le [cahier des charges](../cahier_des_charges.md).
