# Courbes d’action pures — ABI 1.101

`NavigationActionTrajectory` décrit une courbe immuable dans le temps. Elle
renvoie position, vitesse et accélération sans déclencher de callback d’action,
modifier un corps ou dépendre d’un axe de gravité imposé. Le contrat sert aussi
aux sauts, chutes et rails de Studio, dont l’ancienne évaluation a été retirée.

`executeReservedAction` / `ActionTrajectory.advanceReserved` proposent un tick
depuis la pose observée et vérifient tout son déplacement contre la réservation.
Le résultat contient un pas seulement en cas d’admission. Un refus ne consomme
pas l’horloge locale ; après admission, l’hôte applique son mouvement puis conserve
`elapsedSeconds`. Le binding utilise la configuration chaînée commune :

```java
var binding = ReservationExecution.of(table, revision, agentId).body(radius, offset);
var proposal = curve.advanceReserved(elapsed, observed, dt, binding);
```

Ce contrôle ne transforme pas une courbe en physique complète : le départ différé,
la réception, l’autorisation/capacité du lien et la reprise d’un corps en vol sont
gérés par l’exécuteur. Refuser une commande n’arrête pas un corps déjà en mouvement.
Le trajet composite réservé Engine/Studio reste à raccorder. Une action terminée
ne peut pas être prolongée implicitement en occupation stationnaire.

```cpp
auto curve = makeActionTrajectory({}, {4, 0, 0}, 0, [](auto& physics) {
    physics.motion(NavigationTransitionMotion::ballistic)
        .durationSeconds(2).gravity({0, 0, -2})
        .entryDirection(Vec3{2, 0, 2}.normalized()).maximumSpeed(3);
});
if (curve) {
    auto sample = curve->sample(1); // position (2,0,1), vitesse (2,0,0)
}
```

```java
try (var curve = sdk.actionTrajectory(Vec3.ZERO, new Vec3(4, 0, 0), 0,
        physics -> physics.motion(NavigationTransitionMotion.BALLISTIC)
            .durationSeconds(2).gravity(new Vec3(0, 0, -2))
            .entryDirection(new Vec3(1, 0, 1)).maximumSpeed(3))) {
    var sample = curve.sample(1);
}
```

La surcharge reçoit aussi une `NavigationLinkConstraint` existante. C utilise
`rgn_action_trajectory_create/sample/destroy`, avec le descripteur de départ
`RgnMotionPlanActionInfo` et ses points guides. Le budget de points est explicite
et contrôlé avant copie. Java possède le handle natif et ne recalcule pas la courbe.

Deux stratégies sont séparées :

- **Ballistique** : durée et gravité fournies, vitesse de lancement calculée
  pour joindre les endpoints ; enveloppe de vitesse initiale et directions vérifiées.
- **Guidée** : rail parcouru à vitesse constante ; durée explicite ou déduite
  de sa longueur et de la vitesse maximale. Les points consécutifs répétés sont
  supprimés. Au coude, la dérivée est celle du segment sortant.

Le dernier échantillon garde la vitesse précédant le contact. Une réception,
un freinage ou une occupation immobile doivent être traités explicitement par
l’exécuteur. Hors de `[0, durée]`, le temps est refusé. Le rail n’affirme pas une
accélération physiquement réalisable au coude. Ni sa géométrie ni son échantillonnage
ne certifient collisions, support, capacité d’un modèle ou réservation : Studio
conserve ses contrôles corporels et l’hôte SDK doit fournir les siens.

Une action non contrainte, notamment une téléportation, n’est pas transformée
en ligne droite ; la factory native la refuse et C/Java renvoient `NOT_SUPPORTED`.
C++ permet une autre stratégie immuable en implémentant `duration()` et `sample()`.
L'ABI 1.96 expose aussi les stratégies hôtes C/Java :

