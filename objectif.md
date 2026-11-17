# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md) selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) **18/22**, objectif actif.

## Tâche courante — T173 — Contrats d'exécution, de ressources et d'extensions

### P01 — Vérifier la reprise physique sous l'autorité de session

#### Contexte

U03, U05, U07, U19–U22. L'hôte décrit ses mouvements et observe les effets.
La session possède la réparation et au plus une exécution. Le planning,
le monde observé et l'admission ont des révisions et responsabilités
distinctes. Le point des contrats reste ouvert dans le backlog.
Le [contrat d'exécution](docs/kernel.md#observed-execution) et le
[raccord incrémental approuvé](docs/navigation.md#raccord-incrémental-haut-niveau--accord-t15-p09p12)
définissent le comportement de référence.

#### Décision, alternatives et limites

Rejouer d'abord les témoins de session existants dans les arbres C++ Windows
et Linux. Vérifier les chemins publics qui reçoivent un changement de monde
pendant un mouvement engagé et les preuves requises avant une nouvelle
admission. Ce passage permet d'identifier le premier écart reproductible
en séparant coût de planning, coût du contrôle physique et crédit restant.
Corriger dans le propriétaire qui garantit l'effet. Reprendre ses tests
directs et, si la projection Java est touchée, son consommateur installé.

Une campagne générale ferait aussi tourner des familles intactes et
reconstruirait davantage d'exécutables. Un contrôle uniquement côté
binding laisserait les effets réels et les limites du noyau à déduire
des statuts. La qualification du modèle d'essai porte sur ses capacités
déclarées et ses perturbations. Les corps et hôtes supplémentaires
conservent leurs propres critères.

Sources appliquées à la revue
[Nav2, suivi, progression et observation](https://ros-navigation.github.io/mkdocs.nav2.org/lyrical/configuration_and_development/configuration_guide/core_servers/controller_server/),
[MuJoCo, séparation lecture, commande et intégration](https://mujoco.readthedocs.io/en/stable/programming/simulation.html#simulation-loop),
[PX4, commande et limites par étage](https://docs.px4.io/main/en/flight_stack/controller_diagrams).

#### Validation et prochaine action

Utiliser le [périmètre ciblé](tools/test/DEVELOPMENT.md) sur le même
exécutable de contrats de session. Valider l'admission sol/volume après
édition, la conservation de l'autorité et du reçu en attente, les
ressources de la réparation mobile, la fraîcheur du départ après arrêt
et le changement de révision avec connecteur validé. Relever les causes,
crédits et effets observés. Les cinq témoins passent sous Windows x64
et Linux x64 dans WSL, à partir du même exécutable de session par OS.

Prochain témoin dans `stop-connector` : la source résout le connecteur
pendant un changement de révision du monde courant. La revue de
`Session::change` relève une lecture de la révision courante avant la
résolution et une autre après `prepareMovement`. Vérifier par un test
si la préparation physique peut encore appeler le monde entre ces deux
lectures. Observer le statut, le crédit, les rappels et la conservation de
l'épisode. Corriger l'ordre au propriétaire si le témoin échoue.

Clôturer T173 quand les contrats d'exécution, de ressources et d'extensions
des propriétaires de ce point sont renseignés et qualifiés dans leur
périmètre physique ou explicitement bornés. Conserver dans docs/ la
preuve, les limites et les commandes. Les qualifications 2D/2,5D/3D,
steering et multi-agent suivent sur le même noyau.
