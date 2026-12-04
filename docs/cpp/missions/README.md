# Missions, actions et Robot

Une mission décide **quelle action lancer et quand**. Une session de navigation décide **quel déplacement proposer**. L'hôte observe les conditions, applique les effets et rapporte les résultats. Vous pouvez utiliser la logique de mission seule, ou ouvrir un `Robot` qui réutilise la même chaîne de navigation.

## Conditions et décisions

`ConditionBuilder` compose un arbre borné de prédicats. Le registre de faits/observations hôte donne vrai, faux, inconnu ou un statut de calcul. Gardez inconnue une donnée indisponible. Gardes et prédicats doivent être stables durant une évaluation, bornés et sans effet.

| Opération | Sémantique |
| --- | --- |
| `all().…end()` | Toutes les conditions doivent être vraies. Un faux tranche. |
| `any().…end()` | Au moins une condition doit être vraie. Un vrai tranche. |
| `negate().…end()` | Inverse vrai et faux et conserve inconnu. |
| `exclusiveOr().…end()` | XOR binaire. Les entrées inconnues qui empêchent la décision restent inconnues. |
| `exactlyOne().…end()` | Exactement une condition est vraie. Plusieurs vrais suffisent à exclure le résultat. |
| `test(predicateId)` | Lit un prédicat via la source fournie au runtime. |

`DecisionBuilder` propose `ifThen`, `elseIf`, `otherwise` et `onUnknown`. Respectez l'ordre des gardes. Une condition indécidable peut empêcher de sélectionner une branche de priorité inférieure. Exemple. Si le dock est libre et le niveau de batterie bas, demander un trajet vers le dock. Si la disponibilité du dock est inconnue, attendre une observation cohérente, plutôt que d'engager le déplacement.

## Déclarer une machine

`StateMachine` est la définition immuable. Chaque `MissionInstance` possède ses faits, événements, minuteries, historique et actions. Les faits et charges utiles sont typés **unit, boolean, integer ou real**. Déclarez le type, l'état initial et les transitions avant d'ouvrir une instance.

```cpp
rgn::StateMachineBuilder builder(missionRevision, definitionLimits, context);
const rgn::MissionStateId idle{1}, done{2};
const rgn::MissionEventId finish{1};
auto built = builder
    .state(idle)
    .state(done, true)
    .initial(idle)
    .event(finish, rgn::MissionValueKind::unit)
    .transition({idle, finish, done})
    .build();
```

Vérifiez le résultat, ouvrez la définition avec les plafonds d'instance et publiez l'événement. Avancez avec un temps monotone en nanosecondes. Une définition peut être partagée par plusieurs instances. Donnez à leur exécution des propriétaires distincts.

- **Transition**. Donnez source, événement, destination, priorité éventuelle, comparaison de valeur ou garde, et écritures de faits. Le schéma borne ce que la transition peut produire.
- **Hiérarchie**. Regroupez plusieurs états sous un état composé. Déclarez un enfant initial. `MissionHistory::none` redémarre selon l'initialisation, `shallow` se rappelle l'enfant actif, et `deep` sa descendance. Une entrée par historique est explicite.
- **Timer**. `after(state, event, delay)` fournit une échéance liée à l'état. Finissez le traitement des événements et transitions au rythme du propriétaire.
- **Sous-machine**. `MissionSubmachine` se monte avec ports d'événements et de sortie typés. Exemple. Une mission « livraison » délègue un cycle de recharge autonome, puis reçoit un résultat via le port de sortie.

## Décrire les actions

`MissionActionBuilder` définit les schémas d'effet, types d'entrée/sortie et ressources exclusives. Composez `sequence`, `parallel` et `invoke`. Deux actions nécessitant la même ressource ne doivent pas recevoir une autorisation concurrente. La politique de concurrence et la limite d'actions sont explicites.

Le moteur produit un ordre de début ou d'arrêt avec un ticket. L'hôte retourne une acceptation, un refus, une réussite, un échec ou une annulation selon l'étape. Un ordre accepté conserve sa ressource tant qu'il n'a pas reçu l'issue prévue. L'annulation demande un arrêt, puis attend toujours son reçu. Utilisez `act` pour associer un plan d'action à une transition et publier ses effets de mission par les ports prévus.

**Exemple.** Un robot approche de sa cible, immobilise le châssis, manipule une charge, puis repart. L'approche et le redépart requièrent tous deux la ressource de mouvement. Une caméra peut fonctionner en parallèle si sa ressource et ses effets sont indépendants. Déliez la destination suivante et le reçu d'arrivée précédente par deux identités d'action propres.

## Relier une mission à la navigation

Configurez le `RobotBuilder` avec une mission, un profil compatible avec la réparation, un contexte de navigation, un `RobotHost` et les clés d'action qui désignent le mouvement.

```cpp
auto result = rgn::RobotBuilder(owner, body)
    .mission(mission)
    .usingProfile(profile)
    .in(navigation)
    .host(robotHost)
    .navigationActions(navigationActionIds, movementResource)
    .open(robotLimits, openContext);
```

L'interface `RobotHost::resolveNavigation` convertit un ordre de mission en demande de navigation. Pour utiliser le suivi, donnez aussi l'entrée cohérente via `resolveFollowing`. À chaque frame, avancez la mission, relisez l'action, puis proposez et recevez les commandes de mouvement avec les méthodes du robot. Les actions restantes passent par le port d'effets générique. L'instance de mission ne crée pas une seconde autorité physique. Une arrivée ou annulation de mission reste suspendue à la bonne observation et au bon reçu. Le profil limite séparément planification, exécution et travail des callbacks.

[Conditions C++](../../../modules/rgn-kernel/tests/mission_condition_tests.cpp) ·
[Hiérarchie et timers](../../../modules/rgn-kernel/tests/mission_hierarchy_tests.cpp) ·
[Actions et ressources](../../../modules/rgn-kernel/tests/mission_action_tests.cpp) ·
[Parcours Robot, suivi et interruption dans les contrats C++](../../../modules/rgn-kernel/tests/navigation_session_tests.cpp) ·
[Robot et port hôte](../../../modules/rgn-kernel/include/rgn/mission/robot.h).
