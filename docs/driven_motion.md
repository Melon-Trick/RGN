# Mouvement physique et réservations — ABI 1.93

`driveMovement` relie un `MovementController` à un modèle stateless
`INavigationMotionModel`. Le solveur partagé ajuste les actuateurs, intègre le
modèle puis vérifie **son déplacement réel** contre la contrainte de terrain
retenue. Le SDK propose un état ; l’application reste propriétaire du corps.
Un refus ou une exception restaure les curseurs et la progression du contrôleur.

## Configuration C++ et Java

```cpp
#include <beyond_the_stars/motion/control/driven_motion_setup.h>

auto policy = drivenSettings([](auto& s) {
    s.driver([](auto& d) { d.horizon(.25F).predictionSteps(4).sweeps(2); })
     .parking().parkingSpeed(.001F).parkingAngularSpeed(.001F);
});
auto preview = buildDrivenSchedule(controller, model, policy, observed,
    NavigationMotionScheduleSettings{}.step(dt).steps(4096).hold(2));
// Admettre preview.schedule.points avant de commencer l'exécution réservée.
auto proposal = executeReservedDrivenMovement(
    controller, model, policy, observed, reservation, dt);
```

```java
var policy = DrivenConfig.configure(s -> s
    .driver(d -> d.horizon(.25f).predictionSteps(4).sweeps(2))
    .parking().parkingSpeed(.001f).parkingAngularSpeed(.001f));
var preview = controller.drivenSchedule(model, observed, policy,
    MotionScheduleConfig.configure(s -> s.step(dt).steps(4096).hold(2)));
var proposal = controller.reservedDrive(model, observed, dt, policy, binding);
```

Java expose aussi `controller.drive(...)`, les surcharges prenant une lambda
de configuration et `table.recoverDriven(observations, settings -> ...)`.
L’ABI C expose `bts_driven_step`, `bts_driven_schedule`,
`bts_driven_reserved_step` et `bts_driven_recover`. Les mêmes modèles natifs ou
callbacks sont utilisables ; Java ne réimplémente ni solveur ni intégration.

## Observation et exécution

`NavigationDrivenState` / `DrivenState` conserve transform, vitesses linéaire et
angulaire, régime moteur, rapport, derniers actuateurs, télémétrie du modèle,
accélération **observée** et état de support. L’accélération observée vient des
vitesses successives du corps ; elle est distincte de l’estimation de force
renvoyée par le modèle. Fournir une observation fraîche à chaque pas.

Le milieu et les réglages sont capturés pour toute une prévision. Si le terrain,
le milieu, les capacités ou l’observation changent, recalculer et admettre les
horaires du groupe avant de reprendre. Les appels au modèle sont purs et peuvent
être exécutés sur un worker. Un modèle ne doit pas déplacer un corps, consommer
un input ou déclencher un effet externe depuis `step`.

`parkingEnabled` est désactivé par défaut. L’activer signifie que **l’hôte sait
maintenir un corps arrivé et suffisamment lent à sa pose**. Cette capacité est
nécessaire pour annoncer une occupation stationnaire finale ; l’absence de
throttle ne suffit pas. Une attente de départ exige une vitesse linéaire,
angulaire et une accélération observée exactement nulles. Un corps mobile doit
d’abord suivre un horaire de freinage admis. Le parking n’est pas déduit d’un
contact, du type de modèle ou d’une proximité avec le sol.

Le garde réservé vérifie le segment entre les centres réels avant/après
intégration, avec la sphère enveloppante définie par l’application. Il ne vérifie
pas le segment obtenu en intégrant la vitesse souhaitée. N’appliquer une
proposition que si la réservation réussit et si le contrôle corporel de l’hôte
accepte aussi le mouvement. Un refus conserve l’occupation publiée.

## Prévision et groupe

`buildDrivenSchedule` simule une copie du contrôleur avec exactement la même loi
d’exécution. Il conserve l’orientation et les actuateurs et termine seulement
sur un parking explicite. Le pas de simulation doit être identique lors du
rejeu. Un budget épuisé ou un refus ne renvoie pas de trajectoire partielle.

`NavigationReservationRecoveryAgent::dynamics` transporte un modèle retenu,
ses réglages et une observation copiée. Il permet de mélanger les prévisions
cinématiques et physiques dans le même ordonnanceur natif : délais, ordres de
priorité, tiers occupés et publication atomique restent communs. La C ABI et
Java proposent l’admission d’un groupe physique ; après succès elles appliquent
également le mode de freinage aux contrôleurs participants. L’API C++ générale
laisse cette dernière publication au consommateur, comme avant.

## Studio

L’option Réservations utilise le même pilote physique que la prévision. ORCA ne
remplace pas les actuateurs d’un modèle réservé. La reprise de scène capture les
rapports, commandes et vitesses ; une reconstruction refusée conserve le runner
précédent. Les corps, le terrain et les voisins restent contrôlés avant la
publication de l’image simulée. L’arbitrage de trafic sur worker compare les
deux horaires physiques depuis la même observation ; le temps simulé reste figé
pendant cette comparaison.

## Limites du contrat

Ce chemin accepte un `MotionPlan` continu, sans action de départ. Les sauts,
échelles et autres actions ont besoin d’une prévision pure de leur exécuteur ;
appeler un callback d’action réel pendant une prévision serait incorrect.
Le SDK ne résout pas les contacts ou forces du terrain. Le véhicule et le modèle
6-DoF restent des intégrateurs simplifiés. L’orchestration automatique des
modèles dans les agents Engine reste distincte de ce contrôleur public et du
runner Studio. Les adaptateurs fins incrémentaux, formations mobiles, CBS
physique et GPU ne sont pas clos par ce raccordement.
