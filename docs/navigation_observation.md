# Navigation sans locomotion

`noLocomotion()` est une option **par agent**. Le moteur calcule et conserve le
chemin, suit les positions observées et recalcule lorsque le terrain change ou
que l’hôte s’écarte du tracé. Il ne commande aucun déplacement et n’engage aucun
exécuteur d’action. L’intégration peut se limiter à dessiner le chemin.

```cpp
auto agent = engine.agent([](NavigationAgentSetup& a) {
    a.noLocomotion().replanOnDeviation(1.0F, 0.25F);
});
engine.navigate(*agent, start, destination);
// À chaque observation : position et deltaTime sont fournis par l’hôte.
auto frame = engine.update(*agent, observedState, deltaTime);
auto route = engine.route(*agent); // Copie à renouveler après changement de request.
```

```java
var agent = engine.agent(a -> a.noLocomotion().replanOnDeviation(1.0F, 0.25F));
agent.navigate(start, destination);
var frame = agent.update(MovementState.stationaryAt(observedPosition), deltaTime);
try (var route = agent.route()) {
    // Dessiner les points de cette capture avec le moteur de rendu de l’hôte.
}
```

Ajouter `.flight()` pour autoriser le domaine Volume ; la permission et les liens
restent ceux de l’agent. Le mode ne donne aucune capacité supplémentaire.

- `noLocomotion()` active aussi le recalcul après déviation, par défaut à
  **1 unité du monde**, avec **0,25 s** minimum depuis la publication du chemin.
- `replanOnDeviation(distance, intervalSeconds)` règle ce contrôle spatial ;
  `replanOnDeviation(false)` le désactive. Les changements de terrain continuent
  de provoquer un recalcul via les publications ou `notifyNavigationChanged`.
- `observation(NavigationObservationSettings)` en C++, ou
  `observation(NavigationObservationConfig)` en Java, remplace toute cette politique.
  `noLocomotion(false)` réactive l’exécution et désactive le recalcul par déviation ;
  les appels suivants peuvent le réactiver indépendamment.
- Les recalculs utilisent le scheduler existant, depuis la dernière position
  valide, vers la destination courante, avec les options initiales et une capture
  fraîche de la congestion. Une requête en cours n’est pas relancée à chaque image.
- `MOVING`/`moving` signifie ici « suivi actif ». La commande reste invalide et
  nulle ; aucune action en attente n’est produite. Un hôte immobile n’est pas
  déclaré bloqué. L’arrivée et la file des destinations dépendent des positions
  observées, avec la tolérance du contrôleur.

L’arrivée porte sur l’extrémité **résolue** par le provider : une destination peut
être projetée sur le sol. Le statut du chemin reste disponible, notamment pour
une route partielle. Le curseur suit la partie non consommée ; revenir derrière
une partie déjà consommée peut demander un nouveau chemin. Aux intersections
coïncidentes, la première occurrence restante gagne.

Le mode expose le chemin du planificateur, ses corridors et métadonnées, sans
ajuster de trajectoire physique (`MotionPlan`). Les paramètres de fitting/lissage
du contrôleur ne sont donc pas exécutés ; les préférences de recherche et le
post-traitement de la requête restent appliqués. `motionPlan()` est vide en C++
et renvoie `NOT_READY` via C/Java. Le suivi ne certifie pas une exécution physique
ni une collision du déplacement externe ; un saut courbe peut nécessiter un seuil
de déviation adapté à sa distance au tracé.

## Contrats et consommateurs

La politique partagée est exposée par `NavigationAgentSettings.observation`,
`NavigationService::registerAgent` et les deux façades chaînées. Le service bas
niveau émet `replanRequired` ; l’Engine orchestre le recalcul asynchrone.
C ABI **1.76** ajoute `RgnNavigationObservationSettings` et
`rgn_navigation_engine_agent_create_configured`, sans changer les offsets des
anciens champs ou le comportement de `rgn_navigation_engine_agent_create`.
Les flags C acceptent seulement 0 ou 1 et les limites sont validées avant création.

L’éditeur conserve son runner physique : ce lot n’ajoute pas de contrôle ni de
persistance de cette option dans Studio. Elle est destinée aux intégrations SDK.
Les preuves et limites de validation sont conservées dans le
[rapport du lot](../test/benchmarks/reports/observation-20260923/README.md).
