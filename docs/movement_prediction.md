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

Le choix `MovementPredictionMode` est indépendant de ce quota. `tracking` (C++),
`RGN_MOVEMENT_PREDICTION_TRACKING` (C) et `TRACKING` (Java) conservent le comportement
par défaut. `brakingPrefix` / `RGN_MOVEMENT_PREDICTION_BRAKING_PREFIX` /
`BRAKING_PREFIX` sélectionnent une continuation finie de freinage avec le même
noyau physique, y compris pour les commandes de récupération. Il ne s'agit pas
d'une preuve d'arrêt complet si l'horizon expire avant le repos.

Configurer ce choix avec `movement.prediction(MovementPredictionMode::brakingPrefix)`,
`movement.prediction_mode = RGN_MOVEMENT_PREDICTION_BRAKING_PREFIX`, ou
`movement.predictionMode(MovementPredictionMode.BRAKING_PREFIX)`. Studio expose
**Continuation de prévision** et conserve le choix dans le codec de scène partagé.
Une scène ancienne sans ce champ conserve le défaut du schéma. Les snapshots
conservent le choix ; aucune sélection automatique entre politiques n'est effectuée.

L'ABI 1.132 ajoute le mode après le préfixe complet 1.131, sans réinterpréter son
padding. Les préfixes anciens complets restent acceptés ; une extension tronquée
ou une identité inconnue est refusée. Les modèles physiques pilotés prennent en
charge uniquement `tracking` : l'autre politique renvoie `unsupportedPlan` avant
tout appel au modèle. Ni la désactivation de la prévision ni un plan discret
n'autorisent un repli implicite vers un autre mode piloté.

## Exécution

Pour l’intégrateur cinématique ordinaire :

1. Le contrôleur certifie d’abord une commande nominale de suivi. Pour un plan
   ajusté ou discret avec support retenu, il prévoit cette commande puis la continuation
   choisie : suivi réactif ou freinage physique. Au plus `maximumPredictionSteps`
   pas sont certifiés au total, au `deltaTime`
   courant. Une corde de roue libre ne borne pas un virage ultérieur.
   `0` conserve le suivi réactif ; `1` ne prévoit que la commande courante.
2. Le plan et le support restent immuables. La prévision ne cherche aucun chemin
   et s’arrête au repos terminal certifié. Épuiser l’horizon certifie seulement
   ce préfixe fini, sans démontrer un arrêt possible au-delà.
3. Une transaction restaure les curseurs et la progression à la sortie, y compris
   en cas d’exception. Les tableaux du chemin ne sont pas copiés. Les effets des
   callbacks et leurs crédits consommés ne sont jamais remboursés.
4. Sur un plan ajusté, un refus prédit autorise l’anticipation de courbure existante pour le pas réel,
   puis les récupérations certifiées de freinage. Chaque commande acceptée passe
   les contrôles dynamiques et le balayage ordinaires. L’admission immédiate de
   ces alternatives ne certifie pas leur continuation complète. En mode
   `brakingPrefix`, chaque alternative passe aussi sa prévision finie de freinage.
   Si la commande
   nominale est déjà invalide, le déclencheur rectiligne antérieur reste utilisé
   pour décider cette tentative de récupération.

Avant la certification, le producteur de suivi peut autoriser une préférence vers
l'état final de position/vitesse/accélération. Il sélectionne uniquement un
endpoint final ordonné et visible, jamais chaque waypoint ni une cible mobile.
Le calcul discret partagé est O(1), sans allocation : sa durée dérivée des limites
utilisateur n'est ni un quota ni un horizon certifié. Les saturations gardent le
statut de préférence ; les mêmes dérivées réelles, position arrondie, balayages et
prévisions restent obligatoires. La capture existante possède le repos exact,
y compris la libération d'accélération suivante ; le suivi piloté garde son modèle.
[Régressions et limites](../test/benchmarks/reports/terminal-response-20261027/README.md).

