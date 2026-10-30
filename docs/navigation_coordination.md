# Congestion et réservations temporelles

Ces services natifs sont exposés en C++ et en Java avec configuration chaînée,
via l'ABI **1.71**. Ils réutilisent les politiques de requêtes communes aux
domaines Ground, Surface et Volume. L'avoidance locale reste indépendante.

## Coût de congestion

`NavigationCongestion` / `Congestion` conserve des observations identifiées par
l'hôte : boîte dans le monde, pression positive et date de mise à jour. Le coût
ajouté à une arête est sa longueur à l'intérieur de chaque boîte multipliée par
la pression. Les régions superposées s'additionnent. Il n'y a aucun callback Java
par arête pour une politique capturée.

La pression non renouvelée décroît selon sa demi-vie, puis expire. Les nouvelles
observations du même identifiant utilisent un mélange exponentiel et une bande
morte. Cela réduit les variations du signal ; ce n'est pas une garantie contre
les oscillations de choix de route entre plusieurs foules.

Deux portées sont explicites :

- `provider` / `PROVIDER` : domaine, source et révision doivent correspondre à la
  publication interrogée. Le stamp provient du fournisseur, par exemple de son
  contexte de politique de requête ou de sa contrainte de mouvement retenue.
- `world` / `WORLD` : régions dans un repère fixe commun à plusieurs fournisseurs,
  notamment les tuiles streaming. L'hôte fournit son stamp de monde et l'avance
  à chaque mutation du monde ou du repère. Ce changement vide les observations
  et invalide les anciennes politiques lors de leur prochaine évaluation.

Les repères mobiles sont refusés : transformer les observations et coordonner
leur génération avec ces repères reste à raccorder. Les captures figent la
pression au temps passé à `advance` ; rafraîchir la capture avant un nouveau lot
de planification. Une capture conserve sa mémoire après fermeture du service.

```java
try (var traffic = sdk.congestion(c -> c.scope(CongestionScope.WORLD)
        .maximumObservations(256).halfLifeSeconds(2).expirySeconds(10)
        .blendFactor(.25F).deadband(.05F).maximumPenalty(16))) {
    traffic.advance(worldStamp, simulationSeconds);
    traffic.observe(doorId, doorBounds, pressure);
    try (var policy = traffic.capture();
         var route = navigation.findPath(PathQuery.between(start, goal,
                 q -> q.customPolicy(policy)))) {
        // Consommer le résultat retenu.
    }
}
```

`capture(base)` compose une politique native retenue existante. Les réglages C++
correspondants sont `NavigationCongestionSettings{}.appliesTo(...).capacity(...)
.halfLife(...).expiry(...).blend(...).hysteresis(...).penalty(...)`.

## Raccordement au moteur

Depuis l’ABI **1.75**, `NavigationEngine::setCongestion(source)` et
`engine.congestion(source)` en Java retiennent un service initialisé de portée
`WORLD`. Chaque début de planification capture les observations au temps de
simulation fourni par l’hôte : requêtes synchrones, workers asynchrones, étapes
suivantes et recalculs automatiques passent par la même composition native.
La capture conserve la politique personnalisée de la requête comme base.

```java
try (var traffic = sdk.congestion(c -> c.scope(CongestionScope.WORLD)
        .maximumObservations(256).halfLifeSeconds(2).expirySeconds(10))) {
    traffic.advance(worldStamp, simulationSeconds);
    traffic.observe(doorId, doorBounds, pressure);
    engine.congestion(traffic);
    agent.navigate(start, goal);
    // Les prochains navigate / navigateAsync capturent les observations mises à jour.
}
engine.congestion(null); // Désactive la source pour les prochaines requêtes.
```

