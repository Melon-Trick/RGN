# Admission des départs — EDIT-001, 14 septembre 2026

Base : `47b6bd40`, Linux x86_64/WSL GCC Release et Windows x64 MinGW Release.

## Défaut et correction

Les dimensions arrivaient déjà au bake Ground (maximum des acteurs actifs),
aux requêtes/plans et aux formes ORCA/Jolt. Le défaut reproduit est distinct :
l'audit initial détectait un corps en chevauchement, mais la session restait
exécutable et son statut pouvait afficher « Prêt ».

`Runner::resetReport` refuse maintenant l'exécution après audit des poses
projetées, des acteurs immobiles et des paires actives. Un état non fini ou une
erreur d'audit refuse également l'admission. Aucun pas, déplacement ou image
supplémentaire n'est publié. Reset réexécute l'admission ; modifier la scène
impose sa reconstruction. L'option d'interface « Pause au premier échec » ne
peut pas contourner ce verrou. Les poses invalides restent visibles/exportables.

## Preuves retenues

- `red.log` : le nouveau contrat échoue avant correction sur
  `overlapping starts must refuse the first step`.
- `linux.log`, `windows.log` : contrats corporels, plafonds, capsule/boîte,
  plusieurs gabarits, Ground/Volume, acteur désactivé, reset et undo passent.
  Les tests de capacités utilisent maintenant deux départs distincts au lieu
  de superposer leurs acteurs ; leurs assertions de droits restent conservées.
- `ctest.log` : 4/4 suites éditeur, interactions et dépendances comprises.
- `contracts.log` : contrats étendus, programmes, croisements, objets,
  Volume et terrain sculpté dans les deux sens passent.
- `ceiling-start.png` : capture native Linux inspectée après une demande de
  10 pas ; boîte orange, terrain/plafond gris, message de refus et temps nul.
  Axes isotropes, vue d'ensemble ; le bilan est la preuve lisible de l'admission.
- `reports.tar.gz` : rapports natifs Linux, y compris les 32 cas Recast
  (8 paires × original/édition × deux sens), actions et régressions de départ.
  28/32 plans exécutables, 4/32 arrivées sans échec ; les autres échecs sont
  conservés et ne deviennent pas des succès physiques.

Rejeu (build configuré avec Ground, avoidance et éditeur) :

```sh
cmake --build build/rerun-removal --target beyond-the-stars.editor-report-tests beyond-the-stars.editor-tests
build/rerun-removal/tools/editor/beyond-the-stars.editor-report-tests test/fixtures/recast-v1.6.0/dungeon.obj /tmp/editor-start-replay
ctest --test-dir build/rerun-removal -R editor- --output-on-failure
build/rerun-removal/tools/editor/beyond-the-stars.editor-tests test/fixtures/recast-v1.6.0/dungeon.obj tools/editor/tests/fixtures/codec-roundtrip.btscase /tmp/editor-start-contracts
xvfb-run -a build/rerun-removal/tools/editor/beyond-the-stars.editor /tmp/editor-start-replay/ceiling-start-box.json --steps 10 --view navigation --capture /tmp/editor-start.ppm
```

## Limites

Il s'agit d'un refus de départ, pas d'une recherche automatique de pose libre.
La scène exacte de la capture utilisateur n'est pas fournie en JSON : sa cause
géométrique précise n'est donc pas attribuée à cette reproduction.
Le contrôle Jolt porte sur les triangles source : il ne prouve pas l'absence
de confinement intégral dans un solide fermé sans intersection de ses faces.
Les collisions en cours de parcours, notamment la colline historique, restent
détectées. Aucun solveur dynamique ni correction du support natif n'est ajouté ;
aucune conclusion de performance. EDIT-001 reste partiel.
