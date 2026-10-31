# Mouvement physique et réservations

`driveMovement` relie un `MovementController` à un modèle stateless
`INavigationMotionModel`. Le solveur partagé ajuste les actuateurs, intègre le
modèle puis vérifie **le déplacement qu’il prédit** contre la contrainte de terrain
retenue. Le SDK propose un état ; l’application reste propriétaire du corps.
Un refus ou une exception restaure les curseurs et la progression du contrôleur.

## Configuration C++ et Java

```cpp
#include <rgn/motion/control/driven_motion_setup.h>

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
L’ABI C expose `rgn_driven_step`, `rgn_driven_schedule`,
`rgn_driven_reserved_step` et `rgn_driven_recover`. Les mêmes modèles natifs ou
callbacks sont utilisables ; Java ne réimplémente ni solveur ni intégration.

## Reçu du producteur — ABI 1.141

Les nouvelles méthodes Java `controller.driveWithReceipt(...)`,
`controller.reservedDriveWithReceipt(...)` et `agent.driveWithReceipt(...)`
renvoient `DrivenStepResult<T>`, avec le résultat historique et un reçu optionnel
du même appel. Les anciennes méthodes, résultats et constructeurs restent
inchangés. Exemple Engine :

```java
var step = agent.driveWithReceipt(model, observed, dt, policy);
var frame = step.result();
var receipt = step.receipt();
```

Le reçu décrit modèle, parking promis par l'hôte, attente réservée, prédiction
d'action ou acquittement observé. Il n'est pas déduit du statut ou du travail.
Le contrôleur fournit l'origine seule ; Engine peut ajouter le certificat du
segment préparé. Une frame finale masquée n'a aucun reçu applicable, même si
son corps brut est présent. Une erreur API/callback lève l'exception existante
sans retourner de résultat ; un refus métier conserve sa cause et son travail,
avec reçu vide. Aucun état de reçu retenu par agent.

Une complétion d'action peut consommer l'observation et intégrer le segment
suivant au même tick : son reçu décrit alors ce dernier pas modèle et sa source.
L'acquittement qui conserve un corps au repos garde son origine distincte.
Ne pas rejouer une prédiction acquittée ni transformer une origine parking en
capacité de contact/maintien physique. L'hôte reste seul propriétaire de
l'application et doit fournir une observation fraîche au pas suivant.
Le chargeur Java exige1.141 avant de lier les trois ports ;
[qualification et limites](../test/benchmarks/reports/java-driven-receipt-20261030/README.md). Le [raccord Studio](../test/benchmarks/reports/studio-driven-receipt-20261031/README.md) conserve les mêmes faits dans la publication,
les captures et rapports. Ils ne fournissent toujours aucune capacité de contact/parking.

## Prévision avec état de solveur

Le [rejeu physique isolé](../test/benchmarks/reports/lab-contact-replay-20261031/README.md) correspond exactement
aux1170 pas réels par OS dans cinq catégories, dont sol, sommeil et obstacle
mobile. Il conserve aussi90 rollouts de six pas et90 snapshots utilisables
après destruction des corps source. C’est un probe de la piste de composition,
pas un nouveau modèle SDK ou une capacité de parking livrée.

L’état cinématique de `INavigationMotionModel` ne transporte pas à lui seul
l’historique de contacts et l’horloge d’une telle branche. Conserver ce contrat
stateless. Le [contrat privé de rollout](../test/benchmarks/reports/motion-driver-rollout-20261031/README.md) isole
maintenant ces évaluations dans le propriétaire du driver. L’entrée existante
compose `StatelessMotionDriverRollout` ; objectif, sélection, appels/crédits et
erreurs restent conservés. Les vues empruntées ne survivent pas au fit.
Les scopes `motion-driver-evaluation` (deux contrats) et `motion-model-api`
(un seul modèle) gardent leurs périmètres. Le [préparateur Lab commun](../test/benchmarks/reports/lab-step-context-20261031/README.md)
isole aussi source, temps et admission Jolt sous contrat statique ; sa commande
privée reste appliquée une seule fois par World. Le [contexte privé Jolt](../test/benchmarks/reports/lab-context-owner-20261031/README.md)
possède maintenant les ressources sous le contrat statique d’initialisation/pas,
séparé de la façade World ; aucune sélection publique ou allocation supplémentaire.
La [branche privée Lab](../test/benchmarks/reports/lab-branch-state-20261031/README.md) possède maintenant capture fermée, faits réels, horloge et
worker fourni. Rejeu commun sous `PhysicsBranchReplay` sans mutation du World
vivant ; état/exception/refus explicites, aucune relance ou autorité implicite.
La source ne survit pas nécessairement aux replays. Les quotas mémoire partagés
bornent métadonnées/payload seulement ; worker, géométrie et allocations Jolt
ont leurs admissions propres. Travail parent cumulatif en opérations, distinct
des crédits modèle/solveur/CPU. Payload mesuré334–544 octets dans les nouvelles
fixtures, sans borne RSS ou certificat de contact/parking/fraîcheur future.
Le [raccord privé au vrai ajusteur](../test/benchmarks/reports/lab-driver-branch-20261031/README.md) utilise maintenant la branche possédée : 90 variantes et 15 fits physiques par OS.
Source/gravité fermées liées exactement ; refus et reçus réels conservés.
Objectif/recherche/stateless inchangés.
Le [pas transactionnel privé](../test/benchmarks/reports/driven-step-composition-20261031/README.md) reçoit maintenant ce backend : suivi/support communs,
offset centre/ancre obligatoire et admission extérieure sous le checkpoint existant.
Six seuls CTests avant/après par OS, 48 tentatives physiques par OS et douze revues
strictes/cognitives passent ; les anciens résultats restent identiques.
Les permissions restent chez l’hôte de fixture ; la revalidation physique
est désormais possédée par contexte/branche.
Les [ressources des workers](../test/benchmarks/reports/lab-worker-admission-20261031/README.md) sont maintenant admises par un contrat substituable :
octets déclarés/instances/threads, bail jusqu’à destruction et opération cumulée
avant construction. Backend vide sans copie de maillage ; cinq seuls CTests
Lab avant/après par OS, cinq catégories nouvelles et quatorze revues ciblées.
Pools Jolt, géométrie retenue, piles/RSS et plafonds manuels historiques restent
hors de cette borne. Le [read-set physique privé](../test/benchmarks/reports/lab-source-readset-20261031/README.md) est maintenant possédé par contexte/branche :
backend/entrées fermés, identité épinglée sans World, version avant écritures
et refus sans renouvellement. Cinq catégories par OS, dont24 contre-exemples
au snapshot solveur seul ; cinq seuls CTests puis branche seule, douze revues
strictes/cognitives et témoin de confidentialité rouge/vert. La [tentative World privée](../test/benchmarks/reports/lab-world-attempt-20261031/README.md) possède désormais la branche et son application unique :
réserve d’owner/capture avant backend, permission/source vérifiées, reçu World
original ou exception sans rejeu.48 tentatives natives migrées vers le vrai
World, cinq catégories par OS dont12 erreurs et12 exceptions après vrai Update ;
cinq seuls CTests puis replays directs,22 revues strictes/cognitives. Les
déplacements de World invalident les anciennes préparations ; témoin négatif
avec le seul ancien objet conservé comme preuve puis retiré. Suite : parcours
physiques complets Ground/perturbés, composition dense et raccord service/ports
avant exposition ; aucune récupération arbitraire d’exception qualifiée. Ne pas transmettre
la vitesse prévue à un second servo. Aucun port SDK nouveau ; parcours composés
à qualifier avant exposition.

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

La capture de parking est une intervention explicite de l'hôte, distincte des
actuateurs du modèle. Elle peut retirer la rotation résiduelle sous le seuil
`parkingAngularSpeed`, même si le modèle ne possède aucun couple de freinage.
La télémétrie restitue alors l'accélération angulaire de cette capture ; elle ne
prétend pas qu'un couple disponible dans le modèle l'a produite. Sans parking,
une telle rotation reste dans l'observation intégrée. Les limites de vitesse,
accélération et jerk linéaires restent vérifiées, capture comprise.

Le suivi géométrique et la progression sont communs aux exécutions cinématique
et physique. Le pas physique est certifié à partir des vitesses réellement
produites par le modèle, puis vérifié sur le terrain retenu. Son anticipation
réexécute ce même modèle. Le fitter anticipe aussi le plafond de vitesse dans
son objectif ; une prédiction à commandes constantes n'est pas utilisée comme
preuve d'incapacité du modèle. Les bornes linéaires ne constituent pas une
certification générale des couples ni des contacts du corps applicatif.


Le garde réservé vérifie le segment entre les centres réels avant/après
intégration, avec la sphère enveloppante définie par l’application. Il ne vérifie
pas le segment obtenu en intégrant la vitesse souhaitée. N’appliquer une
proposition que si la réservation réussit et si le contrôle corporel de l’hôte
accepte aussi le mouvement. Un refus conserve l’occupation publiée.

Les certificats de terrain par arête sont fournis par le segment qui prépare
réellement le pas, avant qu’une complétion/acquittement ne change le curseur.
Une réception d’action peut préparer un parking sans évaluation de modèle :
`modelSteps` mesure uniquement le travail, jamais la provenance du certificat
ni l’autorité d’actionnement. Un refus, une exception ou un budget incomplet
ne publie pas de vecteur partiel de certificats. Ce reçu de terrain ne décrit
pas comment l’hôte doit réaliser physiquement le mouvement.
[Contrat et limites](../test/benchmarks/reports/driven-step-stamp-20261030/README.md).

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

## Agents Engine

`engine.drive(agent, observation, dt)` conserve le cycle normal de l’agent :
requêtes asynchrones, déviation, invalidation du terrain, file de destinations et
arrivée. `observation` est un `NavigationDrivenForecast` possédant le modèle, ses
réglages et l’état complet. Une surcharge accepte modèle, état et lambda
`DrivenSetup`. La proposition physique est dans `frame.driven` ; les frames en
attente d’un chemin n’en ont pas. Appliquer son `next`, après validation corporelle
par l’hôte. Ne pas intégrer une seconde fois `frame.movement.desiredVelocity`.
L’exécution libre n’exige pas le parking ; les horaires avec occupation finale
l’exigent. Une action ne bascule pas implicitement sur le contrôleur cinématique.

```java
var next = agent.drive(model, observed, dt, settings -> settings.parking());
var preview = agent.drivenSchedule(model, observed, settings -> settings.parking(), timing);
var group = List.of(new NavigationReservationObservation(agent, model, observed,
    settings -> settings.parking()));
