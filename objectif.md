# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T131 — Vérifier la résidence d'un groupe sur un parcours régional long

### Contexte et exigences

[T64](docs/studio.md#studio-regional-population-scale) et
[T65](docs/studio.md#studio-ground-shared-samples) qualifient le
détail régional partagé jusqu'à 16 corps. [T88](docs/kernel.md#measured-navigation-envelope)
mesure des parcours allant jusqu'à huit passages en groupe. Les mesures
de portée native plus longue concernent d'autres configurations. U07, U08 et U09 demandent une preuve où la
longueur du parcours augmente sous le même plafond physique et avec des
reçus de groupe réels.

### P01 — Allonger le parcours à géométrie locale et quotas comparables

Prolonger le banc régional Studio existant à huit et 32 passages pour
huit corps, en Ground puis en Volume. Garder la taille et la résolution
d'une région, les enveloppes des agents et les plafonds de détail et
de préparation comparables. Mesurer séparément les résumés de route,
les fenêtres et le détail actifs, la mémoire totale de l'hôte,
ainsi que le travail de navigation et de validation physique.
Le nombre de passages peut augmenter le nombre de résumés. Les données
physiques doivent suivre le nombre de régions effectivement empruntées
en même temps. La consommation CPU totale n'est pas une cible constante.

Agrandir chaque tuile modifierait la géométrie et le coût local.
Mesurer seulement un corps ou seulement une recherche abstraite
laisserait de côté la résidence et les reçus du groupe. Réutiliser le
banc sous forces permet de comparer la longueur au périmètre T88.
[Botea, Müller et Schaeffer, abstraction hiérarchique](https://webdocs.cs.ualberta.ca/~mmueller/ps/2004/hpastar.pdf) ·
[Hönig et al., exécution physique multi-agent](https://www2.cs.sfu.ca/~hangma/pub/icaps16.pdf) ·
[Kalibera et Jones, mesure de performance](https://kar.kent.ac.uk/33611/).

### P02 — Vérifier le règlement et la libération en cours de trajet

Exercer un reçu de transfert inconnu après plusieurs passages observés,
puis le régler et rejoindre chaque destination initiale sous la même
autorité. Comparer les fenêtres et les baux autour de cette frontière.
Rejouer un refus sous plafond et vérifier qu'il ne publie pas l'effet
refusé. Préserver les budgets et la sécurité existants. Si le banc
révèle une résidence croissante ou un coût inattendu, isoler le
propriétaire et vérifier sa cause avant de modifier les seuils. Utiliser
un FlameGraph ciblé si les mesures isolent une hausse de temps CPU.

Une simulation qui remplace les reçus par une arrivée logique
n'exercerait pas les baux. Augmenter uniformément la mémoire masquerait
une rétention. Les résultats qualifient ce corridor et cette densité,
avec les limites des géométries et hôtes déjà documentées.
[Hönig et al., exécution physique multi-agent](https://www2.cs.sfu.ca/~hangma/pub/icaps16.pdf) ·
[Herlihy et Wing, validation et effets](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf) ·
[Botea, Müller et Schaeffer, abstraction hiérarchique](https://webdocs.cs.ualberta.ca/~mmueller/ps/2004/hpastar.pdf).

### Critères de fin

1. Huit corps terminent les parcours Ground et Volume de huit et
   32 passages. Les reçus physiques libèrent les autorités et les
   fenêtres. Le banc vérifie aussi la rétention temporaire au reçu
   inconnu et la poursuite vers les buts.
2. Rejouer le refus de mémoire et un conflit du banc existant.
   Comparer les verdicts, les pics de résidence et les crédits sur
   Windows et Linux, sous des limites physiques comparables.
3. Documenter les écarts entre résumés, résidence physique et
   travail cumulé. Rejouer les régressions régionales directement
   liées et la catégorie instrumentée disponible sous Linux.

### Prochaine action

Examiner `scaledCourse` et ses quotas, puis étendre le banc existant
pour comparer huit et 32 passages avec un reçu différé en milieu de trajet.
