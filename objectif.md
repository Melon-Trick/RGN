# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T47 — Piloter l'attente régionale dans Studio

### Contexte et exigences

[T46](docs/kernel.md#regional-availability-recovery) qualifie dans
le noyau la reprise après publication d'une nouvelle révision.
Le [parcours Studio](docs/studio.md#studio-regional-recovery-desktop)
enchaîne le freinage et le détour quand le détail est déjà
disponible. U07 et U08 demandent de distinguer une attente de
données d'un refus, et de borner le travail et la résidence.

### P01 — Relier la disponibilité à la reprise observée

Raccorder le pilote Studio à une publication explicite de l'hôte,
sous les budgets de l'épisode. Après un `missingData`, finir de
régler le reçu d'arrêt, exposer l'attente et rendre les fenêtres.
Un événement récent ouvre la recherche depuis une observation
arrêtée encore valide. L'annulation reste disponible pendant
l'attente. Une première qualification utilise les scènes de
développement et la physique hôte déjà déclarées.

Un sondage à chaque image chargerait plusieurs fois le même
détail. Un pilote de reprise supplémentaire dupliquerait la
gestion de l'autorité et du reçu. Comparer les points d'entrée
existants puis garder celui qui compose le même propriétaire
de mouvement, le fournisseur et `refreshTopology`.
[Detour](https://recastnav.com/classdtNavMesh.html) ·
[LaValle](https://lavalle.pl/planning/ch7.pdf) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### Critères de fin

1. Le scénario atteint une frontière confirmée et expose distinctement
   l'arrêt en cours, l'attente de détail et la reprise.
2. L'événement avant règlement reste sans effet physique. Les notifications
   répétées ou périmées ne reconstruisent aucune requête.
3. L'annulation pendant l'attente empêche le redémarrage. Une couverture
   ou un budget insuffisant reste un refus explicite.
4. Le scénario confirme l'arrivée au même but après publication de la
   disponibilité. Mesurer le travail et la résidence et rejouer les
   régressions directes du pilote Studio.

### Prochaine action

Comparer le propriétaire de reprise de `RegionalJourney` et le
fournisseur partagé des parcours Ground et Volume. Identifier où
conserver la seule observation d'arrêt et accepter un événement
sans conserver le chemin ou les fenêtres périmés.