En C++, partager un `std::shared_ptr<NavigationCongestion>` et vérifier le booléen
renvoyé par `setCongestion`. En C : `rgn_navigation_engine_set_congestion`.
L’Engine conserve la propriété native après fermeture du handle hôte. Le refus
d’une source non initialisée ou limitée à un provider préserve la précédente.
Le réglage ne provoque pas un recalcul des routes déjà publiées. Un travail en
file prend la source présente lorsqu’il commence sa planification ; un travail
déjà préparé conserve sa capture. Une liste d’observations vide conserve les
raccourcis et le cache ordinaires du provider, sans politique vide supplémentaire.

L’hôte reste responsable des observations, du temps et du stamp de monde lors
des mutations. Ce raccordement ne produit pas encore de densité depuis les corps,
ne détecte pas seul les bouchons et n’exécute aucun horaire réservé. Les sources
actives créent une nouvelle identité de politique à chaque capture ; la
mutualisation des captures inchangées entre requêtes reste une optimisation future.

## Réservations et départ différé

`NavigationReservations` / `Reservations` réserve des trajectoires linéaires
par morceaux avec des temps absolus de simulation en double précision et un
rayon sphérique conservateur par agent. La résolution de la distance relative
sur chaque intervalle commun détecte les croisements entre points, les échanges
de sens sur une arête et les attentes stationnaires en 3D.

```java
try (var reservations = sdk.reservations(c -> c.maximumAgents(128)
        .maximumPoints(8192).delayStepSeconds(.05).maximumDelaySteps(100))) {
    reservations.advance(worldRevision, simulationSeconds);
    var result = reservations.schedule(worldRevision, agentId, bodyRadius,
            timedRouteIncludingGoalDwell);
    if (result.conflict().status() == ReservationStatus.SUCCESS) {
        // result.points() contient l'attente initiale et le trajet décalé admis.
        // L'exécuteur doit respecter ces positions ET ces temps.
    }
}
```

En C++ : `NavigationReservations table(NavigationReservationSettings{}.agents(128)
.points(8192).delayStep(.05).delaySteps(100))`, puis les mêmes opérations.

`check` consulte, `reserve` remplace atomiquement une réservation, `schedule`
cherche un départ différé et le réserve atomiquement. Le scheduler vérifie aussi
le corps pendant l'attente ; il ne fait pas disparaître l'agent avant son départ.
L'ordre des appels définit les priorités. Le nombre maximal d'essais est
`maximumDelaySteps + 1`. Une recherche épuisée renvoie `budgetExceeded` et aucun
trajet, sans supprimer l'ancienne réservation. Ce résultat ne prouve pas qu'une
solution est impossible.

Une nouvelle révision invalide toutes les réservations ; une ancienne révision
est refusée. `release` libère un agent. `advance` libère les réservations dont le
dernier instant est atteint. Réserver explicitement l'attente à l'arrivée pour
un agent qui reste présent. Aucun mouvement n'est réservé avant le premier point
ni après le dernier.

Les points, agents et essais sont bornés. Le coût d'un contrôle dépend des segments
des réservations en présence ; ce premier index parcourt les réservations actives.
Les budgets ne constituent pas encore une admission mémoire globale de l'Engine.

## Publication de groupe et contrôle du suivi

`reserveAll(revision, requests)` remplace les identités fournies dans une seule
transaction. Les nouveaux horaires sont contrôlés entre eux et contre les agents
inchangés ; un refus conserve intégralement la table précédente. Les identités
dupliquées sont refusées. La copie candidate est bornée par les plafonds existants,
mais sa coexistence avec l'ancienne table n'est pas un budget d'octets global.

`sample(revision, agent, seconds)` interpole la position et donne la vitesse du
segment ainsi que l'instant du prochain point. Une attente renvoie une vitesse
nulle ; à un virage, la vitesse est celle du segment suivant. L'instant final est
échantillonnable tant que `advance` n'a pas expiré la réservation.

