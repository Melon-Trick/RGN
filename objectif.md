# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T56 — Qualifier le maintien et la reprise au sol avec plus de trois corps

### Contexte et exigences

[T55](docs/studio.md#studio-larger-physical-groups) qualifie
quatre et cinq corps Volume. Les régressions Ground portent
sur des paires et des trios. U02, U07 et U18 demandent de
composer les mêmes services sous contraintes d'appui et de
mémoire. Un arrêt sous gravité exige des preuves de maintien
et des observations que le banc en vol ne couvre pas.

### P01 — Exercer le groupe ordinaire sur un croisement Ground

Construire un corpus avec un croisement réel et un trajet
indépendant sur appui. Comparer une avance par sous-groupe
à l'ordre individuel avec le même corps et le même modèle.
Les créneaux peuvent partager un calendrier, mais un maintien
doit satisfaire le modèle de contact et le dégagement.

Exercer une déviation en mouvement et la reprise vers les
mêmes buts après reçus d'arrêt. Comparer à une interruption
sans relance et à un recalcul immédiat depuis une prédiction.
La reprise observée conserve une seule autorité et part
d'états confirmés. Une preuve manquante ou une capacité
insuffisante doit rester visible. Le banc doit distinguer
une absence de route d'un horizon trop petit ou d'une
couverture incomplète.
[Detour, corridor et suivi local](https://recastnav.com/classdtPathCorridor.html) ·
[Li et al., planification par fenêtres](https://arxiv.org/abs/2005.07371) ·
[Hönig et al., règlement observé](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### Critères de fin

1. Observer au moins quatre corps au sol, dont un maintien
   sous appui pendant une avance admise.
2. Qualifier l'arrêt et la reprise, le reçu retardé et un
   refus de couverture, de contact ou de quota.
3. Comparer créneaux, crédits et pics à la référence
   individuelle sur le même corpus.
4. Rejouer les tests ciblés Windows/Linux et les cas
   nouveaux sous ASan/UBSan.

### Prochaine action

Réutiliser le pilote T55 et le fixture Ground coordonné.
Choisir les trajectoires et la géométrie d'appui qui isolent
le conflit, le maintien et la reprise sans modèle dédié.
