# PLAN-001 — formations physiques : capacités et régression de guidage

Preuves natives du 29 septembre 2026, sur la pièce fixe Recast Dungeon et ses véritables
triangles. La géométrie importée reste présente dans les scènes modifiées. Aucun mouvement
n’est simulé par les scripts Python ; les figures utilisent les positions et états appliqués
par les tests C++. Les données volumineuses sont conservées dans `native-traces.tar.xz`, après décompression
des gzip individuels pour mutualiser la compression. Les 58 entrées ont été relues et
vérifiées contre les SHA-256 de `trace-manifest.json` avant suppression des copies gzip.

## Validation

Le coordinateur a exécuté la campagne commune de 308 tests : 303 passent, dont les cinq
cibles de ce lot et les replays décrits ici. Les cinq autres échecs sont quatre lancements GPU
avec chemin d’environnement incorrect et une garde de fixture, suivis séparément par le
coordinateur. Cette preuve ne qualifie donc pas toute la campagne comme verte.

Les traces de ce dossier proviennent aussi du probe isolé conservé `isolated_probe.py` :
flags CMake réels, objet de guidage remplacé explicitement, archives natives/Studio/Jolt
cohérentes du checkpoint. Les hashes initiaux figurent dans `sources.json` ; `sources-after-review.json` décrit la
normalisation des axes et les libellés/couleurs relus. Les traces des cadres unitaires
ne changent pas avec cette correction ciblée. Les objets
et exécutables restent sous `build/plan-team/formation-groups/final-validation`.

- Corpus deux membres : **12/12**, Ground/Volume, original/édité droit/édité courbe, aller/retour.
- Grille physique compatible : **8/8**, 8 ou 16 membres, Ground/Volume, aller/retour.
- Tiers réellement mobile : **2/2**, Ground et Volume, 773 ticks globaux chacun.
- Enveloppe générée : 4 050 projections initialement ; extension à 6 750 avec axes valides
  non unitaires. `non-unit-frame` garde le FAIL avant et le PASS après normalisation.

## Ce qui est effectivement vérifié

Les capsules ont rayon 0,15 m et hauteur 0,30 m. Un membre a un plafond de vitesse de
2,5 m/s, les autres de 1,5 m/s. Chaque tick utilise dt=1/60 s. Les tests vérifient la position
et l’horloge exactement contre la prévision, les dérivées d’état appliquées et les plafonds
vitesse/accélération/jerk du profil, les balayages entre toutes les paires et les collisions
contre la géométrie source via Jolt. L’arrivée impose vitesse et accélération exactement nulles.

Les quotas restent 64 MiB, un million de vérifications, 60 000 pas et 250 000 points.
Aucun refus ne déclenche une diminution de corps ou une augmentation de ces limites.
Les scènes sont sauvegardées puis rechargées avant la préparation qui produit les replays.

Le corpus deux membres mesure la déformation réellement exécutée : largeur corps inclus
2,10 m → 0,30 m → 2,10 m à travers une ouverture physique de 1,60 m. Le départ peut inclure
un assemblage physique explicite, terminé au repos avant la progression commune. Les
identités de pistes et les slots finaux restent fixes. La courbe libre garde une vitesse
intérieure positive ; le temps total n’est pas utilisé seul comme preuve de continuité.

La grille de 8/16 membres traverse une ouverture de **2,20 m** en **10,333 s**. Elle garde
exactement deux colonnes : largeur réelle 0,80 m Ground / 1,05 m Volume, distances minimales
entre centres 0,50 / 0,75 m. Tous les offsets relatifs sont vérifiés pendant l’exécution.
Ce cas prouve un passage de groupe physiquement compatible, **pas un rétrécissement 4→3**.

Le tiers mobile croise réellement les deux membres sur le terrain capturé par Studio.
L’admission simultanée doit refuser un conflit avec l’agent 99 sans muter la table. Le test
hôte impose ensuite un départ du groupe retardé de 240 ticks (environ 4 s), réserve aussi
l’attente initiale et les repos finaux, et exécute les trois pistes sur la même horloge.
Chaque segment doit rester accepté par la table et les oracles physiques. Cette fixture
exerce les API natives sur le terrain Studio ; elle ne prétend pas représenter un groupe
partiel sélectionné dans l’interface Studio ni une déviation ORCA d’un horaire réservé.

## Régression corrigée et limites encore ouvertes

Le repère des slots peut rester orienté +X pendant un trajet −X : la queue nominale passe
alors devant le guide. L’ancienne anticipation omettait cette empreinte. `before-curved`
conserve le refus Volume du guide courbe modifié. La borne avant projette maintenant les
centres possibles sur les directions entrante et sortante, et normalise les axes comme
le contrat de transformation. Les certifications terrain/corps/dynamique restent obligatoires.

Le guide courbe modifié passe désormais dans les deux sens : Ground 32,033 / 18,083 s,
Volume 32,033 / 36,517 s. Le guide droit modifié Volume retour reste lent (49,083 s) ;
ces données ne constituent pas une preuve d’optimalité ni de performance suffisante.

Le rétrécissement standard de grandes grilles 4→3 à identités stables reste un chantier
actif en staging. L’interpolation directe peut rapprocher deux corps sous leurs rayons
réservés alors que les deux dispositions extrêmes sont légales. Les expérimentations de
voies intermédiaires ne sont pas incluses dans cette validation de production.

## Figures et légendes

- `ground.png`, `volume.png` : original et passage droit modifié, deux sens.
- `ground-curved.png`, `volume-curved.png` : même original et passage courbe modifié.
- `groups8.png`, `groups16.png` : pistes réelles, corps à t=6 s, deux profils et deux sens.
- `third.png` : trois corps à t=4 s et attente réservée du groupe.

Traits pleins : aller ; pointillés : retour. Les traits gris verticaux sont les sondes de
largeur du terrain, pas la largeur du groupe. Celle-ci figure en bleu dans le panneau du bas,
avec l’étendue longitudinale en violet. Les disques des vues de dessus ont le vrai rayon.
Les mêmes échelles sont conservées entre domaines et sens. Toutes les images ont été
inspectées ; les ralentissements, l’assemblage initial et les oscillations Volume restent visibles.

## Reproduction des figures archivées

Les deux renderers acceptent directement `native-traces.tar.xz` à la place du dossier
source. Seul le dataset concerné est extrait dans un répertoire temporaire, supprimé à
la fermeture ; aucune entrée de lien ou chemin imbriqué n’est admise.

```powershell
python tools/visualization/render_moving_formations.py test/benchmarks/reports/moving-formation-capacity-20260929/native-traces.tar.xz output.png --domain volume --curved
python tools/visualization/render_moving_formation_capacity.py test/benchmarks/reports/moving-formation-capacity-20260929/native-traces.tar.xz output.png --members 16
```