`checkStep(revision, agent, radius, from, to)` vérifie **tout** le déplacement
linéaire proposé, y compris les points intermédiaires de l'horaire. La tolérance
est la différence entre le rayon réservé et le rayon réel. Cela interdit de
couper un virage réservé même si les deux extrémités du pas correspondent.
Un conflit avec `otherAgent == 0` désigne une sortie observée du volume réservé,
pas l'instant du premier contact avec un autre corps. Une nouvelle génération,
une réservation absente ou un pas hors de sa durée sont refusés.

Ces opérations sont identiques en C++, C et Java. Le consommateur doit préserver
la génération pendant l'exécution et vérifier terrain, accélération et corps
indépendamment ; interpoler des points ne constitue pas une simulation physique.

## Limites suivies

### Contrôle d’exécution Engine — ABI 1.79

`NavigationReservationExecution` raccorde une réservation au contrôleur natif.
Le contrôle conserve les commandes ordinaires, avec leurs limites d’accélération,
de jerk et leur vérification du terrain. Avant publication de la commande, il
vérifie le déplacement `position + vitesse * dt` sur **tout** l’intervalle réservé.
Il inclut la position observée au début : une déviation de l’hôte est donc refusée.

```cpp
auto agent = engine.agent([&](auto& a) {
    a.flight().radius(.3F).reservations(NavigationReservationExecution{}
        .source(reservations).owner(worldRevision, reservationId)
        .body(1.F, {0, 0, .9F}));
});
// Publier auparavant un horaire réalisable, pour le centre de cette sphère.
// Une seule avance de l’horloge, puis les update() de tous les agents du groupe.
const auto advanced = reservations->advance(worldRevision, now);
const auto frame = engine.update(*agent, observed, dt);
```

```java
var agent = engine.agent(a -> a.flight().radius(.3F).reservations(
    ReservationExecution.of(reservations, worldRevision, reservationId)
        .body(1, new Vec3(0, 0, .9F))));
reservations.advance(worldRevision, now);
var frame = agent.update(observed, dt);
```

Le rayon est celui d’une **sphère enveloppant le corps**, pas simplement le rayon
du chemin. Son centre est l’ancre plus un décalage fixe dans le repère du monde.
La table peut réserver un rayon supérieur pour autoriser une erreur de suivi.
Le moteur retient la table après fermeture du handle C/Java. La même identité ne
peut pas être attachée à deux agents d’un service ; l’hôte préserve aussi cette
unicité entre moteurs distincts.

Un refus termine la requête avec une commande invalide ;
`reservationExecutionStatus()` distingue conflit, réservation absente/hors durée
et génération périmée. Avant le premier contrôle d’une nouvelle requête, aucun
résultat n’est disponible. Un refus, une arrivée ou la destruction de l’agent
ne libèrent **pas** la réservation : le corps physique ne disparaît pas.

Un pas réservé refusé restaure les curseurs et la progression du contrôleur,
sans recopier le chemin ni modifier la vitesse observée. Après remplacement
cohérent de l’horaire, un consommateur de `executeReservedMovement` peut reprendre
à partir de cette observation. Engine conserve son contrat d’échec explicite et
demande une nouvelle navigation ; cette transaction locale ne constitue pas
encore une récupération automatique de groupe.
Le détachement explicite utilise `setReservationExecution(agent, std::nullopt)`
en C++, une table NULL en C et `agent.withoutReservations()` en Java.

### Horaires physiques — ABI 1.80

Après `navigate`, prévisualiser le contrôleur installé avec le même pas fixe que
l’exécution. Le résultat inclut l’accélération, les courbes et le freinage jusqu’à
vitesse **et** accélération nulles, puis une occupation stationnaire de la cible.
La prévision conserve le curseur/progression du contrôleur et ne modifie pas l’agent.
Elle refuse les quotas insuffisants sans fournir d’horaire partiel.

