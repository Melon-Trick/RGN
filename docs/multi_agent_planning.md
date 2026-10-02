# Planification multi-agents CBS

`NavigationMapf` cherche conjointement des horaires sans collision entre agents
sur un `NavigationConnectivityGraph`. Le même solveur C++ est exposé par l’ABI C
et Java 25 (service introduit en ABI 1.73). Il peut modifier les chemins et insérer des attentes ; l’avoidance
locale et le scheduler de départ différé restent des services distincts.

```cpp
auto graph = std::make_shared<NavigationConnectivityGraph>();
// graph->rebuild(regions, portals) : connexions dirigées autorisées.
NavigationMapf job(graph, NavigationMapfSettings{}
    .agents(8).horizon(128).timeStep(.25)
    .highLevelNodes(1024).expansions(262144));
const bool first = job.add(NavigationMapfAgent{}
    .identity(1).endpoints(11, 27).bodyRadius(.4F).speed(3.F));
const bool second = job.add(NavigationMapfAgent{}
    .identity(2).endpoints(27, 11).bodyRadius(.3F).speed(2.F));
if (first && second && job.execute(.1)) {
    const auto* result = job.result();
    // Consommer seulement success et une génération toujours actuelle.
}
```

```java
try (var graph = sdk.connectivity()) {
    graph.rebuild(regions, portals);
    try (var job = graph.mapf(s -> s.maximumAgents(8)
            .maximumTimeSteps(128).timeStepSeconds(.25)
            .maximumHighLevelNodes(1024).maximumExpansions(262144))) {
        job.add(MapfAgent.configure(a -> a.id(1).start(11).goal(27)
                .radius(.4F).maximumSpeed(3.F)))
           .add(MapfAgent.configure(a -> a.id(2).start(27).goal(11)
                .radius(.3F).maximumSpeed(2.F)));
        var info = job.execute(.1);
        var result = job.result();
    }
}
```

Importer `MapfAgent` depuis `navigation.coordination`. En C, utiliser
`RGN_MAPF_SETTINGS_INIT`, puis `mapf_create/add/execute/info/route_info`,
`mapf_copy_points`, `mapf_copy_steps` et `mapf_destroy`, avec le préfixe
`rgn_navigation_`. `RgnNavigationStatus` décrit l’appel ; `RgnMapfInfo.status`
décrit la recherche (`RGN_PATH_*`). Les valeurs neutres des structures de résultat
ne constituent pas une configuration d’agent.

## Modèle et garanties

