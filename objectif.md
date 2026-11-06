# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24n — Composer une consigne d'accélération

### Contexte et exigences

U02, U04, U06 et U19 demandent des stratégies configurables
et réalisées par les mouvements déclarés de l'hôte.
Le [steering direct](docs/kernel.md#direct-steering-setpoints)
accepte déjà une direction ou une vitesse. Les entrées
`ACCELERATE` et `MATCH_ACCELERATION` expriment une variation
de vitesse dans le temps. Le [banc Paper](docs/build.md#minecraft-ground-pending)
attend l'acceptation de l'EULA.

### P01 — Étudier une consigne de variation de vitesse

Comparer une accélération vectorielle et une direction avec
module en unités de longueur par temps carré. Étudier une
préférence obtenue à partir de la vitesse observée et de
l'intervalle de composition. Définir le sens d'une consigne
nulle, les limites vectorielles et la priorité de l'admission
physique et de l'évitement. Réutiliser les observations,
le registre et l'autorité existants.

Appliquer une force dans le registre mêlerait préférence et
locomotion. Une vitesse cible fixe perdrait la relation avec
l'intervalle réel. Une consigne persistante avec historique
ajouterait un propriétaire alors que la vitesse observée
fournit déjà le point de départ. Comparer la composition à
partir de la vitesse terminale et une contrainte dédiée sur
la trajectoire.
[Reynolds, limites du corps et locomotion](https://www.red3d.com/cwr/steer/gdc99/) ·
[PX4, consignes d'accélération et repères](https://docs.px4.io/main/en/flight_modes/offboard) ·
[LaValle, intégration de l'état](https://lavalle.pl/planning/ch14.pdf)

### Critères de fin

1. Exprimer la consigne en unités explicites dans le repère
   observé, avec paramètres et limites compatibles avec le profil.
2. Vérifier la variation de vitesse, la consigne nulle,
   les limites et la composition avec les autres axes.
3. Observer la réalisation physique au sol et en volume,
   ainsi que les refus, sous les quotas et le builder existants.
4. Documenter les résultats et les limites, avec les régressions
   ciblées du registre et de l'exécution.

### Prochaine action

Auditer la résolution de vitesse et sa relation avec les bornes
d'accélération. Distinguer la préférence intégrée d'une force
appliquée ou d'un certificat d'accélération.
