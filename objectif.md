# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24p — Raccorder la dérive passive à la locomotion

### Contexte et exigences

U02, U03, U04, U06 et U19 demandent des modes composables
exécutés par les mouvements déclarés par l'hôte. `COAST`
préserve le cap en laissant la vitesse évoluer selon la
dynamique passive. Le [freinage demandé](docs/kernel.md#steering-brake)
dispose de sa propre consigne. Le
[banc Paper](docs/build.md#minecraft-ground-pending) attend
l'acceptation de l'EULA.

### P01 — Auditer les mouvements réalisables sans poussée de translation

Comparer une prédiction passive de l'hôte, un modèle de
mouvement déclaratif qui représente sa dynamique et une
préférence de vitesse dérivée. Définir les préconditions
de cap, de contact et de couverture, ainsi que la politique
si l'évitement ou un autre axe demande une correction active.
Réutiliser le contrôle de trajectoire et l'autorité existants.

Une accélération nulle demande de maintenir une vitesse,
ce qui peut exiger une force. Une décélération arbitraire
fixerait un amortissement à la place de l'hôte. Une coupure
d'actuation sans preuve perdrait la trajectoire entre les
observations. La dynamique, son repère et les capacités
physiques doivent être fournis par l'hôte.
[MuJoCo, forces passives et actuation](https://mujoco.readthedocs.io/en/stable/computation/index.html#passive-forces) ·
[Box2D, amortissement et contacts](https://box2d.org/documentation/md_simulation.html) ·
[Reynolds, steering et locomotion](https://www.red3d.com/cwr/steer/gdc99/)

### Critères de fin

1. Définir une consigne et une capacité hôte explicites,
   avec les hypothèses de dynamique et de cap.
2. Qualifier la composition et les refus sur perte de
   capacité, d'observation ou de couverture.
3. Observer la dérive et la vitesse réellement intégrées,
   sous l'autorité et les budgets existants.
4. Documenter les résultats et les limites, avec les
   régressions directes.

### Prochaine action

Auditer la préparation physique, la résolution d'endpoint
et les phases existantes afin de distinguer une trajectoire
passive vérifiée d'une commande de vitesse active.
