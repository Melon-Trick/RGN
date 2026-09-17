# Contrat des requêtes de plugins

L'API de plugins 1.2 conserve les préfixes binaires 1.0/1.1. Elle ajoute une
capture des paramètres de recherche et les métadonnées des providers. L'ABI
hôte reste 1.39 : ce lot n'ajoute pas encore la création d'un provider ou planner
personnalisé depuis Java.

## Configuration

`BtsPluginPathRequest::configuration` est emprunté pendant le callback. Vérifier
`struct_size` avant de lire ce champ avec un ancien hôte. `configuration.path`
porte les 30 champs de politique déjà exposés par `BtsNavigationPathQuery` ;
`slope_weight` et `action_weight` complètent la politique native. Une seule table
sert à décoder les requêtes C et à encoder la capture destinée aux plugins.

Les pointeurs de politiques et d'observation ne sont pas des paramètres
sérialisables. En l'absence de ports d'invocation, leur présence produit
`invalidRequest`, avec un message explicite, au lieu d'être ignorée. La sélection
de politiques de plugins pour les planners intégrés reste disponible. Le champ
`attached_features` indique le budget scratch de l'orchestration extérieure ;
il ne certifie pas l'admission des allocations du plugin.

L'annulation et le délai restent dans `request.control`. L'hôte les vérifie
avant et après le callback. Un callback qui ne coopère pas peut toujours bloquer
pendant son exécution ; cette vérification ne constitue pas une préemption.

## Providers

`query_capabilities` utilise le contrat commun `BtsQueryCapabilities`. Les
ensembles d'algorithmes et de fonctionnalités doivent être connus et disjoints.
Un descripteur invalide annule toutes les inscriptions du chargement. Les
descripteurs historiques, réellement plus courts, restent acceptés et déclarent
des capacités inconnues. Leurs nouveaux champs ne sont jamais lus.

`revision(user_data)` doit changer avec le snapshot du provider. Zéro signifie
inconnu. Une modification pendant la recherche produit `staleVolume` et aucun
trajet. Les objets résolus conservent la bibliothèque après son retrait des
registres. Ce contrat ne rend pas thread-safe un monde que son propriétaire
modifie sans synchronisation.

## Résultats

Tout refus du writer invalide le résultat entier, même si le plugin ignore le
code de retour et annonce un succès. Une longueur calculée non finie est refusée,
même si les coordonnées des points sont finies. Les configurations invalides sont refusées
avant l'appel. Les échecs ne publient pas de préfixe de trajet par accident.

## Suite ARCH-001

Les ports hôtes C/Java de création, les invocations de politiques/observateurs,
la production de topologie et les captures physiques personnalisées restent à
raccorder. Le writer historique ne représente pas tout `Path`. Loaders/archives
et consommation des modèles physiques par l'éditeur restent également ouverts.
La capture de paramètres ne suffit donc pas à déclarer l'unification terminée.
