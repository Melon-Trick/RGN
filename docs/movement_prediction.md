# Prévision courte du mouvement

Une trajectoire géométriquement valide peut demander un virage impossible depuis
la vitesse et l'accélération observées. Le contrôleur détecte certains de ces
refus avant d'atteindre le virage, puis active l'anticipation de courbure. Les
limites d'accélération, de jerk et l'oracle de support restent inchangés.

## Configuration par agent

```cpp
MovementControllerSettings movement;
movement.predictionSteps(32);
// NavigationAgentSetup::movement(movement), ou MovementController(profile, movement).
```

```java
var movement = MovementControllerConfig.defaults().predictionSteps(32);
// NavigationAgentSetup.movement(movement), ou sdk.createMovementController(profile, movement).
```

```c
RgnMovementControllerSettings movement = RGN_MOVEMENT_CONTROLLER_SETTINGS_INIT;
movement.maximum_prediction_steps = 32;
```

Le défaut partagé est **32 pas**, `0` désactive la prévision. L'ABI 1.86 ajoute
ce champ en fin de structure ; un ancien préfixe utilise le défaut natif, une
extension tronquée est refusée. Studio expose **Pas de prévision max** dans les
propriétés de l'agent et conserve la valeur dans les scènes et rapports.

## Exécution

1. Un test de poursuite rectiligne sur une portée issue des limites de freinage
   et de jerk déclenche éventuellement la prévision. Ce test filtre le travail ;
   il ne certifie pas un arrêt.
2. Le même contrôleur exécute au plus le budget de pas, avec le `deltaTime`
   courant, sur des observations locales. Il utilise le plan et le support
   immuables déjà retenus. Il ne cherche pas de nouveau chemin.
3. Une transaction restaure les curseurs et la progression à la sortie, y compris
   en cas d'exception. Le contrôleur ne copie pas les tableaux du chemin et
   n'alloue pas de stockage de prévision.
4. Un refus prédit active le plafond anticipé de courbure pour le pas réel.
   Celui-ci passe toujours les contrôles dynamiques et le balayage ordinaires.

Le coût supplémentaire est borné par le nombre de pas et les budgets existants
de suivi/oracle ; un budget plus grand augmente le travail possible par mise à
jour. La durée prévue dépend donc aussi du pas de simulation. Les contraintes
fournies par l'hôte peuvent être interrogées plusieurs fois pendant un appel.

Tous les modes de courbe ajustée utilisent ce même précontrôle de support, y
compris les optimiseurs de knots. Leur anticipation géométrique de courbure ne
certifie pas la réponse dynamique filtrée ; elle ne désactive donc pas la
prévision physique. Aucun mode ne reçoit une tolérance ou un quota différent.

La projection géométrique sur la courbe affine chaque intervalle échantillonné
par une proposition sur sa corde, puis compare un point de la courbe réelle.
Elle reste dans la fenêtre ordonnée et ne dépend pas du rayon d'arrivée : un
rayon nul ne sélectionne pas un autre algorithme de suivi. Cela évite les sauts
de phase qui décalent l'anticipation des virages et le freinage terminal. La
tolérance ne définit que l'acceptation finale, avec la progression ordonnée.

Cette prévision locale ne garantit pas une arrivée sur toute route : elle ne
simule ni les futures décisions d'avoidance de l'hôte, ni les contacts, ni les
actions. Les réservations utilisent le même contrôleur et son intégration de
commandes, mais leur admission de groupe reste une opération distincte. Les
mutations de terrain passent toujours par l'invalidation/replanification.

## Régression externe

CTest `ground-motion-corpus` rejoue une descente Recast Dungeon dans les deux
sens, avant/après édition, depuis les ancres projetées par la requête. Il exige
les quatre arrivées physiques. Le corpus historique garde séparément ses
départs hors support et ses routes avec transitions non exécutables.
Les campagnes Studio existantes conservent leurs budgets de durée et de fluidité.
