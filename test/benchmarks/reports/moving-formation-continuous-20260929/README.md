# PLAN-001 — Formation continue sur Recast Dungeon, 29 septembre 2026

Les huit exécutions du test permanent `tools/editor/tests/moving_formation_corpus_tests.cpp`
passent dans la sonde isolée, liée aux archives natives et Studio cohérentes identifiées
par `sources.json`. Ce résultat précède leur exécution dans le CTest partagé.
Aucune production n'est modifiée par ce lot de preuve.

## Cas et assertions

La pièce est fixée au centre `(-0.1152159348, -19.7912731171, 10.1972951889)` du
véritable `test/fixtures/recast-v1.6.0/dungeon.obj`. Le test ne cherche plus une autre
pièce en cas de refus. Il conserve les triangles importés. Les quatre variantes sont
Ground/Volume × original/édité, chacune exécutée dans les deux sens après sauvegarde,
relecture de scène et reconstruction complète.

Deux membres de rayon 0,15 m et hauteur 0,30 m partent au repos. Leurs vitesses
maximales distinctes sont 2,5 et 1,5 m/s ; accélération 8 m/s², décélération 12 m/s²,
jerk 64 m/s³. L'horloge commune est `float(1/60)` s. La famille est cinématique à
translation latérale ; elle n'exécute ni modèle dynamique ni action hôte.

- La courbe libre possède neuf guides et garde une ligne de 1,8 m entre centres,
  soit 2,1 m de largeur corporelle. Le test contrôle cette forme à chaque pas, pas
  seulement les points d'arrivée. La vitesse intérieure doit rester supérieure à
  0,05 m/s entre 12,5 % et 87,5 % de progression longitudinale.
- L'édition ajoute deux boîtes de dimensions `(1, 2.4, 2)` laissant une ouverture
  physique de 1,6 m. Le guide édité est droit et centré. Le terrain doit produire
  une restriction mesurée, puis une réexpansion. Les positions réellement appliquées
  doivent former une colonne (largeur corporelle 0,30 m, écart longitudinal 1,80 m),
  franchir l'ouverture avec le rayon de chaque membre et retrouver la ligne finale.
- Chaque position et horloge appliquées sont exactement celles de la prévision commune.
  Les vitesses et accélérations stockées décrivent les différences des positions appliquées ;
  les normes de vitesse, accélération et jerk sont testées sans marge supplémentaire.
  L'accélération est ici contrôlée contre `min(accélération, décélération) = 8`.
- Une minimisation analytique indépendante de la distance entre les segments simultanés
  vérifie la séparation entre membres. Le runner exécute aussi son audit de corps Jolt
  contre le terrain importé et les autres membres ; les rapports doivent comporter des
  contrôles de corps et aucun échec. Tous les membres arrivent au repos exact.

L'évitement démontré correspond aux trajectoires synchronisées, au support de terrain
retenu, aux réservations et aux audits de chaque pas. Ce test n'exerce pas une correction
ORCA locale ni l'arrivée imprévue d'un tiers mobile. La tolérance géométrique de 0,1 mm
porte seulement sur la forme demandée et l'ouverture reconstruite en coordonnées float ;
les limites v/a/j et les certificats de sécurité ne sont pas relâchés.

## Budgets et résultats

Caps explicites : mémoire retenue de routage 64 Mio, 1 000 000 contrôles,
1 024 guides, 60 000 pas de préparation, 250 000 points, 12 reprises de retiming
au facteur 0,65. Sonde latérale 3 m, résolution 0,01 m, anticipation 2 m,
maintien final 1 s, aucun départ retardé. Le test impose une arrivée en moins de
60 secondes simulées. Ce plafond de scénario ne constitue pas une preuve de performance.

| Variante (deux domaines) | Aller | Retour | Contrôles max. | Pas de préparation max. | Octets retenus après préparation |
|---|---:|---:|---:|---:|---:|
| Courbe originale | 8,883 s | 8,883 s | 1 824 | 533 | 76 688 |
| Passage édité | 31,950 s | 49,083 s | 10 549 | 7 457 | 339 920 |

Les compteurs de préparation incluent les essais abandonnés de retiming ; ils ne sont
pas le nombre de pas finalement rejoués. Les octets sont l'occupation retenue observée,
ni le pic total du processus ni une couverture de toutes ses allocations.

Les maxima des huit traces sont 1,448 m/s, 7,238 m/s² et 58,153 m/s³. La distance
balayée minimale entre centres est 1,27279 m, contre 0,30 m nécessaire pour ces rayons.
Les sondes natives trouvent au minimum 1,51328 m en Ground et 1,29766 m en Volume
au passage édité ; elles mesurent le support propre au domaine, et non la largeur brute
entre boîtes. `metrics.json` conserve les valeurs par exécution.

## Preuves et reproduction

`*-report.json.gz` contient les scènes, la géométrie source, les audits, les quotas et
les cadres de formation. `*.json.gz` conserve aussi les scènes rechargeables seules.
`*.csv.gz` contient les positions et mesures de chaque membre à chaque pas.
La colonne `separation` donne la distance balayée minimale entre centres pendant le pas,
`body_width` l'étendue latérale des deux corps, et `longitudinal_span` l'écart des centres
dans l'axe de progression. Les images sont produites uniquement à partir de ces sorties
natives ; aucune trajectoire n'est simulée par le renderer. Les deux images ont été inspectées.

```powershell
python tools/visualization/render_moving_formations.py test/benchmarks/reports/moving-formation-continuous-20260929 ground.png --domain ground
python tools/visualization/render_moving_formations.py test/benchmarks/reports/moving-formation-continuous-20260929 volume.png --domain volume
```

![Ground](ground.png)
![Volume](volume.png)

Traits pleins : aller ; pointillés : retour. En haut, couleurs des deux membres et
segments violets entre eux, avec les sondes de largeur grises. En bas, bleu : largeur
corporelle réellement appliquée ; violet : écart longitudinal entre centres.

## Limites conservées

Le retiming global du passage édité est conservateur, notamment au retour (49,08 s).
Aucun gain temporel ni fluidité générale n'est revendiqué. La preuve porte sur deux
membres dans cette pièce, pas sur un grand groupe ou toutes les régions du mesh.
Les trois dimensions sont auditées, mais le guide Volume reste horizontal.

`exploratory-curved-bottleneck-refusals.csv` conserve les refus de l'ancien essai de
guide courbe dans le goulot. Le guide droit positif ne démontre pas la correction de
ce défaut géométrique. `exploratory-room-selection.csv` conserve l'origine du choix
initial de pièce ; ce processus exploratoire ne fait plus partie du test permanent.
Les interruptions, changements de monde après admission et obligations C/Java relèvent
des contrats dédiés et ne sont pas validés à nouveau par ces huit exécutions.