```cpp
auto schedule = engine.reservationTrajectory(*agent, observed,
    NavigationMotionScheduleSettings{}.start(now).step(dt).steps(16384)
        .hold(2).offset({0, 0, .9F}));
if (schedule.status == PathStatus::success) {
    auto admitted = reservations->schedule(worldRevision, reservationId,
                                           1.05F, schedule.points);
    // Vérifier admitted.conflict.status avant d’exécuter le groupe.
}
```

```java
var schedule = agent.reservationTrajectory(observed,
    s -> s.start(now).step(dt).steps(16384).hold(2).offset(new Vec3(0, 0, .9F)));
if (schedule.status() == PathResultStatus.SUCCESS) {
    var admitted = reservations.schedule(worldRevision, reservationId, 1.05F,
                                         schedule.points());
    // Vérifier admitted.conflict().status() avant d’exécuter le groupe.
}
```

`buildMotionSchedule` et `executeReservedMovement` sont les briques C++ partagées
par Engine et Studio. Un départ différé immobilise un corps déjà au repos, sans
consommer sa progression ni déclencher le détecteur de blocage. Un corps en
mouvement n’est jamais remis à zéro pour attendre. L’arrivée réservée attend la
fin effective du freinage ; elle peut donc suivre l’arrivée ordinaire basée sur
la proximité. Une mutation, une déviation hors marge ou une réservation expirée
invalide la commande. Ces refus conservent l’occupation.

Dans Studio : Chronologie → **Réservations temporelles**. Le runner réserve les
corps initiaux, calcule les horaires et cherche les départs différés dans le
quota configuré. Les commandes admises remplacent les vitesses alternatives ORCA ;
les contrôles du terrain restent actifs. La marge de suivi, le nombre de pas de
prévision, l’attente maximale et l’occupation finale sont persistés. Le calque
**Réservations** et la chronologie affichent les horaires retenus ; les rapports
exportent les points temporisés, les rayons et le premier conflit.

Le sélecteur **Coordination** propose les priorités ou **CBS — départs physiques**.
Ce dernier recherche des départs sans conflit sur les trajectoires physiques
préparées ; il ne recherche pas encore d’autres routes géométriques. Les modèles
et actions utilisent leurs exécuteurs explicites et le même contrôle réservé.
Recalage, reconstruction après mutation et freinage de récupération sont raccordés ;
une action engagée conserve son contrat de reprise. `noLocomotion` laisse toujours
l’application effective du mouvement à l’hôte. Un corps arrivé reste occupé :
Studio renouvelle son attente et refuse une future collision avec cette cible.
L’hôte doit faire de même au-delà du dwell publié. Sérialiser publication,
avance de l’horloge, mises à jour et application des commandes.

Le test natif compare les commandes jusqu’au repos ; Java rejoue la même
prévision via FFM. Studio couvre le croisement avec attente et le corpus Recast
dans les deux sens et après édition. Le test historique conserve sa limite de
30 secondes ; le nouveau rejeu réservé exige l’arrivée dans la durée physique
annoncée par la prévision, sans prolongation arbitraire.

### Recalage atomique du groupe (ABI 1.81)

Après un refus du contrôle de réservation, Engine conserve les curseurs du
contrôleur. Fournir les positions, vitesses et accélérations effectivement
observées, à l’heure de la table. La reprise ne remet aucun corps au repos et
ne décale pas artificiellement un agent déjà en mouvement.

```cpp
std::array observations{
    NavigationReservationObservation{first, firstObserved},
    NavigationReservationObservation{second, secondObserved}};
auto result = engine.recoverReservations(*reservations, observations,
    NavigationReservationRecoverySettings{}.step(dt).margin(.05F)
        .steps(4096).hold(2).agents(64).points(65536));
// Exécuter uniquement après result.status == PathStatus::success.
```

```java
var result = engine.recoverReservations(reservations, List.of(
        new NavigationReservationObservation(first, firstObserved),
        new NavigationReservationObservation(second, secondObserved)),
    s -> s.step(dt).margin(.05F).steps(4096).hold(2).agents(64).points(65536));
// Exécuter uniquement après result.status() == PathResultStatus.SUCCESS.
```

