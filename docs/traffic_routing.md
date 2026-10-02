# Reconsidérer un trajet sous congestion

ABI 1.91. La collecte de trafic modifie le coût des prochaines recherches.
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

Les mêmes champs sont exposés par `RgnTrafficSettings`,
`rgn_navigation_engine_set_traffic` et `rgn_navigation_engine_get_traffic`.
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

Le calcul individuel est synchrone et désactivé par défaut. Une tentative comprend
une recherche et deux prévisions bornées ; l'intervalle n'est pas un budget en
millisecondes. Les modèles physiques utilisent le même pilote et les mêmes états complets que leur exécution. Actions et `noLocomotion` restent exclus de ce comparateur.

## Groupes réservés

`engine.reconsiderReservations(table, observations, trafficSettings, recoverySettings)`
recherche des alternatives pour les destinations retenues, compare deux horaires
réalisables puis publie le groupe entier uniquement si le gain le justifie. Les
deux horaires partent des mêmes observations, de la même table capturée et du
même trafic. Les temps d'attente avant départ comptent dans la somme des durées
d'arrivée ; les occupations finales des buts ne la gonflent pas.

```cpp
auto result = engine.reconsiderReservations(table, observations,
    NavigationTrafficSettings{}.interval(2).cooldown(5).gain(.5, .1)
        .prediction(dt, 4096),
    NavigationReservationRecoverySettings{}.step(dt).steps(4096)
        .points(100000).delay().orders(8));
```

```java
var result = engine.reconsiderReservations(table, observations,
    t -> t.intervalSeconds(2).cooldownSeconds(5)
        .minimumGainSeconds(.5).minimumGainRatio(.1)
        .forecastTimeStep(dt).maximumForecastSteps(4096),
    r -> r.step(dt).steps(4096).points(100000).delay(true)
        .orders(8));
```

L'appel Engine est explicite et synchrone. Il respecte l'intervalle et le délai
entre changements, même si l'appelant réorganise des groupes qui partagent des
agents. Il ne modifie pas l'identité des demandes. Une échéance, annulation,
capacité insuffisante ou réservation tierce incompatible conserve les routes
et horaires actifs. L'hôte sérialise les mutations du monde, l'horloge de la
table et les observations pendant cet appel, comme pour `replanReservations`.

Seul `result.traffic.decision == replaced` confirme la publication Engine.
`current` est toujours une prévision privée ; un statut `success` dans l'une des
deux prévisions ne suffit pas à prouver une publication. Le noyau pur
`compareReservedTraffic` ne publie jamais, même quand il recommande `replaced`.
Le C ABI utilise `rgn_navigation_engine_reconsider_reservations` avec deux
`RgnReservationRecoveryBuffer`. Les deux capacités sont contrôlées avant la
mutation ; ne jamais réessayer automatiquement un appel mutateur.

Dans Studio : **Chronologie → Trafic global → Arbitrage du groupe réservé**.
Activer la collecte et les réservations, puis la réévaluation du groupe. Le
worker utilise les mêmes comparateurs et contrôleurs que le headless, avec le
pas physique de la simulation. Le rendu continue ; le temps simulé attend le
résultat. Le retour est rejeté si la scène ou le temps simulé a changé. Les
réglages sont persistés dans `traffic.group_routing`, le pas effectif figure
dans le rapport et les diagnostics sont conservés par acteur dans la timeline.
Une future reprise sur une observation plus récente reste distincte de ce
modèle de simulation figée. Les callbacks externes Studio ne sont pas exécutés
sur ce worker ; l'Engine conserve sa composition des politiques hôte.

Le groupe couvre les segments continus Ground et Volume, cinématiques ou pilotés par modèle physique, dans Engine et Studio (ABI 1.94). Engine couvre aussi les routes composites avec actions prédites (ABI 1.108) ; Studio les compare aussi depuis ses prévisions physiques préparées (ABI 1.109).
l'hystérésis borne les changements, sans prétendre résoudre tout équilibre
de trafic d'une foule. Les formations/CBS et les alternatives géométriques
coordonnées restent suivies séparément dans PLAN-001.

## Captures de contrôleurs

