# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T63 — Fixer les seuils de performance de la première tranche

### Contexte et exigences

U02, U07, U08 et U16 demandent un produit multi-agent sobre,
capable de trajets longs et vérifiable par le profilage.
Le [backlog](remaining.md) rassemble déjà des mesures sur les
providers, les fenêtres régionales et les parcours coordonnés.
Elles portent sur des périmètres différents. La première tranche
a besoin de seuils explicites et d'une façon reproductible de
détecter leur dépassement.

### P01 — Séparer les plafonds de ressources des mesures de temps

Auditer les corpus existants avant d'ajouter des scènes. Retenir
des parcours vérifiables au sol, en volume, à longue distance
et sous contention multi-agent. Comparer le travail et les
allocations selon leur propriétaire, avec un verdict physique
et des limites de couverture explicites. Les répétitions hors
instrumentation donnent les distributions de temps par machine.
Un échantillonnage avec symboles puis FlameGraph attribue les
coûts des cas retenus, avec des artefacts bornés sur demande.

Un seuil de temps unique pour tous les hôtes mêlerait bruit de
mesure et régression. Les crédits seuls ne décrivent ni le coût
des callbacks ni le comportement de la mémoire. Les plafonds
stables protègent donc le corpus. Les temps et profils se lisent
dans le contexte matériel et logiciel déclaré. Une mesure ne
devient pas une garantie pour des cartes, des hôtes ou une
densité hors du corpus.
[Mytkowicz et al.](https://sape.inf.usi.ch/publications/asplos09.html) ·
[Kalibera et Jones](https://kar.kent.ac.uk/33611/) ·
[Gregg](https://www.usenix.org/conference/atc17/program/presentation/gregg-flame)

Le banc D85 expose déjà les cas Ground et Volume jusqu'à 512
unités. D95 expose un parcours régional exécuté jusqu'à 128
régions. Le cas Studio `joint-course-triple` vérifie une
contention coordonnée. Il faut contrôler la parité de leurs
compteurs avant de fixer les seuils.

### Critères de fin

1. Relier les seuils de travail, résidence, mémoire temporaire,
   portée, échelle et précision à des cas nommés, avec propriétaire
   et verdict physique.
2. Mesurer des exécutions répétées et documenter configuration,
   unités, variabilité et portée des seuils.
3. Vérifier que les cas dépassant un plafond échouent explicitement
   et que les données de profilage restent bornées et optées.
4. Rejouer le lot ciblé sur les hôtes disponibles et retenir
   un FlameGraph symbolisé d'un cas représentatif.

### P02 — Vérifier les plafonds dans les propriétaires du corpus

Les répétitions Windows et Linux concordent sur les compteurs
déterministes. Les contrôles s'appliquent dans les trois bancs
existants, après leurs verdicts physiques. Le corridor à 512
sépare géométrie, source et requête. Le trajet régional sépare
résumés, fenêtres et pic physique à 128 régions. La scène Studio
fixe la référence à trois corps et huit passages. Les mesures
arrondies au-dessus des baselines sont des seuils de régression
du corpus. Les quotas de production et les temps de machine
gardent leur propre contrat.

Un seuil relatif à une baseline recalculée sur chaque exécution
pourrait suivre la régression. Un seuil global d'allocations
pourrait masquer le déplacement d'un coût vers un autre
propriétaire. On garde des plafonds absolus dans les bancs qui
produisent les compteurs, avec les essais de refus existants.
[Mytkowicz et al.](https://sape.inf.usi.ch/publications/asplos09.html) ·
[Kalibera et Jones](https://kar.kent.ac.uk/33611/) ·
[Gregg](https://www.usenix.org/conference/atc17/program/presentation/gregg-flame)

### Validation et prochaine action

Les [seuils et mesures T63](docs/kernel.md#reference-performance-thresholds)
sont documentés. Quatorze contrôles passent par OS, y compris
les refus de quota, de couverture et de précision. Le FlameGraph
Ground couvre 2 086 échantillons symbolisés dans une archive de
62 049 octets. Format et nommage contrôlés. Consigner T63
puis étendre la mesure multi-agent au-delà de trois corps.
