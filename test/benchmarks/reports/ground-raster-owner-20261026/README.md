# Repère planaire Ground et captures par résolution

26 octobre 2026, base `c2a344c0`, STREAM-001 / ARCH-001 / REG-002.
Le stream retient maintenant l'origine XY du premier snapshot publié avec succès,
y compris vide. Un refus ne la fixe pas. Les mises à jour partielles et changements
de résolution réutilisent ce repère ; la plage Z reste celle de la demande.
La taille publique des tuiles reste exprimée en unités du monde.

Ground possède la préparation pure et vérifiée des bornes derrière
`build/ground_raster_frame.h`. Le streaming prépare un layout par résolution et
capture l'union exacte des deux plages ; chaque provider emprunte uniquement ses
triangles. Les quotas de triangles/références/cellules restent explicites, sans
augmentation des défauts, résolution cachée ou nouveau mode. Le fallback fin
existant reste disponible si la construction grossière échoue.
Deux helpers de bbox locaux et le champ publié `TileRecord.buildBounds`, sans
lecteur, sont retirés. Les primitives Foundation et propriétaires existants sont réutilisés.

## Cinq catégories qualifiées

| Catégorie | Preuve et portée |
| --- | --- |
| Repère, refus, mises à jour | 48 variantes publiques : trois partitions, quatre échelles (1/1,5/2/1 milliard pour le fallback), deux translations, producteurs bulk/visitor. Premier refus, première publication vide, raffinement, patch local et répétition sont vérifiés. Le même contrat final lié aux six propriétaires streaming de `c2a344c0` échoue 48 fois sur alignement, patch et publication vide, avec zéro échec de baseline/grant. Aucun second SDK copié. |
| Préparation, géométrie et quotas | 135 variantes de bornes/grants par OS ; précision impossible explicitement refusée, Z conservé, grille brute de deux cellules restant vide. 8 100 préparations natives supplémentaires : 1 500 prêtes, 3 300 vides, 1 980 refus de budget et 1 320 refus de représentation, zéro violation d'enclosure. Les deux producteurs vérifient capture grossière seule, identité fine, quota exact de références et refus. Une régression rouge/verte retire le triangle d'un coin présent seulement dans la bbox englobante, hors des deux résolutions. Les grilles vides respectent aussi le quota de triangles. |
| Consommateurs et architecture | 24 contrats Ground par OS, puis cinq contrats après transport contigu, puis 14 contrats natifs/ports composés avec Gradle `check`, `nativeTest`, `build`, `verifyPublication` par OS après optimisation. Les régressions d'intention et de bornes précédentes restent passantes. Cinq unités clang-tidy propres ; diagnostics initiaux d'imports/casts conservés, sans suppression. ABI 1.139, schéma et baseline numérique 164 inchangés. |
| Cartes, mémoire, différences restantes | Six configurations Recast par OS, éditées et bidirectionnelles : 1 536 comparaisons par OS, zéro route perdue/point hors support/orphelin/erreur. Extras 6→4 ; les quatre initiaux de Dungeon marche disparaissent, les deux après édition restent et apparaissent aussi avec liens. Actions différentes 45→37. Les quatre résiduels concernent la même paire projetée : graphe demandé disjoint, mais route monolithique réussie entre endpoints streamés. 279 822 points Linux / 279 819 Windows : trois points d'écart sur Dungeon liens initial conservés. Memcheck : 843 739 allocations/libérations, zéro erreur/octet vivant ; 1 122 706 726 octets cumulés, **pas un pic RSS**. |
| Performance contrôlée | Vingt objets de workload et 19 ELF identiques ; seul streaming change. Les 21 gardes absolus et huit triplets stricts/temps/contrôle passent après correction. La première série échouait au +10 % : référence 431,470 ms, candidat 498,535 ms, contrôle 435,799 ms. Série finale : référence 428,426 ms, candidat 454,577 ms, contrôle 427,751 ms ; surcoût final ≈6,1 %, seuil inchangé. Requêtes internes : médiane candidat 167,933 ms, maximum 174,576 ms sous 320 ms. Aucun gain CPU sur la référence accepté comme conclusion générale. |

