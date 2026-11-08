# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T134 — Réduire le travail du découpage Ground en régions

### Contexte et exigences

[T133](docs/kernel.md#ground-compact-span-count) retire deux scans du
champ Ground. Au-delà de la compaction, l'érosion, les distances et le
découpage en régions cumulent 9 564 357 crédits sur 32 passages. Les
allocations Recast représentent 4 278 120 de ces crédits. Sous le
plafond standard, le groupe s'arrête encore après 27 passages.
U07–U09 demandent des gains en travail réel et en mémoire sous les
mêmes garanties, avec une mesure attribuée à la bonne étape.

### P01 — Isoler les files et les temporaires du watershed

Reprendre les frontières Recast de T133. Séparer l'érosion, le champ
de distances et la construction des régions. Mesurer la capacité
demandée, l'occupation et les réallocations des files de niveaux
et des espaces de fusion. Rejouer le parcours régional, un relief et
un cas d'occupation irrégulière. La télémétrie reste locale au banc
ou au propriétaire temporaire du build, avec un plafond de sortie.
[Recast, étapes du découpage](https://recastnav.com/group__recast.html) ·
[WG21, capacité et réallocation](https://eel.is/c++draft/vector.capacity) ·
[Kalibera et Jones, répétitions et variabilité](https://kar.kent.ac.uk/33611/) ·
[Gregg, attribution CPU](https://www.brendangregg.com/flamegraphs.html).

### P02 — Réduire une allocation ou une visite effectivement redondante

À partir des mesures, comparer la réserve actuelle des files de
niveaux à une capacité dérivée des données ou à un autre usage
borné de la mémoire temporaire existante. Conserver l'ordre de
visite, la topologie, les diagnostics et le quota sur chaque
allocation. Une réserve plus petite pourrait provoquer des
réallocations et dégrader un cas dense. Un traitement qui change
l'ordre ou remplace le watershed ferait évoluer les contrats de
topologie. Écarter les variantes qui déplacent seulement le coût.
Voir P01 pour les sources. Garder la provenance du backend intégré
et reproduire toute modification par l'adaptateur.

### Critères de fin

1. Isoler les crédits, les octets et le temps par étape sur les
   8 et 32 passages, le relief et l'occupation irrégulière.
2. Vérifier une réduction reproductible sur le poste dominant à
   topologie, résultats physiques et plafonds équivalents. Mesurer
   la progression avec le grant standard de 30 millions.
3. Rejouer les contrats Recast, les fixtures OBJ et le groupe
   Ground sous Windows et Linux, avec refus de ressources et
   catégorie instrumentée. Documenter les limites et coûts.

### Prochaine action

Le banc de référence attribue 1 215 192 octets et 1 617 demandes
à la file différée sur 32 passages. Réutiliser ses cases consommées
conserve l'ordre et le début de balayage commun avec O(1) espace
supplémentaire. La variante de réserve seule dépend des différences
d'occupation. Garder un vecteur partagé prolonge sa résidence.
[Résultat, alternatives, sources et validation](docs/kernel.md#ground-watershed-updates).

Les 47 empreintes concordent. Les 22 cas par OS et les deux
catégories sous ASan/UBSan passent. Le parcours complet revient à
33 089 003 crédits et le plafond standard atteint 28 passages.
Après commit et push, remplacer ce bloc par le lot de rasterisation.
