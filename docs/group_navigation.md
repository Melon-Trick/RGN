# Destinations et horaires de groupe

`NavigationEngine::navigateReservations` démarre des agents réservés au repos ou
remplace les destinations d'un groupe déjà mobile. Il calcule les chemins fins
avec les capacités et paramètres propres à chaque agent, prévoit leurs mouvements
et admet leurs horaires ensemble. Les corps tiers restent occupés.

```cpp
std::array observations{
    NavigationReservationObservation{firstAgent, firstObservedState},
    NavigationReservationObservation{secondAgent, secondObservedState}};
std::array destinations{firstGoal, secondGoal};
auto result = engine.navigateReservations(
    table, observations, destinations,
    NavigationReservationRecoverySettings{}.step(1.F / 60).delay().orders(8));
```

```java
var result = engine.navigateReservations(
    table,
    List.of(new NavigationReservationObservation(first, firstState),
            new NavigationReservationObservation(second, secondState)),
    List.of(firstGoal, secondGoal),
    options -> options.step(1.F / 60).delay(true).orders(8));
```

Les agents doivent déjà être liés à cette table par leur configuration
`reservations(...)`. Le tableau des destinations suit exactement l'ordre des
observations. Le C expose la même opération par
`rgn_navigation_engine_navigate_reservations` (ABI 1.87), avec les structures de
prévision/réservation existantes. Les buffers sont admis avant toute mutation ;
il n'y a pas de deuxième appel qui répète une publication.

Un succès remplace les files de destinations et attribue une nouvelle identité
de requête à chaque agent. Les positions, vitesses et accélérations sont les
observations de l'hôte : aucune téléportation ni remise à zéro. Un échec conserve
les destinations, identités, files, routes et réservations précédentes. Les
allocations des files sont préparées avant la publication du groupe.

`replanReservations` garde les objectifs existants après une édition du terrain ;
`recoverReservations` conserve aussi les routes. Ces trois opérations partagent
la prévision et l'admission atomique. L'hôte sérialise les changements du monde,
de l'horloge, les observations et l'application des commandes.

## Formations accessibles par chaque agent

`navigateFormation` construit la matrice de coûts depuis les chemins fins du
monde et le contrôleur de chaque agent. Un couple agent–place inaccessible ou
sans mouvement cinématique exécutable est interdit. Le coût est la durée du
mouvement prévue, augmentée du coût de réaffectation configuré. Le solveur hongrois
partagé choisit les places, puis la même transaction admet routes et horaires.

```cpp
auto formed = engine.navigateFormation(
    table, observations, targetFrame,
    NavigationFormationSettings{}.layout(NavigationFormationShape::wedge)
        .separation(3).reassignmentCost(1).evaluations(100000),
    NavigationReservationRecoverySettings{}.step(1.F / 60).delay().orders(8));
// Inspect formed.placement.status AND formed.admission.status before execution.
```

```java
var formed = engine.navigateFormation(
    table, observations, NavigationTransform.at(target),
    layout -> layout.shape(FormationShape.WEDGE).spacing(3).switchPenalty(1),
    List.of(),
    schedule -> schedule.step(1.F / 60).delay(true).orders(8));
```

Pour `custom`/`CUSTOM`, passer les places dans le dernier argument C++ ou dans la
liste Java. Elles sont en coordonnées monde et leurs sphères de capacité doivent
être disjointes. Les dispositions générées utilisent le rayon réservé maximal,
la marge de suivi et les dimensions communes du catalogue. Les identités des
assignations sont les indices **à partir de 1** dans les observations, pas les
handles Engine. Les places conservent leurs identités. La dernière place admise
alimente la pénalité de réaffectation ; un nouvel objectif individuel ou une
annulation efface cet historique.

Le C expose `rgn_navigation_engine_navigate_formation` en ABI **1.88**. Il reçoit
les configurations de formation et de récupération existantes. Il faut fournir
les buffers de places et d'horaires avant l'appel ; aucune publication n'est
répétée pour obtenir leur taille. C et Java partagent leurs codecs avec les
services autonomes, sans réimplémenter les algorithmes.

Les plafonds bornent agents, places, évaluations, prévisions et stockage. Les
échéances et annulations des demandes sont composées. Une génération du monde
modifiée pendant le calcul refuse toute publication. Une affectation réussie
peut encore échouer à l'admission temporelle : les deux résultats sont distincts,
et l'ancien groupe est alors conservé. Les chemins sélectionnés sont recalculés
avant admission pour éviter de retenir tous les plans de la matrice en mémoire.

Le coût actuel est proportionnel à tous les couples agents–places, avec une
recherche et une prévision physique par couple admissible. Un refus de quota ne
se transforme pas en preuve d'inaccessibilité. Cette opération reste synchrone ;
mesurer cette charge avant de la placer dans une boucle d'affichage.

Les recherches candidates sont parallélisées selon le nombre de workers Engine :
`NavigationEngineSettings{}.workers(4)` en C++, `worker_count` dans la création C,
`NavigationEngineConfig.defaults().withWorkers(4)` en Java. Le thread appelant participe au
lot ; ses workers temporaires sont joints avant affectation et publication. Ils
sont indépendants des workers de la file Engine, qui peuvent être en attente du
verrou de publication. Une erreur ne publie aucun sous-groupe. La mémoire de
travail simultanée peut augmenter ; le budget partagé reste appliqué. Le nombre
de workers ne garantit pas une accélération proportionnelle.

## Limites d'exécution

Le groupe rejoint ses places ; une forme rigide n'est pas imposée pendant tout le
trajet. La recherche d'une autre affectation après conflit temporel, CBS physique
et le consommateur Studio restent à raccorder. Les actions, `noLocomotion`,
modèles physiques externes et demandes asynchrones en cours restent refusés.
`NavigationFormation` reste disponible pour l'affectation autonome avec les coûts
fournis par l'hôte, ou distance/vitesse en leur absence.