`snapshotMotionController(controller)` capture le plan, les curseurs, la
progression et le freinage pour une prévision indépendante. Le plan doit être
continu ; un contrôleur sans ce plan est refusé. C expose
`rgn_movement_controller_snapshot` et `rgn_movement_controller_set_motion_plan` ;
Java expose `controller.snapshot()` et `controller.setMotionPlan(plan)`. Le
snapshot doit être fermé séparément ; fermer le handle du plan ne détruit pas
les contraintes natives retenues. Les callbacks de support partagés doivent
être immuables ou thread-safe avant toute prévision concurrente.

Lazy Theta* conserve désormais l’arête ordinaire lorsqu’un raccourci visible
coûte davantage. Le test pondéré couvre A*, Theta* et Lazy Theta*, trois échelles
et les deux directions, avec un échec démontré sur l’ancienne implémentation.


## Actions réservées Engine — ABI 1.108

Les observations de `reconsiderReservations` portent le même `actionPrediction`
que `replanReservations` et `navigateFormation`. La prévision déroule toute la
route sur une copie isolée, avec le prédicteur pur de chaque agent, avant de
comparer les horaires admis. Aucun callback d'action réel n'est invoqué.
L'appel C correspondant est `rgn_navigation_engine_traffic_playback` ; Java choisit
ce transport automatiquement dès qu'une observation fournit un prédicteur.
Les configurations chaînées de trafic et de récupération restent communes.

Chaque arête prédite conserve le domaine, la source et la révision du segment
quitté ; le segment suivant prend le relais après l'acquittement de l'action.
Une attente ajoutée au départ reprend la première provenance. Le coût de
congestion suit donc les providers traversés et ne réutilise pas celui de la
première portion sur tout le trajet. Les attentes de départ comptent dans le
score, le dwell final protège le but sans rallonger le temps d'arrivée.

Les deux itinéraires doivent terminer au même but. Un prédicteur absent/refusé,
un quota épuisé ou une révision périmée conserve tout le groupe. La publication
reste atomique et garde les identités de demandes. Une action déjà engagée
n'est pas remplacée géométriquement ; sa reprise temporelle est distincte.
L'association d'un modèle dynamique et d'un prédicteur d'action pour le même
agent reste non prise en charge. L'arbitrage individuel
restent limités aux routes continues dans ce lot.


## Prévisions préparées et Studio — ABI 1.109

`comparePreparedReservedTraffic` compare des horaires certifiés par l'hôte en
réutilisant les mêmes captures indépendantes de la table, ordonnanceur, budgets,
coûts par provenance et gains minimaux. Il ne publie aucune réservation. Chaque
`NavigationPreparedTrafficAgent` fournit les deux `NavigationPreparedReservation`,
leurs provenances par arête, la vitesse maximale et les deux destinations demandées.
Ces destinations doivent être identiques ; les positions physiques d'arrivée
peuvent différer selon la tolérance du contrôleur. L'hôte reste responsable de
certifier les liens entre horaires, destinations, terrain et capacités.

En C : `rgn_reservations_compare_prepared` et `RgnPreparedTrafficAgent`. Les deux
capacités de sortie et tous les budgets sont contrôlés ; les entrées sont
empruntées seulement pendant l'appel. En Java : `table.comparePrepared(agents,
policy, trafficConfig, recoveryConfig)`, ou les deux callbacks de configuration
chaînée `TrafficSetup` et `ReservationRecoverySetup`. `policy` est une capture
native retenue, par exemple `congestion.capture()`. Le résultat expose les deux
horaires privés et la décision commune, sans publication implicite.

Studio capture l'état complet, y compris son exécuteur d'actions, puis prépare
les deux alternatives sur worker. La publication conserve pose, vitesse,
accélération, compteurs d'actions terminées et temps de départ réservé. Une
alternative continue après la dernière action peut remplacer une route composite.
GUI et headless gardent la même procédure ; les douze variantes échelle/parkour
couvrent aussi les réévaluations en mouvement. Les observations du runner et la
table sont synchronisées avant un appel manuel entre deux pas.

Une action engagée reste non remplaçable. L'arbitrage individuel avec actions,
la réconciliation sur des observations plus récentes et les mesures d'oscillation
à grande échelle restent distincts du groupe réservé validé ici.

Une route freinée est exclue de l’arbitrage individuel et collectif (ABI 1.110).
La reprise doit être demandée explicitement ou par la politique de récupération,
avant de comparer à nouveau les alternatives.
