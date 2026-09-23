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
renvoyé par `setCongestion`. En C : `bts_navigation_engine_set_congestion`.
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

## Limites suivies

Une source réutilise sa capture tant que les observations, l'horloge et la
politique composée ne changent pas. Le cache est borné à une capture ; sans
politique hôte il la conserve entre appels, avec une politique hôte il ne retient
qu'une référence faible pour éviter les cycles de propriétaires. Cette économie
de copies n'active pas le cache de chemins Engine pour les politiques personnalisées.
Les snapshots antérieurs restent immuables et une nouvelle génération les invalide.

La congestion est raccordée aux requêtes Engine ; les réservations restent
autonomes. La production automatique des observations par les
foules, les arbitrages durables de priorité, les détours spatiaux, le raccordement
au temps réel du contrôleur Engine et les contrôles/rapports Studio restent ouverts
dans PLAN-001. Les corps non sphériques doivent être enveloppés conservativement.
Le contrat ne certifie ni le terrain ni le suivi physique des horaires. Une
trajectoire courbe doit fournir une enveloppe conservatrice entre points avant
d'utiliser ce certificat de séparation linéaire.

Le corpus `undulating` révèle des épuisements du budget de recherche high-level
avec une pression uniforme de 2. Ils sont également reproduits par la politique
hôte de référence à coût identique. Le garde compare les statuts sans relever
le budget ; ces refus restent une limite de routage à traiter.

Le scheduler de départ différé n'est pas CBS, LPA*, D* Lite ou un flow field.
Ces algorithmes et leurs consommateurs restent des lots distincts dans
[remaining.md](../remaining.md#planification-avancée--plan-001-demande-du-21-septembre-2026).
