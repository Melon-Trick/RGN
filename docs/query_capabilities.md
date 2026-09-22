# Capacités des requêtes — ABI 1.38

`INavigationProvider::queryCapabilities()` décrit l'implémentation appelée. Le
contrat `QueryCapabilities` distingue **supporté**, **adapté**, **indisponible** et
**inconnu**. Une déclaration décrit une capacité ; la requête valide encore les
données, le corps, les bornes et les ressources disponibles.

L'Engine et les repères mobiles transmettent la déclaration du provider réel.
Un provider personnalisé qui ne la renseigne pas reste inconnu, même s'il utilise
le nom de domaine Ground. `NavigationEngine::builtinQueryCapabilities(domain)`
décrit seulement le backend intégré et compilé pour ce domaine. Aucun profil
Ground n'est annoncé dans une compilation sans Ground.

## Algorithmes

| Sélection | Volume | Ground | Surface |
| --- | --- | --- | --- |
| A* | natif | natif | natif |
| Dijkstra | natif | natif | natif |
| Theta*, Lazy Theta* | natif | adaptation vers A* polygonal | adaptation vers A* sur patches |
| A* cinématique | natif | refus | refus |

Ground et Surface ne prétendent pas exécuter les algorithmes Theta sélectionnés.
Leur extraction géométrique reste propre au domaine. L'éditeur indique cette
adaptation et désactive les algorithmes indisponibles. Les limites cinématiques
ne sont actives qu'avec A* cinématique ; les autres recherches ne certifient pas
un rayon de braquage ou une orientation finale.

## Options effectives

**S** : supporté ; **A** : adaptation détaillée ci-dessous ; **N** : indisponible.
Les noms de champs viennent de `planning/core/query_options.h`. Les 26 groupes
ont les mêmes bits en C++, C et Java.

| Groupe | Champs | Volume | Ground | Surface |
| --- | --- | --- | --- | --- |
| heuristic | search.heuristic | S | A | A |
| heuristicWeight | search.heuristicWeight | S | N | S |
| connectivity | search.connectivity | S | N | N |
| expansionBudget | search.maximumExpandedNodes | S | S | S |
| partialPath | search.allowPartial | S | S | N |
| agentRadius | traversal.agentRadius | S | A | N |
| clearancePreference | traversal.preferredClearance, clearanceWeight | S | S | N |
| fixedTraversalCost | traversal.fixedTraversalCost | S | S | S |
| slopeCost | traversal.slopeWeight | S | S | S |
| actionCost | traversal.actionWeight | A | S | N |
| shortcut | postProcessing.shortcutPath | S | N | N |
| subdivisionSmoothing | postProcessing.smoothingSubdivisions | S | N | N |
| postProcessCostTolerance | postProcessing.postProcessCostTolerance | S | N | N |
| corridorSampling | postProcessing.corridorSampleSpacing | S | S | N |
| corridorCapture | postProcessing.maximumCorridorCells | S | S | S |
| trajectorySpeed | trajectory.maximumSpeed, maximumLateralAcceleration | S | S | S |
| hierarchy | hierarchy.enabled, minimumDistanceVoxels, maximumExpandedNodes | S | N | N |
| kinematicLimits | ensemble de KinematicLimits | S | N | N |
| heuristicCallback | policies.heuristicCalculator | S | N | N |
| traversalCostCallback | policies.traversalCostCalculator | S | N | N |
| filterCallback | policies.queryFilter | S | N | N |
| observation | execution.observer | S | N | N |
| cancellation | execution.cancellationFlag, runtimeCancellationFlags | S | S | S |
| deadline | execution.deadline | S | S | S |
| scratchAdmission | execution.memoryBudget | A | N | A |
| genericPolicy | policies.generic | S | S | S |

- Ground/Surface utilisent leur métrique euclidienne. Manhattan est refusé ;
  Dijkstra ne consulte ni heuristique ni poids. Ground conserve son facteur
  euclidien natif et refuse un poids utilisateur différent du défaut.