`recoverMotionReservations` est le contrat natif partagé par Engine et Studio.
Il prévoit tous les trajets, puis publie avec `reserveAll`. Les agents absents du
groupe restent des obstacles temporels. Un quota, un conflit, une route périmée
ou un agent non pris en charge conserve les anciens horaires. Le résultat peut
contenir des prévisions diagnostiques en cas de refus : elles ne sont pas
publiées. `failedAgent` indique l’index de l’observation fautive, ou la sentinelle
maximale (`-1` en Java) pour un résultat global. Les corps inactifs sont acceptés
uniquement à vitesse et accélération nulles et reçoivent une occupation fixe.

Les buffers de `rgn_navigation_engine_recover_reservations` doivent accueillir
`agent_count` horaires et `maximum_points` points avant l’appel. Cette opération
mutante ne suit pas un protocole de lecture en deux appels. Les plafonds de
prévision s’ajoutent aux plafonds de la table, sans les contourner. Une requête
asynchrone Engine en attente de consommation empêche le recalage de cet agent.

Studio vérifie les positions avant chaque pas. **Recaler le groupe** active la
reprise automatique d’une allocation absente/expirée ou d’une position hors de
sa marge. **Reprendre / recaler** demande le même traitement au prochain pas,
même avec l’automatisme désactivé. Les compteurs et le temps du dernier recalage
sont affichés et exportés ; la chronologie conserve les anciens horaires.
Les plafonds, la marge et l’automatisme sont sauvegardés dans la scène. Studio
utilise son pas fixe de 1/60 s pour la prévision et l’exécution.

### Freinage coordonné — ABI 1.82

Les mêmes configurations acceptent `.brake(true)` en C++ et Java :

```java
var stop = engine.recoverReservations(reservations, observations,
    s -> s.step(dt).brake(true).steps(4096).points(65536));
// Après SUCCESS : les update ordinaires exécutent le freinage admis.
// Au repos, l'agent reste MOVING : sa destination n'est pas atteinte.
var resume = engine.recoverReservations(reservations, newObservations,
    s -> s.step(dt).brake(false).steps(4096).points(65536));
```

La prévision et l'exécution partagent le contrôleur, ses limites de décélération/
jerk et la contrainte de terrain retenue. Un arrêt conserve la route et son
curseur ; il ne téléporte pas le corps et ne consomme pas les points restants.
La publication réussie change le mode de tous les contrôleurs Engine, sans
allocation après admission. Un refus de freinage ou de reprise conserve leur
mode et les anciens horaires. Une distance d'arrêt insuffisante reste un refus.

`MotionScheduleSetup.brake(true)` permet la prévision seule. Le contrat natif
`recoverMotionReservations` conserve ses contrôleurs empruntés en lecture seule :
son consommateur applique `controller.braking(config.braking)` **uniquement après
SUCCESS**, comme Engine/Studio. Le contrôleur autonome expose `braking(bool)` et
`isBraking()` en C++/Java, et `movement_controller_set/get_braking` en C. Changer
ce mode seul n'admet aucun horaire. Affecter un nouveau chemin remet le suivi normal.
Les préfixes C précédents restent acceptés avec freinage désactivé ; les extensions
tronquées et les flags inconnus sont refusés.

Dans la Chronologie, **Freiner le groupe** demande ce freinage au prochain pas.
**Freiner si conflit**, sauvegardé dans la scène, tente un arrêt collectif lorsque
la reprise des trajets est refusée. Le groupe arrêté maintient son occupation,
sans recalcul complet à chaque pas. **Reprendre / recaler** tente la reprise ; un
conflit persistant peut donc conserver le freinage. Le temps de freinage/attente
volontaire est exporté séparément (`reserved_braking_s`), sans déclarer d'arrivée
ni masquer les métriques d'accélération, de jerk ou les collisions physiques.