```java
try (var curve = sdk.actionTrajectory(2, seconds -> new MovementState(
        new Vec3(seconds * seconds, 0, 0), new Vec3(2 * seconds, 0, 0),
        new Vec3(2, 0, 0), Vec3.FORWARD, Vec3.UP))) {
    var sample = curve.sample(1);
}
```

La durée et la stratégie sont retenues ensemble. Le callback doit être pur,
déterministe, continu et sûr en concurrence ; il ne doit pas piloter le corps
réel. C utilise `RgnActionTrajectoryCallbacks` avec `rgn_action_trajectory_custom`.
Les hooks retain/release sont présents ensemble dès que `user_data` est non nul ;
un callback sans données peut les omettre. Java réutilise le
registre de callbacks du SDK et empêche la fermeture réentrante du handle
pendant un échantillonnage. Une exception hôte remonte avec sa cause, sans
empoisonner l'appel suivant. Un temps ou un état invalide ne publie aucun résultat.
La création retient le callback mais ne l'évalue pas.

`advanceActionTrajectory(curve, elapsed, dt)` en C++ et `curve.advance(elapsed, dt)`
en Java partagent le pas de lecture utilisé dans Studio. Le résultat conserve le
temps local et l'état analytique ; si le déplacement proposé est refusé, l'hôte
conserve son ancien temps. Atteindre la fin de la courbe ne confirme pas le contact.

La prévision utilise ce même pas, depuis un temps local déjà avancé :

```java
var preview = curve.schedule(0.5F, sampling -> sampling
    .start(10).step(1F / 60).steps(600).offset(Vec3.ZERO));
```

Le callback de configuration part avec `.hold(0)` pour permettre une continuation
explicite. C++ expose `buildActionSchedule(curve, elapsed, settings)` ; C expose
`rgn_action_trajectory_schedule` et `rgn_action_trajectory_advance`. Le transport
des prévisions et les paramètres de temps sont partagés avec les horaires de
locomotion. Les points peuvent être admis dans `NavigationReservations`, puis
chaque déplacement linéaire contrôlé par `checkStep`.

La prévision refuse une attente finale si vitesse ou accélération terminale est
non nulle : elle n'invente pas de réception ou de freinage. Un quota épuisé ne
publie aucun fragment. Le budget des sorties C est vérifié avant d'évaluer un
callback hôte. Les points représentent les déplacements entre ticks, pas une
certification des arcs non échantillonnés ; le corps balayé reste à contrôler.
Les récupérations de groupes exigent toujours une attente finale positive.

Studio compose désormais marche, action et réception dans ses prévisions et son exécution réservée. La reprise temporelle collective Studio est raccordée ; Engine accepte les propositions d’action externes réservées décrites ci-dessous. Les stratégies sont
partagées dans les trois API ; leurs
points d’entrée ne créent ni lien ni exécution `NavigationActionSystem`.

La configuration C++ commune vit dans `planning/core/navigation_link_physics.h` ;
l’ancien include sous `engine/configuration` reste compatible. Les couches motion
et planning ne dépendent pas d’Engine. [Preuves](../test/benchmarks/reports/action-trajectories-20260925/README.md).


## Lecture isolée d’une route installée

`NavigationEngine::snapshotPlayback(agent)` et `agent.snapshotPlayback()` en Java
capturent le curseur, les supports, le segment courant, l’action externe et son
horloge. C expose `rgn_navigation_engine_capture_playback` et les opérations
`rgn_navigation_playback_*`. Chaque capture possède ses propres acquittements :
une prévision ne valide aucune action de l’agent réel.

```java
try (var playback = agent.snapshotPlayback()) {
    var intent = playback.update(predictedObservation, dt);
    playback.pendingAction().ifPresent(action -> {
        // Simuler côté hôte, puis transmettre la prochaine observation de réception.
        playback.completeAction(action, NavigationActionOutcome.SUCCEEDED);
    });
}
```

