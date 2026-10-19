# Évitement réciproque et observation physique

`LocalAvoidanceSystem` conserve le comportement ORCA historique tant qu'aucune
observation physique n'est attachée à un participant. `observeMotion` associe son
profil, son état réellement appliqué et une `AvoidanceMotionSettings`. La sélection
de vitesse doit alors satisfaire les limites individuelles avant publication.
Le SDK Java transporte ce même calcul natif avec `OrcaAvoidance.observeMotion` ;
il ne réimplémente pas le solveur.

Deux stratégies publiques sont disponibles :

| Mode | Contraintes de séparation |
| --- | --- |
| `orca` / `ORCA` | Demi-espaces ORCA historiques, intersectés avec l'enveloppe physique. Une intersection non certifiée est refusée. |
| `reciprocalBraking` / `RECIPROCAL_BRAKING` | Borne radiale réciproque de rapprochement, complétée par les contraintes de la continuation freinante. |

Le second mode est une stratégie distincte. Il n'est ni une nouvelle appellation
d'ORCA ni une implémentation complète d'AVO. Les références de départ sont
[ORCA](https://gamma-web.iacs.umd.edu/ORCA/) et les
[obstacles de vitesse avec accélération](https://gamma-web.iacs.umd.edu/AVO/AVO.pdf).
Les constructeurs de demi-espaces sont séparés ; le registre immuable sélectionne
la stratégie et les certificats physiques restent communs.

## Pas observé et publication

L'état possède une ancre, une vitesse et une accélération. `centerOffset` situe le
centre corporel relativement à cette ancre. `motionState` restitue l'ancre exacte
appliquée, tandis que `position` conserve sa convention historique de centre.
Une soustraction du décalage à un centre arrondi n'est pas un substitut à
`motionState`.

Pour un pas de duree `dt`, `v` est la vitesse physique appliquee par
l'integrateur, puis `a = (v - vitessePrecedente) / dt` et
`j = (a - accelerationPrecedente) / dt`. Leurs normes sont certifiees contre les
bornes d'origine, sans tolerance physique supplementaire. La position mondiale
est calculee par l'integrateur commun `position + v * dt`. Le certificat exige ce
resultat exact et borne son erreur face au calcul elargi par les deux arrondis
float (multiplication puis addition). Il n'accepte pas un endpoint arbitraire dans
une tolerance geometrique. Les balayages de terrain et de corps portent sur les
positions float effectivement publiees. La boule d'accélération utilise prudemment le minimum des limites
d'accélération et de décélération. Les acteurs limités à leur direction de face
sont explicitement non pris en charge par ce contrat cinématique.

Les participants réciproques réservent une continuation où l'accélération décroît
géométriquement vers zéro. Un participant sans voisins peut utiliser le certificat
discret de freinage partagé avec le contrôleur. L'oracle de terrain reçoit les
segments de l'ancre et le rayon de dégagement fourni par l'hôte ; sa génération
retenue est vérifiée. Les balayages relatifs des corps sont contrôlés avant le
commit du groupe. Un refus conserve les positions et les états du pas précédent.
Les observations déjà fournies par l'hôte restent des entrées, pas une transaction
à annuler.

Le solveur travaille avec des boules et des demi-espaces communs au contrôleur.
Une marge arithmétique est appliquée une seule fois à leur intérieur. Une grille
bornée de positions flottantes voisines peut réparer la quantification ; chaque
candidat repasse toutes les contraintes originales. Un candidat approximatif
issu d'une projection épuisée n'est jamais publié sans cette recertification.
`budgetExhausted` signifie qu'aucun certificat n'a été trouvé dans le quota ; il
ne prouve pas mathématiquement l'infaisabilité.

## Intentions physiques retenues

`IPhysicalAvoidanceIntents` est une capacité optionnelle, indépendante du solveur
réactif. `LocalAvoidanceSystem::stepWithIntents` couvre tous les participants du
solveur. Chaque mobile fournit un contrôleur avec un plan continu retenu ; une
source nulle promet explicitement une occupation stationnaire avec vitesse,
accélération et préférence nulles. Les modèles pilotés, actions et profils
imposant la direction de face ne sont pas simulés par ce port.

L'appel essaie le candidat réactif et peut préparer une récupération lorsque ce
candidat est refusé ou s'oppose au changement de vitesse demandé. La prévision
réutilise le contrôleur et l'intégrateur communs, depuis le prochain pas demandé
jusqu'au repos exact. Tous les participants occupent le même horizon, y compris
les stationnaires et ceux qui s'arrêtent plus tôt. L'oracle continu des horaires
vérifie les balayages relatifs. Avant de publier, le noyau réactif recertifie le
pas réel, le support et toutes les paires ; une dernière vérification de terrain,
d'annulation et de deadline précède le commit collectif sans allocation.

Le cache positif possède ses snapshots et ses états. Il ne garde aucun pointeur
vers le contrôleur hôte après retour. Identité/révision de l'intention, plan,
profil, vitesse maximale effective, corps, support, génération, pas temporel et
observation linéaire doivent correspondre ; la prochaine préférence doit être
exactement celle de la prévision. L'hôte incrémente `revision` s'il réinitialise
ou reconfigure l'intention sans remplacer le plan. Ce contrat possède le mouvement
linéaire, pas l'actuation de l'orientation de l'hôte.

Les bornes par défaut sont 64 participants, 8192 pas prévus partagés, 100000
comparaisons temporelles et 2 Mio de stockage privé. `QueryControl` /
`ExecutionControl` ajoutent le ledger partagé, l'annulation et la deadline.
L'admission couvre les copies privées du contrôleur, les points, les états, les
métadonnées et le cache ; les plans/supports immuables déjà fournis et la
comptabilité interne de l'allocateur sont exclus. Le transport C admet ses copies
avant de lire les tableaux volumineux. Les allocations Java de transport ne sont
pas comptées dans le ledger natif. La sélection réactive conserve ses propres
quotas, distincts de ceux de la prévision.

Un refus de prévision optionnelle peut conserver un candidat réactif déjà
certifié : `status` reste par exemple `budgetExhausted` ou `conflict`, alors que
`admission` vaut `reactive`. Cela ne constitue jamais une prévision réussie.
Annulation, terrain périmé et entrée invalide ne sont pas masqués par ce repli.
Après un refus optionnel, `retrySteps` espace les tentatives de reconstruction
(par défaut 60 pas réactifs certifiés, zéro désactive la cadence). Un changement
d'intention, de plan, de terrain, de capacités ou de groupe, ou un refus réactif,
provoque une nouvelle tentative immédiate. `reusedRefusal=true` désigne seulement
le refus précédent réaffiché pendant cette cadence ; ce n'est pas une preuve
qu'une collision est encore prédite. Aucun nouveau travail de prévision n'est
compté pendant ces pas.

Le port `stepWithIntents` reste synchrone. Les plafonds de pas, de paires et de
mémoire bornent le travail admis, mais ne constituent pas une garantie de temps
mur : chaque pas peut inclure la prédiction bornée du contrôleur et les requêtes
du support hôte. `QueryControl.deadline` et l’annulation sont vérifiés pendant
le déroulement et avant publication ; leur refus n’est pas converti en succès
réactif. La sonde swarm de septembre mesure encore environ 0,6–1 s pour une
prévision froide de neuf agents. Il ne faut pas placer ce coût sans préparation
dans une boucle UI. Le travail hors thread UI et le préchargement générique sont
encore à intégrer ; un snapshot stable ne prouve pas l’affinité multi-thread
d’un callback hôte. [Mesures et limites](../test/benchmarks/reports/physical-avoidance-20260929/intent-cache/README.md).

Les occupations terminales exactes peuvent conserver le cache quand le backend
renumérote ses indices ou remplace un acteur arrivé par un obstacle stationnaire.
Le centre de la sphère doit rester exactement identique, son rayon ne peut pas
augmenter, et l’intention doit rester nulle. Le pas réel reste certifié, notamment
le dernier relâchement d’accélération. Une modification en cours de construction
reste un refus stale, même si elle concerne seulement les indices du backend.

```cpp
AvoidanceMotionIntent intent{id, &controller, revision};
AvoidanceIntentSettings policy;
policy.agents(64).steps(8192).checks(100000).memory(2097152).retry(60).control(control);
auto result = solver.stepWithIntents(std::span{&intent, 1}, policy);
// Appliquer ensemble les états uniquement lorsque result.applied() est vrai.
```

```c
RgnAvoidanceMotionIntent intent = RGN_AVOIDANCE_MOTION_INTENT_INIT;
intent.agent = agent;
intent.controller = controller;
intent.revision = revision;
RgnAvoidanceIntentSettings policy = RGN_AVOIDANCE_INTENT_SETTINGS_INIT;
policy.execution = &control;
RgnAvoidanceIntentInfo result = RGN_AVOIDANCE_INTENT_INFO_INIT;
RgnNavigationStatus status = rgn_avoidance_step_intents(system, &intent, 1, &policy, &result);
/* Vérifier status puis result.admission ; conserver result.status pour le diagnostic. */
```

```java
var result = system.stepWithIntents(
    List.of(new AvoidanceMotionIntent(agent, controller, revision)),
    s -> s.agents(64).steps(8192).checks(100000).memory(2097152).retry(60)
        .control(ExecutionControl.defaults().memory(budget).cancellation(token).timeout(1)));
if (result.applied()) {
    var applied = system.motionState(agent);
    // Fournir cette observation physique au prochain update du contrôleur.
}
```

## Consommateurs et limites

### Préparation différée

`IPhysicalAvoidancePreparation` sépare capture, calcul et publication. La capture
retient un instantané privé des contrôleurs, plans, supports et contrôles ; le
travail ne garde aucun pointeur vers le solver vivant. `execute()` crée aucun
thread : l'hôte choisit son ordonnanceur. L'option `worker` exige que chaque
oracle capturé déclare des lectures concurrentes ; les callbacks sans cette
capacité sont refusés explicitement. Tous les propriétaires restent retenus
jusqu'à la destruction sur le thread de capture, y compris après annulation.

`retainPreparedIntents()` publie seulement un candidat. Il conserve la priorité
de l'avoidance réactive et le déclencheur existant de récupération. Une réussite
termine le contrôle de préparation : annuler ensuite ce travail ne révoque pas
le candidat publié. Chaque consommation vérifie ses contrôles courants, les
observations exactes et la génération du terrain. `admitPreparedIntents()` publie
explicitement un pas physique et conserve les contrôles du travail et du pas
jusqu'à cette publication. Un suffixe divergent n'est jamais appliqué.

Les six fonctions C ABI 1.119 et Java exposent ces mêmes opérations. Les tableaux
de transport ont le même coût dans `step`, `capture` et `admit`, pour conserver
l'identité des politiques. Les métadonnées de l'opaque C sont imputées au budget
partagé lorsqu'il existe ; elles sont exclues du quota local du forecast, comme
les métadonnées d'allocateur. Le travail natif et son payload restent bornés.

```java
var capture = system.captureIntents(intents,
    s -> s.agents(64).steps(8192).checks(100000).memory(2097152)
        .control(ExecutionControl.defaults().cancellation(token)),
    AvoidanceIntentCaptureStart.PREPARED_COMMAND,
    AvoidanceIntentExecutionThread.WORKER);
if (capture.work() != null) {
    try (var work = capture.work()) {
        var pending = executor.submit(work::execute);
        // Le thread propriétaire peut continuer son UI et consulter work.ready().
        pending.get(); // Toujours joindre/retirer la tâche avant de fermer work.
        boolean retained = work.retainIn(system);
    }
}
```

Le propriétaire Java doit être un thread plateforme : un thread virtuel peut
changer de porteur natif et ne garantit donc pas l'affinité de destruction.
Un worker virtuel reste possible avec la politique `WORKER`. La fermeture pendant
un emprunt et la fermeture depuis un autre propriétaire sont refusées sans perdre
le handle. Le contrôle d'annulation ne borne pas un callback hôte bloquant.

Studio prépare le candidat initial dans son `SceneJob` puis publie le Runner
par son contrôle de révision existant. Le headless utilise la même préparation
native dans ses contrats. Les prévisions froides ultérieures utilisent le pas
suspendu ci-dessous : Studio conserve la frame visible pendant leur exécution,
puis publie exactement une frame. Reset et changement de scène annulent et
joignent le travail ; le headless exécute le même protocole sans worker.
Les huit replays et les coûts mesurés sont conservés dans les
[preuves Studio](../test/benchmarks/reports/studio-intent-step-20260929/README.md).

### Pas suspendu (ABI 1.120)

`IPhysicalAvoidanceStep::beginIntentStep()` conserve la priorité du cache et de
l'avoidance réactive. Sans nouveau calcul nécessaire, le pas est appliqué dans
l'appel et `work` est vide. Sinon, il capture la prévision et le mouvement réactif
déjà certifié, sans déplacer le groupe. `execute()` utilise le même noyau que la
préparation ; `finishIntentStep()` vérifie l'instant capturé puis publie un seul
pas. Un refus optionnel peut conserver le mouvement réactif original après une
nouvelle certification physique. Un résultat périmé ou annulé ne le peut pas.

Java expose `system.beginIntentStep(intents, configure, WORKER)` puis
`work.finishStepIn(system, intents, configure)`. C expose
`rgn_avoidance_begin_intent_step` et `rgn_avoidance_finish_intent_step` avec les
structures existantes. La configuration chaînée conserve les mêmes budgets,
annulation et délai. `ContextSteering` refuse explicitement cette capacité.

Pendant l'attente, consulter `ready()` sans rappeler `begin`, ni avancer les
contrôleurs. Conserver le ticket sur son propriétaire, exécuter son emprunt dans
l'ordonnanceur hôte, puis terminer sur le propriétaire après achèvement. Une
mutation du solveur, un nouveau début ou un pas ordinaire invalide le ticket ;
remettre les anciennes valeurs ne le réactive pas. Une révision d'intention doit
changer avec l'intention. Un ticket spéculatif ne peut pas terminer un pas et un
ticket de pas ne peut pas être retenu comme candidat spéculatif.

Le solveur ne retient qu'une référence faible au ticket courant : elle ne
prolonge pas les plans, supports ou buffers. Après abandon du ticket, son bloc
de contrôle reste imputé au budget partagé jusqu'à la prochaine mutation ou à
la destruction du solveur. Il ne s'accumule pas au fil des préparations.
Le raccordement de cette suspension à la frame Studio reste un travail distinct ;
l'API seule ne retire pas encore le blocage des prévisions froides de l'interface.

Studio configure la stratégie et son quota, les persiste sous `avoidance_motion`
et publie les observations réellement appliquées. Le terrain est retenu par alias
du plan existant, sans allocation d'un nouveau propriétaire à chaque frame.
Une scène sans cette option conserve le défaut ORCA du SDK ; le mode radial
`reciprocalBraking` doit être sélectionné explicitement, comme dans les contrats
de foule de 32 et 64 participants.
Le bloc `avoidance_intents` choisit explicitement `reactive_only` ou
`certified_recovery` et conserve les budgets et `retrySteps`. Une scène sans ce
bloc utilise `certified_recovery`, pour toute stratégie réactive sélectionnée.
Les rapports publient les admissions, causes, tentatives différées, pas prévus,
comparaisons et pic de stockage retenu. Un participant hôte sans prévision complète
fait choisir à Studio la composition réactive avec `unsupported_capability`
rapporté séparément. Le dernier relâchement d'accélération d'un acteur au repos
reste un pas physique certifié avant son passage à l'occupation stationnaire.
L'arrivée cinématique exige un état au repos avant de transformer l'acteur en
obstacle stationnaire. Les actions, les modèles pilotés et les réservations
gardent leurs propres contrats d'exécution.

Le quota de sélection borne les projections et les certifications de grille par
participant. La recherche de voisins reste limitée par la politique existante.
L'audit final des paires est quadratique et n'a pas encore de quota partagé ; les
allocations des grands ensembles de contraintes ne constituent pas une admission
mémoire globale. Le certificat est celui d'un pas : il ne remplace pas une recherche
de chemins alternatifs, une preuve d'absence de blocage collectif, ni une simulation
de contacts rigides. Des refus physiques et des arrivées tardives restent à résoudre
dans le corpus externe.

Les régressions `physical_avoidance_tests.cpp` et `crowd_routes_tests.cpp` vérifient
les observations retenues, les refus atomiques, un croisement à 95 degrés et les
foules de 32/64 corps. Les replays de foule exportent la vitesse, l'accélération et
le jerk de chaque agent à chaque frame, vérifient les distances balayées et le
repos final. Les fixtures Ground et Volume restent des compléments au corpus Recast
externe, pas un remplacement de celui-ci.

## Quantification et compatibilite physique

Differencier les positions mondiales arrondies introduisait un faux jerk. A
position x `4992.f`, pas `1.f/60` et repos initial, un seul ULP de position vaut
`0.00048828125` : sa troisieme difference donnerait environ `105.47`, au-dessus
d'une limite de jerk de 64, meme pour une acceleration physique correctement
integree. Le contrat historique permet ce mouvement ; il ne doit pas dependre
de l'origine du monde.

Un second contre-exemple conserve est p=v=`0.1f`, a=0, dt=`1.f/60`, A/D/J=`1.e-8f`.
L'endpoint ideal double `0.1016666682685415` est encadre par les floats
`0.10166666656732559` et `0.10166667401790619`. Les jerks deduits artificiellement
des positions seraient `-0.0003755092038773` et `0.0012338160304352641`. La vitesse
physique peut pourtant rester inchangee, avec acceleration et jerk nuls. Ces
contre-exemples expliquent pourquoi les tests separent maintenant les limites
strictes de l'etat physique et l'erreur bornee de position.

Les anciens contrats `tinyResidualStop` et `translatedMotion` restent positifs.
Les observations standalone couvrent aussi les origines +5000 et -5000. Les
oracles de foule gardent les balayages des vraies positions et les limites strictes
de vitesse/acceleration/jerk ; la quantification n'est ni un relachement physique
ni une permission de penetrer un obstacle. La borne est locale a chaque pas,
pas une promesse de precision globale independante du nombre de pas.

## Prévisions terminales — ABI 1.121

Le réglage chaîné `.forecast(AvoidanceForecastAlgorithm::stopping)` choisit un
arrêt collectif certifié ; `destination` conserve la prévision historique jusqu’à
la destination. Chaque stratégie vit dans son fichier, derrière le même contrat
et une table immutable ; capture, rollout, mémoire, annulation, audit continu et
publication restent communs.

Le mode `stopping` certifie d’abord le freinage de tous les participants jusqu’au
repos exact. Il remplace ensuite certains départs par leur commande demandée,
avec une continuation de freinage, seulement si elle reste compatible avec
l’ensemble. Les agents les plus lents sont examinés d’abord pour éviter que les
indices de fin épuisent systématiquement le budget. Le travail d’amélioration
consomme le quota restant : s’il est épuisé, le groupe déjà certifié reste valide.
Une prévision initiale incomplète, périmée ou annulée n’est jamais publiée.

Les commandes ordinaires de tous les participants précèdent le catalogue complet
de détours. Une commande ordinaire refusée parce que sa continuation de freinage
sort du terrain peut essayer ce même catalogue, comme après un conflit corporel.
Le freinage collectif déjà certifié est conservé tant qu’aucun détour ne passe
la réentrée, le rollout complet et toutes les paires. Les contrôleurs en freinage
explicite, erreurs, interruptions et quotas épuisés ne deviennent pas éligibles.
Si ce catalogue ne laisse qu’un maintien collectif, avec vitesses et
accélérations observées exactement nulles, une recherche dyadique peut raffiner
les préférences encore refusées. Elle conserve les directions, limites physiques,
certificats et quotas existants ; elle ne crée pas un nouveau réglage de vitesse.
Le zéro est un point d’ancrage admissible seulement au repos. Chaque proposition
doit produire un déplacement représentable, une continuation jusqu’au repos et
une réentrée valide sur la route. Le raffinement cesse quand le pas numérique
ne diminue plus, quand aucun candidat ne subsiste ou quand le quota est épuisé.
Un groupe dont un participant avance ou porte encore de l’élan conserve le
catalogue historique. Cela ne promet ni dégagement d’un composant isolé pendant
que d’autres circulent, ni résolution des accès fermés par des corps stationnés.

Le contrat de proposition distingue une direction indisponible d’une commande
dont la réentrée échoue à cette amplitude. Ce dernier refus permet encore de
chercher plus fin ; il ne certifie jamais la commande refusée. Terrain, dynamique
et corps sont de nouveau vérifiés pour chaque proposition plus petite.

Pour plusieurs contrôleurs partageant le même but final explicite, ce mode
prépare la coordination dès l'approche. Un participant encore mobile ayant
consommé son préfixe de route peut continuer vers l'intérieur tant qu'un autre
reste dehors : il ne ferme ainsi pas prématurément l'entrée par son arrêt.
Pendant la reprise réactive, cette proposition peut aussi concerner deux buts
distincts dont les enveloppes d'arrivée et de clearance de navigation se touchent.
Le voisin est évalué par rapport à sa propre région finale. Cette proximité
détermine seulement l'éligibilité ; elle ne certifie aucune séparation corporelle
et ne déclenche pas la coordination anticipée des destinations distinctes.

`strategies/stopping_arrival.cpp` porte cette proposition ; la loi native
`following/arrival_speed.h` utilise le `slowdownDistance` choisi pour le contrôleur
dans le cas des buts distincts, avec capture du repos exact au centre si sa dynamique
le permet. Un but partagé conserve sa proposition de dégagement historique,
bornée par la vitesse maximale et la dynamique choisies. Les buts,
rayons et préfixes ordonnés restent inchangés. Le même rollout jusqu'au repos et
les mêmes certificats de terrain/corps décident si la proposition est admissible.
Un refus conserve le freinage déjà certifié. Les contrôleurs en freinage explicite,
les corps déjà au repos, les participants sans contrôleur, les rayons hérités
et les extrémités intermédiaires n'autorisent pas ce dégagement. Les profils
contraints en orientation conservent leurs propositions ordinaires prises en
charge ; cette proposition intérieure optionnelle leur est refusée.
La découverte des groupes est bornée par `maximumAgents` ; les vérifications
de participants pendant la proposition consomment `maximumPairChecks`.
Il n'y a ni nouveau réglage ou identifiant ABI ni algorithme copié dans Java.
[Replays, contre-exemples et limites](../test/benchmarks/reports/ground-nearby-arrivals-20261017/README.md).

```cpp
AvoidanceIntentSettings policy;
policy.forecast(AvoidanceForecastAlgorithm::stopping).agents(128).steps(8192);
auto result = solver.stepWithIntents(intents, policy);
```

```java
var result = system.stepWithIntents(intents,
        c -> c.forecast(AvoidanceForecastAlgorithm.STOPPING).agents(128).steps(8192));
```

C : `RgnAvoidanceIntentSettings.forecast_algorithm`, valeur
`RGN_AVOIDANCE_FORECAST_STOPPING`. Un ancien appel avec la structure de 56 octets
conserve `destination`. Les identités, paramètres et invalidations de cache sont
contrôlés en C++, C et Java. Studio propose **Prévision → Arrêt collectif** dans
**Évitement physique** ; le JSON et les rapports conservent `forecastAlgorithm`.

Le succès certifie les commandes et leurs occupations, pas la résolution de tout
embouteillage. La disposition des destinations occupées et les changements
importants d’ordre/priorité restent des limites de progression distinctes. Les
courbes d’actions et modèles non pris en charge restent explicitement refusés.