La publication certifie ces prévisions cinématiques, pas une récupération physique
universelle. Les actions, modèles dynamiques, routes mutées et replans automatiques
après l'arrêt restent hors de ce contrat. L'hôte sérialise les observations, la
table, le monde et l'application des commandes, et renouvelle l'occupation des corps
arrêtés avant expiration de `goalHoldSeconds` (Studio le fait automatiquement).

### Reprise avec départs décalés — ABI 1.83

Pour un groupe déjà au repos, `.delay(true)` autorise un nouvel horaire des trajets
retenus, sans changer leur géométrie ni leurs limites de mouvement :

```cpp
auto resumed = engine.recoverReservations(*reservations, observations,
    NavigationReservationRecoverySettings{}.step(dt).delay().steps(4096).points(65536));
```

```java
var resumed = engine.recoverReservations(reservations, observations,
    s -> s.step(dt).delay(true).steps(4096).points(65536));
```

Le scheduler traite les agents dans l'ordre fourni. Il réutilise les plafonds de
délai de la table, arrondit son incrément au pas de simulation et réduit le nombre
d'essais si nécessaire pour ne pas augmenter le délai maximal. L'attente initiale
occupe le corps ; les buts restent occupés jusqu'à la dernière arrivée possible du
groupe. Les agents encore à planifier gardent une réservation de leur départ.
L'ensemble remplace les anciens horaires atomiquement ; les owners absents du
groupe restent des obstacles. Les points supplémentaires d'attente comptent dans
les quotas de la table et de l'appel, y compris dans les buffers C/Java.

Une observation avec vitesse ou accélération non nulle conserve le recalage
immédiat : cette option ne peut pas immobiliser artificiellement un agent. Après
un conflit, freiner puis fournir les nouvelles observations au repos. En Studio,
**Décaler les départs après arrêt** active une tentative automatique après le
freinage de conflit. Un freinage demandé manuellement attend toujours la commande
**Reprendre / recaler**. L'option est conservée dans les scènes et rapports
(`delay_departure`). L'occupation au repos continue d'être renouvelée.

Cette recherche prioritaire bornée peut refuser un groupe qu'un autre ordre ou
une autre route rendrait possible. Elle ne remplace pas CBS. Un plafond dépassé
n'est pas une preuve d'absence de solution ; aucun refus ne publie un sous-groupe.
Les trajectoires renvoyées contiennent les attentes et horaires effectifs ;
`steps` compte les mises à jour du contrôleur et exclut ces attentes. La dernière
position mobile précède le dwell final. Les préfixes C de 48 et 56 octets restent
acceptés avec l'option désactivée ; l'extension complète occupe 64 octets.

### Autres consommateurs

Une source réutilise sa capture tant que les observations, l'horloge et la
politique composée ne changent pas. Le cache est borné à une capture ; sans
politique hôte il la conserve entre appels, avec une politique hôte il ne retient
qu'une référence faible pour éviter les cycles de propriétaires. Cette économie
de copies n'active pas le cache de chemins Engine pour les politiques personnalisées.
Les snapshots antérieurs restent immuables et une nouvelle génération les invalide.

La collecte complète est atomique depuis l’ABI 1.78. `Congestion.collect(stamp,
seconds, observations)` remplace toutes les observations : les identités absentes
sont retirées immédiatement, les identités répétées conservent EWMA/deadband.
Un timestamp différent, un doublon, une génération ancienne ou une capacité
insuffisante conserve l’ancien échantillon et son horloge. Une génération nouvelle
invalide également les anciennes politiques déjà capturées.

```cpp
// Une source par monde, configurée avec les réglages chaînés existants.
auto traffic = std::make_shared<NavigationCongestion>(NavigationCongestionSettings{}
    .appliesTo(CongestionScope::world).capacity(4096).halfLife(1).hysteresis(.05F));
// Après les update() de tous les agents : leurs dernières positions acceptées.
const bool accepted = engine.collectCongestion(traffic, worldStamp, now, 1.F, 2.F);
```