L’exemple montre le protocole, pas un simulateur de corps. Les callbacks d’action
qui exécutent des effets réels ne sont jamais copiés ; un registre qui en contient
refuse la capture. Les autres occupations de capacité restent conservées, sans
simuler leur libération future. La capture survit à la destruction de son Engine,
mais vérifie toujours la révision des supports retenus. Elle ne recherche pas de
route, ne copie ni réservations ni file de destinations et ne peut pas replanifier.
L’hôte sérialise capture, mutations du monde et utilisation d’une même lecture.
Ces copies utilisent du stockage détenu par l’appelant, hors quota retenu Engine.

Studio utilise le même cycle marche/action que son runner pour prévoir les routes
réservées. Les délais de départ suspendent réellement l’horloge d’action ; chaque
déplacement appliqué est contrôlé sur tout le tick. Sa réception inélastique
existante est commune à la prévision et à l’exécution : ce n’est pas une simulation
de contact. L’arrivée finale attend la fin effective du freinage avant de réserver
une immobilité. [Contrats et limites](../test/benchmarks/reports/action-playback-20260925/README.md).

## Publication de prévisions composées

L’hôte peut admettre ensemble des prévisions obtenues avec sa lecture isolée :

```java
var prepared = PreparedReservation.of(binding, observation, schedule).waiting(true);
var recovery = reservations.publishPrepared(List.of(prepared), settings -> settings
    .delay(true).orders(4).step(1F / 60).hold(1));
```

C++ expose `publishMotionReservations(table, forecasts, settings)` avec
`NavigationPreparedReservation` ; C expose `rgn_reservations_publish_prepared`.
La configuration est celle de la reprise des contrôleurs et modèles. Chaque
prévision commence à la pose observée et à l’horloge de la table, se termine à
l’arrêt et comprend une attente finale. Un refus conserve toutes les occupations.
L’hôte revalide terrain et actions avant publication, puis applique les horaires
retournés à son exécuteur. La table certifie seulement l’occupation sphérique.

`.waiting(true)` autorise une attente seulement si vitesse et accélération sont
nulles et si l’action peut patienter. La recherche de priorités décalées exige
actuellement que tout le groupe puisse attendre ; sinon les prévisions sont
admises à horaires fixes. `.braking(true)` désigne des prévisions de freinage déjà
calculées ; ce service ne les invente pas. Studio et Engine terminent une action
déjà engagée avant de freiner sur le segment suivant (ABI 1.110). Ils ne suspendent
pas son horloge. Le recalcul géométrique reste limité aux actions non engagées.
[Preuves](../test/benchmarks/reports/prepared-reservations-20260925/README.md).

## Actions réservées dans Engine

L’agent conserve son binding `.reservations(...)` pendant toute une route
composée. La locomotion passe par `update`, l’action externe par `updateAction` :

```java
var action = agent.pendingAction().orElseThrow();
var proposed = curve.advance(localTime, dt).state();
var frame = agent.updateAction(action, observed, proposed, dt);
if (frame.movement().valid()) {
    // Appliquer proposed au corps ; avancer aussi le temps local.
}
```

C++ expose `engine.updateAction(agent, execution, request, observed, proposed, dt)` ;
C expose `rgn_navigation_engine_update_action` (ABI 1.101). L’identité provient de
l’action en attente. La proposition peut provenir d’une courbe native, d’un modèle
hôte ou d’un autre simulateur pur. Valider ses collisions et limites physiques
avant de la soumettre ; elle ne doit pas déplacer le corps avant admission.
Le résultat est une autorisation d’appliquer **l’état proposé entier** : pour une
courbe accélérée, intégrer seulement sa vitesse finale ne reproduit pas sa position.
Les collisions du terrain, les limites physiques et le contact restent à vérifier
par l’hôte ; la réservation certifie le segment entre les deux observations.

Un refus préserve le curseur, l’horloge et l’acquittement en attente. `update()` seul
n’avance pas une action réservée et renvoie un mouvement invalide. L’hôte avance
la table une seule fois par tick et sérialise proposition, admission et application.
Les callbacks qui peuvent produire des effets réels sont refusés avant leur factory.

