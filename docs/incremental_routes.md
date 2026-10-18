# Recherche incrémentale et flow fields

`NavigationIncrementalRoutes` conserve les coûts vers un objectif du
`NavigationConnectivityGraph`. `find(start)` et `flowField()` partagent un seul
solveur natif, exposé en C++20, ABI C 1.77 et Java 25. Ce sont des routes entre
régions : il faut encore interroger les domaines pour obtenir un chemin fin
compatible avec le corps, les capacités et les liens de l'agent.

```cpp
auto graph = std::make_shared<NavigationConnectivityGraph>();
// Publier les régions et leurs portails dirigés avec graph->rebuild(...).
NavigationIncrementalRoutes routes(graph, NavigationIncrementalSettings{}
    .strategy(IncrementalAlgorithm::dStarLite)
    .nodes(65536).portals(262144).expansions(4096));
const auto admitted = routes.refresh(destinationRegion);
const auto result = routes.find(startRegion);
const auto field = routes.flowField();
// Vérifier result.info.status / field.info.status avant consommation.
```

```java
try (var graph = sdk.connectivity()) {
    graph.rebuild(regions, portals);
    try (var routes = graph.incremental(s -> s
            .algorithm(IncrementalAlgorithm.D_STAR_LITE)
            .maximumNodes(65536).maximumPortals(262144)
            .maximumExpansions(4096))) {
        var admission = routes.refresh(destinationRegion);
        var result = routes.find(startRegion);
        var field = routes.flowField();
    }
}
```

Importer `IncrementalAlgorithm` depuis `navigation.world`. LPA* inverse reste le
défaut ; `.algorithm(IncrementalAlgorithm.REVERSE_LPA)` le sélectionne explicitement.
Ce choix concerne un solveur conservé entre requêtes, distinct de `SearchAlgorithm`
pour les recherches ponctuelles.

La configuration vient du schéma commun. En C, utiliser
`RGN_INCREMENTAL_SETTINGS_INIT`, `rgn_navigation_incremental_create`, puis
`incremental_refresh/find/flow`. Les erreurs de transport utilisent
`RgnNavigationStatus` ; le résultat du calcul est `RgnIncrementalInfo.status`
(`RGN_PATH_*`). Une recherche refusée ne produit pas de route ; un flow field
refusé possède son rapport, mais aucune entrée. Détruire les handles retournés.
Le champ `algorithm` accepte `RGN_INCREMENTAL_REVERSE_LPA` ou
`RGN_INCREMENTAL_D_STAR_LITE`. Les anciens préfixes C de 32 octets restent acceptés
avec LPA* ; les structures partielles et valeurs inconnues sont refusées.

## Coût des arêtes

Le mode historique ajoute au `traversalCost` la distance entre centres et portails.
Depuis ABI 1.102, `rebuild(nodes, portals, ConnectivityCostMode::explicitCost)` en
C++ et `rebuild(nodes, portals, ConnectivityCostMode.EXPLICIT)` en Java traitent
ce champ comme le coût total de l'arête. En C : `RGN_CONNECTIVITY_WEIGHTED`.
C'est le contrat à utiliser lorsqu'un adaptateur fournit déjà le coût d'un chemin
fin. Les portails et leurs positions restent conservés ; une arête gratuite ne
réduit jamais la durée physique CBS, calculée séparément depuis géométrie/vitesse.
Le mode par défaut reste géométrique. Changer de mode publie une nouvelle
génération et exige le même `refresh(goal)` qu'une mutation de topologie.
Les coûts sont finis et positifs ou nuls ; les modes inconnus sont refusés avant
publication. [Validation](../test/benchmarks/reports/weighted-connectivity-20260925/README.md).

## Réparation et générations

