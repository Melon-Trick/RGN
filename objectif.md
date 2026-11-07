# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T50 — Qualifier trois agents dans le pilote Studio

### Contexte et exigences

Le [calendrier du noyau](docs/kernel.md#coordination-slot-search)
et les transactions de groupe ont des capacités explicites.
Le [pilote Studio](docs/studio.md#studio-rolling-coordination)
qualifie la progression et les reçus sur deux corps.
U02 et U07 demandent un moteur multi-agent sous quotas.
Les limites au-delà de la paire doivent être démontrées avec
l'hôte physique et ses reçus.

### P01 — Mesurer la composition au-delà de la paire

Exercer trois agents avec les contrats actuels de routes,
créneaux, contrôle continu et règlement. Conserver l'autorité
de chaque corps, la même horloge de groupe et les budgets.
Réutiliser les vues du calendrier et la transaction physique
existante. Séparer la cardinalité du pilote de la présentation
des deux scènes actuelles.

Comparer un conducteur paramétré à trois pilotes de paire.
La décomposition en paires ne garantit pas l'admission commune.
Les créneaux et les transitions ne s'engagent qu'après une
preuve compatible avec le groupe. Borner explicitement le
scratch et distinguer les refus physiques des quotas.
[Silver](https://ojs.aaai.org/index.php/AIIDE/article/view/18726) ·
[Li et al.](https://arxiv.org/abs/2005.07371) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### Critères de fin

1. Exécuter et observer trois corps au sol et en vol sur des
   routes déclarées, avec séparation continue et une seule horloge.
2. Exercer une contention qui demande un créneau ordonné et un
   refus avant effet sur une transaction non admissible.
3. Régler des reçus individuels sans perdre le préfixe ni autoriser
   une avance sous un reçu inconnu. Vérifier la restitution.
4. Mesurer le travail et la mémoire. Rejouer les scénarios à deux
   agents directement concernés par la composition.

### Prochaine action

Auditer la frontière entre les tableaux à deux entrées du
pilote et les vues sous quota du noyau. Identifier le point
d'entrée physique réutilisable en Ground et Volume.