![Chronométrages complets avant et après correction de capture](timing.png)

Chaque série possède sa référence et son contrôle. Barres : médianes ; traits noirs :
min–max ; pointillés rouges : limite de médiane inchangée. Le seuil de 320 ms concerne
le timer de requêtes, pas le workload complet affiché ici.

## Profil et correction du surcoût

Les cinq répétitions instrumentées utilisent les mêmes ELF immuables que la série
contrôlée, sur CPU fixé. Les piles `cycles:u` attribuent le surcoût à la partition et
montrent les préparations répétées des cases denses encore sans triangle. Le layout
est désormais préparé au plus une fois par slot dense, indépendamment de son occupation.
La capture vérifie les deux rectangles eux-mêmes, réutilise l'appartenance fine et
évite de construire un candidat sparse inutilisé sur le parcours dense.

Pour `n` triangles, `c` candidats, `r` références et `T` slots denses : parcours
O(n+c), préparations denses O(T), stockage O(r+T), deux booléens par slot/input plus
padding ABI. Les misses sparse restent O(c), afin de ne pas retenir les plages vides
du monde. Callbacks, allocations des payloads, builds et libérations sont distingués
dans les commentaires d'implémentation. La forme asymptotique du parcours ne change pas.
L'adaptateur conserve la capacité contiguë lorsque le compte fin et les bornes la prouvent.

[Flamme avant correction](flame-before.svg), [après correction](flame-after.svg).
Largeur : poids des périodes perf en cycles utilisateur échantillonnés estimés,
pas nombre brut d'échantillons ni octets. Les captures perdent 74/43 échantillons
référence/premier candidat et 139 après correction ; la partition reste visible
(symboles à 9,92 % puis 9,77 % self, avec formes d'inlining différentes), les
préparations répétées ne dépassent plus le seuil d'affichage 0,5 %. Ces pourcentages
ne comparent pas des coûts normalisés et ne remplacent pas les triplets sans instrumentation.

## Composition et limites restantes

Intent : paramètres capturés avant callback, snapshot et origine possédée.
Candidate : layouts et géométrie privés. Certificate : représentation, enclosure,
quotas et support géométrique dans leur portée vérifiée. Admission : le commit du
graphe précède la rétention du repère, sans modifier l'ancienne publication sur refus.
ExecutionAuthority : aucun mouvement n'est intégré par ce provider ; l'autorité
physique externe reste distincte. Pas de moteur ou bus concurrent ni retry implicite.

Les calculs locaux du backend restent binary32 : aucun voxel global bit-identique,
accord de routes bit à bit entre OS, certification corporelle ou exécution physique
généralisée n'est déduit. Les observations externes omettent explicitement le batch
physique. Projection, 37 différences d'actions, certification de corps et grands
parcours Ground restent ouverts. Les deux modes résiduels choisissent un endpoint
streamé déplacé d'environ 3 m par rapport à la demande et distinct du choix
monolithique après édition ; leurs succès ne
prouvent pas que l'intention demandée est satisfaite. `remaining` reste 122/222.

`evidence.zip` conserve sources, recettes, profils bruts, sorties et reçus, y compris
la première série temporelle refusée, le test de coin rouge et les erreurs d'outillage.
`qualification.json` donne les empreintes ; `cleanup.json` décrit le retrait vérifié
du seul scratch fermé et des références remplacées : 160 138 601 octets Windows et
109 915 067 octets Linux logiques retirés. SDK et caches sont conservés ; aucune
contraction du VHD ni mesure d'espace produit n'est déduite. Les preuves utiles,
profils bruts compris, occupent 6 397 471 octets compressés pour 87 033 057 octets bruts.

```sh
python test/benchmarks/reports/ground-raster-owner-20261026/verify.py --check-source
```
