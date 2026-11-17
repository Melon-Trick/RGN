# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md) selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) **18/22**, objectif actif.

## Tâche courante — T173 — Contrats d'exécution, de ressources et d'extensions

### P03 — Propager les refus entre la validation du corps et la politique de phase

#### Contexte

U03, U05, U07, U19–U22. L'hôte décrit ses mouvements et observe les effets.
La session possède la réparation et au plus une exécution. Le planning,
le monde observé et l'admission ont des révisions et responsabilités
distinctes. Le point des contrats reste ouvert dans le backlog.
Le [contrat d'exécution](docs/kernel.md#observed-execution), le
[raccord incrémental approuvé](docs/navigation.md#raccord-incrémental-haut-niveau--accord-t15-p09p12)
et la [reprise depuis le monde courant](docs/kernel.md#stopped-connector-live-revision)
définissent le comportement de référence. La [préparation](docs/kernel.md#movement-gravity-revision)
appelle un modèle substituable puis délègue la validation du corps à l'hôte.
L'exécution peut ajouter une politique de phase après cette validation. La
tentative physique garde les erreurs d'échantillonnage et de ressources.

#### Décision, alternatives et limites

Vérifier la frontière entre la validation du corps et le rappel de politique
de phase. Utiliser un modèle et une exécution réels avec un hôte instrumenté.
Les refus de trajectoire et de scratch font partie du résultat de préparation.
Confirmer le statut, les crédits et l'absence de commande. Corriger les défauts
reproductibles dans les propriétaires existants et rejouer les contrats
directs. Une politique ne valide un candidat que si les contrôles qui la
précèdent ont réussi.

Une campagne générale ferait aussi tourner des familles intactes et
reconstruirait davantage d'exécutables. Un contrôle uniquement côté
binding laisserait les effets réels et les limites du noyau à déduire
des statuts. La qualification du modèle d'essai porte sur ses capacités
déclarées et ses perturbations. Les corps et hôtes supplémentaires
conservent leurs propres critères. Un changement de révision bloque la
publication du candidat. Les rappels prennent fin sur le thread propriétaire.

Sources appliquées à la revue
[Nav2, suivi, progression et observation](https://ros-navigation.github.io/mkdocs.nav2.org/lyrical/configuration_and_development/configuration_guide/core_servers/controller_server/),
[MuJoCo, séparation lecture, commande et intégration](https://mujoco.readthedocs.io/en/stable/programming/simulation.html#simulation-loop),
[PX4, commande et limites par étage](https://docs.px4.io/main/en/flight_stack/controller_diagrams).

#### Validation et prochaine action

Utiliser le [périmètre ciblé](tools/test/DEVELOPMENT.md) des politiques de
phase. Les cinq cas existants passent sous Windows et Linux x64. Dans
`PhaseWorld`, le validateur du corps peut retourner `ready`
après un échec d'une requête de trajectoire. Vérifier si `validatePrepared`
est alors appelé malgré le refus mémorisé par la tentative physique.
Ajouter le témoin à `phase-policy-barriers` avec une vue physique de test
qui ignore le refus d'un échantillon. Relever le résultat avant de choisir
le raccord commun pour la politique et les autres validations composées.

Clôturer T173 quand les contrats d'exécution, de ressources et d'extensions
des propriétaires de ce point sont renseignés et qualifiés dans leur
périmètre physique ou explicitement bornés. Conserver dans docs/ la
preuve, les limites et les commandes. Les qualifications 2D/2,5D/3D,
steering et multi-agent suivent sur le même noyau.
