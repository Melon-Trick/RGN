# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T25d — Suivre une voie et son couloir

### Contexte et exigences

U02, U03, U04, U06, U07 et U19 demandent un
guidage longitudinal et transversal compatible
avec les mouvements physiques. LANE_FOLLOW suit
le sens d'une voie. LANE_CENTER corrige l'écart
à son centre. CORRIDOR_FOLLOW conserve le guidage
dans une succession de sections admissibles.
Le noyau dispose de repères datés, de limites
latérales et du suivi de chemins. Le banc Paper
attend toujours l'acceptation de l'EULA.

### P01 — Relier le guide longitudinal à la correction de voie

Comparer le suivi du prochain point brut, la visée
anticipée d'un guide et la correction transversale
dans une section datée. Identifier le propriétaire
des sections et des transitions. Examiner les
virages, la fin de voie, les limites physiques du
couloir et la mise à jour du guide. Préserver les
garanties existantes des phases et des reçus.

Coulter décrit le rôle de l'anticipation sur un
chemin. Stanley distingue le cap et l'écart
transversal. Detour conserve un couloir et
réinterroge ses coins lors du déplacement.
Ces mécanismes motivent l'audit du guide. Les
contrôles de corps et de mouvement restent ceux
du noyau RGN et de l'hôte.
[Coulter, Pure Pursuit](https://www.ri.cmu.edu/publication_view.html?pub_id=278) ·
[Thrun et al., Stanley](https://ai.stanford.edu/~gabeh/papers/thrun.stanley05.pdf) ·
[Recast Navigation, dtPathCorridor](https://recastnav.com/classdtPathCorridor.html)

### Critères de fin

1. Définir les sections, les cibles longitudinales
   et les corrections latérales avec révisions et
   quotas publics.
2. Qualifier suivi, recentrage, changement de section
   et refus d'un guide incohérent ou bloqué.
3. Observer les phases Ground et Volume via le
   guidage, l'évitement et les reçus existants.
4. Documenter les mesures et actualiser le catalogue.

### Prochaine action

Auditer le suivi des chemins, les repères de voie
et les vérifications de trajectoire en couloir.