var recovery = engine.recoverReservations(table, group, settings -> settings
    .step(dt).steps(4096).points(10000).delay());
```

`NavigationReservationObservation::dynamics` est optionnel côté C++ : un groupe
peut mélanger modèles et cinématique. Reprise, replan après édition, changement
collectif de buts, arbitrage de trafic et affectation de formation consomment
cette même observation. Les coûts de formation proviennent des horaires du modèle
réel de chaque agent. La configuration et l’état fournis à la prévision et au
rejeu doivent être identiques ; l’hôte reste propriétaire du corps et du temps.
L’arbitrage automatique individuel utilise aussi le modèle pour ses deux candidats.

L’ABI ajoute `engine_driven_step/schedule` et les cinq opérations
`engine_model_*`, avec `RgnReservationModelObservation`. Son pointeur `dynamics`
peut être nul pour un membre cinématique. Les anciens points d’entrée restent
compatibles. Java choisit la représentation adaptée au groupe et garde tous les
modèles empruntés jusqu’au retour natif, y compris pendant leurs callbacks.

## Studio

L’option Réservations utilise le même pilote physique que la prévision. ORCA ne
remplace pas les actuateurs d’un modèle réservé. La reprise de scène capture les
rapports, commandes et vitesses ; une reconstruction refusée conserve le runner
précédent. Les corps, le terrain et les voisins restent contrôlés avant la
publication de l’image simulée. L’arbitrage de trafic sur worker compare les
deux horaires physiques depuis la même observation ; le temps simulé reste figé
pendant cette comparaison.

## Limites du contrat

`driveMovement` et `buildDrivenSchedule` restent des primitives pour un plan
continu. Engine compose les segments et actions avec un prédicteur pur
`NavigationDrivenSettings::actions`. Il reçoit le contexte d'action, l'état
physique complet et le pas ; il rend un `NavigationDrivenActionPrediction` ou
refuse. Orientation, vitesse angulaire, rapport, commandes et contact doivent
être conservés ou mis à jour explicitement. Un prédicteur `MovementState` associé
à `dynamics` reste refusé afin d'éviter toute perte implicite d'état.

Prévision et rejeu appellent le même exécuteur. La proposition terminale est
admise avant son acquittement ; le tick suivant consomme l'observation sans
rappeler le prédicteur, puis exécute le vrai pas du modèle sur le segment suivant.
L'élan reçu ne produit donc pas un tick immobile. La réservation et la provenance
portent sur ce pas réel. Un refus de proposition garde l'horloge et l'occupation ;
un refus du modèle après acquittement conserve l'occupation et demande une reprise.
Reprise temporelle,
replan avant engagement, formation et comparaison collective partagent ce
fonctionnement. Une action engagée ne peut pas être remplacée géométriquement.
Le callback peut transmettre un élan à la réception : le natif ne l'annule pas
lors de l'acquittement et du retour au modèle continu.

Java expose `DrivenSetup.actions(DrivenActionPredictor)` et conserve l'ancien
constructeur `DrivenConfig`. Les callbacks peuvent être simultanés sur les
workers de formation ; leurs propriétaires vivent jusqu'à la jonction et leurs
exceptions ne contaminent pas l'appel suivant. L'ABI 1.115 ajoute deux pointeurs
en fin de `RgnDrivenSettings`, sans changer `RgnDrivenInput` ni les tableaux
d'observations. Le préfixe historique de 104 octets reste accepté, tandis qu'une
extension partielle est refusée.

Studio propose l'exécuteur « Courbes d'actions, réception inélastique » dans les
réglages du modèle. Il utilise les courbes natives avec une orientation tenue,
arrête la rotation durant l'action et impose un arrêt à la réception. Ce choix
est conservé dans les scènes et rapports ; les scènes existantes gardent son
état désactivé. Une famille Studio conservant l'élan et l'interruption physique
personnalisée restent distinctes de ce premier exécuteur.
Le SDK ne résout pas les contacts ou forces du terrain. Le véhicule et le modèle
6-DoF restent des intégrateurs simplifiés. Les adaptateurs fins incrémentaux,
formations mobiles, CBS
physique et GPU ne sont pas clos par ce raccordement.

Studio refuse l'admission d'un trajet dont la prévision physique échoue. Le repli
sur freinage en cas de conflit s'applique seulement après la réussite des prévisions
complètes ; un horaire d'arrêt ne peut pas transformer un trajet non exécutable en
trajet admis. Le pilote de trajet transmet désormais la cible géométrique au fitter physique,
indépendamment de la vitesse limitée pour le prochain tick. Le score angulaire
suit la rotation nécessaire pour rejoindre cette cible au lieu de pénaliser toute
rotation. Le fitter autonome de vitesse conserve son objectif précédent. Pour le suivi
contraint, deux commandes admissibles de coût exactement égal sont départagées
par leur effort : cela permet de quitter un frein maintenu au repos avant de
sonder la propulsion, sans modifier les limites physiques.

Le modèle de roues borne l'impulsion de contact complète par le cercle d'adhérence.
La correction du glissement latéral et l'intégration du virage ne créent pas
d'énergie cinétique sans propulsion ; le freinage ne peut pas propulser le corps
en sens inverse. Sans adhérence, le moment linéaire est conservé. Les scènes
`parkour-islands` et `ladder-loading-dock` servent de régressions des accès obliques,
des actions successives et de la récupération réservée, avec les paramètres du
pilote et les tolérances de destination par défaut.

## Interruption physique et arbitrage individuel

Le contexte d'action expose `braking` / `brakingRequested`. Un callback complet
peut proposer `interrupted` lorsque le freinage est demandé et que le corps
observé est exactement au repos linéaire et angulaire, sans accélération
observée, avec parking explicite. Le service admet d'abord l'occupation balayée,
puis acquitte l'interruption au tick suivant sur une observation fraîche. La
requête devient annulée, conserve son but et peut être replanifiée depuis cette
observation. Elle n'est jamais déclarée arrivée à la destination de l'action.
Un callback incapable de s'arrêter peut poursuivre jusqu'à la réception prévue.

Une observation perturbée à l'acquittement garde son mouvement ; le service ne
la fige pas. Un état arrêté après interruption ou échec peut renouveler son
occupation stationnaire sans effacer le diagnostic terminal. La complétion
manuelle ne permet pas de contourner ces contrôles. L'ABI du callback physique
accepte les issues0/1/2 ; le callback cinématique conserve ses issues0/1.

L'arbitrage individuel Engine compare désormais aussi les plans composés munis
d'un prédicteur physique complet. Les deux prévisions utilisent la même
observation et leurs provenances par arête, puis le score et les seuils de gain
communs. Une action engagée diffère l'arbitrage. Annulation et générations sont
recontrôlées avant d'installer le candidat, sans changer l'identité de requête.
Studio utilise `compareTrafficForecasts` sur deux horaires capturés avec leurs
provenances par arête, puis conserve ou échange la session d'actions complète.
La C ABI expose `rgn_traffic_compare_forecasts` et Java
`RetainedQueryPolicy.compareTrafficForecasts`, avec contrôle d'exécution partagé.
Ce comparateur ne crée aucune réservation ; le consommateur certifie la physique
de ses actions et revalide les générations avant de changer de trajet.
Les contrôles réservés de groupe restent distincts.
