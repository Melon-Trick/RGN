# Masques Ground et hiérarchie — 11 septembre 2026

61 diagnostics `bugprone-signed-bitwise` corrigés sans nouvelle suppression.
Le scan Clang-tidy 23 conserve les règles et exclusions du runner : **269 unités
first-party, 251 propres, 18 en échec, 33 diagnostics uniques restants**.
Le nouveau test retrouve uniquement l'alerte préexistante du constructeur
`btsGroundBuildContext`. LINT-002 reste ouvert.

## Changement

Les conversions précèdent les masques et décalages, notamment pour les champs
de bits et les octets que C++ promeut en `int`. Les signatures, types stockés,
identifiants de sérialisation, positions des bits et valeurs des statuts restent
identiques. L'index arithmétique des directions utilise une multiplication.

La hiérarchie partage son calcul d'indice local XYZ entre reconstruction et mise
à jour : un bit par axe pour les octants, deux pour les feuilles de 64 voxels.
Ce helper privé n'ajoute aucune allocation et conserve l'ordre des bits.

## Vérification

- Windows ARM64 Release : **86/86 tests natifs, 21/21 benchmarks**.
- Ubuntu WSL ARM64 Debug / GCC : **86/86 tests natifs, 20/21 benchmarks**.
  `ground-streaming` dépasse le plafond de temps inchangé : **1 332,53 ms pour
  32 recherches, maximum 320 ms**. PERF-001 reste ouvert ; une campagne Release
  séparée est nécessaire pour évaluer les performances WSL.
- Les **168 métriques hors temps** des 21 benchmarks Windows sont identiques
  au commit `116eed67`. Aucun seuil ni baseline de benchmark n'a changé.
- Les captures des trois corpus Recast externes sont identiques : **54 cas,
  3 346 668 identifiants de spans**. Les 1 770 472 composantes vectorielles et
  les 20 000 points d'échantillonnage gardent aussi exactement les mêmes octets.
- Le nouveau contrat passe sur le code précédent et le code corrigé sous UBSan :
  **131 072 modifications de polygones, 16 384 connexions, 630 états de hiérarchie**.
  À chaque état, reconstruction et mise à jour sont comparées à un décompte brut
  des voxels. Le remplissage puis l'effacement d'un volume 9 × 7 × 5 traversent
  les frontières des feuilles et les quatre niveaux d'octants ; les coordonnées
  de mutation sont dupliquées pour vérifier leur déduplication.
- SDK Java `check nativeTest`, **78 tests common et 31 intégrations natives** passent.
- Quatre images automatiquement régénérées ; la vue 3D a été inspectée.
- Contrôle de duplication complet : neuf tests d'outils, Tree-sitter, couverture
  libclang des 88 fichiers signalés, douze scans CPD et jscpd historique.
  Deux groupes ont disparu (indice hiérarchique partagé et getter converti),
  leurs décisions obsolètes sont retirées ; **963 décisions restent**, sans
  nouveau candidat à approuver ni changement des seuils.

GCC a demandé une borne explicite de 24 bits dans la nouvelle fixture ; celle-ci
a été corrigée avant la validation finale. Les scans de duplication commencés
avant les dernières modifications de ce test ont été rejetés par le contrôle
de fraîcheur, puis régénérés sur les sources finales.

[Inventaire et empreintes](validation.json) · [168 métriques comparées](benchmark-results.json)

## Rejouer

```sh
cmake --preset native-dev
cmake --build build/native-dev --parallel 6
ctest --test-dir build/native-dev -E benchmark-contract --output-on-failure --parallel 4
ctest --test-dir build/native-dev -R benchmark-contract --output-on-failure --parallel 1
bash tools/lint/run_reviewed_duplication_audit.sh build/packed-masks-audit
```

Sous Windows, utiliser le build isolé `build/Windows/native-dev`.
Le contrat complémentaire est `beyond-the-stars.packed-masks`.
La génération visuelle est le test `beyond-the-stars.ground-obstacle-images` ;
ses PNG sont dans `build/Windows/native-dev/visual-evidence/Release/`.
Copie de ce lot : `build/Windows/packed-masks-visual-review/`.

La mesure de temps unique de ce lot ne permet pas de conclure à une amélioration
de vitesse ; d'autres vérifications tournaient simultanément. Les intégrations
utilisent des observations simulées. La CI hébergée n'a pas été exécutée ici.
La revue de duplication porte sur le périmètre déclaré, sans revendiquer un zéro global.