La recherche suit [Conflict-Based Search, Sharon et al.](https://ojs.aaai.org/index.php/AAAI/article/view/8140) :
un arbre de contraintes sépare les solutions incompatibles et une recherche A*
recalcule les chemins affectés. Notre modèle utilise des corps
sphériques et des trajectoires continues ; il diffère du modèle de sommets/arêtes
unitaires de la publication. Les départs ont lieu sur une grille temporelle.

Chaque déplacement suit centre de région → sortie de portail → entrée → centre
suivant. Sa durée est arrondie au tick supérieur, avec une vitesse constante
inférieure ou égale à la vitesse propre à l’agent. Les attentes durent un tick.
Le but reste occupé jusqu’à `maximumTimeSteps * timeStepSeconds`, à partir de zéro.
Le solveur minimise la somme des arrivées finales dans cet horizon fini. Les
contraintes de conflit portent sur l’action et son instant de départ ; elles
s’appliquent aussi aux attentes au but.

Le découpage disjoint impose soit la présence d'un mouvement, soit son absence.
La branche positive interdit à **tous** les autres agents de le croiser, avec
leurs rayons propres. Pour une attente finale, les branches séparent une arrivée
au plus tard au tick du conflit d'une arrivée ultérieure ; la première réserve
le but jusqu'à la fin de l'horizon. Cela évite de redécouvrir chaque attente au but
comme une interdiction indépendante. Une route de même coût avec moins de
conflits peut remplacer celle du parent sans ajouter la contrainte d'essai
(bypass). Les essais consomment toujours les budgets. Références :
[disjoint splitting](https://harabor.net/data/papers/lhsfmk-dsfmapfwcbs-icaps19.pdf),
[bypass CBS](https://www.ijcai.org/Proceedings/15/Papers/110.pdf).

Le départage à coût total égal privilégie moins de conflits, puis l'ordre stable
de création. Le choix du mouvement privilégie l'occupation finale, puis la durée
la plus longue. Ces départages ne modifient pas l'objectif de coût du solveur.

Pour un job de **deux agents**, huit conflits traités déclenchent une fusion
avec redémarrage en A* joint exact, inspirée de [MA-CBS](https://ojs.aaai.org/index.php/SOCS/article/view/18244).
Cette spécialisation évite d'énumérer les variantes d'attente d'un échange étroit.
Elle ne fusionne pas encore des sous-groupes dans un job de trois agents ou plus.
L'état joint conserve chaque mouvement en cours ; seuls les agents arrivés à une
extrémité choisissent le suivant. Les durées peuvent différer. Une arrivée finale
est un choix explicite qui réserve le but jusqu'à l'horizon, avec possibilité de
le quitter temporairement avant cette arrivée. Une recherche inverse fournit les
bornes de durée individuelles exactes ; elles ne supposent ni arêtes unitaires ni
vitesses identiques. L'objectif reste la somme minimale des arrivées.

Le seuil de fusion est une heuristique interne, sans nouveau mode public ni
changement ABI. Les builders C++ et Java conservent les mêmes quotas : la fusion
consomme un nœud high-level, les états joints respectent `maximumLowLevelStates`
et les expansions (y compris la préparation des bornes) restent cumulées dans
`maximumExpansions`. L'ancien arbre est libéré avant la recherche jointe. Les
tables de bornes utilisent les mêmes limites de nœuds/portails que le snapshot.

Le prédicat de collision continue est partagé avec `NavigationReservations`.
Il couvre les croisements entre portails sans sommet commun, les échanges de
positions, les attentes et les différences de rayon. Les sphères tangentes sont
considérées en conflit. Les résultats réussis certifient la séparation des
trajectoires publiées entre elles, pas leur compatibilité avec le terrain.

Les portails fournis doivent représenter les transitions utilisables. Ce service
ne filtre pas encore des capacités différentes par agent et ne simule pas les
sauts, accélérations ou contacts. `traversalCost` et `userData` ne déterminent pas
la durée : seule la géométrie avec la vitesse le fait. Un adaptateur de domaine
doit produire puis valider le chemin physique et réserver de nouveau ses horaires
s’ils diffèrent. L’exécution automatique Engine/Studio et les formations restent
à raccorder sous PLAN-001/ARCH-001.

## Résultats et limites

Les routes contiennent les positions horodatées et les étapes avec identifiants
`from/to`, intervalle temporel et `portalIndex`. Cet index désigne le tableau
**publié et trié** par le graphe, dans la génération capturée ; il ne désigne pas
l’ordre du tableau passé à `rebuild`. UINT64_MAX (`-1` en Java) indique une attente
au même sommet. Les points incluent le maintien au but.

La capture du graphe est cohérente et retient son propriétaire. Une mutation
détectée avant publication produit `STALE_VOLUME`. Après publication, l’hôte doit
comparer la génération du résultat à celle du graphe avant de l’exécuter. Les
copies de résultats Java survivent à la fermeture du job et aux mutations.

Les ensembles de contraintes sont ordonnés canoniquement puis indexés pendant
la requête : deux branches qui ajoutent les mêmes interdictions dans un ordre
différent ne sont explorées qu'une fois. L'index conserve aussi les branches
épuisées ; il partage le plafond de nœuds CBS et disparaît avec la requête.
Cette déduplication ne supprime aucune solution admissible : l'ordre d'ajout
ne change ni les mouvements interdits ni le problème individuel de chaque agent.

Les plafonds bornent agents, nœuds, portails, horizon, ensembles CBS distincts générés, états A*
par recherche, expansions totales et étapes simultanément retenues. L’admission
des étapes précède leur allocation. Ces quotas bornent des cardinalités, pas un
budget transversal exact en octets. Une recherche atteint parfois un plafond
avant de prouver l’existence ou l’absence d’un horaire : `BUDGET_EXCEEDED` publie
alors zéro route. `NO_PATH` concerne seulement l’horizon et ce modèle de mouvement.
Aucun échec ne publie de solution partielle.

`execute(seconds)` est synchrone et utilisable une seule fois ; zéro désactive
seulement l’échéance temporelle. `cancel()` est coopératif et peut être appelé
depuis un autre thread. Les autres opérations C/C++ et la destruction ne doivent
pas chevaucher l’exécution. Java sérialise les opérations ordinaires, laisse
l’annulation concurrente et protège les handles par emprunt.

Les [preuves du lot](../test/benchmarks/reports/mapf-20260922/README.md) conservent
les comparaisons avec une recherche indépendante en espace joint, les cas Recast
avant/après édition, les refus et les vues des horaires natifs.

Le lot [fusion des paires](../test/benchmarks/reports/mapf-pair-merge-20260923/README.md)
résout le dernier plafond Recast : 38/40 horaires réussis, deux `NO_PATH` après
édition dans l'horizon configuré. Les 5 193 comparaisons à un oracle indépendant,
les vitesses hétérogènes et les quotas après fusion complètent les contrats.