- Ground accepte un rayon de requête au plus égal au rayon de construction. Un
  rayon inférieur ne restaure pas l'espace érodé. Surface refuse les rayons
  positifs : le contrat corporel reste suivi dans SURF-001.
- Les coûts fixes portent sur les étapes du graphe natif, pas sur les points
  densifiés de rendu. Les coûts de pente portent sur le déplacement vertical ;
  l'action Volume appartient à la composition des transitions, pas à une arête
  locale de voxel. Ground facture les liens explicites.
- Ground impose son funnel et Surface son extraction intrinsèque. Le lissage
  de trajectoire `linear`/`rounded`/`comfort` appartient à un autre contrat,
  `NavigationTrajectory` avec `TrajectoryConstraint` ; il ne faut pas le
  confondre avec les subdivisions d'une requête Volume.
- Direction, courbure et vitesse recommandée passent par le même calcul.
  Ground et Volume fournissent la clearance ; Surface omet ce facteur inconnu.
  Une vitesse recommandée n'est pas une simulation de contact.
- Le budget Ground borne désormais les expansions du kernel, en plus de la
  capacité du corridor. L'épuisement sans préfixe autorisé renvoie
  `budgetExceeded`. Les limites de construction restent indépendantes.
- L'admission scratch Volume/Surface couvre seulement les allocations
  participantes décrites par `QueryControl::memoryBudget`. Les résultats, caches
  et certaines étapes restent hors de ce plafond. Le contexte Engine peut
  admettre l'orchestration autour d'un provider Ground sans admettre son scratch
  interne. PUB-001 reste ouvert.

Les demandes actives non supportées sont refusées par le validateur commun
Ground/Surface, pour `findPath` comme pour `estimatePath`. Les valeurs historiques
par défaut et les paramètres inactifs restent acceptés pour compatibilité, avec
leur absence de support déclarée : voisinage par défaut, hiérarchie non modifiée,
subdivisions à zéro, callback absent. Changer les seuils d'une hiérarchie activée
est refusé lorsqu'elle est indisponible ; désactiver cette hiérarchie reste valide.

## C, Java, consommation et extensions

`BtsQueryCapabilities` possède le préfixe taille/version habituel, deux masques
d'algorithmes et trois masques de fonctionnalités. La structure fait 40 octets.
Les deux entrées ajoutées en 1.36 ont porté la table C à 140 fonctions :

- `bts_navigation_query_capabilities` : profil intégré par domaine ;
- `bts_navigation_engine_query_capabilities` : provider d'une région enregistrée.

En Java, `sdk.queryCapabilities(NavigationDomains.GROUND)` et
`engine.queryCapabilities(region)` renvoient le même contrat immutable. Exemple :

```java
import fr.vriege.beyondthestar.navigation.query.QueryFeature;

var capabilities = engine.queryCapabilities(region);
var radiusSupport = capabilities.support(QueryFeature.AGENT_RADIUS);
```

Les builders de requête existants restent la source de configuration ; aucune
seconde configuration de capacités n'est nécessaire. Le runner expose le profil
effectif par agent dans `query_capabilities` des rapports JSON. Le profil affiché
pendant l'édition est celui du domaine choisi, même avant reconstruction.

La parité des 415 fonctions C et des 32 groupes de configuration est contrôlée automatiquement,
avec layouts natifs et appels FFM complets/minimaux. Elle ne signifie pas que
toutes les interfaces virtuelles C++ ont un callback Java. Les [politiques
personnalisées](query_policies.md) partagent maintenant un contexte spatial et
leurs ports C/Java ; les anciens plugins voxel restent compatibles. Les autres
extensions hôtes et services sont recensés dans l’[inventaire courant](extensibility_audit.md).

Un nouveau provider implémente le même contrat de requête, déclare ses capacités,
valide les options qu'il accepte et possède son profil dans son module. L'Engine
compose les backends sans introduire de dépendance Ground vers Volume.

Validation et régressions : [rapport du lot](../test/benchmarks/reports/capabilities-20260916/README.md).
