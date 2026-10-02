# Services des requêtes hôtes

ABI hôte 1.42, API plugins 1.4. Providers et planners partagent les mêmes
services empruntés, accessibles par `request.services()` en Java et par
`RgnPluginPathRequest::services` en C. Ils réutilisent les propriétaires attachés
à la requête et la validation des politiques natives.

## Déclaration et opérations

Déclarer les services effectivement pris en charge dans `query_services` du
descripteur C ou `.services(Set.of(QueryFeature.GENERIC_POLICY))` du setup Java.
La déclaration par défaut est vide. Un propriétaire attaché mais non déclaré
produit un refus avant d'appeler l'algorithme. Les anciens descripteurs courts
restent acceptés ; leur suffixe absent n'est pas lu. Les bits inconnus sont refusés.

| Service | Opération | Disponibilité |
| --- | --- | --- |
| Politique spatiale | `evaluate(context)` : filtre, coût, heuristique | Provider ou planner ; domaine, source, révision, repère et références sont conservés |
| Politiques historiques | `evaluateVoxel(operation, from, to, defaultValue)` | Planner avec snapshot Volume ; filtre, coût, heuristique, multiplicateur |
| Observation | `expanded(coordinate, cost)` | Planner Volume ; l'identité du volume est dérivée du snapshot |

`availableFeatures()` indique les propriétaires réellement attachés, pas les
services simplement déclarés. Sans propriétaire, une évaluation restitue la
valeur par défaut et l'observation ne fait rien. Les services voxels refusent
les coordonnées hors du snapshot, les valeurs négatives/non finies et les
valeurs de filtre autres que zéro ou un. Les services Volume ne sont pas
substitués par une approximation spatiale dans les providers génériques.

## Durée de vie et erreurs

En Java, les vues ne sont accessibles que depuis le thread du callback et
pendant son exécution. Les pointeurs C sont empruntés selon le même contrat ;
l'hôte C doit respecter cette durée de vie. Les appels concurrents concernent
des requêtes distinctes, chacune avec son état de validation.

Une exception d'une politique spatiale, une valeur invalide ou un appel de
service refusé invalide le résultat complet, même si l'algorithme ignore le
statut retourné. L'annulation et le délai gardent leurs statuts propres. Les
interfaces C++ historiques `noexcept` conservent leur contrat.

Déclarer un service engage l'algorithme hôte à l'utiliser correctement : le
framework ne peut pas prouver qu'une recherche personnalisée a appliqué chaque
filtre ou coût. Cette interface n'est pas une certification physique du trajet.

## Compatibilité et limites

La table principale garde 177 fonctions, 1 448 octets sur 64 bits. Les ajouts
sont des suffixes aux descripteurs et à la requête de plugins ; le layout de
`RgnNavigationPathQuery` reste inchangé. Java requiert l'ABI 1.42 et vérifie les
layouts natifs. Aucun propriétaire de callback n'est sérialisé dans une scène.

Le port d'observation sait invoquer un observer C++ attaché ; il n'ajoute pas
encore un propriétaire d'observer configurable dans `PathQuery` Java. Le writer
complet de `Path`, les loaders/archives, les pipelines/événements Engine et la
consommation des modèles physiques par le runner restent à exposer.

[Preuves Windows et limites](../test/benchmarks/reports/query-services-20260917/README.md).