```java
try (var traffic = sdk.congestion(s -> s.scope(CongestionScope.WORLD)
        .maximumObservations(4096).halfLifeSeconds(1).deadband(.05F))) {
    engine.collectCongestion(traffic, worldStamp, now, 1, 2);
}
```

La collecte Engine attache la source et survit à la fermeture du handle Java.
Elle ignore les agents jamais observés et retirés ; la génération de leur handle
évite de réutiliser l’identité d’un agent détruit. Les boîtes d’influence sont
centrées sur l’ancre de navigation, avec rayon + padding sur chaque axe : elles
expriment un coût, pas un volume de collision. Les observations incluent l’agent
requérant. Les hôtes peuvent fournir leurs propres volumes via `collect`.

Studio collecte les bornes des corps à intervalle simulé configurable ; les
prochains calculs consomment ce même service natif. Contrôles, persistance, rapport
et calque du dernier échantillon utilisent le même runner GUI/headless. Les routes
actives ne sont pas automatiquement remplacées : arbitrage/hystérésis des replans
et récupération coordonnée restent à raccorder sous PLAN-001. Le suivi réservé
cinématique est décrit ci-dessus. Les corps non
sphériques doivent être enveloppés conservativement pour les réservations. Leur
certificat concerne des segments temporels linéaires et ne certifie ni le terrain
ni une courbe qui s’en écarte.

Les 16 refus high-level du corpus `undulating` sont corrigés aux quotas inchangés :
96/96 demandes initiales/éditées, deux directions, sans hausse des anciens coûts.
[Preuves](../test/benchmarks/reports/congestion-recovery-20260923/README.md).

