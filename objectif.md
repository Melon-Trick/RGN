# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md) selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) **18/22**, objectif actif.

## Tâche courante — T173 — Contrats d'exécution, de ressources et d'extensions

### P04 — Qualifier l'assemblage des propriétaires depuis une demande d'agent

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
Les [validations composées](docs/kernel.md#composed-movement-validation)
gardent les refus de la tentative avant leurs rappels de politique.

#### Décision, alternatives et limites

Relier les contrats signés des propriétaires aux preuves de leurs parcours
réels depuis les mêmes builders C++. Comparer les plans et sessions Ground
et Volume, le partage et la restitution des entrées, les refus avant rappel
et les effets physiques observés. Documenter les limites des providers et
de l'hôte, les ressources contrôlées et les familles d'extensions qualifiées.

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

Utiliser le [périmètre ciblé](tools/test/DEVELOPMENT.md) des demandes
d'agent. Les cinq catégories passent sur Windows et Linux x64.
Rattacher ces catégories à D02, D03, D04, D05, D06 et D08.
Vérifier chaque preuve du noyau et de l'hôte avant de mettre à jour le
point du backlog. Ouvrir ensuite la qualification dimensionnelle.

Clôturer T173 quand les contrats d'exécution, de ressources et d'extensions
des propriétaires de ce point sont renseignés et qualifiés dans leur
périmètre physique ou explicitement bornés. Conserver dans docs/ la
preuve, les limites et les commandes. Les qualifications 2D/2,5D/3D,
steering et multi-agent suivent sur le même noyau.