Après réception, `completeAction(..., SUCCEEDED)` conserve le contrôle du support.
Au tick qui consomme cet acquittement, proposer l’observation inchangée ; une
proposition de déplacement supplémentaire est refusée sans consommer l’acquittement.
Le tick suivant reprend le segment de locomotion. Les captures isolées et
`publishPrepared` restent les briques de prévision et de reprise collective hôte.
La reprise géométrique avant engagement est décrite plus bas ; la composition
avec tous les modèles physiques reste ouverte. [Preuves du premier lot](../test/benchmarks/reports/engine-action-execution-20260925/README.md).

## Prévision d'une route complète — ABI 1.104

`NavigationPlayback.schedule` déroule maintenant la locomotion, les actions et
leurs réceptions sur une seconde copie isolée. Son curseur source reste intact,
y compris en cas d'erreur, de plafond ou d'exception du modèle hôte.

```java
try (var playback = agent.snapshotPlayback()) {
    var forecast = playback.schedule(observed,
        c -> c.start(tableSeconds).step(dt).steps(4096).hold(1),
        (action, state, step) -> hostPhysics.predict(action, state, step));
    // ActionPrediction contient l'observation suivante et le booléen complete.
    // Vérifier forecast.status() avant de publier avec publishPrepared.
}
```

C++ expose la même opération `playback->schedule(observed, configure, predictor)`
et `NavigationActionPrediction`. C expose `rgn_navigation_playback_schedule` avec
un callback synchrone et un contexte emprunté. Le handle d'action reçu dans ce
callback est seulement lisible pendant l'appel : ne pas le détruire. Java copie
ses champs dans `ActionPredictionContext`, sans poignée d'acquittement réel.

Le modèle prédit depuis **l'observation courante**, pas depuis un point de départ
nominal auquel il téléporterait le corps. L'horloge fournie précède le tick ; le
natif avance ensuite exactement une fois avec le même protocole `updateAction`
que l'exécution réservée. `complete=true` est consommé au tick suivant, à pose
inchangée, avec vérification du support requis et de la surface d'arrivée. Un
acquittement déjà en attente ne rappelle pas le modèle de cette action.

La locomotion utilise l'intégrateur cinématique natif et le support retenu ; le
modèle hôte reste responsable de la physique, du contact et des collisions des
actions. Il doit être pur et déterministe, sans déplacer de corps réels ni
modifier le monde pendant la prévision. Un retour vide refuse la prévision ;
aucun horaire partiel n'est publié. L'arrêt final exige vitesse et accélération
nulles. Les prévisions reprennent aussi une action en cours et ses futures actions.

Le freinage utilise les mêmes contrôleurs et prédicteurs. Avant une action,
il arrête l’approche ; pendant une action, il attend son achèvement et freine
sur le segment suivant (ABI 1.110). Il ne crée aucun arrêt en plein saut.
La reprise collective Engine utilise ce même prévisionneur depuis l'ABI 1.105,
comme décrit ci-dessous. Studio conserve son modèle hôte partagé avec son runner.
[Validation et figure](../test/benchmarks/reports/playback-schedule-20260925/README.md).

## Reprise collective avec actions — ABI 1.105

Attacher le prédicteur à l'observation de chaque agent concerné, puis demander une
reprise ordinaire. Les agents continus et les modèles physiques sans actions
peuvent appartenir au même groupe.

```java
var member = new NavigationReservationObservation(agent, observed)
    .prediction((action, state, dt) -> hostPhysics.predict(action, state, dt));
var outcome = engine.recoverReservations(table, List.of(member, otherMember),
    c -> c.step(dt).steps(4096).hold(1).delay());
```

C++ fournit la même chaîne `NavigationReservationObservation.prediction(...)` ;
le prédicteur reçoit `NavigationPendingAction`, l'état observé et le pas. C expose
`rgn_navigation_engine_recover_playback`, avec tableaux parallèles de callbacks
et contextes empruntés ; une entrée callback nulle correspond à un agent continu.
Les capacités des sorties sont vérifiées avant l'appel aux modèles.

