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
`bts_navigation_engine_navigate_reservations` (ABI 1.87), avec les structures de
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

## Formations et limites

Les affectations de `NavigationFormation` peuvent fournir les destinations de ce
groupe, après remise en ordre par l'identité des agents. Les tests exécutent 4 et
16 agents avec des rayons/vitesses différents, puis changent les objectifs alors
qu'ils sont en mouvement. Le contrôleur et les réservations vérifient réellement
les mouvements jusqu'à l'arrivée ; il ne s'agit plus d'un simple dessin de cibles.

L'affectation autonome reste géométrique si l'hôte ne fournit pas sa matrice de
coûts fins. Cette opération ne recherche pas encore une autre affectation quand
une cible est inaccessible, ne maintient pas une forme rigide pendant tout le
trajet et ne réalise pas CBS. Les actions, `noLocomotion`, modèles physiques
externes et demandes asynchrones en cours restent explicitement refusés. Studio
n'utilise pas encore cette commande de groupe ; son intégration reste suivie.
