# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md) selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) **18/22**, objectif actif.

## Tâche courante — T173 — Contrats d'exécution, de ressources et d'extensions

### P02 — Qualifier la frontière des extensions physiques

#### Contexte

U03, U05, U07, U19–U22. L'hôte décrit ses mouvements et observe les effets.
La session possède la réparation et au plus une exécution. Le planning,
le monde observé et l'admission ont des révisions et responsabilités
distinctes. Le point des contrats reste ouvert dans le backlog.
Le [contrat d'exécution](docs/kernel.md#observed-execution), le
[raccord incrémental approuvé](docs/navigation.md#raccord-incrémental-haut-niveau--accord-t15-p09p12)
et la [reprise depuis le monde courant](docs/kernel.md#stopped-connector-live-revision)
définissent le comportement de référence. La préparation physique appelle un
modèle substituable puis délègue la validation du corps à l'hôte.

#### Décision, alternatives et limites

Rejouer les témoins de préparation existants dans les arbres C++ Windows
et Linux. Vérifier l'admission entre la lecture du monde, la prédiction,
les requêtes de trajectoire et la validation. Relever la révision contrôlée
et le budget à chaque frontière. Corriger les défauts reproductibles dans
le propriétaire commun et reprendre ses tests directs, avec un consommateur
installé si la projection Java est touchée.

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

Utiliser le [périmètre ciblé](tools/test/DEVELOPMENT.md) des mouvements.
Comparer l'extension de modèle, la validation physique, la validité après
soumission des résultats, la limite de ressources et l'échantillonnage de
pose hôte. Dans `prepareMovement`, la gravité est lue dans le même appel
que `predict`. Vérifier avec un hôte instrumenté si un changement de
révision pendant cette lecture atteint la prédiction. Observer les appels,
le statut et les crédits réels avant de décider du point de contrôle.

Clôturer T173 quand les contrats d'exécution, de ressources et d'extensions
des propriétaires de ce point sont renseignés et qualifiés dans leur
périmètre physique ou explicitement bornés. Conserver dans docs/ la
preuve, les limites et les commandes. Les qualifications 2D/2,5D/3D,
steering et multi-agent suivent sur le même noyau.
