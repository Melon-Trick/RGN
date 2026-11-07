# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T93 — Qualifier les parcours 2D et 2,5D dans les bindings

### Contexte et exigences

U18 à U22 et le [backlog](remaining.md) demandent de partager le noyau
entre le plan, les surfaces à niveaux et le volume. Le noyau qualifie
déjà le [plan à empreinte physique](docs/kernel.md#planar-physical-navigation),
les [paliers superposés](docs/kernel.md#ground-physical-levels) et le
[relief](docs/kernel.md#ground-physical-relief). Le [binding Ground](docs/build.md#java-ground-execution)
transporte la géométrie, le corps et les reçus. Le [binding mixte](docs/build.md#mixed-navigation-binding)
couvre la jonction vers un volume translaté. Il reste à exercer les
contraintes de dimension et de support à la frontière C et Java.

### P01 — Conserver le provider Ground et qualifier la frontière hôte

Inventorier les validations d'ancres et de corps du transport existant.
Rejouer les cas planaires et les niveaux superposés avec les mêmes
sources et l'autorité native. Le plan relève d'une convention de repère
et d'une politique de collision de l'hôte. En 2,5D la hauteur et le
support doivent distinguer les états à projection identique. Adapter le
contrat seulement là où le banc montre une validation impossible à
exprimer. Les contraintes sont vérifiées à la préparation et pendant
l'exécution, y compris quand le départ et le but coïncident.

Un graphe par dimension dupliquerait les quotas et les propriétaires.
Projeter les paliers sur un seul plan fusionnerait des supports distincts.
Le premier banc fixe l'orientation du corps et utilise des repères
cardinaux. Il qualifie la translation et le relief ainsi que leurs
refus explicites. La rotation continue du corps relève d'un corpus
distinct. La collision planaire et les états planaires sont comparés à
Box2D et OMPL. Recast documente la rasterisation et les spans qui
conservent la dimension verticale du provider.
[Box2D](https://box2d.org/documentation/md_collision.html) ·
[OMPL SE(2)](https://ompl.kavrakilab.org/classompl_1_1base_1_1SE2StateSpace.html) ·
[Recast](https://recastnav.com/group__recast.html)

### P02 — Vérifier les ancres avant la recherche

Le validateur de phase reçoit une trajectoire. Pour une demande à ancre
unique, la recherche peut produire une séquence vide et ne soumettre
aucune phase. Le banc utilise donc une entrée Ground statique qui permet
à l'hôte de valider le corps à chaque ancre, y compris à distance nulle.
Le callback est synchrone et consomme le même grant que la préparation.
Le contrat d'origine reste disponible pour les hôtes qui attestent déjà
leurs ancres. Une fausse phase de durée nulle changerait la sémantique de
préparation et de reçu. Un contrôle de dimension codé dans le transport
confondrait les conventions de l'hôte avec le provider. Les sources de
P01 motivent la séparation entre état autorisé et balayage continu.

### Critères de fin

1. En C et Java, une scène plane distingue deux empreintes et confirme
   un trajet par observation sous un seul propriétaire.
2. Refuser un départ ou une cible hors plan, y compris à distance nulle,
   ainsi qu'un trajet dont le balayage sort de la surface autorisée.
3. Garder les supports superposés distincts et qualifier un changement
   de hauteur autorisé par le relief ou un mouvement déclaré.
4. Rejouer dans un repère cardinal translaté et vérifier les refus de
   collision, de capacité et de quota avec les mêmes statuts C et Java.
5. Vérifier Windows et Linux x64 ainsi que les régressions directes
   Ground et du raccord de dimension existant.

### Prochaine action

Les contrats ciblés sont qualifiés sur Windows et Linux x64.
[Résultats](docs/build.md#dimensional-ground-binding). Clore T93 puis
ouvrir le raccord du Volume tourné dans les bindings mixtes.