La prévision reprend aussi une action en cours sans avancer son exécuteur vivant.
Le groupe n'est publié qu'après toutes les prévisions et la revalidation des
routes retenues. Refus, exception ou plafond préservent les anciennes réservations
et tous les curseurs. La table doit être à l'heure des observations. Une action
en cours ne peut pas attendre artificiellement, même si sa vitesse instantanée
est nulle ; le report de départ concerne les corps au repos avant l'action.

Le prédicteur est synchrone, pur, déterministe, et peut être rappelé. Le verrou
Engine est tenu : ne pas rappeler cet Engine, modifier le monde ou la table,
ni avancer un corps/exécuteur réel depuis le callback. Les collisions et contacts
des actions restent sa responsabilité, comme lors de l'exécution.

L’arrêt arbitraire en plein saut et l'association d'un modèle dynamique et d'un
prédicteur sur un même agent restent non pris en charge. Les actions déjà en
échec nécessitent une politique de récupération physique distincte. Cette reprise
conserve une route valide ; elle ne recrée pas son terrain.
[Preuves](../test/benchmarks/reports/action-group-recovery-20260925/README.md).

## Recalcul d'un groupe avec actions — ABI 1.106

`engine.replanReservations(table, observations, config)` recalcule les routes
depuis les poses observées avec les mêmes prédicteurs. `navigateReservations`
accepte aussi une nouvelle destination par agent. Ces appels C++ et Java
partagent la publication native ; C ajoute `rgn_navigation_engine_replan_playback`
avec un tableau de destinations facultatif (nul conserve les buts courants).

Chaque candidat possède un curseur isolé sur son premier segment et les actions
externes enregistrées. Le prévisionneur complet vérifie le futur avant admission.
Un refus préserve routes, contrôleurs, buts, identités de requêtes et réservations
de tous les agents. Après admission, les contrôleurs préparés sont transférés
sans allocation ; les observations physiques restent celles de l'hôte.

Une action déjà engagée ne peut pas être remplacée : utiliser la reprise temporelle
pour conserver son exécution et recalculer après réception. Les modèles dynamiques
avec actions et l'arbitrage automatique de trafic sur routes composites restent
à raccorder ; la présence d'un prédicteur ne les rend pas implicitement supportés.


## Arrêt et reprise des routes composites — ABI 1.110

Un agent sans réservation accepte `engine.setBraking(agent, true)` en C++,
`agent.braking(true)` en Java et `rgn_navigation_engine_set_braking` en C.
`false` reprend le curseur conservé ; une nouvelle demande de destination installe
un nouveau contrôleur. Le mode d’observation sans locomotion refuse cet appel.

Pour un groupe réservé, utiliser la transaction existante :

```java
var stopped = engine.recoverReservations(table, members,
    c -> c.brake(true).step(dt).steps(4096).hold(2));
// Après observation de l’arrêt, reprendre depuis les poses réelles :
var resumed = engine.recoverReservations(table, updatedMembers,
    c -> c.brake(false).step(dt).steps(4096).hold(2));
```

Un prédicteur est indispensable si une action est engagée : elle garde son horloge,
son exécuteur et son contact de réception. Le contrôleur suivant freine avec les
vitesse/accélération observées. Avant engagement, aucun lien ne démarre pendant
le freinage. La prévision reste pure ; le groupe change seulement après admission
complète des occupations. Le setter direct refuse les agents réservés.

L’arbitrage de trafic ne peut pas reprendre une route freinée. Studio utilise le
même arrêt dans **Freiner le groupe**, puis **Reprendre / recaler** ; son contact
inélastique reste une politique hôte explicite. Les quotas, corps et obstacles
peuvent rendre l’arrêt impossible : aucun arrêt instantané n’est alors inventé.