Le scheduler de départ différé n'est pas CBS, LPA*, D* Lite ou un flow field.
Ces algorithmes et leurs consommateurs restent des lots distincts dans
[remaining.md](../remaining.md#planification-avancee).

### Replanification atomique des routes — ABI 1.84

`NavigationEngine.replanReservations` recalcule les destinations retenues du groupe
sur les providers actuels, avec les réglages de requête et la congestion capturée.
Le contrôle de mouvement est préparé depuis les positions, vitesses et accélérations
observées. La table, les routes et les contrôleurs ne sont remplacés qu'après
admission de tous les horaires ; un refus conserve l'ancien groupe, même si ses
routes sont désormais périmées et doivent rester inexécutées.

```cpp
auto result = engine.replanReservations(table, observations,
    NavigationReservationRecoverySettings{}.step(1.F / 60.F)
        .steps(4096).agents(64).points(262144).delay());
```

```java
var result = engine.replanReservations(table, observations,
    s -> s.step(1.F / 60.F).steps(4096).agents(64).points(262144).delay(true));
```

Le C ABI expose `rgn_navigation_engine_replan_reservations` avec les mêmes
observations/configuration/résultats que `recover_reservations`. L'admission des
buffers de sortie précède la mutation ; aucune relance implicite en deux passes.
Le dispatch ajoute un champ en fin de table, sans déplacer les fonctions existantes.

Une invalidation met les agents réservés en attente de cette opération groupée ;
`update` ne lance plus un replan individuel qui contournerait l'admission. L'hôte
fournit un ensemble cohérent d'observations et sérialise publications du monde,
horloge et mouvement. La révision de table reste l'identité choisie par l'hôte :
si elle change, il doit actualiser les bindings aussi. Les révisions des données
Volume remontent maintenant par le provider, y compris sans notification explicite.
Un échec de lecture de génération n'est jamais transformé en cache valide.

L'opération synchrone garde le verrou Engine ; les callbacks de requête ne doivent
pas réentrer dans cet Engine. Les callbacks de préparation/prévision terminés,
les générations, annulations et deadlines sont revérifiées avant publication.
Les limites de cardinalité et le budget retenu des MotionPlans s'appliquent ; le
scratch des groupes n'est pas encore admis dans un budget transversal en octets.
Les agents en requête asynchrone, en action ou `noLocomotion` sont refusés.
Les départs différés exigent le repos et ne déplacent pas artificiellement les
corps en mouvement. Studio partage maintenant cette admission cinématique via
la reprise depuis les poses dans la Chronologie. Le terrain est préparé dans un
runner privé, puis publié avec les nouveaux trajets et horaires ; aucun échec
ne remplace le runner courant. La simulation est suspendue pendant le worker.
Actions, modèles dynamiques et politiques externes restent à compléter ; ce lot
ne ferme pas PLAN-001. Voir le [contrat Studio](../modules/rgn-studio/README.md).

### Ordres de départ bornés — ABI 1.85

`NavigationReservationRecoverySettings{}.delay().orders(6)` et
`s -> s.delay(true).orders(6)` permettent six ordres de priorité au maximum.
L'ordre fourni reste le premier candidat ; les suivants sont les permutations
lexicographiques des indices des observations. Le défaut `orders(1)` conserve
le comportement antérieur. L'extension C `maximum_priority_orders` est en fin
de structure ; les préfixes ABI 1.81–1.84 restent acceptés avec un seul ordre.

Les corps doivent être au repos. Chaque candidat repart des mêmes observations,
occupations de départ et réservations tierces. Les limites de points, d'attente,
le pas fixe et les contrôles de collision restent identiques. Seul un groupe
entièrement admis remplace la table ; les horaires retournés restent dans l'ordre
des observations, même si les priorités calculées diffèrent. La mémoire de
préparation ne croît pas avec le nombre de permutations essayées.

Il s'agit d'une recherche de priorités sur les routes physiques déjà calculées :
elle ne modifie pas leur géométrie, ne garantit pas le meilleur horaire et ne
remplace pas CBS. Un plafond atteint n'établit pas l'absence de solution globale.
Studio expose « Ordres de priorite max » dans les réservations de la Chronologie,
persiste `maximum_priority_orders`, l'inscrit dans ses rapports et utilise la
même admission groupée dès le départ lorsque l'option dépasse un ordre.

### Nouvelles destinations de groupe — ABI 1.87

[`navigateReservations`](group_navigation.md) prépare de nouveaux objectifs,
chemins fins, contrôleurs et horaires ensemble. Il accepte aussi les agents
inactifs déjà liés à la table. Les files et identités de requête ne changent qu'au
succès ; un refus conserve l'état précédent de tous les membres. La configuration
chaînée et les limites d'exécution sont les mêmes en C++, C et Java.

## Budget du CBS physique

`NavigationReservationCbsSettings{}.budget(NavigationReservationCbsBudgetMode::timeAndMemory).seconds(...).bytes(...)`
autorise la croissance des comptes nœuds/travail sous durée et mémoire choisies
par l'utilisateur. En Java, utiliser `ReservationCbsBudgetMode.TIME_AND_MEMORY`
avec la configuration chaînée ; Studio expose les mêmes réglages. Les défauts
du schéma et les anciennes scènes restent en quotas fixes.

La durée démarre après préparation des routes, avant capture des participants.
Les contrôles sont coopératifs : acquisition d'un verrou et opération admise
ne sont pas préemptées. Le contrôle d'exécution extérieur couvre aussi la
préparation et conserve sa priorité d'annulation/refus. La limite d'octets porte
sur la mémoire de recherche admise, complétée par le ledger partagé éventuel ;
elle ne plafonne pas le RSS du processus ou le stockage préalable du terrain.
Les capacités des caches sont dérivées du domaine puis bornées en mémoire ;
aucune estimation de faisabilité ni garantie de solution en temps fini n'est
ajoutée. La stratégie exacte/bornée et son objectif sont indépendants du budget.
