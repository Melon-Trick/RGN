# Reconsidérer un trajet sous congestion

ABI 1.89. La collecte de trafic modifie le coût des prochaines recherches.
L’arbitrage, activé séparément **par agent**, permet aussi de remplacer un trajet
déjà suivi. L’avoidance locale continue à traiter les interactions immédiates.

```cpp
engine.setCongestion(traffic); // source initialisée, portée world
auto agent = engine.agent([](auto& a) {
    a.traffic([](auto& t) {
        t.automatic().interval(2).cooldown(5).gain(.5, .1).prediction(.05F, 4096);
    });
});
// engine.update(agent, observation, dt) déclenche les vérifications admissibles.
auto result = engine.trafficStatus(*agent);
```

```java
engine.congestion(traffic);
var agent = engine.agent(a -> a.traffic(t -> t
    .enabled(true).intervalSeconds(2).cooldownSeconds(5)
    .minimumGainSeconds(.5).minimumGainRatio(.1)
    .forecastTimeStep(.05f).maximumForecastSteps(4096)));
var result = agent.trafficStatus();
```

Les mêmes champs sont exposés par `BtsTrafficSettings`,
`bts_navigation_engine_set_traffic` et `bts_navigation_engine_get_traffic`.
Les valeurs par défaut viennent de `config/navigation.schema.json`.

## Décision

Une seule capture immuable du trafic sert à la recherche candidate et à la
comparaison. Les deux contrôleurs sont simulés depuis **la même observation**,
avec leurs curseurs propres, jusqu’à l’arrivée et l’arrêt. Le score est la durée
physique prévue plus le coût spatial de congestion divisé par la vitesse maximale.
Cette pénalité exprime une préférence ; elle n’est pas une mesure de temps passé
dans un bouchon. Les politiques de recherche de l’hôte restent appliquées à la
sélection du candidat et ne sont pas converties arbitrairement en secondes.

Le candidat doit améliorer le score d’au moins le gain absolu **et** le gain
relatif configurés. Un gain nul ne remplace jamais le trajet. Le délai entre
changements s’ajoute à l’intervalle des vérifications. Une capture vide permet
également de réexaminer un détour lorsque le trafic disparaît.

Une publication conserve l’identité de la demande, la file des destinations et
la vitesse/accélération observées. Un refus de recherche, de prévision, de quota
ou de génération conserve le trajet et le contrôleur actifs. Les invalidations
géométriques et recalculs nécessaires suivent leur procédure de récupération
habituelle ; l’hystérésis ne maintient pas volontairement un terrain périmé.

`DEFERRED`, `RETAINED`, `REPLACED`, `UNSUPPORTED` et `FAILED` décrivent la tentative
d’arbitrage. `FAILED` ne signifie pas que la navigation active a échoué. Les
scores ne sont interprétables ensemble qu’après une comparaison réussie.

## Studio et coût

Activer la collecte dans **Chronologie → Trafic global**, puis **Propriétés de
l’agent → Adaptation au trafic**. Les réglages sont conservés dans
`actors[].traffic_routing`, les résultats dans le rapport de navigation et les
captures de la chronologie. GUI et headless utilisent le même runner et le même
comparateur natif. Le rapport contient le nombre de vérifications/changements,
les scores, le travail de prévision et la durée du dernier arbitrage.

Le calcul est actuellement **synchrone**, désactivé par défaut. Une tentative
comprend une recherche et jusqu’à deux prévisions de `maximumForecastSteps` pas.
L’intervalle ne constitue pas un budget en millisecondes. Réduire les quotas ou
espacer les vérifications pour les grands groupes ; la préparation asynchrone
avec réconciliation depuis une observation plus récente reste à développer.

Le contrat couvre un segment cinématique continu, au sol ou en volume. Les
réservations demandent une décision collective suivie d’une nouvelle admission ;
les actions, modèles dynamiques et `noLocomotion` ne sont pas arbitrés ici et
retournent `UNSUPPORTED`. Studio refuse également ses politiques génériques
externes dans cet adaptateur ; Engine compose celles de sa demande retenue.
L’hystérésis par agent ne garantit pas l’absence d’oscillation collective dans
une foule : ce point reste suivi dans PLAN-001.

Lazy Theta* conserve désormais l’arête ordinaire lorsqu’un raccourci visible
coûte davantage. Le test pondéré couvre A*, Theta* et Lazy Theta*, trois échelles
et les deux directions, avec un échec démontré sur l’ancienne implémentation.
