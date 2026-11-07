# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T42 — Qualifier les passages régionaux coordonnés Ground

### Contexte et exigences

Les [fenêtres T41](docs/studio.md#studio-rolling-coordination) bornent
la recherche du calendrier sur des routes déjà préparées. Le
[parcours régional T34b](docs/studio.md#studio-regional-native-course)
partage des détails Volume chargés à la demande entre deux corps.
Le [parcours Ground T37](docs/studio.md#coordinated-ground-desktop)
qualifie les contacts horizontaux dans le conducteur local. U02, U07
et U08 demandent maintenant de composer les passages régionaux et les
contacts Ground sous une résidence bornée. Le détail, les résumés et
les reçus doivent garder leur cycle de vie actuel.

### P01 — Raccorder le provider Ground au transfert existant

Auditer le fournisseur de détails de T34b et les gardes physiques
du transfert à deux corps. Comparer un détail Ground partagé à
deux constructions par corps. Le partage est possible pour une
géométrie et un profil de raster communs. Les ancres, les corps
et les permissions restent propres à chaque requête. Conserver
les propriétaires d'exécution et le règlement des permis régional
et coordonné sur le même reçu.

Les gardes qui supposent le vol doivent être remplacées au point où
l'hôte peut prouver des appuis continus et une séparation sur la
trajectoire réellement appliquée. La première qualification couvre
des supports coplanaires et des jonctions au repos. Detour motive
les détails en tuiles, OMPL la validation séparée de chaque mouvement
et Hönig et al. le règlement observé avant libération des protections.
Ces sources guident la composition et ne remplacent pas les preuves
de corps et de contact.
[Detour](https://recastnav.com/classdtNavMesh.html) ·
[OMPL](https://ompl.kavrakilab.org/stateValidation.html) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### Critères de fin

1. Deux corps Ground règlent plusieurs passages régionaux sous
   forces avec appuis observés, séparation et arrivée confirmée.
2. Exercer un reçu inconnu et un refus de support ou de quota.
   Vérifier la conservation des baux pendant le règlement et leur
   restitution à l'arrivée ou à l'arrêt confirmé.
3. Mesurer séparément le pic de détail et de fenêtres ainsi que la
   résidence des résumés sur deux longueurs. Rejouer les contrats
   directs de transfert Volume et de coordination Ground.

### Prochaine action

Auditer `passage_regions`, `RegionalPassage` et les gardes
`ForceGroup` qui supposent le vol. Rejouer le corpus Volume
de référence avant de raccorder les détails et les ancres Ground.