Les deux stratégies partagent l'état et la boucle de réparation. LPA* inverse
emploie une heuristique nulle. Le solveur maintient
`g`, `rhs` et les sommets incohérents ; un changement de coût propage uniquement
les incohérences. Le coût et le nombre de passages forment une clé lexicographique,
ce qui évite les cycles de reconstruction entre arêtes gratuites. Un tas indexé
réserve au plus une entrée par sommet ; la boucle de réparation n'alloue pas.
Référence : [Koenig, Likhachev et Furcy, LPA*](https://idm-lab.org/bib/abstracts/Koen04a.html).
D* Lite utilise la source mobile de `find(start)` et un décalage de clé `km` ;
les anciennes clés sont recalculées à leur extraction, sans jeter les coûts
retenus. L'heuristique géométrique est réduite selon le coût de **tous** les arcs
dirigés : les liens bon marché ou gratuits ne la rendent pas inadmissible.
Passer à `flowField()` désactive l'heuristique et réordonne seulement les sommets
en attente. Reprendre `find` conserve les coûts ainsi calculés.
Référence : [Koenig et Likhachev, D* Lite](https://idm-lab.org/bib/abstracts/Koen02e.html).

Après publication d'un graphe modifié, appeler `refresh(goal)` avant de poursuivre.
La capture des nœuds, portails et génération est atomique. Les plafonds de taille
sont contrôlés avant copie. La préparation du nouvel état parcourt O(V + E),
avec les coûts précédents repris par identifiant si l'objectif ne change pas.
Le nouvel état remplace l'ancien seulement après préparation réussie ; pendant
cette opération, les deux états peuvent coexister en mémoire. Les quotas bornent
leurs cardinalités ; le budget partagé ci-dessous admet aussi ce chevauchement.

## Annulation des requêtes retenues

Les requêtes `NavigationProviderRoutes` transmettent le `QueryControl` public
à la préparation, à la réparation retenue et à la construction du résultat.
Le même solveur natif conserve les coûts et les rounds déjà achevés ; aucune
route ni entrée de champ partielle n’est publiée sur refus. Annulation primaire
ou runtime prioritaire sur échéance ; contrôles empruntés pendant l’appel
sérialisé, sans rétention de flags ou de deadline dans le cache.
Le provider refuse toujours les observers à coordonnées voxel avant l’appel
au port privé : cette sémantique ne convient pas aux régions du graphe.

Les points coopératifs séparent les records de préparation, les mises à jour
complètes de sommet et les arêtes d’un round CPU préparé à part. Vulkan contrôle
entre ses dispatches bornés existants. Une allocation, une reconstruction
d’adjacence, une copie de tableau ou un dispatch/fence en cours ne peut pas être
préempté : aucune borne de latence temps réel n’est promise. L’interruption
observée avant installation d’un nouvel état conserve l’état précédent ; un
travail de réparation terminé peut être repris. Le ledger du contexte reste
propriétaire et un ledger de requête distinct est refusé.

Les entrées directes `NavigationIncrementalRoutes::refresh/find/flowField`
conservent leur contrat sans contrôle d’exécution. Aucun nouvel export, mode,
réglage ou défaut n’est ajouté pour transmettre les contrôles déjà exposés par
les providers C++/C/Java.

## Budget partagé — ABI 1.113

La configuration chaînée accepte un `RetainedMemoryBudget` commun :

```cpp
auto budget = std::make_shared<RetainedMemoryBudget>(64 * 1024 * 1024);
NavigationProviderRoutes routes(provider,
    NavigationIncrementalSettings{}.memory(budget).strategy(IncrementalAlgorithm::dStarLite));
```

```java
try (var budget = sdk.retainedMemoryBudget(64L * 1024 * 1024);
     var routes = provider.flowField(c -> c
         .memoryBudget(budget).algorithm(IncrementalAlgorithm.D_STAR_LITE))) {
    var field = routes.flowField(goal, q -> q.algorithm(SearchAlgorithm.DIJKSTRA));
    var bytes = budget.info().usedBytes();
}
```

En C, renseigner `RgnIncrementalSettings.memory_budget`. Les préfixes de 32,
40 et 48 octets restent acceptés sans ce champ. Le service retient le budget
au-delà de la destruction du handle C/Java. Le même réglage s'applique aux
solveurs de connectivité, aux graphes fins et aux contextes multi-domaines.
Sans budget de service, les requêtes fines utilisent celui de leur exécution,
notamment le budget Engine. Un budget de service différent de celui de la
requête est explicitement refusé ; aucun plafond n'est contourné.
Pour les agents Engine, laisser ce budget de service vide et régler
`maximumRetainedBytes` dans la configuration du moteur : les graphes et
frontières rejoignent alors son budget partagé existant.

Les publications de graphes fins, leurs indices et adjacences, les coûts
immuables du solveur et ses vecteurs de recherche sont admis avant allocation.
Une publication partagée n'est chargée qu'une fois ; chaque copie indépendante
paie ses propres coûts et sa frontière. La capacité complète de cette frontière
est réservée avant publication, même si sa file est vide au moment de la copie.
Un refus de remplacement conserve l'ancien état de solveur ; libérer les autres
propriétaires permet de réessayer. `clear()` libère les charges dont le contexte
est le dernier propriétaire.

Ce compteur couvre les buffers retenus et leurs capacités, pas le RSS : objets
de service, résultats rendus à l'appelant, callbacks hôtes et métadonnées de
l'allocateur restent distincts. Le graphe de connectivité fourni extérieurement
à un solveur reste détenu et financé par son créateur. Les ressources de runtime
ne sont pas sérialisées en pointeurs dans les scènes Studio.

Dans Studio, **Chronologie → Mémoire des champs** règle un plafond commun en
octets (`0` : sans plafond). La scène sauvegarde `retained_routing_budget_bytes` ;
le rapport graphique/headless expose `retained_routing_memory` avec le plafond,
les octets actuellement admis et le booléen `bounded`. Sans plafond, le compteur
n'est pas activé : `used_bytes=0` n'est alors pas une mesure de consommation.
Les destinations compatibles partagent leur champ et son allocation. Une
reconstruction conservant le plafond partage aussi le budget avec l'ancienne
scène, pour admettre leur coexistence ; changer le plafond invalide cette reprise.

`maximumExpansions` borne chaque appel de réparation, pas le temps de capture ou
de sérialisation. `BUDGET_EXCEEDED` conserve le travail et autorise une reprise au
prochain appel. `find` s'arrête quand sa source est résolue ; `flowField` résout
tous les sommets pouvant atteindre l'objectif. Les coûts cumulés sont en double ;
les routes reprennent le format historique float et refusent un coût non représentable.

Toute mutation détectée avant publication donne `STALE_VOLUME`, sans résultat
utilisable. Un résultat précédemment capturé reste une valeur indépendante : son
consommateur doit comparer sa génération au graphe avant de l'exécuter. Les
identifiants doivent conserver leur sens entre deux révisions d'un même graphe.

## Consommer un champ

Chaque entrée contient l'identifiant, le prochain nœud, le coût restant, la
direction et l'index du portail dans la génération capturée. Le coût est infini
pour un sommet inaccessible. Au but, `next=0`, coût nul et direction nulle.
`portalIndex` vaut UINT64_MAX en C++/C, `-1` en Java, lorsqu'il n'y a pas de portail.

La direction vise la sortie du portail depuis le centre des bornes du nœud ; si
ces positions coïncident, elle vise l'entrée puis le centre du nœud suivant. Elle
peut être nulle sur une connexion de longueur nulle. Elle ne constitue pas une
vitesse directement applicable à l'agent. Résoudre le portail avec le provider,
puis appliquer suivi, contraintes de mouvement et avoidance. Les réservations
temporelles restent une admission distincte du choix de chemin.

## Routage retenu des agents Engine — ABI 1.103

`NavigationDomainRoutes` raccorde le solveur au planificateur multi-domaines.
Les états représentent les sorties des transitions ; les arêtes reprennent le
coût des requêtes fines du provider, avec le profil et les politiques de l'agent.
Les chemins sélectionnés sont matérialisés de nouveau, puis assemblés avec leurs
corridors, actions et preuves de révision habituels. Les triangles de debug ne
servent jamais de certificat de passage.

```cpp
auto agent = engine.agent([](auto& a) {
    a.incremental([](auto& r) {
        r.strategy(IncrementalAlgorithm::dStarLite).nodes(4096).portals(16384);
    });
});
// Pour partager un objectif entre agents compatibles :
auto routes = std::make_shared<NavigationDomainRoutes>(NavigationIncrementalSettings{}, true);
auto other = engine.agent([&](auto& a) { a.incremental(routes); });
```

```java
try (var routes = sdk.domainRoutes(c -> c.algorithm(IncrementalAlgorithm.D_STAR_LITE), true)) {
    try (var agent = engine.agent(a -> a.flight().incremental(routes))) {
        agent.navigate(start, goal);
    }
}
// Contexte privé : agent.incremental(c -> c.algorithm(...));
// Champ complet : agent.flowField(c -> c.maximumNodes(4096));
// Retour au routage ordinaire : agent.clearIncremental();
```

En C, créer `RgnDomainRoutes` avec `rgn_navigation_domain_routes_create` et
`RGN_INCREMENTAL_SETTINGS_INIT`, puis l'attacher avec
`rgn_navigation_engine_set_domain_routes`. L'agent conserve le contexte après
la destruction du handle hôte. Passer null détache les prochaines requêtes.
`info` retourne les compteurs de la dernière réparation ; `clear` libère les
coûts/identités retenus. Les identifiants goal/node sont internes à ce graphe.
La réparation complète compte ses expansions dans le rapport, même si la lecture
de la route qui suit n'en ajoute aucune.

Les requêtes initiales, asynchrones et les replans Engine emploient le même
raccordement de service. Chaque requête capture son contexte avant calcul.
L'attachement ne remplace pas la route actuellement exécutée. Le partage sérialise
les appels ; les callbacks ne doivent pas réentrer dans ce même contexte.
Un objectif, profil, politique ou graphe différent invalide les coûts ; une
mutation de provider invalide ses seules estimations. `clear` permet également
une invalidation explicite par l'hôte. Les politiques personnalisées partagées
restent immuables, comme dans le contrat de requête ordinaire.

La préparation parcourt les paires état de sortie / transition accessible dans
chaque provider. Les plafonds nœuds, portails candidats et expansions sont
contrôlés ; l'admission mémoire globale en octets reste distincte. Après un
changement de terrain, les valeurs LPA*/D* Lite sont réparées par identité stable.
Les chemins partiels sont explicitement refusés dans ce mode. Les annulations
sont vérifiées pendant les requêtes fines et avant publication ; la réparation
coarse est bornée par son quota d'expansions.

Par défaut, ce contexte conserve le routage entre providers/transitions. Le mode
fin ci-dessous est explicite : les anciennes configurations et leurs quotas ne
changent pas de sens.

## Graphes fins des terrains — ABI 1.111

`NavigationProviderGraph` sépare capture, projection et matérialisation du solveur
`NavigationProviderRoutes`. Les adaptateurs définissent les arêtes compatibles
avec le corps et les politiques ; LPA*/D* Lite partagent toujours le même noyau.
Une primitive de debug ne certifie jamais une arête. La capacité
`QueryFeature::retainedFineRouting` annonce la présence de cet adaptateur.

L’adaptateur **Volume** utilise les cellules libres, voisinage 6/18/26, rayon,
filtres et coûts natifs, puis reconstruction, post-traitement et corridors
habituels. Il accepte A*/Dijkstra sans chemin partiel, observateur d’expansions ni
heuristique hôte. L’heuristique de réparation appartient à la stratégie retenue.
**Ground** capture les polygones et liens dirigés du maillage de navigation.
Il partage la projection, le funnel, l'échantillonnage du terrain détaillé et la
matérialisation des corridors/actions avec les requêtes ordinaires. Son coût de
graphe suit centre de polygone → portail → centre voisin, avec les préférences et
coûts hôte. Cet objectif fixe permet la réparation ; il n'est pas identique au
coût dépendant du point d'entrée de la recherche Ground ordinaire. Le chemin
final suit le funnel, pas une succession de centres de polygones. Les capacités
du bake et les restrictions de requête restent applicables.

Les identités Ground dérivent de la géométrie et des attributs des polygones ;
une renumérotation interne ne détruit pas les coûts réutilisables. Si le polygone
objectif change de géométrie, son identité change et les coûts sont recalculés.
Une capture conserve son maillage même après reconstruction du provider. Chaque
publication Ground reçoit une révision distincte.

**Surface** capture les triangles actifs et leurs adjacences orientées. Le coût
partage les normales, pentes, frais fixes et callbacks de la recherche ordinaire.
La reconstruction conserve le dépliage intrinsèque et chaque pli : les directions
du champ ne remplacent pas ce chemin fin. Les identités dérivent des triangles
et de leurs normales, indépendamment de la numérotation d'entrée. Désactiver un
patch répare le champ ; réordonner les triangles préserve les valeurs compatibles.
Un objectif exactement sur une frontière peut se projeter sur un autre triangle
après réordonnancement et ainsi changer d'identité.

Le contrat Surface reste celui d'un point sur une feuille : les rayons positifs
sont explicitement refusés. Cet adaptateur n'ajoute ni dégagement corporel ni
locomotion Surface à Studio. Engine et les chaînes C++/C/Java utilisent le même
mode `fineGraph` ; sélectionner le domaine Surface et un rayon nul pour ce contrat.

```cpp
auto routes = std::make_shared<NavigationDomainRoutes>(
    NavigationIncrementalSettings{}.fineGraph().strategy(IncrementalAlgorithm::dStarLite), true);
auto agent = engine.agent([&](auto& a) { a.flight().radius(.3F).incremental(routes); });
NavigationRequestSettings request;
request.pathfinding.search.algorithm = SearchAlgorithm::aStar;
request.pathfinding.search.allowPartial = false;
const auto result = engine.navigate(*agent, start, goal, request);
const auto terrainCounters = routes->providerInfo(0); // agrégat des terrains consultés
```

```java
try (var routes = sdk.domainRoutes(c -> c.fineGraph(true)
        .algorithm(IncrementalAlgorithm.D_STAR_LITE), true);
     var agent = engine.agent(a -> a.flight().radius(.3F).incremental(routes))) {
    agent.navigate(PathQuery.between(start, goal, q -> q.algorithm(SearchAlgorithm.A_STAR)));
    var terrainCounters = routes.providerInfo(0);
}
// Sur une capture indépendante, sans exécuter de locomotion :
try (var provider = volume.captureProvider();
     var routes = provider.flowField(c -> c.algorithm(IncrementalAlgorithm.REVERSE_LPA))) {
    var query = PathQuery.between(start, goal, q -> q.algorithm(SearchAlgorithm.DIJKSTRA));
    try (var path = routes.findPath(query)) { /* vérifier le résultat puis consommer */ }
    var field = routes.flowField(query);
    // routes.source(nextProvider) remplace ensuite la capture, en conservant les valeurs
    // réparables par identifiant ; nextProvider peut être fermé après cet appel.
}
```

Les entrées C `rgn_navigation_provider_routes_create/find/field/info/clear/source`
exposent le même service ; `destroy` libère son handle. Les champs réutilisent les
fonctions de lecture/destruction `rgn_navigation_flow_*`. `fine_graph` est ajouté
à `RgnIncrementalSettings` : les anciens préfixes de 32/40 octets gardent le mode
historique. Une capture Volume est immutable ; une modification de sa source
exige une nouvelle capture et `source`, ou un provider C++ observant le volume
vivant. Une publication remplacée reste validée même si son numéro de révision
coïncide avec l’ancien. Un remplacement incompatible préserve le contexte.

`DomainRoutes.info()` reste le rapport du graphe entre providers.
`providerInfo(id)` concerne le dernier calcul dans un terrain ; zéro agrège les
compteurs avec saturation, sans inventer de génération/objectif communs. Les
wrappers Engine conservent admission du rayon, coût de sélection et rétention du
corridor. Les lectures et les matérialisations participent au même contrôle de
révisions que les requêtes ordinaires.

Studio expose la recherche incrémentale et le champ partagé dans les propriétés
de l’agent. Le worker GUI et le headless appellent le même service natif ; les
acteurs ayant terrain, objectif et politiques identiques partagent un contexte.
Réglages, quotas et compteurs sont sauvegardés et exportés. Chemin, corridor et
trajectoire restent rendus par leurs vues habituelles. La reconstruction répare
des copies indépendantes des contextes compatibles ; le calque de directions
consomme le champ partagé déjà calculé (voir ABI 1.112 ci-dessous).

### Coût et limites du mode fin

La première capture Volume parcourt **toutes les cellules adressables**, y compris les
cellules bloquées, puis les arêtes autorisées. `maximumNodes` borne aussi ce
parcours avant allocation ; `maximumPortals` borne les arêtes dirigées. Un volume
paddé peut donc exiger plus de budget que sa géométrie visible. Le mode n’est pas
un index SVO adaptatif. Les grands volumes fins peuvent être refusés ; augmenter
les quotas augmente aussi la mémoire et le temps de capture.

Les buffers capturés, les publications du graphe de connectivité et les états du
solveur utilisent le même budget mémoire optionnel (ABI 1.113), en plus des quotas
de cardinalité. Une édition recapture O(V+E), puis réutilise les coûts
par ID et répare les incohérences. À génération/politique/objectif identiques,
une requête suivante réutilise le champ. Le contexte Engine conserve un objectif
par provider : changer fréquemment de destination limite le gain. Les callbacks
restent immuables et ne réentrent pas dans le contexte. Les délais/annulations sont
contrôlés pendant capture et avant publication ; la réparation est bornée par
son quota d’expansions.

Les directions seules ne sont pas des commandes physiques. `findPath` matérialise
le chemin et son corridor ; Engine/Studio appliquent ensuite le suivi, les
capacités et les réservations habituelles.

## Reconstruction indépendante — ABI 1.112

Le constructeur de copie C++ de `NavigationProviderRoutes`,
`rgn_navigation_provider_routes_copy` et `ProviderRoutes.copy()` conservent les
coûts et la frontière de recherche dans un contexte indépendant. La copie alloue
O(V) pour les états de recherche et sérialise la lecture du contexte source.
Topologies, indices d'adjacence et captures immuables restent partagés ; les
arêtes ne sont pas recopiées. Modifier la source ou vider la copie ne modifie
jamais l'original. Les quotas et politiques restent identiques. Une copie n'est
pas une nouvelle validation géométrique : appeler `source(nextProvider)` puis
`findPath` pour réparer et contrôler le chemin sur un terrain remplacé.

```java
try (var candidate = routes.copy()) {
    candidate.source(nextProvider);
    try (var path = candidate.findPath(query)) {
        // Publier seulement après vérification du résultat.
    }
}
```

Studio transmet les références des destinations actives au worker de construction.
Celui-ci copie les contextes compatibles, remplace leur terrain, puis recalcule
les chemins. Les acteurs compatibles partagent la nouvelle copie. L'ancienne
scène conserve ses calculs pendant cette préparation. Une reprise physique
refusée conserve la scène active ; un changement de politique ou de quotas
crée un nouveau contexte. Aucun historique de destinations n'est accumulé.

Chaque entrée de champ expose maintenant son origine `position` en C++ et Java.
Le C utilise `rgn_navigation_flow_copy_positions` ; le layout `RgnFlowEntry`
existant reste inchangé. Cette origine est le centre de la cellule de graphe,
pas un point de support certifié. Le calque Studio **Champ** lit
les champs déjà calculés, avec le budget de rendu et le filtre d'agent habituels.
Le nombre maximal de flèches par champ est réglable et sauvegardé ; la sélection
uniforme des cellules borne l'affichage sans recalculer ni modifier le champ.
Il n'est pas affiché pendant la lecture d'une ancienne frame de chronologie.
L'export géométrique contient `flow_fields` et les références `field_index` des
agents, sans recopier les destinations partagées ; `truncated` signale le budget
d'export. Le renderer accepte ces rapports JSON ou les CSV natifs :

```sh
python tools/visualization/render_flow_field.py rapport.json champ.png --field 0
```

## Arrivée partagée et limites physiques

Un objectif ponctuel ne peut pas contenir plusieurs corps simultanément. Le
contrôleur accepte une région finale explicite avec
`MovementControllerSettings{}.arrivalRadius(radius)` en C++,
`MovementControllerConfig.defaults().arrivalRadius(radius)` en Java, et
`RgnMovementControllerSettings.arrival_tolerance` en C. La valeur zéro conserve
la tolérance historique. Studio sauvegarde ce rayon par agent ; il ne modifie
ni le champ partagé ni les limites de collision.

Cette région concerne uniquement la dernière destination. Les passages
intermédiaires, entrées d'actions et boucles gardent leur progression ordonnée.
Entrer dans la région déclenche le freinage borné ; cela n'autorise pas à
téléporter l'agent ou à annuler instantanément sa vitesse. L'hôte doit encore
appliquer les commandes jusqu'au repos physique.

Le contrôleur certifie aussi une continuation possible sous limite de jerk :
la vitesse choisie, son accélération et une continuation de freinage doivent
rester dans les limites individuelles. Une observation devenue irréalisable
est refusée explicitement. Ce contrôle cinématique complète la certification
géométrique du provider ; il ne remplace pas les équations d'un modèle physique.
