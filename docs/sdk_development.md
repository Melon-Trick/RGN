# Développer le SDK C++ et Java

Commencer par le contrat de la fonctionnalité et son propriétaire, puis composer
les validations correspondantes. La [passation](HANDOFF.md) décrit les limites
actuelles ; la [carte des frameworks](frameworks.md) sert à trouver un service
existant. Ce guide ne déclare pas le projet entièrement simplifié.

## Retrouver le bon étage

| Besoin | C++ | Java | Retour ciblé |
| --- | --- | --- | --- |
| Navigation hôte, agents, monde | `engine/navigation_engine.h` ; [contrat Engine](navigation_engine.md) | `NavigationEngine`, types `navigation.*` ; [SDK](../bindings/java/README.md) | `session-actions`, puis contrats du domaine concerné |
| Routage incrémental et champs | `planning/incremental/navigation_incremental_routes.h` | `navigation.world.IncrementalConfig` et `IncrementalSetup` | `incremental`, ou `incremental-kernel` pour le noyau isolé |
| Préparer un mouvement | `motion/control/movement_preparation.h` | `navigation.movement.PreparedMovement` | `movement-preparation-core`, puis `movement-preparation` |
| Préparer une cohorte au repos | `motion/control/stationary_cohort_preparation.h` | `navigation.coordination.guidance.PreparedStationaryCohort` | `stationary-cohort-preparation` ; variante `-headless` selon le build |
| Exécuter des mouvements réservés | `motion/control/reserved_movement_continuation.h` | `navigation.movement.ReservedMovementContinuation` | `movement-continuation` |
| Configurer/publier la cohorte Studio | `tools/editor/include/rgn_editor/coordination/cohorts/cohort_publication.h` ; [contrat](studio_reserved_execution.md) | Consommateur du SDK natif, aucun algorithme Java à ajouter | `stationary-cohort-publication` ; `stationary-cohort-policy` requiert le GUI |

Les chemins C++ de la table sont relatifs à `native/include/rgn/`, sauf Studio ;
les packages Java sont relatifs à `fr.vriege.rgn`. Les scopes comprennent leurs
gardes et consommateurs déclarés dans le catalogue, pas tout le projet.

## Une modification, un pipeline partagé

1. Décrire entrées, résultats/refus, unités, ownership, capacité, contrôle et
   budget dans le contrat de la fonctionnalité. Conserver les refus explicites
   des domaines incompatibles. Les réglages utilisateur et défauts appartiennent
   au [schéma partagé](configuration_architecture.md).
2. Composer les services du propriétaire. Un nouvel algorithme implémente le
   [contrat de sa famille](algorithm_strategies.md), avec inscription centrale ;
   ses consommateurs n'ajoutent pas leur propre dispatch. Un adaptateur ou une
   transition de publication ne justifie pas de recopier un algorithme.
3. Exposer les valeurs à la frontière C dans le [souspackage propriétaire](../native/src/ffi/readme.md).
   Faire suivre Java par son transport `internal`, puis son type public sous
   `navigation`. Les noms qualifiés Java restent dans les imports. Garder les
   contrats de durée de vie et les refus natifs ; aucun solveur recopié en Java.
4. Ajouter la régression au propriétaire et rejouer ses consommateurs historiques.
   Combiner le parcours natif et `bindings` si nécessaire. Les contrats natifs,
   ABI, FFM, styles et Javadoc sont ainsi demandés dans une commande, avec un seul
   graphe Gradle. Un scope qui inclut déjà Java ne le lance pas deux fois.
5. Vérifier les autres consommateurs exposés : Studio, codec, contrôles, rapports,
   rendu. Supprimer les chemins remplacés après découverte CMake/CI/scripts/docs
   et tests ; conserver les anciens contrats encore utiles. Documenter le lot
   validé et les limites dans le suivi existant.

La cohorte illustre une frontière à conserver : **préparer → revalider les
sources et l'état hôte → publier atomiquement → exécuter les réservations**.
`PreparedStationaryCohort` ne publie ni réservation ni pose. L'hôte revalide les
identités, permissions et observations réelles, puis utilise l'exécuteur natif.
La préparation exige le repos exact ; un arrêt physique n'est pas un setter de
vitesse. Voir les [garanties de capture](stationary_cohort_preparation.md) et
la [continuation](movement_continuation.md) avant d'étendre cette composition.

## Trouver et lancer le retour utile

```sh
python tools/test/development.py --list-scopes cohort
python tools/test/development.py --scope stationary-cohort-publication --scope bindings --build build/Windows/editor --plan
python tools/test/development.py --scope stationary-cohort-publication --scope bindings --build build/Windows/editor --publication
```

Sous Linux, remplacer `--build` par l'arbre configuré correspondant ; sous Windows,
utiliser JDK25 et les outils du toolchain configuré. Aucun arbre n'est reconfiguré
ou téléchargé par ce runner. Les caches Java suivent le build natif. Les options
et limites sont dans [la boucle de développement](../tools/test/DEVELOPMENT.md).

Le catalogue est la source des sélections : aucune liste de cibles à recopier
dans ce guide ou un nouveau script. `--plan` n'exécute aucun test. Un retour
ciblé réussi ne clôt pas un comportement ou une performance : corpus externe,
replays et comparatifs restent nécessaires selon la modification.

## Simplification encore nécessaire

La cohorte expose encore un membre Java à 16 paramètres et des étapes de
publication explicites ; le parcours C++ emprunte plusieurs ressources dont les
durées de vie doivent être garanties. Prochaine tranche : une entrée de domaine
nommée autour de ces données, utilisée par les consommateurs réels, sans nouvelle
permission implicite ni double orchestration. Conserver le noyau, les quotas et
les contrats natifs ; qualifier l'ergonomie C++ et Java sur le même cas d'usage.
Ce travail accompagne la récupération Ground encore ouverte dans PLAN-001.
