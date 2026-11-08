# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T135 — Réduire le coût de la rasterisation Ground

### Contexte et exigences

[T134](docs/kernel.md#ground-watershed-updates) ramène le cas de
huit corps sur 32 passages à 33 089 003 crédits. Le quota standard
de 30 millions atteint 28 passages et s'arrête au repos. La sonde
[T133](docs/kernel.md#ground-compact-span-count) attribue 8 039 229
crédits à la rasterisation, dont 3 965 016 aux demandes d'allocation.
U07–U09 demandent de réduire le travail et la mémoire en conservant
la fidélité physique et les limites explicites du moteur.

### P01 — Attribuer le coût raster

Mesurer séparément la préparation des pages de spans, la fusion
dans les colonnes et le découpage des triangles. Relever le nombre
de pages, le maximum de spans vivants, les réemplois et les places
inutilisées. Garder les mêmes parcours à 8 et 32 passages, le
relief et l'OBJ irrégulier. Comparer l'ordre des intervalles et
leurs zones avant les filtres. La sonde reste temporaire et la
sortie bornée. Les crédits et les octets distinguent une opération
retirée d'un déplacement de coût entre étapes.
[Recast épinglé, rasterisation et réemploi](https://github.com/recastnavigation/recastnavigation/blob/6dc1667f580357e8a2154c28b7867bea7e8ad3a7/Recast/Source/RecastRasterization.cpp) ·
[Johnstone et Wilson, mesure de la fragmentation](https://doi.org/10.1145/301589.286864) ·
[Kalibera et Jones, comparaison de mesures](https://kar.kent.ac.uk/33611/).

### P02 — Comparer une amélioration sous les quotas existants

La liste libre relie actuellement chaque case d'une page dès son
allocation. Comparer une avance à la demande qui conserve le
réemploi des spans fusionnés. Une arène monotone standard conserve
les spans libérés jusqu'à la fin du build et pourrait augmenter
le pic. Réduire la taille des pages peut diminuer les places
inutilisées et multiplier les demandes sur les cas denses. Une
optimisation du découpage n'est admissible que si les intervalles
de hauteur et les zones restent identiques, y compris aux frontières
de cellules. Choisir selon P01. Garder les checkpoints du travail
effectué, les allocations facturées et le refus sans résultat
partiel. Régénérer l'adaptation à partir de la source épinglée.
[Recast, source épinglée](https://github.com/recastnavigation/recastnavigation/blob/6dc1667f580357e8a2154c28b7867bea7e8ad3a7/Recast/Source/RecastRasterization.cpp) ·
[WG21, croissance et libération monotones](https://eel.is/c++draft/mem.res.monotonic.buffer.mem) ·
[Lea, compromis entre réemploi et taille des blocs](https://www.cs.princeton.edu/courses/archive/fall19/cos217/asgts/06heapmgr/LeaMalloc.html) ·
[Johnstone et Wilson, séparation des surcoûts](https://doi.org/10.1145/301589.286864).

### Critères de fin

1. Mesurer le raster sur les deux longueurs, le relief et l'OBJ
   irrégulier avec les coûts et l'occupation attribués.
2. Réduire un coût observé et comparer les intervalles, les zones,
   le résultat physique, les pics et la progression sous 30 millions.
3. Rejouer les contrats Recast et les fixtures OBJ, le groupe Ground,
   les refus de ressources et ASan/UBSan Linux. Comparer les cas
   ciblés Windows/Linux et documenter le périmètre du gain.

### Prochaine action

La sonde de référence isole l'appel raster du reste de la
préparation. Sur 9 puis 33 builds, il coûte 1 995 984 puis
7 318 608 crédits. Sur 33 builds, il demande 3 244 824 octets en
99 pages et initialise 202 752 liaisons. Il fusionne 27 588 spans
et laisse 743 places inutilisées au pic dans chacun de ces builds.
Le pic atteint 513 spans sur le relief (4 builds), puis 39 065
sur l'OBJ irrégulier (2 builds). Les empreintes sont calculées sur
le champ brut avant filtres. Les 48 empreintes de référence sont
disponibles pour la comparaison.

Le curseur à la demande retire les liaisons anticipées en gardant
la taille des pages. Les 48 empreintes et les demandes de pages
concordent. Le coût du curseur est de 8 octets par champ sur les
plateformes testées. Le parcours complet économise 202 488 crédits
et le plafond standard atteint 29 passages. Les 22 cas par OS et
les deux catégories ASan/UBSan passent.
[Résultats, alternatives, limites et preuves](docs/kernel.md#ground-raster-span-pool).
Après commit et push, ouvrir le lot sur les deux fenêtres finales
qui désignent les mêmes données géométriques.