Un arrêt explicite, terminal ou de support garde les mêmes limites physiques.
Sa cible à la pose courante n'est pas un objectif de navigation : une réparation
arrondie peut devoir avancer pour respecter l'élan, le jerk et le support. Le
noyau cherche dans la grille locale de sa réponse physique, sans la rediriger
vers le look-ahead ni exiger de progression vers la pose actuelle. Le suivi
conserve cette condition de progression et ses projections ordinaires. Chaque
voisin reste contrôlé par les mêmes limites et balayages ; un échec refuse,
un maintien n'est pas une arrivée. La borne numérique et l'horizon ne changent
pas. [Régressions et limites](../test/benchmarks/reports/braking-response-lattice-20261027/README.md).

Dans un rollout ordinaire synchrone isolé, un workspace peut réutiliser le
préfixe déjà certifié et prévoir seulement un nouveau pas à sa queue. Route,
réglages, mode et pas restent constants ; le support doit respecter son contrat
de snapshot stable. Seule une observation attendue identique bit à bit autorise
ce réemploi ; déplacement, refus et exception l’invalident. Pour `S` pas et un
horizon `N`, le nombre d’appels noyau passe de `O(SN)` à `O(S+N)` sur des préfixes
réutilisables, avec `O(1)` stockage temporaire. Le pire cas sous invalidations
reste `O(SN)`. Aucun cache par agent n’est conservé. Géométrie, callbacks,
allocations, destruction et stockage du résultat gardent leurs coûts propres.

Le coût supplémentaire reste borné par l’horizon et les budgets existants de
suivi/oracle ; un budget plus grand augmente le travail possible par mise à
jour. La durée prévue dépend aussi du pas de simulation. Les contraintes hôtes
peuvent être interrogées plusieurs fois par appel. Les modèles pilotés gardent
leur exécuteur et leur propre prévision physique ; le workspace de l’intégrateur
ordinaire ne leur est pas appliqué.

Tous les modes de courbe ajustée utilisent ce même précontrôle de support, y
compris les optimiseurs de knots. Leur anticipation géométrique de courbure ne
certifie pas la réponse dynamique filtrée ; elle ne désactive donc pas la
prévision physique. Aucun mode ne reçoit une tolérance ou un quota différent.

La projection géométrique sur la courbe affine chaque intervalle échantillonné
par une proposition sur sa corde, puis compare un point de la courbe réelle.
Elle reste dans la fenêtre ordonnée et ne dépend pas du rayon d'arrivée : un
rayon final nul ne sélectionne pas un autre algorithme de suivi. La tolérance
de waypoint garde un rôle distinct : devant une branche transverse/retournante,
la position courante du corps peut couvrir le préfixe ajusté si sa courbe entière est
certifiée dans la boule de ce rayon autour du corps observé. Les contrôles de
Bézier restreints sont enfermés avec une borne d'erreur d'évaluation binary32 ;
les seuls endpoints proches ne suffisent pas. Un échec conserve la projection
ordinaire, sans consommation partielle ni allocation/état retenu supplémentaire.
La position peut être observée ou simulée dans la prévision privée, dont le
checkpoint restaure le curseur. Un target virtuel de preview utilise
uniquement l'ancienne projection de branche. Les actions restent dans leurs
feuilles distinctes. Cette preuve géométrique ne remplace ni le corps balayé,
ni les dérivées réellement produites, ni l'arrivée physique au repos.
[Contrat de préfixe et limites](../test/benchmarks/reports/curve-prefix-capture-20261027/README.md).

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

[Qualification du suivi réel, cinq catégories et limites](../test/benchmarks/reports/ground-prediction-gate-20261020/README.md) :
47 suivis isolés sur 50 terminent, sans réussite perdue. Les trois refus restants
et les neuf grands refus locaux Ground restent ouverts ; une courbe certifiée
et un préfixe sûr ne constituent pas une garantie de progression universelle.
