# Contrat des requêtes de plugins

L'API de plugins 1.4 conserve les préfixes binaires précédents. Depuis 1.2,
les callbacks reçoivent les paramètres de recherche et métadonnées des providers.
Les ABI hôtes 1.40/1.41 ajoutent leur création C/Java ; 1.42 ajoute les
[services de politiques et d'observation](query_services.md).

## Configuration

`RgnPluginPathRequest::configuration` est emprunté pendant le callback. Vérifier
`struct_size` avant de lire ce champ avec un ancien hôte. `configuration.path`
porte les 30 champs de politique déjà exposés par `RgnNavigationPathQuery` ;
`slope_weight` et `action_weight` complètent la politique native. Une seule table
sert à décoder les requêtes C et à encoder la capture destinée aux plugins.
Le propriétaire est `engine/plugins/plugin_query_configuration.h` : projection
privée de valeurs, sans reconstruction des propriétaires d'exécution/callbacks.
L'identité wire nulle est refusée sans affecter ce champ. Les autres identités
sont décalées de un vers les enums natives à type sous-jacent fixe ; une identité
non nulle inconnue reste inconnue jusqu'au refus par `QueryOptions::valid()`.
La conversion C++ définie ne constitue donc pas une admission métier. Les
appelants conservent leur validation de préfixe/version et ne publient pas une
configuration refusée ; la projection seule ne promet pas de rollback de sa sortie.

Les pointeurs de politiques et d'observation ne sont pas des paramètres
sérialisables. En l'absence de ports d'invocation, leur présence produit
`invalidRequest`, avec un message explicite, au lieu d'être ignorée. La sélection
de politiques de plugins pour les planners intégrés reste disponible. Le champ
`attached_features` indique les propriétaires de services attachés et le budget
scratch de l'orchestration extérieure ;
il ne certifie pas l'admission des allocations du plugin.

L'annulation et le délai restent dans `request.control`. L'hôte les vérifie
avant et après le callback. Un callback qui ne coopère pas peut toujours bloquer
pendant son exécution ; cette vérification ne constitue pas une préemption.

## Providers

`query_capabilities` utilise le contrat commun `RgnQueryCapabilities`. Les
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

## Ports complémentaires

Les [résultats complets](path_data.md), [services de requête](query_services.md),
[loaders](volume_streaming.md), [archives](world_archives.md) et le
[runner de modèles](editor_dynamics.md) sont livrés. Le writer historique de
points reste distinct du transfert de Path complet. Les [providers hôtes](host_provider_services.md)
peuvent fournir inspection et captures physiques ; le descripteur de plugin
ne gagne pas implicitement ces callbacks. Voir l'[inventaire](extensibility_audit.md).
