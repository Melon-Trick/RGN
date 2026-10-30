# Terrain physique : lecture à la pose réelle

30 octobre 2026 — ARCH-001 / KIN-001. Observation géométrique dans l’hôte Lab,
sans modification du mouvement, des réglages ou des budgets existants.

Le probe natif confirme que `WereBodiesInContact` et le compteur cumulatif ne
définissent pas le support actuel. Le cache accepte des manifolds spéculatifs
à profondeur négative ; il est vidé pour les corps endormis au pas suivant.
La documentation de Jolt vendue distingue explicitement ces cas.

![Mesures du probe Windows](outcomes.png)

`1/0` indiquent vrai/faux. `Overlap hits` compte les résultats de la requête
géométrique sans marge de séparation ; `Added total` reste le compteur historique.
Capsule rayon0,25/demi-hauteur0,5, pas1/64, précision de distance et relative0,0001 ;
gravité nulle pour les écarts, active pour le sommeil. Le cas séparé de0,02
unité conserve un cache actif sans chevauchement géométrique. Au sommeil,
le chevauchement reste observable quand le cache actif devient vide.
La table provient des sorties natives et a été inspectée.

## Frontière d’observation

`PhysicsWorld::terrainContact` lit les formes réellement retenues et leurs poses
actuelles via `TransformedShape`, y compris au sommeil et après remplacement
de terrain. Les snapshots libèrent leurs locks avant le dispatch Jolt ; les
appels World sont sérialisés et l’hôte reste son seul écrivain. Les références
de formes restent locales ; le résultat ne conserve ni World ni corps.

`physics/terrain_contact.h` possède requête, résultat et refus typés. L’appelant
doit fournir préférence de normale et deux précisions : aucun défaut caché.
La tolérance de distance et son carré doivent être positifs/représentables ;
la précision de pénétration est une fraction relative dans(0,1). Aucun champ
de défaut ou baseline numérique n’est ajouté. La préférence est normalisée,
pas convertie implicitement en axe de gravité ou en classification de pente.

Le prédicat emploie une marge de séparation nulle et ignore les profondeurs
négatives, avec les précisions choisies ; ce n’est pas une preuve mathématique
indépendante des tolérances. Bords actifs/direction suivent les réglages et la
vitesse observés du corps, avec le même terrain orienté que la simulation.
Un seul collector local choisit le témoin par normale préférée, profondeur et
ordre lexicographique des valeurs finies. O(H) sélection pour H hits, O(1)
stockage propre ; le backend traverse son BVH/GJK/EPA, avec pire cas O(T) en
triangles source et ses coûts distincts. Aucun vecteur de tous les hits,
historique par contact ou nouvelle requête implicite dans `step`.

Ce résultat est un fait géométrique, pas une impulsion résolue, un grounded,
une classification `NavigationSupportState` ou une permission future. `noOverlap`
signifie absence de hit non négatif accepté à cette précision, pas une garantie
de corps physiquement non supporté. Obstacles dynamiques hors terrain, contact
continu et réponse future restent hors de ce prédicat. Valeurs non représentables
et indisponibilité refusent explicitement plutôt que retourner une scène vide.

## Qualification ciblée

| Catégorie permanente | Résultat par OS |
| --- | --- |
| Requête et refus | 14 refus de précision/direction, indisponibilité initiale, aucun déplacement/réveil ni diagnostic d’exécution effacé |
| Géométrie | 24 observations au sol,48 cas spéculatifs sans chevauchement,39 témoins murs/sol/plafond ; sphère/capsule, trois échelles, axes/signes et choix de normale dans un coin |
| Sommeil et source | 6 corps endormis,48 lectures sans mutation,6 remplacements/transferts ; le nouveau terrain est lu et les anciennes valeurs copiées restent inchangées |

Six seuls contrats directs passent sur Windows/Linux : agent-body,
update-observation, ground-physics, procedural-hills, physics-admission et
jolt-runtime. Après correction de l’include direct et d’une initialisation
redondante signalés par la revue, seul agent-body est rejoué par OS. World final
et test inchangé passent strict/cognitive. Le consommateur Ground enrichi est
ensuite compilé/testé seul par OS ; sa troisième unité passe les deux revues.
Diagnostics de revue conservés, sans suppression ni seuil modifié.

Par OS,12 CSV plats et quatre fichiers procéduraux sont identiques au parent ;
résumé complet identique hors `metrics.initial_query_milliseconds` et
`metrics.wall_clock_milliseconds`. Le dernier replay Ground Linux conserve
aussi ses12 CSV. Le vérificateur relit réellement les archives des deux versions.

Le diagnostic d’échec Ground consomme désormais cette frontière. Rejeu Windows
linéaire avec barrière : les12 CSV restent identiques au parent,7 refus et5
plafonds,0/12 allers-retours. Les nouveaux témoins donnent11 chevauchements
sélectionnés selon la préférence verticale et un cas sans hit accepté. Un
témoin choisi ne décrit pas l’ensemble des contacts. Pour le premier refus,
le point physique est à Z0 avec profondeur0,000312179327 ; l’état brut reste
inchangé. Ces résultats séparent les situations et ne prouvent aucune cause
unique des12 échecs. Ils ne sont pas transformés en passages.

## Revue d’architecture et suite

World possède lecture des corps, formes et durée de vie Jolt ; le collector
satisfait l’interface Jolt existante sans rappel vers World/Engine. Calculs et
résultat sont locaux, requête/résultat typés, aucun bus global ni nouveau
propriétaire de mouvement. Les Intent/Candidate/Certificate/Admission natifs
gardent leurs propriétaires ; cette observation n’accorde aucune autorité ni
validité pour un futur pas. ExecutionAuthority reste `PhysicsWorld::step`.

SRP : observation physique dans son adaptateur, calcul de sélection isolé ;
OCP : mêmes interfaces de collision pour les formes ; LSP : anciens parcours
et refus conservés, limites du prédicat explicites ; ISP : requête et valeur
sans dépendance de consommateur vers Jolt ; DIP : seuls les détails de World
dépendent du backend. L’API ajoutée appartient à l’outil Lab ; aucun mode/ABI
du SDK C++/C/Java ou réglage du contrôleur n’est ajouté.

Prochaine action : confronter les témoins physiques aux cibles/certificats du
parcours Ground pour qualifier la liaison entre géométrie de navigation,
préparation physique et modèle d’exécution. Préserver la pose brute ; ne pas
réparer les échecs par scène, projection cachée, faux support, modification de
budget ou présomption que tous les cas viennent du même contact.
Les12 situations bloquées et la réponse physique générale restent ouvertes ;
remaining128/222, aucune case globale close.

Même cache/outils ; rapports Linux sous `/tmp`, métadonnées restaurées,
archives vérifiées avant nettoyage. Sources, probes et échecs sont conservés ;
binaires privés reconstructibles identifiés par empreinte. `storage.json`
décrit le retrait vérifié du propriétaire et des trois sorties Lab, avec
références actives/builds configurés conservés et aucune compaction VHD revendiquée.
Retrait vérifié :177 fichiers/25 476 933 octets logiques Windows ; archive
3 776 716 octets et table PNG inspectée. Aucun scratch Linux du lot ne subsiste.

```powershell
python -B test/benchmarks/reports/ground-contact-source-20261030/verify.py --check-source
```
