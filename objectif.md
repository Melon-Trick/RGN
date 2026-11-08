# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T163 — Préférences latérales sur guide daté en C et Java

### Contexte et exigences

[T25c](docs/kernel.md#passing-side) qualifie KEEP_SIDE, PASS_LEFT et
PASS_RIGHT dans le noyau. Les bindings savent déjà composer une
correction normale. U02, U06 et U25 demandent que l'hôte puisse
obtenir cette correction à partir du même guide et des mêmes
observations qu'en C++.

### Décisions à éprouver

Exposer les deux résolveurs natifs. L'hôte choisit le côté et fournit
le repère orienté, ses bornes et les révisions et instants attendus.
Pour le passage, il transmet l'observation courante et l'échantillon
des enveloppes conservatrices du corps et de l'obstacle. Renvoyer la
correction normale existante et le travail consommé. Réutiliser
`Steering.PlaneCorrection` pour composer le résultat avec le
guidage longitudinal.

Un décalage constant perdrait l'effet du gabarit. Une sélection
réciproque du côté ou un créneau réservé changerait la responsabilité
de la décision. La correction est une préférence à recalculer aux
frontières. Le préparateur valide ensuite le balayage et les capacités
physiques avant toute prise d'autorité.
[Moussaïd et al.](https://arxiv.org/abs/0908.3131) ·
[Snape et al.](https://gamma.cs.unc.edu/HRVO/HRVO-T-RO.pdf) ·
[SUMO](https://sumo.dlr.de/docs/Simulation/Safety.html#lane-changing-model).

### Validation et prochaine action

Comparer les côtés et le maintien au noyau, y compris le signe,
les enveloppes dissymétriques et le décalage impossible. Vérifier
les refus du guide ou du corps périmé et les quotas de travail
et de conversion. Composer la correction retournée avec le
guidage d'une phase et vérifier le refus physique du côté obstrué.
Rejouer les contrats ciblés C++, C et Java et le paquet installé
sous Windows et Linux x64.
