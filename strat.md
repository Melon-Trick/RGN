# Stratégie de navigation

Décisions appliquées le **29 septembre** : libérer les derniers propriétaires
hôtes hors des verrous après publication atomique ; préadmettre le stockage de
retrait lorsque le nettoyage ne doit pas allouer. Les registres modèles, slots,
actions et volumes possèdent des preuves de réentrance. Les familles Studio
réutilisent la table immuable de la fondation et séparent validation, composition
et implémentations. La [matrice de revue](docs/architecture_review_findings.md)
distingue désormais faits observés, corrections et couverture restant à établir.
Ces règles ne remplacent pas les critères fonctionnels des quatre lots PLAN-001.


## Règle permanente d'architecture — 29 septembre 2026

Le [mandat de revue](CODE_REVIEW.md) s'applique à tout développement et prime
sur les conseils historiques contradictoires : contrats d'interface obligatoires
pour les implémentations, composition explicite, SRP, souspackages cohérents,
fondations techniques partagées et absence de duplication de règles métier.
Migrer par tranches testées avec frontières de dépendances contrôlées ; conserver
la performance, la compatibilité et les distinctions sémantiques des domaines.
Chaque agent corrige son lot avant intégration ; la revue transversale reste
ouverte sous ARCH-001, sans remplacer les critères fonctionnels PLAN-001.

### Intégration physique en cours — 29 septembre

La composition d'intentions conserve des prévisions immuables et recontrôle le
pas physique réel avant publication atomique. Un refus de prévision optionnelle
reste distinct de l'admission d'un mouvement réactif valide. Les budgets sont
partagés, la cadence évite de répéter immédiatement un calcul refusé et aucun
résultat périmé n'est appliqué. Les gardes ABI, Java et build minimal passent ;
la latence froide reste à traiter avec travail réutilisable et borné. Une capture
propriétaire peut être calculée par un worker uniquement si les contrats du monde
autorisent ces lectures ; l’admission doit retrouver le suffixe exact observé,
sans translater approximativement une ancienne prévision. La scène partage le
runner GUI/headless et ses jobs existants ; aucun pool concurrent ad hoc.

Les formations gardent leurs identités de places pendant une déformation. Une
mise en colonne ne peut réduire les corps ni permuter silencieusement les agents.
Le calcul GPU reste optionnel : les mesures actuelles ne justifient pas de le
substituer par défaut au CPU. Les campagnes chronométrées doivent être exécutées
sans les charges concurrentes de compilation et de revue.

## État courant — 25 septembre 2026

L'unification recensée est livrée : contrats, stratégies et adaptateurs partagés,
API C++/C/Java, builders, services autonomes et consommateurs recensés. ABI 1.98,
501 fonctions C et 46 familles contrôlées ; les intégrations PLAN-001 restent partielles. L'[inventaire des contrats](docs/extensibility_audit.md)
décrit le périmètre et les refus explicites ; les ports n'imposent pas une
représentation unique à Ground, Surface et Volume.

Les codecs, durées de vie, politiques de requête et contrôles des consommateurs
sont partagés. Les scènes refusent les callbacks de session ; les rapports
conservent les options effectives. Les frontières de compilation et les audits
de duplication continuent à protéger cette architecture.

Contrôle antérieur Windows, lot de stratégies : 176/176 fonctionnels, Java complet,
minimal ciblé 5/5 et 21/21 contrats de benchmark. La comparaison temporelle globale
reste inconclusive sur le contrôle du même binaire référence `snapshot-cow`, après
six comparatifs acceptés. [Preuves](test/benchmarks/reports/algorithm-strategies-20260923/README.md).
L’ancien refus streaming à 329,531 / 320 ms reste conservé ; ce passage des contrats
ne résout pas sa cause. [Lot précédent](test/benchmarks/reports/reservation-execution-20260923/README.md).
Le lot d’unification précédent valide Linux ciblé 5/5 et Java Windows/Linux/minimal ;
la campagne Linux globale reste à reprendre. La cause des pics REG-002 reste ouverte.

Priorité réaffirmée le 23 septembre : terminer PLAN-001 de bout en bout ; les
extractions ARCH-001 de l’[audit transversal](docs/algorithm_strategies.md)
accompagnent les implémentations sans s’y substituer. Après le recalage, freinage et reprise temporelle
Engine/Studio, compléter mutations, replans géométriques et actions, puis incrémental/flow fields, formations/CBS et
GPU après profilage. Reprendre ensuite REG-002, STREAM-001, LINT-002 et SEM-001
selon [tickets.md](tickets.md). Mémoire PUB-001, support
corporel SURF-001 et exécution/contact KIN-001 restent des garanties distinctes.
Les sections datées ci-dessous conservent les décisions techniques et leurs
preuves ; leur ancienne « prochaine étape » ne remplace pas le suivi courant.

## Ambition

Pour les familles appelées à accueillir beaucoup d'algorithmes, séparer le contrat,
le catalogue et les implémentations. Les choix intégrés utilisent un dispatch
immuable indexé par des IDs explicites ; les extensions hôtes gardent leurs
registres retenus et callbacks existants. Les primitives, objectifs, budgets et
oracles ne sont pas recopiés par stratégie. Les identités et inscriptions sont
contrôlées jusqu'à C/Java. [Découpage et audit transversal](docs/algorithm_strategies.md).

BeyondTheStars doit fournir une navigation plus simple Ã  intÃ©grer que les middlewares spÃ©cialisÃ©s,
sans sacrifier la qualitÃ© des chemins, la diversitÃ© des domaines ni le passage Ã  l'Ã©chelle. Le
produit cible n'est pas Â« Detour avec davantage d'options Â» : c'est un kernel qui transforme une
description du monde et d'un agent en un mouvement continu, explicable et directement exÃ©cutable.

La comparaison avec Mercuna sert de rÃ©fÃ©rence fonctionnelle, pas de preuve automatique de qualitÃ©.
Mercuna documente publiquement un Ground hybride quadtree/polymesh, le streaming par invokers, les
reconstructions locales, le pathfinding hiÃ©rarchique, les chemins asynchrones, les courbes
polynomiales, le look-ahead, l'Ã©vitement et les mises Ã  jour de chemins. Leurs algorithmes internes,
leurs budgets exacts et leur pipeline de QA ne sont pas publics. Nous devons donc mesurer nos propres
rÃ©sultats au lieu de prÃ©tendre Ã  une paritÃ© invÃ©rifiable.

## DÃ©cision structurante : cinq pipelines propriÃ©taires

| Package | Transformation | ResponsabilitÃ©s exclusives |
|---|---|---|
| `world` | donnÃ©es hÃ´te â†’ snapshot spatial | gÃ©omÃ©trie normalisÃ©e, chunks, index spatiaux, obstacles, rÃ©visions, zones sales |
| `navigation` | snapshot + forme d'agent â†’ donnÃ©es navigables | Ground, Surface, SVO, rÃ©gions, tuiles, LOD, portails, links automatiques |
| `planning` | donnÃ©es navigables + politique â†’ corridor | recherche, hiÃ©rarchie, coÃ»ts, filtres, funnel/string-pulling, multi-domain |
| `motion` | corridor + capacitÃ©s â†’ plan de mouvement | splines, vitesse, courbure, look-ahead, transitions, steering, avoidance, recovery |
| `engine` | requÃªte produit â†’ lifecycle atomique | sessions, jobs, cache, streaming, publication, diagnostics, faÃ§ade et ABI |

Les forks Recast/Detour et les stockages SVO sont des backends de `navigation`, pas des couches du
produit. `bindings/java` transporte les contrats et possÃ¨de les ressources natives.
Lâ€™hÃ´te capture le monde, fournit les observations physiques et applique les commandes natives.
Le SDK Java reste un binding maintenu, indÃ©pendant des intÃ©grations applicatives.
Java et les applications hÃ´tes ne doivent jamais rÃ©implÃ©menter une recherche, une trajectoire gÃ©nÃ©rique ou un
Ã©tat de progression dÃ©jÃ  connu du kernel.

La dÃ©pendance autorisÃ©e suit strictement le flux :

```text
world -> navigation -> planning -> motion -> engine -> ABI/bindings/platform
```

Une interface partagÃ©e descend dans le package qui possÃ¨de son sens. Aucun `common`, `utils` ou
`internal` global ne peut devenir une frontiÃ¨re implicite. Les utilitaires numÃ©riques restent prÃ¨s
de leur algorithme, sauf lorsqu'au moins deux pipelines partagent rÃ©ellement le mÃªme contrat.

## Les quatre reprÃ©sentations d'une route

Les problÃ¨mes visuels et les erreurs de suivi actuels viennent principalement de reprÃ©sentations
confondues. Le kernel publiera quatre objets distincts :

1. `NavigationCorridor` : polygones, portails, clearance, domaines et transitions ordonnÃ©s.
2. `GeometricPath` : coins issus du funnel/string-pulling, toujours contenu dans le corridor.
3. `MotionPlan` : courbes continues, enveloppe de vitesse et actions physiques explicites.
4. `MotionCommand` : direction, facing, vitesse et action Ã  appliquer pendant la frame courante.

Les Ã©chantillons de rasterisation et les croisements de chaque polygone sont des diagnostics. Ils ne
doivent piloter ni le joueur ni le rendu `medium`. Cette sÃ©paration reproduit le principe visible
dans Mercuna : la recherche trouve un chemin, puis une courbe lissÃ©e est produite et suivie.


## Invariant produit : mouvement toujours naturel

Un chemin techniquement valide mais visuellement robotique est un Ã©chec. Toute route publiÃ©e pour
exÃ©cution doit sembler fluide, intentionnelle et prÃ©visible pour un observateur : pas de zigzag issu
de la tessellation, pas de mini-boucle, pas de demi-tour sans gain rÃ©el, pas de rotation brutale vers
un point trop proche et pas d'arrÃªt Ã  chaque waypoint.

Les portions continues visent au minimum une continuitÃ© de tangente `C1`; les profils qui le
nÃ©cessitent visent une courbure continue `C2` et un jerk bornÃ©. Les discontinuitÃ©s ne sont admises
qu'aux actions physiques explicites (`jump`, `fall`, changement de domaine), avec anticipation avant
l'action et reprise progressive aprÃ¨s l'atterrissage. Le chemin le plus court n'est choisi que parmi
les solutions exÃ©cutables et naturelles selon la fonction de coÃ»t multi-critÃ¨re.

La camÃ©ra suit une cible de look-ahead continue, filtrÃ©e dans le temps et distincte de la cible de
dÃ©placement. Elle peut anticiper un virage, mais ne doit ni osciller avec les points du mesh ni
modifier les touches nÃ©cessaires au suivi physique.

## StratÃ©gies algorithmiques

### World : traiter moins de gÃ©omÃ©trie

- snapshots immuables et rÃ©visions monotones ;
- partition spatiale indÃ©pendante du dÃ©coupage de lâ€™hÃ´te ;
- hash de gÃ©omÃ©trie et de configuration par tuile ;
- invalidation des seules tuiles touchÃ©es et de leur bordure de raccordement ;
- capture priorisÃ©e autour des agents et du corridor prÃ©visionnel ;
- publication coarse-to-fine atomique ;
- stockage compact et coordonnÃ©es locales rebasables pour les mondes immenses.

Cette stratÃ©gie correspond aux avantages documentÃ©s des nav invokers et des reconstructions locales
de Mercuna. Elle permet le facteur de vitesse le plus important : un monde inchangÃ© ne doit provoquer
aucune reconstruction.

### Navigation : une reprÃ©sentation adaptÃ©e Ã  chaque domaine

- Ground : polymesh pour la recherche globale, index hiÃ©rarchique compact pour les requÃªtes spatiales
  dÃ©taillÃ©es, tuiles raccordÃ©es par portails stables ;
- Volume : SVO/octree sparse multi-rÃ©solution, sans Â« fly links Â» entre cellules voisines ;
- Surface : graphe orientÃ© par normales et transitions de domaine explicites ;
- LOD superposÃ©s choisis automatiquement selon l'agent et la distance ;
- links Ground gÃ©nÃ©rÃ©s depuis la gÃ©omÃ©trie, projetÃ©s sur le navmesh final, regroupÃ©s et dÃ©dupliquÃ©s ;
- transitions spÃ©ciales conservÃ©es comme actions, jamais absorbÃ©es par le lissage.

Mercuna documente un Ground hybride quadtree/polymesh et un octree sparse pour la 3D. Nous adoptons
la mÃªme sÃ©paration de responsabilitÃ©s, sans imposer la mÃªme structure interne lorsque nos mesures
montrent qu'un BV-tree, un quadtree ou une autre hiÃ©rarchie est prÃ©fÃ©rable.

### Planning : produire un corridor propre avant de lisser

- A* standard, recherche hiÃ©rarchique et recherche cinÃ©matique sÃ©lectionnÃ©es par politique ;
- funnel/string-pulling dÃ©terministe par portion continue ;
- suppression des doublons et cycles de coÃ»t nul ;
- coÃ»ts de hauteur, clearance, transitions et changement de direction configurables ;
- filtres composables, sans constantes mÃ©tier dispersÃ©es ;
- chemins partiels terminÃ©s sur le vÃ©ritable frontier ;
- rÃ©paration locale du suffixe aprÃ¨s une modification au lieu d'un recalcul global.

Le corridor est l'oracle : une optimisation ou une spline ne peut jamais sortir de son enveloppe.
Une route plus courte n'est pas meilleure si elle ajoute une transition fragile, une rotation inutile
ou une clearance insuffisante.

### Motion : obtenir la qualitÃ© visible dans les captures Mercuna

`NavigationTrajectory` devient indÃ©pendante du stockage Volume grÃ¢ce Ã  un contrat
`TrajectoryConstraint`. Les implÃ©mentations sont la clearance du corridor Ground, les raycasts SVO,
la projection Surface et, si nÃ©cessaire, une combinaison de contraintes.

Les stratÃ©gies de courbe sont sÃ©lectionnÃ©es selon l'agent :

- piÃ©ton : Hermite/BÃ©zier corridor-aware avec vitesse limitÃ©e par la courbure ;
- animal : tangentes plus longues et virages amples, avec rÃ©duction locale prÃ¨s des passages serrÃ©s ;
- vÃ©hicule : courbe bornÃ©e par le rayon de braquage, accÃ©lÃ©ration, freinage et marche arriÃ¨re ;
- vol : courbe 3D avec pitch, roll anticipation et accÃ©lÃ©ration ;
- jump/fall/transition : segment balistique ou action dÃ©diÃ©e entre takeoff et landing exacts.

La validation est adaptative : subdivision selon longueur de corde et erreur de courbe, puis rÃ©duction
locale des tangentes si une contrainte est violÃ©e. Si le lissage Ã©choue, seul le span concernÃ© revient
Ã  une ligne droite valide ; le chemin complet n'est pas dÃ©truit.

La progression utilise la longueur d'arc du `MotionPlan`. Les index du chemin brut, du corridor et du
plan restent sÃ©parÃ©s. Un jump ne devient terminÃ© que lorsque l'Ã©tat et la position d'atterrissage le
confirment. Le look-ahead de dÃ©placement et celui de camÃ©ra sont exprimÃ©s en distance ou en temps,
jamais en Â« nombre de nodes Â» dÃ©pendant de la densitÃ© du mesh.

### Engine : presque rien Ã  faire cÃ´tÃ© utilisateur

Le workflow public cible est :

```text
engine.world().submit(geometry/change)
engine.createAgent(profile)
engine.navigate(agent, destination)
engine.update(agent, state, dt) -> MotionCommand
```

`navigate` orchestre automatiquement sÃ©lection du domaine/LOD, corridor, trajectoire et cache. Les
requÃªtes sont asynchrones et annulables. La publication est atomique : un ancien plan valide reste
actif jusqu'Ã  ce que son remplacement soit complet. Le C ABI expose des handles opaques et des accÃ¨s
bulk ; le binding Java ne reconstruit pas les objets point par point lorsque cela peut Ãªtre Ã©vitÃ©.

## Comparaison vÃ©rifiable avec Mercuna

| CapacitÃ© publiquement documentÃ©e | BeyondTheStars actuel | StratÃ©gie retenue |
|---|---|---|
| Ground quadtree + polymesh | polymesh, BV-tree, streaming Ground | mesurer BV-tree/quadtree puis garder l'index le plus compact et rapide |
| courbes polynomiales lisses | trajectoire Volume et Ground continu certifiÃ© ; MotionPlan multi-spans/actions exposÃ© C/Java ; suivi raccordÃ© Ã  lâ€™agent Engine | vÃ©rifier le naturel en jeu et complÃ©ter la prÃ©sentation des courbes |
| look-ahead temporel | look-ahead natif et hÃ´te partiellement sÃ©parÃ©s | progression en longueur d'arc, anticipation mouvement/camÃ©ra configurables |
| recherche asynchrone | disponible dans Engine | unifier build/query/repair dans le scheduler Engine |
| hiÃ©rarchie grande distance | disponible, streaming encore Ã  fiabiliser | portails stables, LOD superposÃ©s, rÃ©paration de suffixe |
| invokers et rebuild local | Ground stream persistant et zones sales | capture prÃ©dictive, prioritÃ© agent/corridor, zÃ©ro rebuild sur cache hit |
| mise Ã  jour automatique des chemins | invalidation et repath prÃ©sents | validation de spans puis petit ajustement ou repath bornÃ© |
| obstacles stationnaires intÃ©grÃ©s | promotion temporaire disponible | lifecycle Engine unique et invalidation locale |
| multi-waypoints | exposÃ© dans Engine/ABI | continuitÃ© de trajectoire et append sans arrÃªt de l'agent |
| ORCA/context steering | les deux existent | composer avoidance et trajectoire dans `motion`, sans modifier le corridor global |
| debug spÃ©cialisÃ© | snapshots complets mais trop bruyants | rendu sÃ©mantique `low/medium/high` dÃ©crit ci-dessous |

Mercuna reconnaÃ®t aussi publiquement certaines limites de Surface Navigation, notamment les escaliers,
les liens automatiques et les invokers. Notre architecture multi-domain peut dÃ©passer cette limite si
les transitions restent des contrats communs et si lâ€™hÃ´te fournit correctement ses observations physiques. Cela
reste un objectif Ã  prouver, pas une victoire acquise.

## Audit du kernel actuel

Cet inventaire est fondÃ© sur le code prÃ©sent dans le dÃ©pÃ´t, pas sur l'architecture souhaitÃ©e.

| Brique existante | Preuve | Verdict |
|---|---|---|
| politiques de recherche typÃ©es, validÃ©es et comparables par valeur | [`query_options.h`](native/include/beyond_the_stars/planning/core/query_options.h) regroupe A*, Theta*, Lazy Theta*, A* cinÃ©matique, clearance, post-process, hiÃ©rarchie, annulation et deadline | **conserver** : c'est une bonne base de contrat et de cache |
| configuration centralisÃ©e | [`navigation_defaults.h`](native/include/beyond_the_stars/navigation/configuration/navigation_defaults.h) alimente dÃ©jÃ  une grande partie des budgets et presets | **renforcer** : finir la migration des tunables encore locaux |
| hiÃ©rarchie Volume sparse et mises Ã  jour incrÃ©mentales | [`volume_hierarchy.cpp`](native/src/world/hierarchy/volume_hierarchy.cpp) stocke masks de feuilles/enfants et rÃ©pare les ancÃªtres modifiÃ©s | **conserver l'incrÃ©mental**, **refaire le full build** pour Ã©viter les `unordered_set` rÃ©pÃ©tÃ©s par niveau |
| snapshots immuables, rÃ©visions et clearance mise en cache | [`volume.h`](native/include/beyond_the_stars/world/volume/volume.h) expose snapshot stable, rÃ©vision, archive, hiÃ©rarchie et statistiques | **conserver** : fondation saine pour jobs asynchrones |
| Ground persistant, tuilÃ© et synchronisable | [`navigation_engine.h`](native/include/beyond_the_stars/engine/navigation_engine.h) expose stream, LOD, synchronisation et remplacement stable | **renforcer** : l'assemblage aux coutures doit devenir identique au build monolithique |
| Engine asynchrone, prioritaire, annulable et cachÃ© | [`navigation_engine_scheduler.cpp`](native/src/engine/navigation_engine_scheduler.cpp) et [`managed_navigation_provider.cpp`](native/src/engine/managed_navigation_provider.cpp) | **conserver** : bonne couche d'orchestration, Ã  couvrir par tests de charge |
| invalidation locale, repath, obstacles temporaires et multi-waypoints | [`navigation_engine_world_updates.cpp`](native/src/engine/navigation_engine_world_updates.cpp) et [`navigation_engine.h`](native/include/beyond_the_stars/engine/navigation_engine.h) | **conserver le contrat**, **durcir les invariants** et les replays |
| trajectoire Hermite adaptative, collision-checkÃ©e, longueur d'arc et courbure | [`navigation_trajectory.cpp`](native/src/motion/trajectory/navigation_trajectory.cpp) | **gÃ©nÃ©raliser** : les mathÃ©matiques sont bonnes, la dÃ©pendance exclusive Ã  `Volume` ne l'est pas |
| rÃ©paration locale bornÃ©e avec fallback global | [`navigation_dynamic_replanner.cpp`](native/src/planning/dynamic/navigation_dynamic_replanner.cpp) | **remplacer l'algorithme interne** par une vraie recherche incrÃ©mentale si les benchmarks D* Lite/LPA* gagnent ; garder le contrat d'escalade |
| ORCA et context steering | [`local_avoidance.cpp`](native/src/motion/avoidance/local_avoidance.cpp) et [`context_steering.cpp`](native/src/motion/avoidance/context_steering.cpp) | **conserver**, puis composer avec `MotionPlan` au lieu de corriger le corridor global |
| suite de benchmarks multi-domain | [`native/benchmarks`](native/benchmarks) couvre Ground, Volume, trajectoire, streaming, Engine, avoidance et scalabilitÃ© | **refaire les scÃ¨nes et seuils**, pas l'infrastructure : ajouter corpus rÃ©el, cold/warm/dirty et contrÃ´les de rÃ©sultat |

Le kernel a donc une base avancÃ©e. Sa dette principale est une dette de **composition** : plusieurs
briques correctes ne partagent pas encore le mÃªme corridor, le mÃªme plan de mouvement et les mÃªmes
oracles. Ce diagnostic est prÃ©fÃ©rable Ã  une rÃ©Ã©criture globale qui jetterait des composants valides.

## Fondations mathÃ©matiques

### Une fonction objectif explicite

La qualitÃ© ne sera plus confondue avec la seule distance. Pour une trajectoire `r(s)` et une suite de
transitions `a`, le planificateur minimise une fonction normalisÃ©e du type :

```text
J = wL L + wT T + wC âˆ« Ï†(clearance(s)) ds
  + wK âˆ« Îº(s)Â² ds + wJ âˆ« ||dÂ³r/dtÂ³||Â² dt
  + Î£ transitionPenalty(a) + Î£ riskPenalty(a)
```

avec contraintes dures : position dans le corridor, clearance de l'agent, collisions, pente,
rayon de braquage, accÃ©lÃ©ration et validitÃ© des actions. Les poids sont dimensionnÃ©s et regroupÃ©s
dans un profil d'agent ; aucun poids mÃ©tier ne doit rester cachÃ© dans un `.cpp`. Cela empÃªche un
petit gain de distance de justifier un saut fragile, un demi-tour ou un passage sans marge.

### Recherche et optimalitÃ©

- A* ordonne par `f(n) = g(n) + w h(n)`. Avec `w = 1` et une heuristique admissible/consistante, la
  recherche conserve l'optimalitÃ© sur le graphe. `w > 1` est un mode explicitement sous-optimal,
  rÃ©servÃ© aux profils qui acceptent ce compromis.
- Theta* et Lazy Theta* sont pertinents dans le Volume : ils retirent la contrainte artificielle des
  directions de la grille par des tests de ligne de vue. Lazy Theta* reporte ces tests, avantageux en
  3D oÃ¹ ils sont nombreux. Ces implÃ©mentations existent dÃ©jÃ  et doivent rester.
- Le Ground cherche d'abord une bande de polygones adjacents. Le funnel maintient les deux chaÃ®nes
  gauche/droite des portails et n'Ã©met un coin que lorsque l'entonnoir s'inverse. Chaque point produit
  doit donc appartenir Ã  la fermeture du corridor : c'est un invariant testable, pas un effet visuel.
- Polyanya calcule un plus court chemin euclidien optimal en ligne sur un navmesh de polygones
  convexes. Il doit devenir un **benchmark de rÃ©fÃ©rence Ground** face Ã  A* + funnel avant toute
  adoption ; il ne remplace pas automatiquement les coÃ»ts sÃ©mantiques ni les transitions.
- La hiÃ©rarchie rÃ©duit l'espace explorÃ© : les portails inter-rÃ©gions donnent un corridor grossier,
  puis la recherche fine est bornÃ©e Ã  ce corridor. HPA* publie un gain pouvant atteindre 10Ã— dans
  ses scÃ¨nes pour des chemins Ã  moins de 1 % de l'optimal ; ce chiffre est une piste, pas notre budget.
- Pour un monde modifiÃ© localement, D* Lite/LPA* rÃ©utilise les valeurs de la recherche prÃ©cÃ©dente.
  Notre replanificateur actuel rÃ©utilise des points, mais pas encore l'Ã©tat de recherche : il faut
  comparer les deux sur les replays `dirty-tile`.

### Corridor, courbe et commande

Une courbe cubique Hermite existante suit :

```text
r(t) = (2tÂ³-3tÂ²+1)p0 + (tÂ³-2tÂ²+t)m0
     + (-2tÂ³+3tÂ²)p1 + (tÂ³-tÂ²)m1,  t âˆˆ [0,1]
```

Sa courbure est `Îº = ||r' Ã— r''|| / ||r'||Â³`. Une enveloppe physique simple impose
`v(s) â‰¤ sqrt(a_lat_max / max(Îº(s), Îµ))`, puis une passe avant/arriÃ¨re applique accÃ©lÃ©ration et
freinage. Le code calcule dÃ©jÃ  Hermite, longueur d'arc et courbure ; il manque le contrat Ground et
une optimisation explicite du jerk aux raccords. Une quintique minimum-jerk sera benchmarkÃ©e pour
les agents/camÃ©ras qui en bÃ©nÃ©ficient, sans la forcer sur les transitions balistiques.

Le look-ahead est continu : `s_target = clamp(s + max(d_min, v Ï„), 0, L)`. Le mouvement et la camÃ©ra
ont des horizons `Ï„` diffÃ©rents, filtrÃ©s en temps et bornÃ©s par les prochains virages/actions. Il ne
dÃ©pend jamais d'un nombre de points, puisque leur densitÃ© est un dÃ©tail de tessellation.

### SVO/octree et grands volumes

- La mÃ©moire doit Ãªtre proportionnelle aux nÅ“uds matÃ©rialisÃ©s, pas au volume englobant. Les masks
  `64-bit` des feuilles et `8-bit` des enfants existants vont dans ce sens.
- Codes de Morton + tri radix permettent de construire les feuilles et niveaux parents par plages
  contiguÃ«s. Le full build actuel par `unordered_set` Ã  chaque niveau est correct mais devient la cible
  principale Ã  remplacer par une construction triÃ©e, compacte et parallÃ¨le.
- Les nÅ“uds uniformes stockent une valeur de tuile et permettent de sauter les grands espaces vides
  ou pleins. OpenVDB valide industriellement cette sÃ©paration topologie/valeur et les accessors
  locaux cachÃ©s ; on emprunte ces principes sans importer toute la bibliothÃ¨que.
- NanoVDB/LBVH GPU restent des expÃ©riences isolÃ©es. Les transferts, la topologie dynamique et la
  portabilitÃ© peuvent annuler leur gain ; aucune dÃ©pendance GPU n'entre dans le kernel sans benchmark.

### Triangles, terrain et robustesse numÃ©rique

Pour `T` triangles et `K` tuiles, balayer chaque triangle pour chaque tuile coÃ»te `O(TK)`. Un binning
par AABB calcule une fois les tuiles recouvertes et vise `O(T + Î£ overlaps)`, puis chaque job rasterise
un span contigu de rÃ©fÃ©rences. Les triangles axis-aligned de Minecraft gardent leur chemin rapide ;
les formes gÃ©nÃ©rales passent par le test triangle/boÃ®te.

Les trois partitionnements du fork Ground restent des politiques mesurÃ©es : `layers` pour les petites
tuiles dynamiques, `watershed` pour une qualitÃ© prÃ©calculÃ©e, `monotone` pour une preview trÃ¨s rapide.
Recast avertit que monotone produit parfois des polygones longs et fins et donc des dÃ©tours : il ne
doit pas devenir le preset haute qualitÃ©.

Les dÃ©cisions topologiques critiques (orientation, croisement, triangulation, fusion de contours)
doivent utiliser un filtre flottant rapide puis un prÃ©dicat adaptatif exact seulement prÃ¨s de zÃ©ro.
Les travaux de Shewchuk montrent pourquoi un simple epsilon peut inverser une orientation et casser
un mesh. Cette stratÃ©gie cible directement les triangles solitaires, coutures et dÃ©gÃ©nÃ©rescences sans
faire payer l'arithmÃ©tique exacte au cas gÃ©nÃ©ral.

### Millions de triangles sans explosion mÃ©moire

Mercuna ne publie ni son nombre de triangles par seconde, ni le layout exact de ses allocations.
Les faits publics sont toutefois suffisants pour identifier son modÃ¨le : le Ground conserve le
dÃ©tail dans un quadtree compact et utilise un polymesh comme accÃ©lÃ©rateur de pathfinding ; les nav
invokers ne gardent que des patches autour des agents ; les patches inutiles sont retirÃ©s derriÃ¨re
eux ; les octrees 3D sont chunkÃ©s, streamÃ©s et purgÃ©s au dÃ©chargement ; les grands espaces homogÃ¨nes
sont compressÃ©s ; un LOD grossier peut Ãªtre construit avant le plein dÃ©tail ; un mÃªme octree gÃ¨re
plusieurs tailles d'agent. Leur vitesse apparente vient donc surtout de la rÃ©duction du **working
set**, pas d'une conservation permanente des triangles sources.

BeyondTheStars adopte le lifecycle bornÃ© suivant :

```text
geometry source
  -> batch transient bornÃ©
  -> binning AABB vers les seules tuiles recouvertes
  -> raster/voxel compact local
  -> contours + polymesh/quadtree/SVO persistant
  -> libÃ©ration immÃ©diate des triangles et buffers intermÃ©diaires
```

La mÃ©moire de pointe doit respecter `Mpeak = Mpersistent + JÃ—Mscratch + Mpending`, oÃ¹ `J` est le
nombre de jobs simultanÃ©s. Les trois termes ont des budgets explicites. Les arenas scratch sont
rÃ©utilisÃ©es, les rÃ©fÃ©rences de triangles sont des indices compacts, les sommets identiques sont
partagÃ©s localement et aucun `TriangleSoup` global n'est recopiÃ© pour chaque tuile ou LOD.

Pour ne jamais abÃ®mer un chemin actif, une tuile n'est pas modifiÃ©e en place :

1. capturer le snapshot/rÃ©vision actuellement utilisÃ© par les routes ;
2. construire la nouvelle tuile dans un buffer privÃ© ;
3. valider topologie, portails, clearance et corridors actifs affectÃ©s ;
4. publier par remplacement atomique de snapshot ;
5. rÃ©parer uniquement les suffixes touchÃ©s et conserver les autres routes ;
6. libÃ©rer l'ancienne tuile lorsque plus aucune requÃªte ou route ne la rÃ©fÃ©rence.

Mercuna documente les rebuilds locaux et le recalcul des chemins proches aprÃ¨s publication, mais pas
son protocole atomique interne. Le protocole ci-dessus est donc notre conception, fondÃ©e sur des
snapshots immuables/ownership partagÃ© dÃ©jÃ  prÃ©sents dans le kernel. Son oracle est strict : une route
non intersectÃ©e reste bit-identique ; une route intersectÃ©e garde son prÃ©fixe exÃ©cutÃ© et reÃ§oit un
suffixe valide sans frame intermÃ©diaire vide.

### Low-memory dans chaque pipeline

Le low-memory est un invariant du produit, pas une optimisation tardive. Chaque type persistant doit
documenter sa taille, son propriÃ©taire, sa rÃ©vision, sa condition d'Ã©viction et son maximum. Chaque
allocation temporaire appartient Ã  une arena bornÃ©e par job ou par thread.

| Pipeline | StratÃ©gie mÃ©moire obligatoire |
|---|---|
| `world` | ingestion par batches, meshes indexÃ©s, coordonnÃ©es locales quantifiables, dÃ©duplication des sommets et aucun miroir global de la gÃ©omÃ©trie hÃ´te |
| `navigation` | arrays contigus/SoA, bitsets et masks pour occupancy, tuiles indÃ©pendantes, detail mesh optionnel, LOD fins uniquement dans le working set actif |
| `planning` | arena rÃ©utilisable par worker, records de recherche sparse, generation stamps plutÃ´t que remise Ã  zÃ©ro de grands tableaux, corridor compact sans copie des polygones |
| `motion` | segments et coefficients de courbe conservÃ©s, samples denses produits Ã  la demande, table de longueur d'arc adaptative et bornÃ©e |
| `engine` | snapshots copy-on-write, anciennes versions libÃ©rÃ©es aprÃ¨s les lecteurs, caches limitÃ©s en **octets** et non seulement en nombre d'entrÃ©es |
| C ABI/Java | handles opaques, remplissage de buffers bulk fournis par l'appelant ou vues natives Ã  durÃ©e contrÃ´lÃ©e ; aucune reconstruction objet-par-objet inutile |
| observabilitÃ© | compteurs toujours disponibles, primitives lourdes seulement si demandÃ©es, ring buffers bornÃ©s et zÃ©ro allocation de debug lorsque le niveau est dÃ©sactivÃ© |

L'Ã©viction suit une politique pondÃ©rÃ©e : routes et tuiles actives sont Ã©pinglÃ©es, puis sont
Ã©vincÃ©s d'abord diagnostics, rÃ©sultats de query, detail meshes lointains et LOD fins inactifs. Une
pression mÃ©moire ne peut jamais supprimer une donnÃ©e encore rÃ©fÃ©rencÃ©e ni invalider silencieusement
un chemin ; elle provoque une dÃ©gradation explicite de LOD ou un statut `budgetExceeded`.

### Scanner trÃ¨s vite sans sacrifier la gÃ©omÃ©trie

Le contrat gÃ©omÃ©trique natif doit accepter plusieurs formes de source dans un mÃªme `GeometryBatch` :

- `AabbPrimitive` pour les blocs pleins et obstacles orthogonaux ;
- `VoxelColumnRun` pour une suite verticale ou horizontale homogÃ¨ne ;
- `IndexedTriangleMesh` pour les formes arbitraires sans rÃ©pÃ©ter les sommets ;
- `HeightPatch` pour les terrains reprÃ©sentables comme champ de hauteur ;
- attributs sÃ©mantiques sÃ©parÃ©s de la position afin de ne pas dupliquer la gÃ©omÃ©trie par agent.

Lâ€™hÃ´te fournit la primitive la plus compacte correspondant Ã  la collision rÃ©elle. Le kernel
choisit automatiquement le rasterizer spÃ©cialisÃ© ; la triangulation gÃ©nÃ©rale reste le fallback exact.
Ainsi, un cube plein n'est plus obligatoirement matÃ©rialisÃ© en douze triangles, sans perdre les
escaliers, dalles, coins de blocs ni collision particuliÃ¨re.

La chaÃ®ne rapide est :

```text
revision/hash reject
  -> broadphase AABB hiÃ©rarchique
  -> binning Morton/radix par tuile
  -> classification de primitives en batches homogÃ¨nes
  -> kernels axis-aligned/SIMD ou fallback triangle
  -> merge dÃ©terministe des sorties locales
```

Les accÃ©lÃ©rations prioritaires sont :

1. **zÃ©ro travail inchangÃ©** grÃ¢ce aux hashes de sources, rÃ©visions et settings ;
2. **culling spatial avant lecture dÃ©taillÃ©e** par AABB de chunk/source/meshlet ;
3. **suppression des faces internes** entre voxels/blocs adjacents avant toute triangulation ;
4. **batches homogÃ¨nes** pour Ã©viter branchement virtuel et dispatch triangle-par-triangle ;
5. **donnÃ©es contiguÃ«s** et ordre Morton pour localitÃ© cache ;
6. **workers locaux sans contention**, chacun avec scratch arena, puis merge stable ;
7. **calcul coarse-to-fine**, le LOD grossier ouvrant rapidement la navigation tandis que le dÃ©tail
   se construit uniquement lÃ  oÃ¹ il apporte une nouvelle traversabilitÃ© ;
8. **dÃ©bit adaptatif**, limitÃ© par temps de frame et pression mÃ©moire sans publier un demi-rÃ©sultat.

Une optimisation de scan n'est acceptÃ©e que si la soupe de rÃ©fÃ©rence et les primitives compactes
produisent la mÃªme occupancy, les mÃªmes contours, les mÃªmes portails et le mÃªme corridor Ã  tolÃ©rance
dÃ©finie. Le chemin naturel final reste l'oracle principal.

### Avoidance

ORCA transforme chaque interaction proche en demi-plan de vitesses admissibles et choisit la vitesse
la plus proche de la vitesse prÃ©fÃ©rÃ©e par un petit programme linÃ©aire. Le module existant est donc une
bonne fondation locale. L'avoidance peut dÃ©former temporairement la commande, jamais rÃ©Ã©crire le
corridor ; une violation durable remonte au replanificateur.

## Conserver, refaire, supprimer

### Conserver et consolider

- `QueryOptions`/`QueryPathPolicy`, les providers, handles gÃ©nÃ©rationnels et snapshots immuables ;
- A*, Theta*, Lazy Theta*, A* cinÃ©matique et la hiÃ©rarchie coarse-to-fine ;
- Ground raster/contours/polymesh, mais derriÃ¨re des stages et contrats BTS stables ;
- masks SVO, mise Ã  jour incrÃ©mentale, clearance cache et archive ;
- scheduler, requÃªtes asynchrones, annulation, cache, LOD, multi-waypoints et obstacles temporaires ;
- Hermite adaptatif, longueur d'arc, courbure, ORCA et context steering ;
- ABI versionnÃ©e et accÃ¨s bulk.

### Refaire derriÃ¨re les contrats existants

1. **Ground streaming** : portails de couture N-vers-N, rÃ©fÃ©rences stables et oracle d'Ã©quivalence
   streamÃ©/monolithique. Le plafond de deux portails est supprimÃ© : les intersections de polygones
   avec la frontiÃ¨re commune dÃ©terminent dÃ©sormais les passages, sans raccordement par proximitÃ©.
   Les portails continus autorisent maintenant un funnel suivi d'une validation par provider.
   Pour les actions traversant une couture, le halo inclut la portÃ©e et les supports raster
   des endpoints. Des relais sans dÃ©placement dans le recouvrement permettent au provider
   d'exÃ©cuter son link dirigÃ© ; l'extracteur doit conserver takeoff et landing mÃªme colinÃ©aires.
   Les 64 comparaisons dÃ©diÃ©es, l'audit externe et les captures maillage/corridor sont dÃ©crits
   dans [ACTION_VALIDATION.md](test/fixtures/recast-v1.6.0/ACTION_VALIDATION.md).
   Les halos et endpoints supplÃ©mentaires accroissent le travail : aucune amÃ©lioration de
   performance n'est dÃ©duite de cette correction de connectivitÃ©.
   Restent les rÃ©fÃ©rences stables aprÃ¨s Ã©dition locale et la sÃ©lection globale de corridor ;
   l'Ã©quivalence de longueur streamÃ©/monolithique n'est pas acquise.
2. **Corridor Ground** : objet canonique `polygons + ordered portals + clearance + actions`, validÃ©
   avant tout funnel ou lissage.
3. **Motion** : `TrajectoryConstraint` et `MotionPlan` multi-domain, enveloppe de vitesse, actions et
   progression en longueur d'arc.
4. **Replanification** : Ã©tat incrÃ©mental rÃ©utilisable, invalidation par rÃ©vision et preuve que le
   suffixe conservÃ© reste dans un corridor valide.
5. **Full build SVO** : construction Morton/radix compacte ; garder la rÃ©paration incrÃ©mentale.
6. **Build Ground** : binning de triangles par tuiles, buffers de travail rÃ©utilisÃ©s, tÃ¢ches par
   stage, hash stable de gÃ©omÃ©trie/configuration, budgets mÃ©moire du working set et publication
   transactionnelle avec conservation du snapshot actif.
7. **PrÃ©dicats gÃ©omÃ©triques** : remplacer les tests topologiques sensibles Ã  epsilon par le schÃ©ma
   rapide + adaptatif exact.
8. **Configuration** : migrer `maximumSubdivisionDepth`, budgets de rÃ©paration, limites de coutures,
   batch sizes et tolerances qui influencent le produit. Garder locaux uniquement constantes
   mathÃ©matiques, formats binaires et tailles imposÃ©es par la reprÃ©sentation.
9. **Benchmarks** : scÃ¨nes million-triangles, longues distances, tuiles sales, canopÃ©e, diagonales,
   goulets, LOD et foules ; chaque run vÃ©rifie aussi la validitÃ© du rÃ©sultat.

### Supprimer, mais seulement aprÃ¨s remplacement et test de non-rÃ©gression

- toute conversion directe d'un `pathPointIndex` brut vers un index du plan simplifiÃ© ;
- les chemins de production qui reconstruisent un Engine ou un navmesh complet par requÃªte ; le
  build monolithique reste toutefois comme **oracle de test**, pas comme hot path ;
- les variantes de smoothing et de cache dupliquÃ©es entre providers aprÃ¨s migration vers les
  contrats communs ;
- les packages poubelles `common`, `utils` ou `internal` transversaux. Un helper reste local ou
  monte dans le pipeline propriÃ©taire seulement aprÃ¨s deux usages sÃ©mantiquement identiques ;
- les limites arbitraires silencieuses et les fallback qui changent la qualitÃ© sans diagnostic.

Rien n'est supprimÃ© parce que son origine est externe ou parce que son fichier est ancien. On retire
uniquement une implÃ©mentation dominÃ©e aprÃ¨s preuve fonctionnelle, benchmark et migration de ses appels.
Les avis de licence requis ne sont pas une dette d'architecture et ne font pas partie de ce nettoyage.

## Contrat visuel

| Niveau | Contenu |
|---|---|
| `none` | rien |
| `low` | trajectoire finale, objectif, action active |
| `medium` | low + corridor translucide, arcs de transition, vitesse/courbure, look-ahead |
| `high` | medium + polymesh, portails, raw path, links acceptÃ©s/rejetÃ©s et Ã©tapes de build |

Le corridor sera un ruban translucide ou l'empreinte balayÃ©e de l'agent. Les jumps seront des arcs
physiques. Les milliers de candidats de links, triangles bruts et cellules ne seront jamais rendus en
`medium`.

## Pourquoi cette stratÃ©gie convient au projet

1. Elle place chaque dÃ©cision dans le kernel tout en laissant Ã  lâ€™hÃ´te uniquement les faits qu'il
   est seul Ã  connaÃ®tre : blocs, attributs physiques, touches et camÃ©ra.
2. Elle fonctionne pour Ground, Surface et Volume sans tripler la trajectoire, le cache ou le suivi.
3. Elle rend les optimisations sÃ»res : chaque pipeline possÃ¨de un input, un output et des oracles de
   non-rÃ©gression indÃ©pendants.
4. Elle permet les grands mondes par suppression de travail, streaming et hiÃ©rarchie, plutÃ´t que par
   micro-optimisation d'un rebuild global.
5. Elle explique les erreurs : le report peut dire si l'Ã©chec vient du snapshot, du navmesh, du
   corridor, de la courbe, de l'action ou de l'actuation.
6. Elle Ã©vite la dette d'intÃ©gration : ABI et Java transportent les mÃªmes concepts que le C++, au lieu
   d'inventer une deuxiÃ¨me navigation cÃ´tÃ© hÃ´te.

La stratÃ©gie n'est considÃ©rÃ©e Â« parfaite pour nous Â» que si les preuves suivantes restent vertes.
Une ressemblance visuelle avec Mercuna ne suffit pas.

## Preuves et budgets d'acceptation

### Admission des mÃ©tadonnÃ©es â€” lot en validation au 7 septembre 2026

`graph-budget` Ã©tend l'allocateur d'admission existant aux conteneurs du registre et des snapshots
multi-domaines, aux adjacences, aux identifiants gÃ©nÃ©rÃ©s et aux checkpoints. Les allocations et leur
chevauchement ancien/nouveau sont comptÃ©s avant allocation ; chaque snapshot possÃ¨de sa ressource,
sans rÃ©clamation sous verrou. Le rail immuable reste partagÃ©. Les plafonds incluent le coÃ»t des
conteneurs vides propre Ã  la bibliothÃ¨que standard : un budget nul peut refuser la construction.
L'Engine doit distinguer un bake rÃ©ussi d'une registration refusÃ©e et restituer un statut de budget.
Les tests isolÃ©s Linux/Windows et les suites C/Java passent. Les limites prÃ©cises et le
raccordement encore manquant du batch LOD Java restent dans PUB-001
de `debt.md`. Aucun gain de temps ni plafond RSS global n'est revendiquÃ© par cette extension.

PremiÃ¨re mesure reproductible sur le fixture de partage existant (64 rails de 4 096 points,
30 publications, driver GCC `-O2`, kernel Debug identique) : 1 080 allocations avant/aprÃ¨s ;
450 240 â†’ 454 320 octets allouÃ©s cumulÃ©s, soit +136 octets par publication pour les propriÃ©taires
de comptage. Les 4 096 points sont vÃ©rifiÃ©s dans les deux sens. Ce n'est ni un pic RSS ni un gain CPU.
Le scÃ©nario avec ledger de 16 Mio, 896 providers et 895 transitions rÃ©ussit 50/50 requÃªtes ;
547 216 octets restent avant/aprÃ¨s requÃªtes pour le graphe admis, sans scratch retenu. Les logs
`build/graph-budget-benchmark-{before,after,admitted}.log` conservent les observations locales ;
ces mesures ne prouvent pas une accÃ©lÃ©ration et n'incluent pas les coÃ»ts du registre Engine.

Le rejeu sous saturation a ensuite rÃ©vÃ©lÃ© un rollback LOD compensatoire qui pouvait Ã©chouer et
laisser une rÃ©gion. `lod-transaction` prÃ©pare dÃ©sormais tous les niveaux avant une seule publication
graphe/handles, partagÃ©e avec la registration unitaire. Les handles sont staged hors de la vue des
lecteurs et le commit/abandon du registre n'alloue pas ; les callbacks const voient l'ancien Ã©tat.
Les injections d'allocation, le rejeu exact, Valgrind et le lint passent ; la suite Linux compte
70 tests rÃ©ussis, les bindings passent sous Linux et Windows et les sept scÃ©narios d'intÃ©gration
Minecraft passent. La configuration minimale passe 60/60 et les deux consommateurs du SDK
installÃ© passent Ã©galement. Ces validations ne remplacent pas un essai visuel en jeu.
Le test C de suppression a Ã©galement reproduit un arrÃªt du processus sur exception de quota ;
la protection commune transforme maintenant cet Ã©chec en statut rÃ©cupÃ©rable, vÃ©rifiÃ© via FFM.
Le lot suivant `lod-abi` retire la boucle Java de construction/rollback : l'ABI 1.29 transporte
un batch natif unique, les rÃ©glages Ground complets et les diagnostics de phase/niveau. Le
prÃ©fixe d'updates dÃ©crit des builds privÃ©s, jamais des rÃ©gions partiellement publiÃ©es. Une
capture globale n'invente pas de niveau fautif. Le lot passe 71/71 tests Linux complets, 61/61
en configuration minimale, trois tests ciblÃ©s MSVC, les bindings Linux/Windows, sept scÃ©narios
d'intÃ©gration Minecraft et deux consommateurs installÃ©s. Le test C et les 365 injections
d'allocation natives passent sous Valgrind sans erreur ni fuite. Les diagnostics supplÃ©mentaires
ne ferment pas le budget mÃ©moire global : ses charges restantes sont suivies dans PUB-001.

Avant d'admettre les tables de handles dans ce budget, `registry-cleanup` supprime une
allocation de retrait reproduite sous panne : la capacitÃ© de recyclage est prÃ©parÃ©e lors de
l'insertion et partagÃ©e par `erase`, `clear` et l'abandon d'un batch. Le vidage ne crÃ©e plus un
second tableau. La croissance reste amortie et les gÃ©nÃ©rations empÃªchent la rÃ©surrection des
handles aprÃ¨s rÃ©utilisation. Les validations et les limites de cette garantie sont dans PUB-001 ;
ce changement n'admet pas encore les payloads du registre et ne revendique aucun gain CPU.
Le lot `agent-publication` applique ensuite le mÃªme staging aux agents : prÃ©parer les ressources
avant l'enregistrement Service, puis publier le handle sans allocation. Le rejeu d'un Ã©chec tardif
reproduit auparavant un agent inaccessible. La rÃ©servation gÃ©omÃ©trique commune conserve une
croissance amortie pour les petites publications de rÃ©gions/agents au lieu de recopier leur table
Ã  chaque ajout ; son test couvre refus d'allocation et conservation des donnÃ©es. L'admission
globale de ces tables Ã©tait un chantier sÃ©parÃ©, suivi dans PUB-001 avec les preuves de validation.

Le lot `registry-budget` raccorde les slots Engine, listes de handles et staging au ledger
existant, avec une seule ressource dont la durÃ©e de vie et la sÃ©rialisation sont explicites.
La capacitÃ© rÃ©utilisable reste une charge rÃ©elle ; suppression/abandon ne rÃ©clament pas une
nouvelle allocation. Les tests saturent le budget partagÃ© et conservent un Ã©tat publiÃ© utilisable.
Un refus de retrait a aussi rÃ©vÃ©lÃ© que restaurer une copie ne restaure pas nÃ©cessairement la
capacitÃ© initiale. Le checkpoint garde donc les conteneurs d'origine et le writer utilise des
copies : rollback = restitution des buffers originaux. Pour un vecteur de taille `n` et capacitÃ©
`c`, la copie demande `min(c, 2n)` emplacements (calcul saturÃ©), afin de garder une marge amortie
sans doubler un ancien pic creux. L'original reste vivant jusqu'au commit/abandon et les deux
allocations sont admises simultanÃ©ment. Les tests vÃ©rifient les donnÃ©es et le cas creux ; aucun
gain CPU ni plafond RSS n'est dÃ©duit de cette seule borne. Les tables Service et payloads imbriquÃ©s
restent Ã  admettre ; les validations et limites sont dÃ©taillÃ©es dans PUB-001.

`service-budget` Ã©tend ensuite le mÃªme ledger Ã  la table d'agents du Service et Ã  leurs objets
Ã  ownership unique. La fabrique privÃ©e s'appuie sur `BudgetAllocator` : admission avant
construction, alignement conservÃ©, libÃ©ration aprÃ¨s destruction et rollback sur exception.
Les slots recyclÃ©s admettent eux aussi chaque nouvel objet ; ils ne constituent pas une exemption
de quota. DÃ©placer le profil dÃ©jÃ  possÃ©dÃ© supprime la copie supplÃ©mentaire du chemin recyclÃ©.
Les allocations imbriquÃ©es des profils, routes et messages restent distinctes de la taille de
l'objet lui-mÃªme et ne sont pas dÃ©clarÃ©es couvertes par cette Ã©tape. PUB-001 garde les preuves
et la liste des charges restantes ; aucun gain temporel n'est revendiquÃ© sans mesure.

Pour les objets partagÃ©s dont le dernier propriÃ©taire peut disparaÃ®tre hors du thread Engine,
`shared-agent-budget` utilise un allocateur rebindable qui conserve directement l'Ã©tat atomique
du ledger. `allocate_shared` fournit la taille effective de son bloc objet/contrÃ´le : aucune
estimation de `sizeof(T)` ni table d'adresses n'est nÃ©cessaire. Les rÃ©fÃ©rences faibles prolongent
la charge jusqu'Ã  la libÃ©ration rÃ©elle du bloc. La rÃ¨gle d'admission atomique reste commune aux
rÃ©servations existantes ; elle ne dÃ©clenche pas de callbacks sous les verrous participants.
`AgentRuntime` est le premier consommateur ; les buffers imbriquÃ©s et les autres objets doivent
Ãªtre raccordÃ©s explicitement. Les tests de propriÃ©tÃ©, concurrence et refus sont suivis dans PUB-001.

`scheduler-budget` raccorde les requÃªtes Engine, leurs jetons indÃ©pendants, le registre actif,
la file et le tableau de workers au mÃªme allocateur partagÃ©. Pour un tas de `n` travaux, insertion
et extraction conservent un coÃ»t `O(log n)` ; l'extraction dÃ©place les captures et n'effectue aucune
allocation. La prioritÃ© dÃ©croissante et le numÃ©ro de soumission croissant donnent l'ordre stable.
La file ne publie aucun travail avant que ses mÃ©tadonnÃ©es soient prÃ©parÃ©es, et un refus annule
l'insertion du registre sous le mÃªme verrou. Les workers sont joints avant destruction de l'Ã©tat
qu'ils observent. L'erreur d'allocation possÃ¨de une issue typÃ©e sans diagnostic allouÃ©, y compris
si c'est la construction du diagnostic initial qui Ã©choue. Cette garantie n'admet pas implicitement
les captures, rÃ©sultats, piles de threads ou l'autre scheduler autonome ; PUB-001 les conserve
ouverts, avec les frontiÃ¨res de remplacement dÃ©taillÃ©es dans PUB-001. Aucun gain de dÃ©bit
ou plafond mÃ©moire processus n'est infÃ©rÃ© de la seule suppression des copies de tÃ¢ches.

L'annulation utilisateur et le shutdown n'ont pas la mÃªme portÃ©e : `cancelAll()` de l'Engine
arrÃªte les agents et leurs recherches, sans supprimer les mises Ã  jour du monde. La maintenance
reste dans le tas avec sa prioritÃ© et son ordre initiaux ; elle ne repasse pas par l'admission.
La primitive de suppression sÃ©lective compacte le vecteur puis reconstruit le tas en O(n), sans
allocation ni copie des captures. L'arrÃªt du scheduler rÃ©utilise cette primitive pour tout retirer,
puis joint les workers. Le rejeu obstacle Ground + worker bloquÃ© vÃ©rifie une vÃ©ritable nouvelle
rÃ©vision du navmesh aprÃ¨s annulation, et pas seulement un compteur de tÃ¢ches.
L'annulation abandonne Ã©galement les destinations restantes : une route conservÃ©e pour diagnostic
n'est pas une intention de repartir. Les invalidations ignorent les files de destinations vides.
Les replays natifs et C/Java vÃ©rifient qu'aucun replan ne ressuscite un dÃ©placement arrÃªtÃ© ; seul
un nouvel ordre explicite relance le suivi.

Pour les remplacements asynchrones, prÃ©parer les destinations et les rÃ©glages avant de demander
une place au scheduler. L'acceptation prÃ©cÃ¨de un commit sans allocation sous le verrou Engine :
swap de la queue prÃ©parÃ©e, dÃ©placement des rÃ©glages et annulation de l'ancien travail. Une
soumission refusÃ©e ne change donc ni l'intention de rÃ©cupÃ©ration ni les waypoints suivants.
Le cas Ã  un waypoint emprunte exactement ce chemin, sans Ã©tape intermÃ©diaire. Les propriÃ©taires
de rÃ©sultats FFI doivent Ãªtre prÃ©parÃ©s avant l'appel publiant la requÃªte ; les rÃ©sultats acceptÃ©s
ne peuvent pas dÃ©pendre d'une allocation C tardive. Les tests incluent une vraie pression par
handles publics retenus, pas seulement un quota approximatif.

La mÃªme frontiÃ¨re vaut pour l'admission synchrone : `ServicePlanning::begin` prÃ©pare toutes
les copies d'entrÃ©e avant de rÃ©initialiser la requÃªte vivante. Son retour par move ne peut pas
allouer. L'Engine prÃ©pare d'abord les destinations/rÃ©glages, appelle `begin`, puis seulement
annule l'ancien calcul asynchrone et publie l'intention complÃ¨te sans allocation. Recherche et
fitting restent dans `prepare`, la pose du plan dans `publish` : pas de second kernel pour les
appels synchrones ou Java. Les erreurs de calcul aprÃ¨s acceptation restent distinctes des refus
d'admission ; aucune conservation du plan prÃ©cÃ©dent n'est dÃ©duite dans ce cas (PUB-001).
Elles sont capturÃ©es dans le travail prÃ©parÃ© puis publiÃ©es avec son identitÃ© et les mÃªmes gardes
d'obsolescence. L'Ã©chec mÃ©moire, l'Ã©chec du provider et l'annulation ne peuvent pas laisser un agent
en prÃ©paration indÃ©finiment ni conserver un segment partiellement activÃ©. Les textes diagnostiques
sont de la tÃ©lÃ©mÃ©trie facultative : leur allocation ne conditionne ni l'arrÃªt ni l'observation de
l'Ã©tat terminal. Les limites des copies publiques et du budget global restent explicites.

Les destinations ordonnÃ©es utilisent le mÃªme allocateur partagÃ© : blocs du deque et table de
pointeurs interne sont admis avant allocation, y compris pendant la prÃ©paration d'un remplacement.
La publication Ã©change ensemble stockage et ledger sans allouer. Une file non vide n'est remplacÃ©e
qu'aprÃ¨s prÃ©paration complÃ¨te ; un refus laisse ses valeurs intactes. `clear()` peut conserver de
la capacitÃ©, toujours comptÃ©e : libÃ©ration logique et libÃ©ration physique ne sont pas synonymes.
Le token de prÃ©paration Service utilise `allocate_shared` avec ce ledger ; son bloc de contrÃ´le
reste comptÃ© jusqu'au dernier propriÃ©taire faible, mÃªme aprÃ¨s destruction du Service.
Ces admissions atomiques n'appellent aucun rÃ©cupÃ©rateur sous les verrous des propriÃ©taires.
Le Navigator autonome sans ledger, les captures, les rÃ©glages imbriquÃ©s et les rÃ©sultats restent
hors de cette fermeture ciblÃ©e. Aucun plafond RSS ni gain de vitesse n'en est dÃ©duit.

Aux frontiÃ¨res Ã©trangÃ¨res, contenir toute exception d'une opÃ©ration fallible avec la protection
ABI existante. Une observation qui copie un diagnostic prÃ©pare cette copie avant d'Ã©crire les
champs de sortie ; son Ã©chec ne consomme pas le rÃ©sultat conservÃ©. Tester l'injection dans les
objets de production, puis les consommateurs rÃ©els de la DLL/SO. Distinguer cette garantie de
confinement des exceptions de l'atomicitÃ© des mutations. L'inspection des routes pour invalidation
emprunte maintenant le chemin source sous le verrou Service, sans copie ni allocation. Elle conserve
le prÃ©dicat conservateur des AABB de segments, sans prÃ©tendre certifier le volume balayÃ© du plan.
Sans corridor publiÃ©, une requÃªte en file ou en calcul est dÃ©tachÃ©e et annulÃ©e si une rÃ©gion
enregistrÃ©e est touchÃ©e ; son rÃ©sultat tardif ne peut plus Ãªtre publiÃ©. Les destinations/rÃ©glages
restent disponibles pour le prochain update, sans ressusciter une intention explicitement annulÃ©e.
Ce choix peut recalculer une requÃªte qui aurait Ã©vitÃ© la zone ; il privilÃ©gie la validitÃ© tant que
ses dÃ©pendances spatiales ne sont pas connues. La prÃ©paration des occlusions et des reconstructions
Ground exige encore une stratÃ©gie native transactionnelle de propagation/reprise (PUB-001).

Les mutations d'occupation Volume suivent la mÃªme frontiÃ¨re : prÃ©parer une gÃ©nÃ©ration privÃ©e
avec les conteneurs paginÃ©s existants, rÃ©parer ensemble occupation/hiÃ©rarchie/clearance, puis
publier par Ã©change de pointeur sans allocation. Un simple verrou ne suffit pas : il faut aussi
laisser l'ancien Ã©tat cohÃ©rent quand une allocation Ã©choue. L'ancienne optimisation Â« modifier
sur place si aucun snapshot n'existe Â» est retirÃ©e ; elle pouvait publier une page incomplÃ¨te.
La propagation lit les voisins avant de demander un accÃ¨s mutable pour ne copier que les pages
qui reÃ§oivent effectivement une mise Ã  jour. Conserver les mÃªmes critÃ¨res de distance et d'ordre.
Mesurer les mutations sans snapshots en plus du premier write partagÃ© : le coÃ»t COW supplÃ©mentaire
est rÃ©el, et l'admission de ces gÃ©nÃ©rations dans le ledger global reste Ã  complÃ©ter. Cette primitive
mono-Volume constitue la base de la transaction d'obstacles multi-volumes dÃ©crite ci-dessous.
Le lot `volume-atomic` mesure explicitement son prix : cinq triplets GCC Release sur CPU 0,
scÃ¨ne snapshot-cow Ã  8 192 voxels occupÃ©s, 128 Ã©ditions sans snapshot de la gÃ©nÃ©ration active.
Le coÃ»t mÃ©dian passe de 522,731 Ã  556,302 Âµs/Ã©dition. Les inspections en lecture rÃ©duisent de
61 560 832 Ã  56 315 904 les octets cumulÃ©s allouÃ©s par la version transactionnelle, mais l'ancienne
version en place n'en allouait que 37 168. Ne pas confondre cet allÃ¨gement du staging avec un gain
global sur la version non sÃ»re. RÃ©duire les copies de mÃ©tadonnÃ©es/pages et admettre le stockage
temporaire reste nÃ©cessaire avant de revendiquer un budget mÃ©moire complet ou une latence bornÃ©e.

Pour les obstacles, composer les deltas par Volume rÃ©el avant d'appliquer cette primitive. AcquÃ©rir
les verrous dans un ordre total, prÃ©parer toutes les gÃ©nÃ©rations et tous les propriÃ©taires, puis
publier par Ã©changes sans allocation. Ne pas utiliser clear/destruction comme rollback : leur
propre mutation peut Ã©chouer. `obstacle-atomic` retire la voie de remplacement destructrice et
rÃ©utilise la mÃªme publication privÃ©e pour les appels unitaires et l'Engine. L'observation et son
compteur restent inchangÃ©s si la prÃ©paration Ã©choue ; l'invalidation suit le commit sous le verrou
Engine. Ground reste une reconstruction sÃ©parÃ©e aprÃ¨s publication des occupations Volume.
Revoir une mÃªme observation ne doit ni rerasteriser ni avancer la rÃ©vision. Comparer Ã©galement
les handles/identitÃ©s des volumes, car le streaming peut changer les destinataires sans changer
les bounds. Le fixture exige zÃ©ro allocation pour ce chemin et teste la rÃ©conciliation des rÃ©gions.
Cela n'impose pas une cohÃ©rence globale aux snapshots capturÃ©s sÃ©parÃ©ment autour d'un commit.
Les budgets de prÃ©paration restent Ã  complÃ©ter.

`occlusion-release` conserve aussi le retrait lorsque clear Ã©choue pendant une destruction ou
une affectation move autonome. Chaque owner rÃ©serve le nÅ“ud portant ses cellules avant toute
publication, sans second conteneur de secours. En cas de panne, ce nÅ“ud passe au Volume sans
allocation et sans cycle de
propriÃ©tÃ©. Les accÃ¨s Ã  l'Ã©tat passent par deux portes privÃ©es communes (lecture/Ã©criture) qui
vident la file sous verrou exclusif, via la mÃªme mutation transactionnelle. Un refus de prÃ©paration
remonte Ã  l'appelant et conserve la file ; il ne doit pas retourner un obstacle fantÃ´me comme Ã©tat
courant. Les snapshots dÃ©jÃ  capturÃ©s restent sur leur gÃ©nÃ©ration. La publication multi-volumes
fusionne ces retraits Ã  ses deltas avant commit, puis libÃ¨re les nÅ“uds. Ã€ la destruction du Volume,
la file est simplement libÃ©rÃ©e itÃ©rativement : aucune reconstruction d'un monde sans lecteur.
La vÃ©rification inclut panne persistante, chevauchement, move, retry, accÃ¨s C et lecteurs concurrents.
Le chemin sans retrait ajoute un test de pointeur sous le verrou existant ; aucune promesse de
gain de temps. Le nÅ“ud rÃ©servÃ© par owner, les cellules en attente et le staging restent Ã  admettre
au ledger global ; ce mÃ©canisme ne ferme ni la limite RSS ni la reconstruction Ground.

Le contrat de gÃ©nÃ©ration est Ã©galement partagÃ© par Service et les registres Engine : une
gÃ©nÃ©ration retirÃ©e augmente strictement jusqu'Ã  `UINT32_MAX`, puis devient zÃ©ro dÃ©finitivement.
ZÃ©ro est dÃ©jÃ  invalide dans les handles publics. La fonction privÃ©e de Foundation n'alloue rien ;
chaque propriÃ©taire doit exclure les slots Ã©puisÃ©s de ses candidats de rÃ©utilisation. Cela ferme
le retour Ã  1 du Service, qui pouvait aliaser un ancien handle, et unifie erase/clear/rollback sans
faire dÃ©pendre Runtime de Registry. Les tests de borne et les validations sont dans PUB-001.

### QualitÃ©

- 100 % des reports rejouables deviennent des tests dÃ©terministes ;
- aucun saut, step, fall ou changement de domaine ne peut Ãªtre ignorÃ© par le curseur ;
- zÃ©ro cycle de coÃ»t nul et zÃ©ro sortie du corridor validÃ© ;
- continuitÃ© `C1` sur tous les spans ordinaires, avec courbure/jerk bornÃ©s selon le profil ;
- rÃ©duction mesurÃ©e de variation d'angle, courbure maximale, jerk, marche arriÃ¨re, arrÃªts et
  nombre d'actions ;
- aucun zigzag, mini-boucle ou changement de direction causÃ© uniquement par la tessellation ;
- comparaison visuelle automatisÃ©e et replay temps rÃ©el pour dÃ©tecter une route valide mais
  perceptuellement mauvaise ;
- scÃ©narios dÃ©diÃ©s : plaine, virage Ã©troit, escalier, jump diagonal, drop, canopÃ©e, frontiÃ¨res de
  tuiles, LOD, obstacle ajoutÃ© et destination mobile.

### Performance

- distinguer capture, normalisation, rasterisation, rÃ©gions, contours, polymesh, detail mesh, links,
  query, corridor et motion plan ;
- publier pour chaque stage temps, dÃ©bit, octets persistants, pic scratch, allocations et octets
  copiÃ©s ;
- cible chaude : monde inchangÃ© = zÃ©ro rebuild ;
- cible scan inchangÃ© : rejet par rÃ©vision/hash sans parcourir triangles ou blocs ;
- cible scan modifiÃ© : travail proportionnel aux primitives recouvrant les tuiles sales, jamais Ã 
  la taille totale du monde chargÃ© ;
- cible dirty-tile : publication locale sous 20 ms au p95 sur la machine de rÃ©fÃ©rence ;
- cible query locale : sous 2 ms au p95 ;
- cible `MotionPlan` : sous 1 ms au p95 ;
- la cible 250 000 triangles sous 20 ms est un objectif de pipeline mesurÃ©, pas une promesse de cold
  build tant que capture et construction ne sont pas sÃ©parÃ©es dans les rÃ©sultats ;
- mÃ©moire, allocations et dÃ©bit sont mesurÃ©s sur des scÃ¨nes de millions de triangles streamÃ©es, pas
  sur un unique mesh monolithique irrÃ©aliste.
- chaque cache possÃ¨de un budget en octets, un taux de hit, un coÃ»t d'Ã©viction et une preuve qu'une
  entrÃ©e active reste Ã©pinglÃ©e ;
- le benchmark publie octets par mÃ¨tre carrÃ© navigable pour Ground, octets par nÅ“ud actif pour SVO,
  octets par route et pic total du working set.

Chaque optimisation issue d'un flamegraph doit conserver les oracles fonctionnels et produire un
commit `[TICKET-ID] perf(flamegraph): <amÃ©lioration> <gain mesurÃ©> et cause`, selon
[convention.md](convention.md). Une suppression de travail est valide
uniquement si elle retire un calcul redondant, jamais une capacitÃ©.

## Ordre d'exÃ©cution

### Ã‰tat vÃ©rifiÃ© au 5 septembre 2026

Le durcissement des kernels Ground est en cours. Le lot contours sÃ©pare traÃ§age, simplification,
raccordement des trous et publication transactionnelle. Son contrat est portÃ© par
`ground_builder_contours_internal.h` et `btsGroundBuildBuildContours`; les rÃ©gressions dÃ©diÃ©es sont
dans `ground_contour_tests.cpp`. Ce lot concerne la correction et la gestion des allocations; il
ne dÃ©montre aucun gain de latence ni l'achÃ¨vement des Ã©tapes produit ci-dessous.

Le lot coutures remplace le plafond de deux raccords et le fallback de proximitÃ© par des intervalles
de largeur positive sur la frontiÃ¨re commune. La condition de hauteur est
`|zA(t) - zB(t)| <= maximumClimb`, avec interpolation linÃ©aire sur chaque intervalle et vÃ©rification
des projections sur les deux providers. Les contacts ponctuels et les trous sans surface ne crÃ©ent
pas de raccord. Les voisins sont recherchÃ©s par coordonnÃ©es triÃ©es (O(T log T)), puis les
intersections compatibles sont conservÃ©es sans quota arbitraire par couture.

Les rÃ©gressions `ground_streaming_tests.cpp` comparent la connectivitÃ© au build monolithique : trois
passages sÃ©parÃ©s, couture Y en coordonnÃ©es nÃ©gatives, trois Ã©tages superposÃ©s, trou d'un bloc, dans
les deux sens, et absence de connexion entre passages/Ã©tages indÃ©pendants. L'ancien code perdait le
passage central des trois premiÃ¨res scÃ¨nes et traversait Ã  tort le trou de la derniÃ¨re. Une
synchronisation identique conserve maintenant le graphe, la rÃ©vision et le chemin sans publication.
Elle partitionne encore la gÃ©omÃ©trie : ce n'est pas encore le rejet O(1) par rÃ©vision hÃ´te.

Ce lot ne termine pas le corridor canonique : le snapshot de debug
sert encore Ã  extraire les polygones pour la dÃ©couverte des portails, et une Ã©dition locale reconstruit encore toute la topologie
des portails. La stabilitÃ© des rÃ©fÃ©rences lors des remplacements/affinages et l'Ã©quivalence de
qualitÃ© streamÃ©/monolithique restent Ã  prouver. Aucun gain de temps n'est revendiquÃ© ici.

Validation du lot sous WSL : suites Ground, streaming, contours et contrat de dette rÃ©ussies ;
clang-tidy 18 sans diagnostic utilisateur sur les trois unitÃ©s modifiÃ©es ; format clang-format 22
vÃ©rifiÃ©. Valgrind sur `ground-streaming` : zÃ©ro erreur, zÃ©ro octet restant, 12 409 allocations et
libÃ©rations. Ce pÃ©rimÃ¨tre ne remplace ni une validation Minecraft en jeu ni un passage Windows/CI.

Le lot suivant introduit `NavigationTransitionPortal` : deux segments orientÃ©s de mÃªme projection XY
dÃ©crivent la largeur franchissable. Le graphe conserve ses reprÃ©sentants stables ; un funnel propose
des traversÃ©es continues sur la route sÃ©lectionnÃ©e, puis chaque provider revalide ses tronÃ§ons.
Une portion n'est remplacÃ©e que si longueur et coÃ»t n'augmentent pas. Les actions restent des
ancrages fixes, les chemins partiels/projetÃ©s ailleurs sont rejetÃ©s et les dÃ©lais sont propagÃ©s.
Les suites `continuous-portals`, `ground-streaming` et `multi-domain` passent : le dÃ©tour artificiel
d'une route plane dÃ©calÃ©e disparaÃ®t, sans prÃ©tendre Ã  un optimum global ni Ã  un gain de latence.
Contrat et complexitÃ© : `multi_domain_portal_refinement.h`. Les passages non amÃ©liorÃ©s conservent
leur route validÃ©e ; le funnel n'est pas utilisÃ© comme preuve de collision.

`TrajectoryConstraint` fournit maintenant l'oracle commun de validation des segments balayÃ©s,
avec un adaptateur Volume et un stamp de snapshot vÃ©rifiÃ© avant publication. Le fitter borne
la dÃ©viation de toute la courbe via les points de contrÃ´le BÃ©zier, y compris les courbes en S
dont le milieu seul ne dÃ©tectait pas les excursions. Ses six paramÃ¨tres viennent du schÃ©ma
partagÃ© C++/C/Java. Validation : 44/44 tests natifs, suite Java contre ABI native, lint ciblÃ©
et Valgrind sur trajectory-shape (0 erreur, 226 allocations/libÃ©rations). Ces tests ne prouvent
pas encore, Ã  ce stade historique, la qualitÃ© des courbes sur les corridors Ground rÃ©els.
Le premier lot du cache exact Engine introduisait deux limites simultanÃ©es : nombre d'entrÃ©es et payload
retenu en octets (`runtime.engine.maximumCachedPathBytes`, initialement 8 Mio par provider,
zÃ©ro = dÃ©sactivÃ©). Ce n'est pas un plafond global RSS : l'allocateur, les snapshots providers
et les rÃ©sultats appartenant aux appelants sont exclus. Les buffers de `Path` sont comptÃ©s
par capacitÃ©, pas seulement par taille ; un rÃ©sultat trop gros reste retournÃ© mais non conservÃ©.
Un epoch empÃªche une requÃªte en vol de repeupler un cache invalidÃ©, et deux misses identiques
ne conservent qu'une entrÃ©e. En l'absence d'un certificat complet des dÃ©pendances de recherche,
une modification invalide tous les chemins du provider touchÃ© : se limiter Ã  l'AABB de l'ancien
trajet manque les ouvertures de raccourcis. Les autres providers restent inchangÃ©s.
Contrat : `managed_navigation_provider.h` ; tests : `managed-cache` ; budget et compteur
exposÃ©s en C++/ABI 1.16/Java. Validation : 45/45 tests natifs, suite Java contre ABI native
(dont budget zÃ©ro et compteur en octets), lint ciblÃ© et Valgrind managed-cache
(0 erreur, 640 allocations/libÃ©rations). Les benchmarks Engine et trajectoire rÃ©ussissent
leurs oracles fonctionnels ; aucune comparaison temporelle avant/aprÃ¨s n'a Ã©tÃ© effectuÃ©e pour
ce lot, donc aucun gain de vitesse annoncÃ©. Le plafond global de mÃ©moire des snapshots,
jobs en vol et caches de tous les providers restait Ã  construire. Le partage du plafond de cache
entre rÃ©gions est traitÃ© dans le lot du 6 septembre ci-dessous ; les autres enveloppes restent ouvertes.

Le rÃ©sultat C++ de chaque requÃªte Ground matÃ©rialisÃ©e conserve dÃ©sormais sa topologie propre
(`NavigationCorridorSnapshot`, `Path::topology`) : polygones dans l'ordre du corridor, frontiÃ¨res,
triangles dÃ©taillÃ©s et cellules de transition explicites. La capture lit directement les rÃ©fÃ©rences
de la requÃªte, indÃ©pendamment du dernier debug et de sa dÃ©sactivation dans le streaming.
Elle copie uniquement les cellules sÃ©lectionnÃ©es dans deux buffers contigus prÃ©allouÃ©s, en
O(cellules + sommets + triangles), sans retenir le mesh complet. Le snapshot immuable survit
Ã  une autre requÃªte, Ã  un rebuild et Ã  la destruction du provider ; son identifiant source est
local au processus et ne constitue pas une identitÃ© d'archive stable.

L'assemblage rebase les plages de points et partage les snapshots ; le suivi natif conserve leurs
plages lors de l'activation d'un segment. Le cache charge conservativement leur payload une fois
par plage, sans allocation de dÃ©duplication. Une erreur indÃ©pendante de composition est corrigÃ©e :
des Ã©chantillons Ground de positions diffÃ©rentes ne sont plus fusionnÃ©s parce que leurs identifiants
voxel sont tous nuls. Ã€ position rÃ©ellement identique, la clairance la plus restrictive est conservÃ©e.

Contrats : `navigation_corridor.h`, `ground_corridor_capture.h` ; rÃ©gressions : `path-composition`,
`ground` et `ground-streaming`. Validation sous WSL : 46/46 tests natifs, suite Java contre la
bibliothÃ¨que reconstruite et lint ciblÃ© rÃ©ussis. Valgrind : zÃ©ro erreur et zÃ©ro octet restant sur
`path-composition`, `ground` et `ground-streaming` (respectivement 21, 4 054 et 15 481 allocations
et libÃ©rations). Ces totaux d'allocations ne sont pas une mesure du pic mÃ©moire ; aucun gain de
latence ni validation Minecraft en jeu n'est revendiquÃ© pour ce lot. Ce stockage n'est **pas**, Ã  lui
seul, un oracle de collision : `valid()` vÃ©rifie les indices, la propriÃ©tÃ© exhaustive des buffers et
les donnÃ©es finies. Les getters ABI/Java de topologie et le corridor-ribbon restent Ã  implÃ©menter.

### Lot Ground continu / MotionPlan actif â€” 5 septembre 2026

`GroundTrajectoryConstraint` travaille sur le dÃ©tail du corridor retenu par la requÃªte, sans trace
debug ni pointeur empruntÃ© au provider. Les triangles sont reliÃ©s par leurs arÃªtes 3D exactes ; une
union d'intervalles XY ne suffit pas, car elle relierait des Ã©tages proches sans passage rÃ©el.
La couverture de tout le segment est obtenue par clipping linÃ©aire et parcours des adjacences.
Les arÃªtes internes sont supprimÃ©es de la frontiÃ¨re ; la distance de toute la corde Ã  cette
frontiÃ¨re doit excÃ©der le rayon demandÃ©. Les fissures ne sont jamais refermÃ©es par un epsilon.

Pour une surface de pente maximale `L`, la majoration de l'erreur verticale d'un tube de rayon `r`
est `r * sqrt(1 + LÂ²)` (Cauchy-Schwarz). Elle est retranchÃ©e de la tolÃ©rance de support avant de
valider la corde. Avec la borne BÃ©zier du fitter, cela certifie une **enveloppe du corridor**,
pas une projection exacte sur le sol, une simulation de saut ou une nouvelle preuve de headroom.
Les dimensions de l'agent doivent Ãªtre couvertes par celles du bake. L'inset du fitter est
supplÃ©mentaire : le rayon physique n'est pas appliquÃ© une deuxiÃ¨me fois. Le stamp distingue Ã  la
fois le build et la tolÃ©rance de support ; une tolÃ©rance plus stricte invalide l'ancien certificat.
Le snapshot conserve aussi la rÃ©solution verticale du bake. La bande verticale effective est cette
rÃ©solution plus la tolÃ©rance configurÃ©e : sur le fixture rÃ©el, le sol physique est Ã  z=0 alors que
le dÃ©tail rasterisÃ© est Ã  z=0,200000048. Ignorer cette provenance refusait un bon atterrissage et
la premiÃ¨re corde de suivi. Aucun seuil Minecraft ne corrige cet Ã©cart ; il est portÃ© par le natif.
Cette bande ne prÃ©tend pas borner toutes les autres erreurs de simplification gÃ©omÃ©trique.
PrÃ©traitement O(T log T), mÃ©moire O(T), validation d'une corde O(T), budgets explicites.

`MotionPlan` est maintenant construit par le service et consommÃ© par le contrÃ´leur de l'Engine.
Le calcul initial ne tient pas le verrou de cancellation ; une annulation interdit sa publication.
L'API C++ et l'ABI 1.17/Java exposent une capture immuable du **segment provider actif**, sa courbe,
son statut et son chemin source. Il ne s'agit pas encore d'un plan multi-domain complet. Le suivi
utilise la longueur d'arc et valide aussi la corde directe vers le look-ahead ; une cible qui coupe
un virage est raccourcie, jamais acceptÃ©e parce que la courbe seule Ã©tait valide. AprÃ¨s un succÃ¨s
d'action hÃ´te, la reprise sur un segment Ground certifiÃ© exige une position dans sa surface de
support. L'Ã©tat physique d'atterrissage reste confirmÃ© par l'hÃ´te, pas inventÃ© depuis une position.

Les fallbacks sont explicites et conservent la route : snapshot absent/incomplet, body incompatible,
surface non certifiable, Ã©chec du fitter ou nÃ©cessitÃ© de sÃ©parer les actions. Les T-junctions non
raccordÃ©es restent conservatrices. Un parcours avec off-mesh links n'est **pas** encore dÃ©coupÃ© en
spans lissÃ©s ; les transitions ne sont pas effacÃ©es. Surface/Volume conservent leur suivi antÃ©rieur
dans l'Engine ; le fitter Volume spÃ©cialisÃ© reste disponible. Les rÃ©glages sont issus du schÃ©ma
et configurables en C++ ; leur personnalisation C/Java est raccordÃ©e depuis le lot ABI 1.18 ci-dessous.

RÃ©gressions : Ground rÃ©el capturÃ©, tessellation entre cellules, trous, fissures sous-Ã©chantillonnÃ©es,
pentes, marches, Ã©tages superposÃ©s (y compris tolÃ©rances qui se chevauchent), bons et mauvais atterrissages,
body incompatible, changements de stamp et conservation des captures aprÃ¨s cancellation.
Le benchmark `trajectory` ajoute une nappe plane de 128 triangles dÃ©taillÃ©s et 16 waypoints :
il vÃ©rifie 20 plans certifiÃ©s et leurs Ã©chantillons, puis mesure sÃ©parÃ©ment leur construction.
C'est une mesure de motion, pas un replay Minecraft ni un benchmark de millions de triangles.
Validation WSL Debug : 47/47 tests natifs, dont contrats de configuration, architecture, exports
et signatures ABI. La suite Java 25 passe contre la vraie bibliothÃ¨que native ; les contrats,
le format et la Javadoc stricte passent Ã©galement. Clang-tidy ciblÃ© sur les unitÃ©s modifiÃ©es ne
rapporte pas de diagnostic first-party ; cela ne remplace pas une nouvelle passe complÃ¨te du dÃ©pÃ´t.
Memcheck sur `ground-trajectory` : zÃ©ro erreur et zÃ©ro bloc conservÃ© Ã  la sortie.

Baseline Release (`-O3 -DNDEBUG`), mÃªme machine WSL, 30 exÃ©cutions sous `perf cpu-clock` : mÃ©diane
des moyennes de construction de **2,25 ms**, plage **2,06â€“3,35 ms**. Chaque exÃ©cution construit
20 plans ; ce n'est donc pas un p95 individuel. AprÃ¨s ajout de la rÃ©solution verticale du bake,
une nouvelle exÃ©cution Release confirme **2,29 ms** par construction (moyenne de 20 plans).
Le snapshot final de 128 triangles occupe **9 832 octets**,
hors index du certificat, courbe et allocations temporaires. Le profil de 2 987 Ã©chantillons,
sans perte, attribue 30,67 % du temps propre au contrÃ´le `covers` et 10,78 % Ã  `permitsSegment`
sur le benchmark combinÃ© Volume/Ground. Le clipping de triangles reste la prochaine cible mesurÃ©e ;
aucun facteur de gain ni respect du budget p95 de 1 ms n'est prÃ©sumÃ©.

Artefacts locaux : `build/motion-plan-release-repeated.svg`,
`build/motion-plan-perf-repeated-report.log`, `build/motion-plan-complete-tests.log`,
`build/motion-plan-valgrind.log` et `build/motion-plan-java-final.log`. Reproduction du scÃ©nario :
construire la cible `beyond-the-stars.trajectory-benchmark` en Release puis exÃ©cuter le binaire ;
le scÃ©nario et ses vÃ©rifications sont versionnÃ©s dans `native/benchmarks/trajectory_benchmark.cpp`.

Restent : MotionPlan multi-spans/actions et migration physique vers cinq packages,
budget mÃ©moire global (providers + caches + jobs + plans), puis profils et optimisations comparÃ©es.
La validation en jeu, Windows et CI n'est pas remplacÃ©e par les tests WSL.

### Alignement obligatoire des bindings Java

Chaque contrat natif livrÃ© doit traverser l'ABI C puis Java sans rÃ©implÃ©mentation de l'algorithme :
configuration, unitÃ©s, diagnostics, donnÃ©es de sortie, annulation et durÃ©e de vie des captures.
Une simple mÃ©thode Java qui appelle le natif ne suffit pas Ã  dÃ©clarer cette migration terminÃ©e.
Les rÃ©glages ne doivent pas exister sous forme de configurations Java inutilisÃ©es ou de valeurs
par dÃ©faut parallÃ¨les : le schÃ©ma reste leur source et un test doit vÃ©rifier leur effet natif.

Premier nettoyage appliquÃ© au lot MotionPlan : un codec de trajectoire privÃ© au package dÃ©code les
mÃ©tadonnÃ©es/Ã©chantillons communs et valide les distances finies non nÃ©gatives. Les records publics
ne portent plus le dÃ©codage FFM. Les statuts MotionPlan sont dÃ©codÃ©s par valeurs ABI explicites,
sans dÃ©pendance Ã  l'ordinal Java ni allocation d'un tableau Ã  chaque lecture ; une valeur inconnue
reste `UNKNOWN`, jamais une certification implicite. La sÃ©mantique du champ hÃ©ritÃ© `volumeRevision`
est documentÃ©e lorsqu'il transporte le stamp Ground, sans le prÃ©senter comme une rÃ©vision du monde.

RÃ©gressions Java : toutes les valeurs de statut connues et inconnues, distances nÃ©gatives/NaN/infinies
sur les deux API, accÃ¨s aprÃ¨s fermeture, fermeture idempotente, captures lisibles aprÃ¨s destruction
de l'Engine et de ses providers. Ces tests doivent passer contre la vraie ABI, en plus des contrats
Java seuls, du vÃ©rificateur de layout et de la Javadoc stricte.

Le lot ABI 1.18 expose les rÃ©glages MotionPlan C/Java Ã  la crÃ©ation d'agent : `MotionPlanConfig`
rÃ©utilise `TrajectoryConfig`, ajoute les trois limites du schÃ©ma, et s'insÃ¨re avec
`MovementControllerConfig.withMotionPlan(...)`. Les constructeurs courts dÃ©lÃ¨guent aux mÃªmes
valeurs gÃ©nÃ©rÃ©es. Le marshalling rÃ©utilise le writer de fitting et initialise les deux headers
imbriquÃ©s ; tailles et offsets sont confrontÃ©s au compilateur natif. Deux scÃ©narios Java exigent
un effet natif observable : budget de corridor insuffisant -> `INVALID_CORRIDOR`, budget de samples
insuffisant -> `FITTING_FAILED`, sans perdre le chemin d'origine. Les anciens prÃ©fixes C sont testÃ©s
sur une allocation rÃ©ellement plus petite ; un nouveau tail incomplet est refusÃ©.
Validation de ce lot : **48/48 tests natifs**, suite Java contre l'ABI 1.18, contrats Java,
vÃ©rification du layout, format et Javadoc stricte rÃ©ussis. Memcheck du test C de politique :
zÃ©ro erreur, zÃ©ro fuite. Les conversions fitting/agent/mouvement ont Ã©tÃ© sÃ©parÃ©es du fichier
central dans `native_api_movement_policy.cpp`, en conservant le contrÃ´le de taille des sources.
Le lint ciblÃ© de ces conversions et des tests associÃ©s passe sans diagnostic first-party.
Les logs sont `build/motion-policy-native-tests.log`, `build/motion-policy-java-native.log`,
`build/motion-policy-java-quality.log` et `build/motion-policy-valgrind.log`.

Le lot ABI 1.19 ajoute `MotionPlan.diagnostics()` : Ã©tat du fitter explicitement distinct du statut
de repli, avec `NOT_ATTEMPTED` lorsque les prÃ©requis Ã©chouent, et identitÃ© domain/source/revision
de la contrainte effectivement soumise. Le C++ utilise un rÃ©sultat optionnel : ne pas avoir tentÃ©
un lissage n'est plus assimilÃ© Ã  `invalidPath`. Ce lot conservait seulement la petite identitÃ© aprÃ¨s
Ã©chec. Depuis la scission des actions dÃ©crite plus bas, le support est Ã©galement retenu pour valider
l'atterrissage, mÃªme sans courbe. La prÃ©sence du stamp n'est jamais une preuve de certification, et la
rÃ©vision Ground dÃ©crit une politique, pas une rÃ©vision du monde Minecraft. Les valeurs Java sont
immuables, sans lecture diffÃ©rÃ©e dans la mÃ©moire native. La table C est Ã©tendue sans changer ses
anciens prÃ©fixes ni les structures de sortie dÃ©jÃ  publiÃ©es.

Validation ABI 1.19 : 48/48 tests natifs et suite Java contre la bibliothÃ¨que compilÃ©e rÃ©ussis,
avec contrÃ´le des tailles/offsets, contrats, format et Javadoc. Le lint ciblÃ© Clang 22 passe ; sa
nouvelle rÃ¨gle interdisant `#pragma once` est explicitement exclue car ce choix d'en-tÃªtes est
supportÃ© par nos trois compilateurs cibles (Clang/GCC/MSVC), sans retirer les autres contrÃ´les de
portabilitÃ©. Les scÃ©narios distinguent absence de tentative, budget de samples Ã©puisÃ©, points hors
corridor et chord traversant un trou. Le test C vÃ©rifie les sorties nulles, versions invalides,
allocation de prÃ©fixe rÃ©ellement courte, extension sentinelle et absence de stamp rÃ©siduel.
Valgrind du test C complet termine avec zÃ©ro erreur et zÃ©ro fuite. Il avait rÃ©vÃ©lÃ© un dÃ©lai de test
asynchrone trop court sous instrumentation ainsi qu'un nettoyage manquant sur ses sorties d'Ã©chec :
seul le budget du test a Ã©tÃ© adaptÃ©, pas les limites de production.
Preuves : `build/motion-diagnostics-tests.log`, `build/motion-diagnostics-java-native.log`,
`build/motion-diagnostics-java-quality.log`, `build/motion-diagnostics-tidy22-final.log` et
`build/motion-diagnostics-valgrind-final.log`. Windows et Minecraft en jeu restent non validÃ©s ici.

Le lot ABI 1.20 prÃ©pare maintenant **tous les segments de providers** avant publication du plan.
Le suivi rÃ©utilise les feuilles dÃ©jÃ  construites au changement de provider ; il ne refait plus
le fitting dans `update()`. Chaque feuille garde son certificat ou son repli explicite. Le parent
multi-provider porte `COMPOSITE`, sans courbe fictive Ã  travers une action. Un trajet Ã  un seul
provider partage directement le Path de sa feuille, sans deuxiÃ¨me copie intÃ©grale dans le parent.

Les descriptions de routes, segments et contraintes physiques vivent dans le contrat de planning
`navigation_domain_route.h`, sous le registre des providers : MotionPlan n'introduit pas de
dÃ©pendance remontante vers le planner multi-domain. `extractPathRange` prÃ©serve les rÃ©visions,
mÃ©tadonnÃ©es, indices rebasÃ©s et snapshots partagÃ©s ; une topologie voisine qui touche seulement
une extrÃ©mitÃ© n'est pas prÃ©sentÃ©e comme une seconde surface traversÃ©e par la feuille.

C et Java exposent les captures indÃ©pendantes des segments et leurs dÃ©parts : identitÃ©, coÃ»t,
positions, directions, vitesses, gravitÃ© et points de guidage. Le connecteur de sortie peut avoir
un indice distinct du point d'atterrissage du provider quand leurs mÃ©tadonnÃ©es de volume diffÃ¨rent.
La prÃ©paration contrÃ´le l'annulation et l'Ã©chÃ©ance entre les fits bornÃ©s ; aucun plan partiel
n'est publiÃ©. Les coÃ»ts non finis et les associations de providers incohÃ©rentes sont refusÃ©s.

Validation : **49/49 tests natifs**, suite Java contre la vraie ABI 1.20 et contrÃ´le des layouts,
contrats Java, format et Javadoc rÃ©ussis. Le lint ciblÃ© Clang 22 passe. Les tests couvrent deux
surfaces Ground certifiÃ©es sÃ©parÃ©es par une action, les captures aprÃ¨s destruction du parent,
les indices hors limites et un trajet Volume guidÃ© traversant entiÃ¨rement C/Java. Memcheck sur
le test C et le plan multi-provider : zÃ©ro erreur et zÃ©ro fuite. Preuves locales :
`build/motion-route-tests.log`, `build/motion-route-java-native.log`,
`build/motion-route-java-quality.log`, `build/motion-route-tidy-final.log`,
`build/motion-route-valgrind-c.log` et `build/motion-route-valgrind-plan.log`.

Le lot ABI 1.21 expose les snapshots de corridor sÃ©lectionnÃ©s par la requÃªte jusqu'Ã  Java,
indÃ©pendamment des derniÃ¨res traces debug. La capture partage le payload natif sans recopier le
navmesh ; les lecteurs bulk paginÃ©s transfÃ¨rent sommets, vrais triangles de dÃ©tail et cellules
ordonnÃ©es, avec discontinuitÃ©s explicites. Indices, source, plage de points et dimensions du bake
restent disponibles. La validation refuse une plage invalide avant toute Ã©criture. Les buffers
Java plats limitent les objets par primitive ; leur taille reste choisie par l'appelant.

Validation ABI 1.21 : **50/50 tests natifs**, suite Java rÃ©elle, layouts, contrats, format,
Javadoc et lint ciblÃ© rÃ©ussis ; Memcheck du test C corridor sans erreur ni fuite. RÃ©gressions :
pages partielles, dÃ©passements/overflow, prÃ©fixe C rÃ©ellement court, extension sentinelle, capture
aprÃ¨s destruction du provider et aprÃ¨s une autre requÃªte/debug. Preuves locales :
`build/corridor-abi-tests.log`, `build/corridor-java-native.log`,
`build/corridor-java-quality.log`, `build/corridor-abi-tidy.log`, `build/corridor-abi-valgrind.log`.
ComplexitÃ© : validation O(cellules + triangles + sommets) Ã  la capture, partage O(1) du payload,
lecture O(taille de page) sans allocation native. Ces coÃ»ts ne sont pas un benchmark de performance.

Minecraft consomme maintenant ces captures sur son worker via `SelectedCorridorMapper`, puis un
Ã©vÃ©nement indÃ©pendant des snapshots debug publie des buffers plats immuables. Les coordonnÃ©es
subissent seulement l'Ã©change Z-up/Y-up. En medium, le rendu affiche les contours sÃ©lectionnÃ©s ;
en high, les arÃªtes des **vrais** triangles de dÃ©tail. Les anciens Ã©ventails centre-vers-sommets
ont Ã©tÃ© supprimÃ©s. Une transition reste une discontinuitÃ©, pas un polygone ni une courbe de saut
physiquement certifiÃ©e. Lorsqu'une route sÃ©lectionnÃ©e est disponible, les flags de la derniÃ¨re
requÃªte debug ne peuvent plus choisir ses polygones ou ses links visuels.

Les primitives sÃ©lectionnÃ©es sont construites paresseusement et rÃ©utilisÃ©es lors des frames
suivantes ; quitter high libÃ¨re son cache de dÃ©tails. Changer de cible remplace les captures,
et les Ã©vÃ©nements d'anciennes requÃªtes sont ignorÃ©s. La dÃ©duplication d'arÃªtes par indices empÃªche
de dessiner deux fois l'arÃªte partagÃ©e de deux triangles du mÃªme snapshot. Les autres primitives
debug dynamiques ne sont pas toutes optimisÃ©es, et aucun gain FPS n'est annoncÃ© sans mesure.

Validation Windows : DLL MSVC de `minecraft-runtime`, outil de layout MSVC et compilation Fabric
26.1 rÃ©ussis. Suite Java complÃ¨te contre cette DLL, contrats, layout, format et Javadoc rÃ©ussis.
Tests des modules Minecraft navigation, presentation, runtime et diagnostics, formats et contrÃ´le
d'architecture rÃ©ussis. Les tests du nouveau rendu couvrent gÃ©omÃ©trie immutable, vraie diagonale,
transition sans polygone, donnÃ©es sans debug, Ã©vÃ©nements pÃ©rimÃ©s et rÃ©utilisation des primitives.
Preuves locales : `build/corridor-java-windows-native.log`, `build/corridor-windows-native-build.log`,
`build/minecraft-corridor-windows-tests.log` et `build/minecraft-corridor-fabric-compile.log`.
Une vÃ©rification visuelle **en jeu** reste nÃ©cessaire ; une compilation Fabric ne la remplace pas.

Reste Ã  livrer : scission des actions **internes** Ã  un provider Ground et migration du suivi/lissage
Minecraft vers le MotionPlan natif. Le budget mÃ©moire global et la migration physique restent ouverts.
Ces lots n'Ã©tablissent ni zÃ©ro dette des bindings ni un gain de performance mesurÃ©.

PrÃ©alable Ã  cette scission : `NavigationCorridorView` borne une suite contiguÃ« de cellules sans
recopier le snapshot. Chaque portion continue peut ainsi exclure les cellules de saut et les sols
des portions voisines de son certificat. La validation et le budget du fitter portent seulement
sur les cellules/sommets/triangles sÃ©lectionnÃ©s, pas sur tout le snapshot partagÃ©. Les contrÃ´les
de structure des vues et du snapshot complet rÃ©utilisent le mÃªme contrat interne.
La capture C rebase les indices de triangles et de cellules vers les buffers locaux, sans changer
l'ABI 1.21 ; son coÃ»t mÃ©moire annoncÃ© reste celui du backing conservÃ©. Le stamp Ground incorpore
la sÃ©lection des cellules et la tolÃ©rance : c'est une provenance hashÃ©e, pas un identifiant de
sÃ©curitÃ©. La preuve repose sur la gÃ©omÃ©trie immuable effectivement retenue.

Les rÃ©gressions `corridor-view` couvrent deux sols sÃ©parÃ©s par un link, le partage sans copie,
la certification indÃ©pendante, les indices C d'une vue ne commenÃ§ant pas Ã  zÃ©ro, la durÃ©e de vie
autonome et les plages/indices invalides. Cette infrastructure ne gÃ©nÃ¨re pas encore les portions
d'action automatiquement et ne remplace pas l'exÃ©cution physique Minecraft.

Validation du lot vues : **51/51 tests natifs**, suite Java contre la bibliothÃ¨que WSL, Clang 22
ciblÃ© et Memcheck (`corridor-view`, zÃ©ro erreur et zÃ©ro fuite). La DLL MSVC compile Ã©galement,
et la suite Java passe contre cette DLL (`build/corridor-view-java-windows.log`).
Preuves : `build/corridor-view-tests-final.log`, `build/corridor-view-java-native.log`,
`build/corridor-view-tidy.log`, `build/corridor-view-valgrind.log`,
`build/corridor-view-windows-build.log`. Les bornes de complexitÃ© ci-dessus ne sont pas des gains
chronomÃ©trÃ©s et ne concluent pas le chantier du budget mÃ©moire global.

Le producteur Ground conserve dÃ©sormais `Path::discontinuities` : source du build, rÃ©fÃ©rence de
la cellule-link sÃ©lectionnÃ©e et deux indices adjacents d'entrÃ©e/sortie dans l'ordre d'exÃ©cution.
Les endpoints physiques exacts ne sont plus dÃ©placÃ©s par la dÃ©duplication des samples du sol.
Le contrat commun `validPathDiscontinuities` contrÃ´le identitÃ©s, indices et ordre sans chevauchement.
Composition, extraction inclusive et comptabilitÃ© de stockage prÃ©servent ces occurrences ; une
portion qui touche seulement l'entrÃ©e ou la sortie ne rÃ©exÃ©cute pas l'action. Les plages invalides
sont rejetÃ©es avant mutation et le fitter continu signale explicitement `requiresActionSplit`.

La simplification et le rÃ©parateur **mono-volume** refusent les corridors providers et les actions
au lieu de perdre leurs mÃ©tadonnÃ©es. Cela ne dÃ©sactive pas le replanificateur Engine : ces outils
n'ont pas le contrat nÃ©cessaire pour prouver un saut Ground. Leurs routes Volume sans ces donnÃ©es
restent couvertes par les tests de simplification et de rÃ©paration partielle.

Il s'agit de provenance gÃ©omÃ©trique, **pas encore** d'une commande physique ou d'un `NavTransitionId`
enregistrÃ© : les identitÃ©s locales de polygones ne doivent jamais entrer en collision avec les
transitions inter-providers. Restent la construction des feuilles/actions Ã  partir de ces occurrences,
leur exposition complÃ¨te dans MotionPlan C/Java et leur exÃ©cution par l'Engine/Minecraft.

Validation des occurrences : **51/51 tests natifs** (gaps, steps, descentes, diagonales,
composition/extraction, rejet atomique des plages invalides et des optimiseurs non compatibles),
Clang 22 ciblÃ©, Memcheck Ground sans erreur/fuite, suite Java rÃ©elle WSL et compilation DLL MSVC.
Preuves : `build/path-discontinuity-tests-final.log`, `build/path-discontinuity-tidy.log`,
`build/path-discontinuity-valgrind.log`, `build/path-discontinuity-java-native.log`,
`build/path-discontinuity-windows-build.log`. La suite Java passe aussi contre cette DLL Windows
(`build/path-discontinuity-java-windows.log`). Aucun gain de temps ni rÃ©sultat en jeu n'est infÃ©rÃ©.

La scission automatique utilise dÃ©sormais ces occurrences pour produire le plan d'exÃ©cution :
`motion_route_layout` associe chaque link choisi Ã  sa cellule, vÃ©rifie ses endpoints ordonnÃ©s,
puis crÃ©e des portions marchables Ã  gÃ©omÃ©trie partagÃ©e. La provenance absente ou contradictoire
est un Ã©chec explicite, pas une infÃ©rence par proximitÃ©. Toutes les portions sont prÃ©parÃ©es avant
publication ; aucun fitting n'est dÃ©placÃ© dans `update`. Une arrivÃ©e rÃ©duite Ã  un point conserve
son support Ground sans inventer une courbe. Une courbe ratÃ©e n'efface plus la contrainte de support.

Le service suit le dÃ©coupage du MotionPlan, et non le nombre initial de providers. Une action locale
possÃ¨de un `NavigationProviderLink` (domaine/source/rÃ©fÃ©rence/endpoints), jamais un faux identifiant
de transition globale. Elle exige la capacitÃ© `navigation_actions::groundLink` et un handler physique
enregistrÃ© pour le domaine Ground. L'absence de handler ou de capacitÃ© Ã©choue explicitement ; le
contrÃ´leur isolÃ© refuse de marcher sur un plan qui exige encore une scission. AprÃ¨s le succÃ¨s du
handler, le service vÃ©rifie l'observation d'atterrissage contre le support de la prochaine portion.

L'ABI 1.22 et Java transportent cette origine optionnelle dans les dÃ©parts MotionPlan. Le prÃ©fixe
C historique reste acceptÃ©, les nouvelles donnÃ©es ne sont Ã©crites que si la structure les contient.
L'API C++ permet l'enregistrement du handler physique. Ã€ la fin du lot 1.22, le protocole de
demande/acquittement C/Java restait Ã  livrer ; le lot 1.23 ci-dessous le complÃ¨te. La consommation
Minecraft reste ouverte : exposer des donnÃ©es n'est pas encore exÃ©cuter les touches du jeu.

Le support conservÃ© aprÃ¨s un Ã©chec de fitting prolonge la durÃ©e de vie de l'index O(T) de la portion,
bornÃ© par `maximumCorridorTriangles`. C'est nÃ©cessaire Ã  l'admission d'atterrissage ; ce coÃ»t devra
Ãªtre portÃ© au ledger mÃ©moire global, qui reste ouvert. La gÃ©omÃ©trie des corridors n'est pas copiÃ©e
par la scission. Le coÃ»t gÃ©omÃ©trique du saut reste dans la route Ground d'origine et n'est pas
facturÃ© une deuxiÃ¨me fois comme pÃ©nalitÃ© de dÃ©part.

Validation du lot actions locales / ABI 1.22 : **52/52 tests natifs**. Les rÃ©gressions couvrent deux
links successifs dans un provider, leur composition avec une transition inter-provider, les
identitÃ©s/endpoints falsifiÃ©s, une arrivÃ©e Ã  un point, la durÃ©e de vie des feuilles, les capacitÃ©s,
les handlers absents, la protection des handlers actifs, les collisions de namespaces et le rejet
d'un mauvais atterrissage.
Le prÃ©fixe C court est testÃ© avec une allocation rÃ©elle de 152 octets sous Memcheck (zÃ©ro erreur,
zÃ©ro fuite). Clang 22 ciblÃ©, suites Java natives Linux/Windows, layouts, contrats, format et Javadoc
passent. Les tests Minecraft navigation/presentation, sa compilation Fabric et son contrÃ´le
d'architecture passent Ã©galement ; cela ne valide pas encore le comportement visuel en jeu.
Preuves : `build/provider-actions-tests-release.log`, `build/provider-actions-valgrind-release.log`,
`build/provider-actions-tidy-final.log`, `build/provider-actions-tidy-motion-final.log`,
`build/provider-actions-tidy-layout-release.log`, `build/provider-actions-java-quality-final.log`,
`build/provider-actions-java-native-final.log`, `build/provider-actions-java-windows-verified.log`,
`build/provider-actions-windows-build-verified.log`, `build/provider-actions-minecraft-check.log`.

#### Actions externes : ownership et acquittement natifs

Le mode `NavigationActionRegistration::external(capacity, timeoutSeconds)` permet Ã  un hÃ´te
de consommer une demande d'action sans fabriquer un objet callback C++. Il rÃ©utilise le mÃªme
registre et le mÃªme lifecycle que les handlers natifs : aucune machine d'Ã©tat de navigation
supplÃ©mentaire cÃ´tÃ© Java. Une registration reste explicite, et les capacitÃ©s de l'agent restent
obligatoires. Le timeout est dÃ©fini dans le schÃ©ma partagÃ© (`runtime.action.timeoutSeconds`),
surchargeable par registration ; le systÃ¨me bas niveau accepte aussi une surcharge par exÃ©cution.

`NavigationEngine::pendingAction(agent)` retourne une copie de l'action active, identifiÃ©e par
agent gÃ©nÃ©rationnel, requÃªte et exÃ©cution. Lire n'avance ni l'action ni son horloge.
`completeAction(agent, execution, request, succeeded/failed)` met en attente un seul rÃ©sultat.
Il refuse les callbacks classiques, les doubles rÃ©ponses et les identitÃ©s pÃ©rimÃ©es ou Ã©trangÃ¨res.
Une annulation invalide Ã©galement une confirmation dÃ©jÃ  en attente.

L'unique point de consommation reste `update` : le timeout natif a prioritÃ© sur une confirmation
tardive, puis la nouvelle observation de position doit appartenir au support Ground d'arrivÃ©e.
Â« L'hÃ´te dit rÃ©ussi Â» ne signifie donc ni Â« tÃ©lÃ©porter l'agent Â», ni Â« ignorer le corridor Â».
Le temps utilisÃ© est celui des updates valides, pas une horloge murale ; un hÃ´te qui suspend les
updates suspend aussi cette horloge. La physique et les touches restent la responsabilitÃ© du jeu.

L'acquittement utilise une recherche moyenne O(1), sans copie de gÃ©omÃ©trie ni fitting. Le mode
externe n'alloue aucun handler ; il conserve un Ã©tat par exÃ©cution comme le mode callback.
Un poll copie les mÃ©tadonnÃ©es de transition, donc O(G) si celle-ci contient G points guides.
La capacitÃ© de registration borne les actions simultanÃ©ment actives ; les Ã©tats terminaux du
systÃ¨me bas niveau exigent `release`, que le service effectue automatiquement. Cette capacitÃ©
ne remplace pas le budget mÃ©moire global restant Ã  implÃ©menter.

Ce lot prÃ©pare le contrat C++/Engine, transportÃ© depuis le lot 1.23 ci-dessous. Son branchement aux
vraies touches Minecraft reste ouvert. Les rÃ©gressions simulent des observations et ne constituent pas une
validation en jeu ; aucune accÃ©lÃ©ration mesurÃ©e n'est revendiquÃ©e pour cette Ã©volution de contrat.

Validation : **52/52 tests natifs**, rÃ©gressions du service et de l'Engine pour les rÃ©ponses en
double, la mauvaise requÃªte/le mauvais agent, l'agent dÃ©truit, l'expiration prioritaire, l'annulation
et les deux links consÃ©cutifs avec admission d'atterrissage. Memcheck : zÃ©ro erreur, zÃ©ro fuite.
Les trois unitÃ©s de production modifiÃ©es passent Clang 22 ; le build MSVC et les suites Java
contre les bibliothÃ¨ques natives Linux/Windows passent. Configuration gÃ©nÃ©rÃ©e, audit numÃ©rique,
contrats Java, format Java et Javadoc passent. Les scÃ©narios Minecraft en jeu restent non validÃ©s.
Preuves : `build/external-actions-tests-final.log`, `build/external-actions-valgrind.log`,
`build/external-actions-tidy-final.log`, `build/external-actions-windows-build.log`,
`build/external-actions-java-native.log`, `build/external-actions-java-windows.log`,
`build/external-actions-java-quality.log`, `build/external-actions-config-check.log`,
`build/external-actions-numeric-audit.log`.

#### ABI 1.23 : demandes d'actions complÃ¨tes jusqu'Ã  Java

Le natif capture maintenant atomiquement l'exÃ©cution active et les endpoints exacts des portions
du MotionPlan. Cela couvre les links locaux et les transitions entre providers : le client n'a pas
Ã  deviner les endpoints d'une transition guidÃ©e. `NavigationPendingAction` est un snapshot, pas une
nouvelle machine d'Ã©tat. Les registres action/domaine/transition restent distincts ; une registration
spÃ©cifique de transition prime sur son fallback d'action. Les identitÃ©s C sont scoped Ã  l'Engine.

Le contrat C expose enregistrement, retrait, capture possÃ©dÃ©e, mÃ©tadonnÃ©es, copie paginÃ©e des guides,
destruction et acquittement. Les captures survivent Ã  l'Engine, mais leurs confirmations pÃ©rimÃ©es
sont refusÃ©es. Les checks de version/taille, plages sans overflow et sorties nulles sur Ã©chec
suivent les autres contrats ABI. Le prÃ©fixe court de `BtsMotionPlanActionInfo` reste utilisable.
Son encodeur est partagÃ© entre les dÃ©parts de plan et les actions actives, sans divergence de format.

CÃ´tÃ© Java, `engine.actions().register(target, identity, policy)` configure l'exÃ©cution externe.
`agent.pendingAction()` retourne un snapshot entiÃ¨rement Java et dÃ©truit sa capture C temporaire,
mÃªme en cas d'erreur de dÃ©codage. Les guides sont transfÃ©rÃ©s en bloc, sans un downcall par point.
`agent.completeAction(request, outcome)` garde les identitÃ©s natives et refuse aussi une demande
appartenant Ã  un autre objet agent/Engine Java. Le codec d'enveloppe est commun Ã  MotionPlan et aux
demandes actives ; aucun lissage, timer de navigation ou dÃ©cision d'atterrissage n'est ajoutÃ© Ã  Java.

L'hÃ´te doit reconnaÃ®tre une demande rÃ©pÃ©tÃ©e par son `executionId`, et ne dÃ©marrer son action physique
qu'une fois. Il acquitte uniquement aprÃ¨s avoir observÃ© la rÃ©ussite ou l'Ã©chec physique, jamais
immÃ©diatement Ã  la capture. L'update suivante apporte l'Ã©tat rÃ©cent utilisÃ© par le natif. L'actuation
Minecraft doit employer les touches du jeu ; les dÃ©placements instantanÃ©s des tests sont des
observations simulÃ©es, pas une implÃ©mentation proposÃ©e pour le jeu.

CoÃ»t : capture O(G) pour G guides et mÃ©tadonnÃ©es, copie paginÃ©e O(nombre de points demandÃ©s),
acquittement moyen O(1). Aucune gÃ©omÃ©trie de corridor ni courbe n'est dupliquÃ©e par cette interface.
L'appelant C possÃ¨de la durÃ©e de vie de ses captures et doit les dÃ©truire ; ce contrat ne remplace
pas le ledger mÃ©moire global restant. Ce lot ne revendique ni gain mesurÃ© de vitesse ni paritÃ©
Mercuna, et ne termine pas la migration du suivi Minecraft.

Validation du lot : **52/52 tests natifs**, Memcheck sans erreur ni fuite, signatures et layouts
C/Java vÃ©rifiÃ©s, suites Java contre les bibliothÃ¨ques Linux et Windows, contrats/format/Javadoc
Java verts. Les scÃ©narios couvrent les deux links Ground successifs, les transitions guidÃ©es,
la prioritÃ© d'une registration de transition sur son fallback, les captures conservÃ©es aprÃ¨s
destruction de l'Engine, les doubles confirmations, les mauvaises requÃªtes et l'appartenance
Java Ã  un autre agent/Engine. Les six unitÃ©s natives modifiÃ©es passent Clang 22.
Minecraft : tests navigation et compilation Fabric verts ; aucune validation en jeu dans ce lot.
Preuves : `build/action-abi-tests-final.log`, `build/action-abi-valgrind.log`,
`build/action-abi-tidy-release.log`, `build/action-abi-java-native-release.log`,
`build/action-abi-java-windows.log`, `build/action-abi-java-quality-release.log`,
`build/action-abi-windows-build.log`, `build/action-abi-windows-layout.log`,
`build/action-abi-minecraft-check.log`.

Les huit sources d'outils du manifeste
`tools/profiling/analysis-tools.lock` sont prÃ©sentes dans `tools/profiling/.cache/sources`.
Clang-tidy, perf, Valgrind, heaptrack et Hotspot ont Ã©tÃ© localisÃ©s dans WSL. La rÃ©cupÃ©ration des
sources de Tracy, Bloaty, Samply, IWYU et Google Benchmark ne vaut pas validation de leur compilation,
de leur intÃ©gration ni de leur utilisation effective. Le passage Ã  une stratÃ©gie optimisÃ©e reste
conditionnÃ© aux preuves fonctionnelles et aux mesures dÃ©crites plus haut.


### Migration physique en cours â€” World, 5 septembre 2026

Premier lot : les 20 fichiers de gÃ©omÃ©trie d'entrÃ©e et de primitives spatiales sont dÃ©placÃ©s dans
`world/geometry` et `world/spatial`, symÃ©triquement dans les headers publics, privÃ©s et les sources.
Les consommateurs C++, tests, benchmark Engine et laboratoire utilisent les nouveaux includes ;
aucun header de compatibilitÃ© n'est ajoutÃ©. Les algorithmes, identitÃ©s C++ et contrats C/Java ne
changent pas. Il s'agit d'une migration de propriÃ©tÃ© physique, pas d'une optimisation mesurÃ©e.

Le registre CMake dÃ©clare dÃ©sormais des chemins de packages complets. Son validateur rÃ©sout le
propriÃ©taire par ancÃªtre dÃ©clarÃ©, contrÃ´le les nouvelles racines et vÃ©rifie aussi les includes entre
guillemets. Des configurations de rÃ©gression isolÃ©es prouvent le rejet d'un package inconnu, d'une
mauvaise cible de compilation, d'une dÃ©pendance inverse et d'une fuite de header privÃ©, avec et sans
guillemets. Les headers parapluies publics sont des exceptions nommÃ©es, pas une exemption gÃ©nÃ©rale.
Le reste de la migration vers cinq pipelines et le budget mÃ©moire global restent ouverts.

Validation de ce lot : suites natives complÃ¨te 53/53 et minimale 49/49 ; DLL Windows reconstruite ;
suite Java 25 et deux tests d'intÃ©gration Minecraft rÃ©ussis ; consommateur C++ du SDK installÃ©
compilÃ© et exÃ©cutÃ© sans headers internes. La variante minimale a rÃ©vÃ©lÃ© des helpers Engine/ABI
Ground compilÃ©s Ã  tort sans ce backend : ils sont maintenant conditionnÃ©s avec leurs consommateurs.
Les tests ABI Ã  allocations courtes partagent une copie de prÃ©fixe bornÃ©e, sans agrandir les
allocations testÃ©es. Memcheck ne relÃ¨ve aucune erreur ni fuite sur ces trois tests.

Preuves locales : `build/world-package-final-tests.log`, `build/world-package-minimal-tests.log`,
`build/world-package-java.log`, `build/world-package-consumer.log` et
`build/world-package-minecraft-final.log`. Ce dernier confirme Ã©galement que la modification du
contenu de la DLL, au mÃªme chemin, invalide maintenant le rÃ©sultat Gradle du test natif.
Clang vÃ©rifie les unitÃ©s dÃ©placÃ©es et les variantes avec/sans Ground ; les tests ABI ont une
suppression locale documentÃ©e pour la copie C standard, dont les tailles source/destination sont
contrÃ´lÃ©es. Cette validation ciblÃ©e ne constitue ni un audit Clang de tout le dÃ©pÃ´t ni une preuve
de gain de performances.

### Plafond de cache partagÃ© â€” 6 septembre 2026

Le rÃ©glage existant `runtime.engine.maximumCachedPathBytes` borne maintenant la somme des payloads
de chemins retenus par toutes les rÃ©gions d'un mÃªme Engine. Sa valeur par dÃ©faut reste 8 Mio ;
zÃ©ro dÃ©sactive la rÃ©tention. Le nombre maximal d'entrÃ©es reste rÃ©gional. Cette modification de
sÃ©mantique est rÃ©percutÃ©e dans le schÃ©ma, C++, C et Java sans changer la disposition de l'ABI.

HypothÃ¨se adoptÃ©e : le streaming ne doit pas multiplier implicitement le plafond de cache par le
nombre de rÃ©gions. Un compteur partagÃ© et une liste des providers non vides sont protÃ©gÃ©s par le
mÃªme verrou que les caches. Chaque accÃ¨s promeut son provider ; sous pression, on retire l'entrÃ©e
la plus ancienne du provider le moins rÃ©cemment utilisÃ©. Il s'agit d'un LRU par groupe, **pas**
d'un LRU global exact des entrÃ©es. Recherche O(entrÃ©es locales), promotion O(1), Ã©viction O(entrÃ©es
retirÃ©es). Le calcul du chemin reste hors verrou ; les copies de rÃ©sultats sont encore sous verrou.
Une rÃ©gion invalidÃ©e ou dÃ©truite restitue sa charge. Deux Engines ont des enveloppes indÃ©pendantes.
L'Ã©chec d'allocation d'une admission facultative ne supprime pas le rÃ©sultat dÃ©jÃ  calculÃ©.

Invariant : somme des charges retenues <= plafond, y compris lors d'admissions concurrentes.
Les capacitÃ©s des buffers et les snapshots de corridor sont comptÃ©s conservativement ; le partage
de certains snapshots peut donc Ãªtre surcomptÃ©. **Ce n'est toujours pas un budget mÃ©moire global** :
navmeshes/providers, mÃ©tadonnÃ©es de l'allocateur, copie temporaire d'admission, jobs et plans appartenant
aux appelants ne sont pas inclus. Les rÃ©sultats Ã©vincÃ©s restent disponibles chez leurs propriÃ©taires.

Mesure reproductible dans `managed-cache` : 16 providers, un chemin identique demandÃ© Ã  chacun,
plafond de deux entrÃ©es Ã©quivalentes. Anciennes enveloppes indÃ©pendantes : **17 152 octets** ;
enveloppe partagÃ©e : **2 144 octets**, soit **âˆ’87,5 % de payload retenu sur cette scÃ¨ne synthÃ©tique**.
Les chemins vÃ©rifiÃ©s ne changent pas. Ce n'est ni une rÃ©duction de RSS mesurÃ©e ni un gain de vitesse :
la contrepartie est davantage de misses sur les rÃ©gions Ã©vincÃ©es et un verrou de cache commun.

Validation : 53/53 tests natifs, 30 passages consÃ©cutifs du test concurrent, tests de suppression
de rÃ©gions et d'isolation entre Engines, suites Java 25 Linux et Windows/MSVC contre l'ABI rÃ©elle
avec 16 rÃ©gions Volume. Les deux tests d'intÃ©gration Minecraft passent contre la DLL reconstruite ;
ils simulent les observations du joueur et ne certifient pas la fluiditÃ© en jeu.
Memcheck ne relÃ¨ve aucune erreur ni fuite sur le cache et sur le cycle de vie Engine. Clang 22
passe sur les quatre unitÃ©s modifiÃ©es contrÃ´lÃ©es. Helgrind reste **non vert** : ses cinq contextes
signalÃ©s concernent les accÃ¨s internes de `std::barrier` dans le harnais ; ce rÃ©sultat n'est pas
prÃ©sentÃ© comme une certification d'absence de races. Aucune suppression ajoutÃ©e au kernel.

Preuves locales : `build/shared-cache-tests-final.log`, `build/shared-cache-repeat.log`,
`build/shared-cache-memcheck.log`, `build/shared-cache-engine-memcheck.log`,
`build/shared-cache-helgrind.log`, `build/shared-cache-lint.log`, `build/shared-cache-java.log`,
`build/shared-cache-java-windows.log`, `build/shared-cache-windows.log` et
`build/shared-cache-minecraft.log`.
Le gÃ©nÃ©rateur de configuration conserve Ã©galement les fichiers et dates inchangÃ©s : une correction
de description ne doit plus dÃ©clencher une reconstruction de tous les consommateurs des constantes.

### ContinuitÃ© Ground entre snapshots â€” 6 septembre 2026

DÃ©faut reproduit : le contrÃ´leur ralentissait Ã  chaque fin de segment et le service rendait une
commande vide pendant son changement de segment. Une frontiÃ¨re de stockage devenait donc un arrÃªt,
mÃªme sans action physique. `provider-link-motion` Ã©choue avant correction sur la continuitÃ© de la
vitesse, le look-ahead traversant la frontiÃ¨re et l'arrivÃ©e finale (`continuous-seam-before.log`).

DÃ©cision : `MotionPlan::buildRoute` essaie une seule union par sÃ©quence maximale de vues Ground
contiguÃ«s, d'un mÃªme provider et sans action. Si le lissage de l'union est certifiÃ©, cette sÃ©quence
devient un segment continu ; sinon les segments locaux et leurs preuves de support sont conservÃ©s.
Les transitions physiques et les frontiÃ¨res entre providers restent explicites. Aucun nouveau
contrÃ´leur Java et aucune modification directe de la position/vitesse Minecraft ne sont ajoutÃ©s.

StratÃ©gie gÃ©omÃ©trique, documentÃ©e dans `GroundTrajectoryConstraint` :

- les arÃªtes 3D exactement partagÃ©es Ã©tablissent les voisinages ; les recouvrements entre sources
  doivent Ãªtre coplanaires avec intersection d'aire positive ou arÃªte commune de longueur positive ;
- les tests d'axes sÃ©parateurs et le clipping par demi-plans identifient ces recouvrements ; seules
  les portions d'arÃªtes intÃ©rieures sont retirÃ©es, aprÃ¨s union de leurs intervalles en double ;
- les intervalles retirÃ©s sont arrondis vers l'intÃ©rieur : on prÃ©fÃ¨re conserver trop de mur que
  supprimer une bordure. Pas d'epsilon pour raccorder un vide ou deux Ã©tages ;
- la couverture d'une corde suit le graphe de voisinage rÃ©el, puis contrÃ´le la distance aux
  frontiÃ¨res restantes et la marge verticale tenant compte des pentes ;
- les triangles identiques entre sources sont dÃ©dupliquÃ©s, pas ceux rÃ©pÃ©tÃ©s dans une source
  malformÃ©e. Les snapshots originaux restent dÃ©tenus sÃ©parÃ©ment, mÃªme aprÃ¨s destruction de l'Engine.

Ce sont des calculs gÃ©omÃ©triques en double, pas une preuve formelle de robustesse numÃ©rique pour
toutes les coordonnÃ©es flottantes. Les bandes de recouvrement partielles des tuiles rÃ©elles sont
couvertes : leur raccordement n'exige pas une Ã©galitÃ© des contours externes.

Budget : la somme des triangles d'entrÃ©e consomme `maximumCorridorTriangles` avant dÃ©duplication.
Les examens de paires sont plafonnÃ©s Ã  trois fois cette limite. Avec T triangles, C examens et
P paires acceptÃ©es, construction O(T log T + C + P log P), stockage O(T+P), corde O(T+P).
L'Ã©puisement refuse l'union facultative, jamais le chemin initial ; sa mÃ©moire est relÃ¢chÃ©e avant
de construire les segments de repli. Une seule tentative Ã©vite des ajustements rÃ©pÃ©tÃ©s sur chaque
suffixe. Ce lot amÃ©liore la continuitÃ©, **pas un gain de vitesse chiffrÃ©**.

RÃ©gressions : jonctions exactes et en T, bandes entiÃ¨res et partielles, ordre inversÃ© des sources,
coins seuls, petits vides, Ã©tages proches, budget Ã©puisÃ©, sources dupliquÃ©es et actions distinctes.
Les 18 routes du test Ground streamÃ© demandent un segment certifiÃ©, dans les deux sens, sur les axes
X/Y et des Ã©tages superposÃ©s. Java exerce le vÃ©ritable Engine streamÃ© avec les rÃ©glages Ground par
dÃ©faut, un look-ahead franchissant la tuile et un plan conservÃ© aprÃ¨s destruction de l'Engine.

Validation finale : 53/53 tests natifs ; suites Java 25 Linux et Windows/MSVC ; 2/2 tests Minecraft
contre la DLL reconstruite, sans tests ignorÃ©s. Memcheck : zÃ©ro erreur et zÃ©ro octet retenu Ã  la
sortie des tests `ground-trajectory`, `provider-link-motion` et `ground-streaming`. Clang 22 passe
sur les cinq unitÃ©s modifiÃ©es ; cela ne remplace pas un audit lint complet du dÃ©pÃ´t.
Preuves locales : `build/continuous-seam-verified-tests.log`, `build/continuous-seam-verified-lint.log`,
`build/continuous-seam-memcheck-{ground,motion,streaming}.log`, `build/continuous-seam-java.log`,
`build/continuous-seam-java-windows.log` et `build/continuous-seam-minecraft.log`.

Limites ouvertes : unions non certifiables (notamment certains raccords non coplanaires), frontiÃ¨res
inter-providers et repli discret peuvent encore produire une rupture. La fluiditÃ© rÃ©elle du joueur
et de la camÃ©ra n'est pas dÃ©montrÃ©e par les observations simulÃ©es des tests. Les trajectoires
Surface/Volume, la migration restante et le budget mÃ©moire global restent Ã  traiter. Disposition
C ABI inchangÃ©e ; Java expose le plan et toutes ses sources sans rÃ©implÃ©menter le kernel.

### Migration physique Motion â€” 6 septembre 2026

Les trajectoires et le suivi ne sont plus rangÃ©s dans le moteur de recherche ; les contrÃ´leurs,
profils, actions et modÃ¨les physiques ne sont plus noyÃ©s dans le lifecycle runtime. Les 45 fichiers
concernÃ©s (publics, privÃ©s et implÃ©mentations) vivent maintenant sous `motion/` : `trajectory`,
`following`, `control`, `agent`, `actions`, `models` et `avoidance`. `bts_motion` est un vrai module
compilÃ©, dÃ©pendant des contrats infÃ©rieurs Foundation/World/Planning/Providers. Runtime, Engine et
les adaptateurs le consomment ; Planning et les providers ne peuvent pas remonter vers Motion.
L'avoidance garde ses deux cibles optionnelles, sous ce mÃªme package physique, sans devenir une
dÃ©pendance obligatoire du contrÃ´leur.

HypothÃ¨se adoptÃ©e : une responsabilitÃ© doit avoir le mÃªme propriÃ©taire dans l'arborescence et dans
le graphe de compilation. Ce lot change les chemins et les propriÃ©taires, pas les algorithmes, les
valeurs de configuration, le format ABI ou la logique Java. Aucun header de compatibilitÃ© n'est
ajoutÃ© ; les consommateurs C++ utilisent directement les nouveaux chemins. Les notices du backend
avoidance sont conservÃ©es et leurs rÃ©fÃ©rences de chemin mises Ã  jour.

Le validateur interdit Ã©galement de rÃ©introduire les anciens chemins de mouvement sous les parents
`navigation/pathfinding` et `navigation/runtime` encore existants. Les tests d'architecture exercent
ce rejet et une dÃ©pendance ascendante interdite vers Motion. Le consommateur installÃ© World est
Ã©tendu en un seul `native/tests/cmake/sdk_consumer` : World, contrÃ´leur, plan, actions, modÃ¨les et,
si activÃ©e, avoidance ; aucun include source/interne ajoutÃ© Ã  ce projet externe.

Le garde-fou des constantes parcourt dÃ©sormais toute l'API publique au lieu du seul ancien dossier
`navigation`. Les 40 entrÃ©es dÃ©placÃ©es restent suivies. Les 17 candidats supplÃ©mentaires dÃ©couverts
Ã  la racine sont des initialisations d'en-tÃªtes/version, de compteurs vides ou de descripteurs C/plugin,
pas de nouveaux rÃ©glages comportementaux. Les valeurs gÃ©nÃ©rÃ©es restent contrÃ´lÃ©es par leur schÃ©ma.
Cette migration ne dÃ©montre aucun gain de performance ; elle rend les responsabilitÃ©s vÃ©rifiables.
Le dÃ©placement physique de Planning/Engine et des autres responsabilitÃ©s restantes n'est pas terminÃ©.

Validation : 53/53 tests natifs complets et 49/49 sans Ground/avoidance ; Clang 22 sur les 21 unitÃ©s
de mouvement dÃ©placÃ©es ; suites Java 25 Linux et Windows/MSVC ; 2/2 tests d'intÃ©gration Minecraft
sur la DLL reconstruite. Le mÃªme consommateur C++ externe compile et s'exÃ©cute contre les deux SDK
fraÃ®chement installÃ©s, complet et minimal. La comparaison des 45 fichiers dÃ©placÃ©s ne trouve aucun
changement hors includes et espaces de formatage. Les constantes restent identiques.
Preuves locales : `build/motion-package-tests-final.log`, `build/motion-package-minimal-tests.log`,
`build/motion-package-lint.log`, `build/motion-package-java.log`, `build/motion-package-java-windows.log`,
`build/motion-package-minecraft.log`, `build/motion-package-consumer.log` et
`build/motion-package-minimal-consumer.log`. Les erreurs de l'audit numÃ©rique du premier passage
ont conduit Ã  Ã©tendre son pÃ©rimÃ¨tre, pas Ã  retirer du baseline les politiques dÃ©placÃ©es.

### Capture Ground bornÃ©e et partagÃ©e â€” 6 septembre 2026

**DÃ©cision : adopter.** Les niveaux crÃ©Ã©s par `buildGroundLod` retiennent dÃ©sormais une seule
capture immuable. Pour L niveaux et T triangles, le payload source retenu passe de
`L * T * sizeof(Triangle)` Ã  `T * sizeof(Triangle)` ; les navmeshes restent propres Ã  chaque LOD.
Une synchronisation remplace la capture du seul niveau concernÃ©. Les captures prÃ©cÃ©dentes
restent vivantes tant qu'un autre niveau les utilise.

La politique existante `maximumInputTriangles` s'applique avant la partition, dÃ¨s la capture.
Les triangles finis comptent mÃªme hors des bounds ; les non-finis sont ignorÃ©s comme auparavant
par le provider C++. L'ABI C conserve son rejet des triangles non-finis et refuse les comptes
trop grands **avant** conversion, sans inspecter leurs Ã©lÃ©ments. Les paramÃ¨tres et pointeurs
sont validÃ©s d'abord. Un lot LOD applique la plus petite limite demandÃ©e avant publication.
Un refus de capture ne remplace pas une rÃ©gion existante.

CoÃ»t : deux passages O(T) sur une source contiguÃ«, un passage sur un provider Ã  callbacks,
O(min(T, budget)) Ã©lÃ©ments temporaires. Le callback ne permet pas d'interrompre son producteur :
le temps d'Ã©numÃ©ration cÃ´tÃ© hÃ´te n'est donc pas plafonnÃ©. Ce changement ne constitue pas un
budget mÃ©moire global et ne plafonne ni RSS, ni scratch de build, ni buffers Java/C appelants.

ScÃ¨ne `engine_ground_memory_tests` : huit LOD d'un sol de 32 Ã— 32 cellules, 2 048 triangles,
72 polygones cumulÃ©s avant/aprÃ¨s (kernel de rÃ©fÃ©rence `2fe951b`). Le payload source retenu passe de 589 824 Ã  73 728 octets
(âˆ’87,5 %). Massif mesure un pic de heap de 4 883 335 puis 4 565 556 octets (âˆ’6,51 %).
Les petits cas de validation ajoutÃ©s aprÃ¨s la baseline s'exÃ©cutent aprÃ¨s suppression des huit
LOD ; cette mesure reste une observation de cette scÃ¨ne, pas un seuil CI ni un gain de latence.
Les logs/profils locaux portent le prÃ©fixe `build/engine-geometry-`.

RÃ©gressions : captures contiguÃ«s et callbacks, non-finis, paramÃ¨tres invalides avant capture,
refus de synchronisation sans perte du provider existant, refus du lot LOD avant publication,
retrait indÃ©pendant des niveaux, dÃ©passement et pointeur nul dans l'ABI C. Le partage physique
est Ã©tabli par l'ownership du code et le profil mÃ©moire ; le test fonctionnel ne compte pas
les allocations internes. Le budget global de toutes les reprÃ©sentations reste Ã  rÃ©aliser.

Validation du lot : 54 tests natifs complets, 49 sans Ground/avoidance, bindings Java 25 Linux
et Windows, deux tests d'intÃ©gration Minecraft sans skip, Memcheck Ground/C sans erreur ni fuite.
Le linter strict des fichiers modifiÃ©s passe aprÃ¨s ajout des dÃ©pendances directes manquantes.
Ces contrÃ´les ne constituent pas un test de fluiditÃ© en jeu. Le pic Massif est bien situÃ© dans
la construction LOD avant/aprÃ¨s ; son plus gros poste restant est la rÃ©serve anticipÃ©e des
candidats de traversal, Ã  traiter sÃ©parÃ©ment sans modifier leur sÃ©lection.

### Stockage des liens proportionnel au rÃ©sultat â€” 6 septembre 2026

**DÃ©cision : adopter pour la mÃ©moire ; aucun gain CPU revendiquÃ©.** Le profil Massif du lot
prÃ©cÃ©dent montrait une rÃ©serve de 65 536 candidats mÃªme sur un sol sans saut. Les six tableaux
coordonnÃ©s (extrÃ©mitÃ©s, rayon, flags, aire, direction, identifiant) consommaient 36 octets par
slot : 2 359 296 octets rÃ©servÃ©s sans rÃ©sultat utile. La gÃ©nÃ©ration augmente maintenant leur
capacitÃ© gÃ©omÃ©triquement, uniquement lorsqu'un candidat entre dans le rÃ©servoir, sans demander
plus que sa limite. Aucun rayon, test de collision, hash ou choix de remplacement ne change.
Pour n candidats retenus : O(n) stockage, O(1) insertion amortie, O(log n) agrandissements ; zÃ©ro
tableau de liens pour n=0. Les anciennes allocations peuvent coexister briÃ¨vement avec les
nouvelles pendant un agrandissement : ce n'est pas un plafond global d'allocateur.

La sÃ©lection connaÃ®t dÃ©jÃ  sa taille finale aprÃ¨s projection, regroupement et tri. Son buffer
de sortie est donc rÃ©servÃ© exactement Ã  cette taille, aprÃ¨s ces Ã©tapes, au lieu de rÃ©server
`maximumGeneratedLinks` dÃ¨s l'entrÃ©e. Les diagnostics de rejet restent disponibles.

Preuves sur le kernel de rÃ©fÃ©rence `22b60d2` et le patch de ce lot :

- test mÃ©moire ajoutÃ© puis exÃ©cutÃ© avant correction : Ã©chec attendu sur les capacitÃ©s ;
- 25 cas (plat, marche, trou, escaliers, plafond bas Ã— limites 0/1/3/17/65 536), comparaisons
  avant/aprÃ¨s identiques de l'empreinte de **tous** les tableaux de candidats ;
- contrÃ´le CI des capacitÃ©s de chacun des six tableaux, rÃ©pÃ©tabilitÃ© et sortie vide ;
- 55/55 tests natifs, 54/54 scÃ©narios Ground ; Memcheck du nouveau test sans erreur ni fuite ;
- scÃ¨ne huit LOD, 2 048 triangles : pic heap Massif **4 565 556 â†’ 2 206 260 octets (âˆ’51,68 %)**,
  avec les mÃªmes 72 polygones cumulÃ©s. Ce rÃ©sultat n'est ni du RSS ni un plafond gÃ©nÃ©ral.

Flamegraphs CPU, cinq rÃ©pÃ©titions chacun, dans `build/profiling/runs/` :
`20260906T013433Z-22b60d22d896` avant et `20260906T013928Z-22b60d22d896` aprÃ¨s (patch non
committÃ© lors de la mesure). Les sorties non temporelles sont identiques : 294 liens sur le
slalom, 2 003 sur le stress, 94 sur les 250 000 triangles, chemin de 771 points et checksum
9 030 000. MÃ©dianes de build sous profiler : slalom 25,52 â†’ 24,94 ms, stress 53,65 â†’ 54,34 ms,
250k 128,46 â†’ 130,11 ms. Les plages se recouvrent ; cette sÃ©rie ne prouve pas une accÃ©lÃ©ration.
La cible <20 ms reste non atteinte. Logs complÃ©mentaires : `build/traversal-memory-*`.
Le build MSVC, les bindings Java 25 Windows et les deux tests d'intÃ©gration Minecraft passent
Ã©galement sur la DLL reconstruite. Aucun contrat ABI ou algorithme cÃ´tÃ© Java n'a Ã©tÃ© ajoutÃ©.

### Migration physique Planning et Engine â€” 6 septembre 2026

Les 81 fichiers des frontiÃ¨res existantes sont dÃ©placÃ©s sans changer leurs algorithmes :

- `planning/core`, `planning/search`, `planning/queries`, `planning/dynamic`,
  `planning/post_processing`, `planning/semantic`, `planning/tactical` ;
- `engine/` pour la faÃ§ade, sa configuration, son Ã©tat privÃ©, les builds Ground et les providers
  gÃ©rÃ©s. Le contrat compilÃ© des requÃªtes rejoint `planning/queries`.

Les targets `bts_planning` et `bts_engine` possÃ¨dent ces arborescences. Leurs dÃ©pendances compilÃ©es
restent inchangÃ©es, sans nouvel accÃ¨s ascendant. Le validateur refuse les anciens fichiers sous
`navigation/{engine,pathfinding,planning,semantic,tactical}` ; aucun forwarding header n'est
conservÃ©. Tous les includes consommateurs, manifests, contrÃ´les de documentation et rÃ©fÃ©rences
du registre de valeurs sont migrÃ©s. La dette sÃ©mantique SEM-001 reste ouverte : dÃ©placer son enum
ne le rend pas extensible.

Le consommateur SDK installÃ© utilise maintenant directement le header Engine et crÃ©e/dÃ©truit
un agent, en plus de ses contrats World/Motion. Les fixtures nÃ©gatives vÃ©rifient les anciens
emplacements et interdisent une dÃ©pendance World â†’ Planning/Engine. Les signatures, namespaces
C++, layouts C et packages Java ne changent pas ; seuls les chemins d'include C++ changent.

Cette Ã©tape ne termine pas toute la migration des responsabilitÃ©s : `navigation/runtime`,
les registres et l'observabilitÃ© doivent encore Ãªtre distribuÃ©s dans les pipelines propriÃ©taires,
et les dÃ©pendances actuelles providers â†’ planning ne prouvent pas encore le flux cible strict.
Les snapshots, rÃ©gions et policies conservent leurs propriÃ©taires runtime actuels ; aucun coÃ»t
mÃ©moire ou gain CPU n'est revendiquÃ© pour ce dÃ©placement physique.

Validation : 55/55 tests natifs complets, 49/49 minimaux, consommateurs des SDK installÃ©s complet
et minimal, build MSVC, Java 25 Linux/Windows et deux tests Minecraft sans skip. Le linter strict
a analysÃ© les 40 unitÃ©s C++ dÃ©placÃ©es : quatre implÃ©mentations de recherche incluent dÃ©sormais
leur dÃ©claration commune, et six annotations de complÃ©tude d'interface restent attachÃ©es Ã  leur
include aprÃ¨s tri. Aucun warning utilisateur ne reste dans ce lot. Le registre conserve ses
109 entrÃ©es numÃ©riques, avec neuf chemins dÃ©placÃ©s et aucun nouveau dÃ©faut acceptÃ©.
Logs de preuve : `build/planning-engine-*`. La comparaison des fichiers dÃ©placÃ©s avant/aprÃ¨s,
hors includes et espaces, a confirmÃ© l'absence de changement algorithmique avant ces correctifs
d'include. Cette validation ne clÃ´ture ni SEM-001 ni le budget mÃ©moire global.

### MotionPlan Volume raccordÃ© Ã  l'Engine â€” 6 septembre 2026

Le provider Volume fournit dÃ©sormais une contrainte gÃ©omÃ©trique possÃ©dÃ©e par le plan, capturÃ©e sur
un snapshot COW dont l'identitÃ© et la rÃ©vision doivent correspondre Ã  la route. Le dÃ©corateur de
cache transmet ce contrat ; le service l'utilise pour prÃ©parer les courbes avant publication.
Le contrat gÃ©omÃ©trique commun appartient Ã  `world/geometry`, sans dÃ©pendance provider â†’ Motion.
Surface peut fournir le mÃªme contrat, mais son oracle natif reste Ã  implÃ©menter : aucun statut
continu n'est inventÃ© en son absence. Les actions et transitions restent des segments distincts.

Le contrÃ´le Volume utilise la distance exacte aux boÃ®tes de voxels occupÃ©s et aux limites du volume.
Cette distance est 1-Lipschitz : avancer de moins de `distance - rayon` prouve le dÃ©gagement de tout
le segment balayÃ©. La demi-marge conserve une rÃ©serve numÃ©rique ; le budget de requÃªte spatiale
borne les itÃ©rations, avec rejet conservateur Ã  Ã©puisement. Cela Ã©vite de confondre dÃ©gagement au
centre d'un voxel et dÃ©gagement Ã  la position rÃ©elle. MÃ©moire auxiliaire O(1), hors snapshot/cache
de distance conservÃ©s ; aucune nouvelle reconstruction ni recherche de chemin dans ce contrÃ´le.

Volume utilise le rayon physique demandÃ© plus la marge de fitting. Ground conserve sa marge
supplÃ©mentaire, son gabarit Ã©tant dÃ©jÃ  intÃ©grÃ© au mesh. Look-ahead et admission d'atterrissage
utilisent ce mÃªme rayon. Les atterrissages Ground de rayon supplÃ©mentaire nul restent autorisÃ©s
sur les bords appartenant au corridor. L'ABI 1.24/Java ajoute `CERTIFIED_PROVIDER`, sans changement
de layout ; les getters existants exposent courbe, domaine, identitÃ©, rÃ©vision et rÃ©sultat du fitter.

Les rÃ©gressions `volume-motion` couvrent coins, limites, rayon physique, mauvais domaine, rÃ©visions
contradictoires/pÃ©rimÃ©es, mutation COW et destruction des propriÃ©taires. Le benchmark Engine exige
dÃ©sormais dix plans Volume continus, et non dix seules routes discrÃ¨tes. Pas de gain CPU revendiquÃ©
pour ce travail supplÃ©mentaire de certification ; le suivi Surface, la preuve en jeu et le budget
mÃ©moire global restent ouverts.

Validation du lot Volume : **56/56 tests natifs complets**, **50/50 minimaux**, Java 25 Linux et
Windows contre les bibliothÃ¨ques rÃ©elles, build MSVC et deux intÃ©grations Minecraft sans skip.
Clang strict passe sur les sept unitÃ©s de production touchÃ©es et le benchmark ; Memcheck du
scÃ©nario Volume retourne zÃ©ro erreur et zÃ©ro octet conservÃ© en sortie. Baseline numÃ©rique :
109 entrÃ©es inchangÃ©es. Logs : `build/volume-motion-*`.

Mesure de contrÃ´le, pas optimisation revendiquÃ©e : le benchmark Engine liÃ© au kernel minimal
Release (GCC 13, pilote compilÃ© `-O3`) produit dix courbes certifiÃ©es sur 37 unitÃ©s de volume libre
en 3,77â€“4,39 ms/navigation selon cinq exÃ©cutions, mÃ©diane des moyennes 4,24 ms. Capture, recherche
et prÃ©paration MotionPlan sont incluses ; le build initial est mesurÃ© sÃ©parÃ©ment. Les cinq runs
conservent `svo_certified_queries=10` et `svo_route_checksum=30`. Ce cas ne mesure ni des millions
de triangles, ni une scÃ¨ne dense, ni la fluiditÃ© rÃ©elle ; il ne prouve pas l'objectif global <20 ms.

### SÃ©quence produit

1. Corriger le raccordement Ground streamÃ© encore divergent du build monolithique.
2. Introduire `TrajectoryConstraint` et valider les courbes Ground contre leur corridor.
3. CrÃ©er `MotionPlan` avec spans continus et transitions explicites, puis l'exposer en C++/C ABI/Java.
4. Faire possÃ©der automatiquement le plan par Engine et supprimer le lissage gÃ©nÃ©rique de Minecraft.
5. Ajouter progression en longueur d'arc, look-ahead temporel et validation d'atterrissage.
6. ImplÃ©menter le corridor-ribbon et les vues sÃ©mantiques de debug.
7. Migrer physiquement les modules vers les cinq packages, une frontiÃ¨re et un commit Ã  la fois.
8. Reprendre les flamegraphs et optimiser chaque pipeline jusqu'aux budgets mesurÃ©s.

### Reconstruction Surface sur son support â€” 6 septembre 2026

L'ancien trajet `dÃ©part â†’ centres des triangles â†’ arrivÃ©e` coupait les plis en espace libre et
laissait `Path.length` Ã  zÃ©ro. Le provider reconstruit dÃ©sormais le chemin dans le corridor choisi :
triangles dÃ©pliÃ©s par isomÃ©trie autour de leurs arÃªtes communes, funnel dans ce plan, puis remontÃ©e
en 3D de **chaque** franchissement de portail. Deux croisements successifs sont dans un mÃªme triangle
convexe : leur segment reste sur ce support. La proximitÃ© seule ne permet pas d'effacer un pli.
Les sommets soudÃ©s utilisent une position canonique commune, et l'ordre des voisins/ex aequo de
recherche est stable. Les arÃªtes stockent leur indice local, pas deux nouvelles positions 3D.

Cette reconstruction est intrinsÃ¨que au provider, pas un lissage Java ou un raccourci 3D gÃ©nÃ©rique.
Elle amÃ©liore la route **dans la bande choisie** ; la sÃ©lection A* par centres ne prouve toujours pas
le plus court chemin gÃ©odÃ©sique global. Le gabarit positif et le MotionPlan continu Surface restent
ouverts : les triangles capturÃ©s sont une preuve de support, pas un certificat de collision du corps.

La route possÃ¨de un snapshot immuable de ses seules cellules sÃ©lectionnÃ©es, accessible par les
getters de corridors C/Java existants, sans nouveau layout ABI. MÃ©moire de sortie O(corridor) ; la
recherche conserve O(patches + arÃªtes) de scratch. Les reprises du funnel ont un plafond de travail
indÃ©pendant rÃ©utilisant `maximumExpandedNodes`. Annulation/deadline couvrent aussi reconstruction,
remontÃ©e et capture ; un Ã©chec ne publie pas une route tronquÃ©e.

RÃ©gressions : sol-mur-plafond (longueur intrinsÃ¨que `sqrt(26)`), changement rigide d'axes, virage
concave dans les deux sens, pli infÃ©rieur Ã  l'ancien seuil de dÃ©doublonnage, soudure et captures
survivant aux changements/destructions du provider. Le test Java traverse l'Engine et l'ABI rÃ©elle.
Le benchmark Surface vÃ©rifie dÃ©sormais longueur et corridors conservÃ©s, pas seulement le succÃ¨s :
50/50 requÃªtes sur 8 192 triangles, erreur maximale de longueur observÃ©e 0,0000611 unitÃ©. Aucun gain
CPU n'est revendiquÃ© Ã  partir de cette exÃ©cution Debug ni face Ã  l'ancienne baseline Release.
DÃ©cision : adopter la reconstruction sur support ; ne pas annoncer le suivi Surface complet.

Validation : 56/56 tests natifs complets, 50/50 minimaux ; Java 25 Linux/Windows et deux tests
d'intÃ©gration Minecraft sans skip. Clang strict passe les six unitÃ©s Surface/benchmark modifiÃ©es ;
Memcheck retourne zÃ©ro erreur et zÃ©ro octet retenu en sortie. Logs : `build/surface-corridor-*`.
Le lanceur de benchmarks sauvegardÃ©s rÃ©utilise maintenant le mÃªme validateur que CTest : l'ancien
contrÃ´le de seules clÃ©s ne savait ni lire ni faire respecter les seuils `<=`, `>=` et `==`.

### Enveloppe locale du fitter commun â€” 6 septembre 2026

Une droite de rayon 0,01 dans une bande de demi-largeur 0,02 Ã©tait rejetÃ©e si la dÃ©viation maximale
configurÃ©e valait 0,25 : le fitter ajoutait ce maximum Ã  chaque contrÃ´le, mÃªme avec une courbe droite.
La rÃ©gression a Ã©chouÃ© avant correction (`build/curve-envelope-before-test.log`). Chaque subdivision
utilise maintenant la distance maximale de ses contrÃ´les BÃ©zier au segment. Une capsule Ã©tant convexe,
contenir ces contrÃ´les contient leur enveloppe convexe et donc toute la portion cubique, y compris les
excursions opposÃ©es d'un S. Le rayon physique/inset reste ajoutÃ© ; l'inflation positive est arrondie
vers l'extÃ©rieur. Le plafond de dÃ©viation reste un critÃ¨re de subdivision, pas une marge imposÃ©e.

Le contrÃ´le intervient directement Ã  la feuille de subdivision : pas de stockage supplÃ©mentaire par
Ã©chantillon ni de seconde passe de collision. Rejet, budget d'Ã©chantillons et contrÃ´le de rÃ©vision
restent explicites ; aucune courbe partiellement validÃ©e n'est publiÃ©e. Les tests opposent droite
Ã©troite, corps trop large, S avec deux tolÃ©rances, corridor Ground dÃ©jÃ  Ã©rodÃ© et inset demandÃ© trop grand.

L'Ã©valuation Hermite et ses dÃ©rivÃ©es sont exprimÃ©es avec `fin - dÃ©but`, en coordonnÃ©es locales.
C'est la mÃªme expression algÃ©brique, sans annulation de deux grands termes mondiaux : un axe constant
reste constant. Le test de translation Ã  un million d'unitÃ©s reproduisait des oscillations avant cette
rÃ©Ã©criture, puis vÃ©rifie 1 001 positions/tangentes. Ce n'est pas une preuve que tout jitter Minecraft
venait de lÃ , ni une certification gÃ©nÃ©rale de prÃ©cision absolue aux limites des flottants.

Ce correctif bÃ©nÃ©ficie au fitter Ground/Volume existant. Il ne fournit pas encore le gabarit/oracle
Surface orientÃ© et ne ferme ni le suivi Surface ni le budget mÃ©moire global. Pas de changement ABI.

Validation : 56/56 tests natifs, 50/50 minimaux, Java Linux/Windows, Minecraft 2/2 sans skip,
clang-tidy strict et Memcheck (zÃ©ro erreur, zÃ©ro octet retenu en sortie). Le benchmark conserve
1 455 Ã©chantillons moyens, checksum 200808, 20 plans Ground certifiÃ©s et 9 832 octets de corridor.
Les deux mesures Debug non isolÃ©es donnent respectivement 16,41 s puis 15,73 s pour 100 constructions
Volume, mais 34,93 puis 36,64 ms/plan Ground : elles ne prouvent pas un gain CPU. C'est un correctif
de qualitÃ©, pas une optimisation chronomÃ©trÃ©e revendiquÃ©e. Preuves : `build/curve-envelope-*`.

### Budget partagÃ© des donnÃ©es retenues â€” 6 septembre 2026

Le cache de requÃªtes et les captures sources Ground de l'Engine utilisent maintenant le mÃªme
registre d'admission `RetainedMemoryBudget`. Une rÃ©servation dÃ©plaÃ§able suit le propriÃ©taire du
stockage et n'est libÃ©rÃ©e qu'aprÃ¨s ses buffers. Les alias d'une capture entre plusieurs LOD ne
multiplient pas sa charge. Les rÃ©servations distinctes sont utilisables concurremment ; leurs
compteurs atomiques Ã©vitent le dÃ©passement par addition concurrente ou dÃ©bordement arithmÃ©tique.
La croissance Ã©chouÃ©e laisse la rÃ©servation existante intacte. Une admission est O(1) hors
contention ; rÃ©cupÃ©rer du cache est O(nombre d'entrÃ©es Ã©vincÃ©es).

`runtime.engine.maximumRetainedBytes` vaut par dÃ©faut 512 Mio. Le plafond plus spÃ©cifique
`maximumCachedPathBytes` reste applicable au cache. Sous pression, les entrÃ©es facultatives sont
Ã©vincÃ©es avant de refuser une capture. Les sources encore utilisÃ©es sont Ã©pinglÃ©es : remplacer
une rÃ©gion exige de pouvoir conserver l'ancien et le nouveau snapshot jusqu'Ã  publication.
Un refus conserve la rÃ©gion prÃ©cÃ©dente et expose `budgetExceeded`, avec une cause explicite.
ZÃ©ro interdit les captures Ground retenues et la mise en cache, sans interdire les providers
qui ne passent pas par ces stockages. Aucun algorithme n'est recopiÃ© dans les bindings.

L'ABI 1.25 ajoute `maximum_retained_bytes` et `retained_payload_bytes` en fin des structures C.
Les prÃ©fixes historiques restent bornÃ©s par `struct_size`. Java expose le rÃ©glage et la mesure ;
`withMaximumRetainedBytes` permet de changer le plafond sans recopier toute la configuration.
Le compteur inclut les captures en cours, pas seulement les rÃ©gions publiÃ©es ; ce n'est pas un
snapshot transactionnel de toutes les autres statistiques sous concurrence.

**Limite non rÃ©solue :** ce budget ne couvre pas les navmeshes, les jobs, les MotionPlans,
les allocations temporaires de construction/rÃ©allocation, la conversion FFI, les rÃ©sultats
appartenant aux appelants ni les mÃ©tadonnÃ©es de l'allocateur. Ce n'est ni un plafond RSS ni
la fermeture du chantier mÃ©moire global. L'admission concerne le payload retenu, pas le pic
transitoire de toutes les allocations. Aucun gain CPU n'est revendiquÃ© pour ce lot.

Les rÃ©gressions couvrent les rÃ©servations concurrentes et transfÃ©rÃ©es, la libÃ©ration du dernier
alias LOD, la compÃ©tition entre rÃ©gions, le remplacement refusÃ© sans perte de l'ancien snapshot,
l'Ã©viction du cache au profit d'un propriÃ©taire Ã©pinglÃ© et les contrats C/Java correspondants.
Les preuves de validation de ce lot sont conservÃ©es sous `build/retained-budget-*`.

Validation : 56/56 tests natifs complets, 50/50 minimaux, suites Java Linux/Windows et deux
intÃ©grations Minecraft sans skip ; lint strict des six unitÃ©s natives touchÃ©es. Memcheck donne
zÃ©ro erreur et zÃ©ro octet conservÃ© en sortie pour les scÃ©narios cache et captures Ground.
La scÃ¨ne conserve ses huit LOD, 2 048 triangles et checksum de 72 polygones ; les 73 728 octets
de triangles sources ne sont stockÃ©s qu'une fois. Le scÃ©nario cache de 16 rÃ©gions conserve
les chemins calculÃ©s sous pression (2 192 octets retenus avec le plafond de deux entrÃ©es).
Ces chiffres vÃ©rifient le contrat de rÃ©tention ; ils ne mesurent pas le pic mÃ©moire du build.

### Migration physique de l'orchestration Engine â€” 6 septembre 2026

Les 67 fichiers de runtime, Ã©vÃ©nements, diagnostics, registres et plugins quittent leurs anciens
rÃ©pertoires `navigation/*`. Ils rejoignent les sous-packages `engine/session`, `agents`, `routing`,
`scheduling`, `world`, `streaming`, `persistence`, `events`, `diagnostics`, `registry` et `plugins`.
`engine/world` possÃ¨de la publication des donnÃ©es navigables et les snapshots de requÃªte ; il ne
remplace pas `world/geometry`, propriÃ©taire de la gÃ©omÃ©trie brute. La compilation conserve ses
sous-modules runtime/registry/plugins/observability/faÃ§ade et son graphe acyclique. Les algorithmes,
types publics et formats C/Java ne sont pas modifiÃ©s par ce dÃ©placement.

Le contrÃ´le de dÃ©pendances rÃ©sout le propriÃ©taire le plus proche pour les sous-packages imbriquÃ©s.
Le fait de vivre dans `engine/` ne donne donc pas aux registres ou au runtime les dÃ©pendances de la
faÃ§ade. Les tests exercent une imbrication permise et une dÃ©pendance ascendante interdite.
Les anciens chemins sont refusÃ©s, et les deux derniers headers de redirection sont supprimÃ©s :
observateur directement dans `planning/core`, compilation des registres dans `engine/registry`.
Le marqueur de compatibilitÃ© ne permet plus de contourner les frontiÃ¨res ; un test nÃ©gatif le
vÃ©rifie. Les exemples, includes, manifestes et baseline numÃ©rique suivent les propriÃ©taires.

Cette Ã©tape ne certifie ni les trajectoires Surface Ã  gabarit positif, ni la fluiditÃ© en jeu,
ni le plafond mÃ©moire global. Elle retire la dette de classement de ces modules, sans nouvelle
abstraction d'exÃ©cution ni gain CPU annoncÃ©. Preuves de validation : `build/engine-packages-*`.

Validation : 56/56 tests natifs complets, 50/50 minimaux, 34 unitÃ©s de production au lint strict,
Java Linux/Windows, build MSVC et Minecraft 2/2 sans skip. Les 109 entrÃ©es de la baseline numÃ©rique
gardent leurs valeurs ; seuls les chemins et leur ordre changent. Un SDK minimal installÃ© dans un
prÃ©fixe neuf compile et exÃ©cute les consommateurs C/C++ et leur plugin, sans chemin `internal`
ni anciens headers de redirection. La revue du dÃ©placement ne montre aucun changement des corps
d'algorithmes : les diffÃ©rences C++ sont les includes et la suppression des redirections.

### Validation des requÃªtes Surface â€” 6 septembre 2026

La validation locale de Surface recopiait seulement une partie de `QueryOptions::valid()`.
Une rÃ©gression a reproduit six politiques invalides acceptÃ©es (recherche, traversÃ©e, post-traitement,
vitesse, hiÃ©rarchie, cinÃ©matique), ainsi qu'un callback d'heuristique voxel ignorÃ©. Surface appelle
dÃ©sormais le contrat commun, sans maintenir sa propre copie des rÃ¨gles numÃ©riques ; les callbacks
voxel non applicables sont refusÃ©s explicitement. La validation reste O(1), sans allocation.
Les demandes de rayon positif gardent un refus explicite : ce correctif ne fournit ni gabarit
Surface, ni oracle de courbe, ni algorithmes voxel/cinÃ©matiques sur triangles. Aucun changement ABI
ou gain CPU annoncÃ©. Reproduction et validations : `build/surface-policy-*`.

### Ground : ownership transactionnel et diagnostic de l'Ã©chec original

Deux dÃ©fauts ont Ã©tÃ© reproduits par injection d'un Ã©chec d'allocation C++ aprÃ¨s la crÃ©ation du
buffer navmesh sÃ©rialisÃ©. Le builder perdait ce buffer si la crÃ©ation de son propriÃ©taire levait
`std::bad_alloc`. Le streaming relanÃ§ait ensuite une construction pour expliquer l'Ã©chec : une
panne transitoire pouvait donc Ãªtre rapportÃ©e comme `status=success, message=none`.

Le buffer est dÃ©sormais dÃ©tenu par RAII avant toute allocation C++ suivante, puis transfÃ©rÃ© au
navmesh uniquement aprÃ¨s son adoption rÃ©ussie. Chaque rÃ©sultat de tuile conserve le statut,
message ou exception de sa tentative rÃ©elle ; produire le diagnostic ne reconstruit rien.
L'ancienne gÃ©nÃ©ration reste navigable si le remplacement Ã©choue. Les limites de triangles
remontent comme `budgetExceeded`, sans publication partielle. Le stockage du diagnostic est
O(nombre de tuiles + messages conservÃ©s), sans copie supplÃ©mentaire de gÃ©omÃ©trie.

La rÃ©gression `ground-build-ownership` vÃ©rifie la libÃ©ration du buffer, la conservation du chemin
et de la rÃ©vision prÃ©cÃ©dents, ainsi que le refus de budget. Sur son Ã©chec forcÃ©, le diagnostic
effectuait 16 allocations permanentes Ground Query ; il n'en provoque plus de nouvelles et la
tentative reste Ã  une seule allocation permanente. Ce compteur ne mesure ni un gain CPU normal
ni le pic mÃ©moire. Ce lot n'Ã©tend pas le budget global aux navmeshes ou aux allocations scratch.

Validation : 57/57 tests natifs avec Ground, 50/50 sans Ground, rÃ©gression d'allocation Ã©galement
compilÃ©e et exÃ©cutÃ©e avec MSVC, bindings Java Linux/Windows et
deux tests d'intÃ©gration Minecraft (positions simulÃ©es, pas une validation de physique en jeu).
Memcheck : zÃ©ro erreur et zÃ©ro octet restant sur la rÃ©gression injectÃ©e. L'option
`--soname-synonyms=somalloc=libstdc++.so*` conserve l'opÃ©rateur `new` du test ; sans cette option,
Valgrind le remplace et le test Ã©choue car la panne n'est plus injectÃ©e. Clang vÃ©rifie les trois
unitÃ©s de production modifiÃ©es ; la suppression locale documente seulement le transfert du
buffer dÃ©jÃ  adoptÃ©. Reproductions et validations : `build/ground-ownership-*`.

### Admission partagÃ©e des gÃ©nÃ©rations Ground conservÃ©es

Le registre `RetainedMemoryBudget` est dÃ©sormais un contrat Foundation commun, utilisÃ© par les
caches Engine, les sources Ground et les gÃ©nÃ©rations de navmesh. Il ne dÃ©pend pas de l'Engine.
Une gÃ©nÃ©ration possÃ¨de sa rÃ©servation jusqu'Ã  la libÃ©ration de ses buffers : un snapshot qui
garde un ancien provider vivant continue donc de consommer le budget, mÃªme aprÃ¨s remplacement
ou retrait de sa rÃ©gion.

Les octets admis incluent le stockage du provider, les donnÃ©es sÃ©rialisÃ©es adoptÃ©es par le mesh,
les tables de tuiles, les deux pools de recherche, la file ouverte et la capacitÃ© des diagnostics
de liens rejetÃ©s. Le calcul est O(nombre de tuiles du mesh), sans copie ni allocation. Les
rÃ©servations concurrentes utilisent le mÃªme registre atomique. La construction privÃ©e prÃ©cÃ¨de
l'admission ; une admission refusÃ©e dÃ©truit le candidat et ne remplace pas la gÃ©nÃ©ration publiÃ©e.
Les builds directs, remplacements, tuiles et raffinements crÃ©Ã©s par l'Engine utilisent ce contrat.
Le statut `budgetExceeded` est conservÃ© jusqu'au statut C/Java existant, sans changement de layout
ABI. Deux LODs partagent leur source, mais paient chacun leur propre reprÃ©sentation navigable.

Les tests `engine-ground-memory` couvrent le plafond exact, le remplacement refusÃ© avec maintien
de l'ancienne gÃ©nÃ©ration, la durÃ©e de vie prolongÃ©e par un second propriÃ©taire, le rollback d'un
lot LOD et le partage de source sans exemption des meshes. `JavaEngineCacheTest` vÃ©rifie aussi
l'admission d'un build direct et son statut de refus via l'ABI.

Limites restant ouvertes : l'admission n'est pas un plafond du pic de construction. Les graphes
de streaming, traces de requÃªte, rÃ©sultats, MotionPlans, tÃ¢ches, buffers temporaires et mÃ©tadonnÃ©es
d'allocateur ne sont pas encore comptÃ©s. Un provider externe enregistrÃ© directement conserve
sa propre politique mÃ©moire. L'admission baked participe dÃ©sormais Ã  l'Ã©viction des caches
facultatifs dÃ©crite ci-dessous, sans Ã©vincer les gÃ©nÃ©rations encore vivantes. Aucun gain CPU ou RSS
global n'est dÃ©duit de ce lot. Mesures et validations : `build/ground-retention-*`.

Validation de ce lot : 57/57 tests natifs complets, 50/50 sans Ground, Java Linux/Windows et
deux tests d'intÃ©gration Minecraft Ã  positions simulÃ©es. Les cinq unitÃ©s d'intÃ©gration et les
deux unitÃ©s de comptage du kernel passent Clang en warnings-as-errors. Memcheck ne dÃ©tecte ni
erreur ni octet restant sur `engine-ground-memory` et `ground-build-ownership`. La scÃ¨ne Ã 
huit LODs/2 048 triangles conserve 72 polygones : 73 728 octets de triangles partagÃ©s et
747 704 octets admis au total sur Linux x64. La calibration plane Ã  deux triangles retient
83 160 octets baked seuls et 83 288 octets avec sa capture Engine. Ce sont des octets de
payload suivi, pas des mesures RSS, et leurs valeurs dÃ©pendent de l'architecture/ABI C++.

### MotionPlan : rÃ©servations par propriÃ©taire et prioritÃ© sur les caches facultatifs

Chaque propriÃ©taire immutable de plan/segment conserve une rÃ©servation aprÃ¨s sa prÃ©paration et
avant publication. Les copies de plan et les getters C/Java partagent cette rÃ©servation. Un segment
exportÃ© garde son propre stockage admis aprÃ¨s destruction du parent, sans immobiliser les autres
segments. Le comptage inclut les capacitÃ©s privÃ©es des chemins, courbes, Ã©chantillons, tableaux
de segments/ranges/dÃ©parts et guides d'action. Les tableaux de `Path` utilisent un calcul commun
Ã  Planning, Motion et aux caches ; ce calcul ne copie pas leurs donnÃ©es.

L'admission de tous les segments est transactionnelle : si le plafond refuse un segment, les
rÃ©servations dÃ©jÃ  obtenues et les buffers privÃ©s du plan entier sont libÃ©rÃ©s. Aucun plan partiel
n'est exÃ©cutable. L'Engine propage `budgetExceeded` par les requÃªtes synchrones/asynchrones et
l'ABI existante ; la valeur explicite 9 de MotionPlanStatus signifie un refus d'admission, jamais
une courbe certifiÃ©e. Java transporte ce statut sans dÃ©pendre de l'ordre de ses enums.

Les admissions obligatoires (sources, meshes, plans) peuvent maintenant libÃ©rer les caches
facultatifs les moins rÃ©cemment utilisÃ©s. Le contrat Foundation sÃ©pare `tryReserve` atomique,
utilisable sous le verrou d'un cache, de `reserve` avec reclamation sur pression seulement.
Le registre Engine est rÃ©fÃ©rencÃ© faiblement par la politique de reclamation : aucune boucle
d'ownership ne retient un Engine dÃ©truit. Les rÃ©servations obligatoires ne sont jamais Ã©vincÃ©es.
Le coÃ»t est O(segments + guides) pour le comptage et O(entrÃ©es Ã©vincÃ©es) en cas de pression.

Les tests `motion-route` vÃ©rifient les copies, le segment exportÃ© et le rollback d'une admission
partielle. `navigation-engine` et `JavaEngineCacheTest` rÃ©servent deux entrÃ©es de cache plus un
plan calibrÃ©, puis traversent seize rÃ©gions sans modifier les rÃ©sultats ; les admissions de plans
doivent Ã©vincer le cache excÃ©dentaire. Un plafond nul rejette explicitement le plan d'une requÃªte
Volume pourtant gÃ©omÃ©triquement valide, y compris via C/Java.

Ã€ la validation initiale de ce lot, les snapshots de corridor n'Ã©taient pas encore comptÃ©s hors
cache ; leur admission partagÃ©e est traitÃ©e dans le lot suivant. Les implÃ©mentations des contraintes
retenues par un plan, la copie de route du service, les copies du suivi historique par trajectoire et les
allocations temporaires de fitting restent hors budget. Aucun plafond global RSS ni gain de temps
n'est revendiquÃ©. Reproductions et validations : `build/motion-retention-*`.

Validation : reconstruction native cohÃ©rente puis 57/57 tests complets, 50/50 sans Ground,
bindings Java Linux/Windows et deux tests d'intÃ©gration Minecraft sans test ignorÃ© (positions
simulÃ©es, pas un oracle de physique en jeu). Clang est vÃ©rifiÃ© sur les six unitÃ©s modifiÃ©es ;
la correction de visibilitÃ© de la politique de reclamation est validÃ©e sÃ©parÃ©ment dans
`motion-retention-reclamation-lint.log`. Memcheck : zÃ©ro erreur et zÃ©ro octet restant pour
`motion-route` et `navigation-engine`. Les premiers binaires intermÃ©diaires mÃ©langeaient les
layouts antÃ©rieur et nouveau du registre mÃ©moire ; la trace GDB conserve cette cause et les
validations finales utilisent la reconstruction complÃ¨te `motion-retention-clean-*`.

### Admission des corridors partagÃ©s

Les snapshots immuables conservent leur gÃ©omÃ©trie et leur adresse. Foundation fournit une admission
par identitÃ© : un registre faible rend des `shared_ptr` aliasÃ©s sur un propriÃ©taire qui possÃ¨de la
rÃ©servation et le snapshot original. Tous les chemins, vues et plans admis par un mÃªme Engine
partagent cette rÃ©servation. La derniÃ¨re rÃ©fÃ©rence admise libÃ¨re les octets et retire l'entrÃ©e du
registre, mÃªme aprÃ¨s destruction du cache ou de l'Engine. Les rÃ©fÃ©rences originales dÃ©tenues par
un fournisseur externe ne sont pas une promesse de comptabilitÃ© du RSS de ce fournisseur.

Le coÃ»t est O(1) moyen par snapshot dans le registre et O(spans) pour l'admission d'un chemin,
sans copie des sommets/triangles. Le plafond global compte une fois les capacitÃ©s du snapshot et
le payload fixe de son propriÃ©taire/entrÃ©e ; les buckets et mÃ©tadonnÃ©es d'allocateur restent exclus.
Le plafond propre au cache conserve son estimation conservatrice par entrÃ©e. Deux plafonds ne
doivent donc pas Ãªtre confondus : `cacheRetainedBytes` n'est pas une composante Ã  additionner
directement au compteur global dÃ©dupliquÃ©.

Une requÃªte avec cache dÃ©sactivÃ© doit Ã©galement faire admettre son corridor avant retour. Un refus
produit `budgetExceeded`, sans chemin exÃ©cutable non comptÃ©. MotionPlan admet ses snapshots avant
fitting et conserve le rollback de l'ensemble des propriÃ©taires privÃ©s en cas de refus. La
reclamation des caches ne s'exÃ©cute jamais sous le verrou du registre partagÃ©.

Les rÃ©gressions `managed-cache` couvrent huit admissions concurrentes Ã  capacitÃ© exacte, les tailles
contradictoires, le dÃ©bordement arithmÃ©tique, les vues survivantes, le nettoyage rÃ©pÃ©tÃ© du registre,
le cache dÃ©sactivÃ© et l'Ã©viction sous pression. `motion-route` vÃ©rifie qu'un segment exportÃ© garde
son seul corridor aprÃ¨s destruction du parent. Validation et mesures : `build/corridor-retention-*`.
La prÃ©paration des requÃªtes du service est sÃ©parÃ©e du suivi des agents dans `engine/session` ;
l'Ã©tat partagÃ© reste privÃ©. Cette sÃ©paration rÃ©tablit la limite de taille sans changer le lifecycle.

Validation : 57/57 tests complets et 50/50 en configuration minimale ; Java Linux/Windows,
build MSVC et deux tests d'intÃ©gration Minecraft (positions simulÃ©es, zÃ©ro test ignorÃ©).
Les six unitÃ©s de production modifiÃ©es passent Clang strict. Memcheck ne dÃ©tecte aucune erreur
et aucun octet restant pour `managed-cache` et `motion-route`. Le test concurrent a Ã©galement
passÃ© 100 rÃ©pÃ©titions. Le transfert requÃªte â†’ MotionPlan vÃ©rifie l'identitÃ© du propriÃ©taire partagÃ©,
pas seulement l'Ã©galitÃ© des adresses de gÃ©omÃ©trie.

RelevÃ© du fixture Linux `sharedCorridorCaching` : une entrÃ©e conservatrice de 2 784 octets,
2 888 octets admis globalement avec son propriÃ©taire partagÃ© ; deux entrÃ©es comptent 4 032 octets
globalement contre 5 568 dans le plafond conservateur du cache. AprÃ¨s invalidation, 1 744 octets
restent admis tant qu'une route exportÃ©e rÃ©fÃ©rence le corridor, puis zÃ©ro aprÃ¨s sa destruction.
Ce relevÃ© dÃ©montre la correction du comptage et du lifecycle, pas une baisse identique du RSS :
les sommets Ã©taient dÃ©jÃ  partagÃ©s. Aucune accÃ©lÃ©ration du pathfinding n'est revendiquÃ©e par ce lot.

### Atterrissage : observations physiques et diagnostic de timeout

La frontiÃ¨re reste explicite : Minecraft fournit les touches et confirme un dÃ©part observÃ© puis
un contact au sol proche de la cible Ã  la hauteur attendue. Cette confirmation ne dÃ©place pas
l'agent et ne suffit pas Ã  reprendre le suivi. L'update natif suivant vÃ©rifie sa nouvelle position
contre le support certifiÃ© du segment destination ; une confirmation devenue obsolÃ¨te entre deux
frames ne permet pas de marcher sur un autre Ã©tage. Aucun moniteur concurrent de progression
n'est ajoutÃ© cÃ´tÃ© Java.

Quatre scÃ©narios d'intÃ©gration complÃ¨tent le saut rÃ©ussi et l'annulation : absence de dÃ©part
observÃ©, contact au mauvais Ã©tage, arrivÃ©e horizontalement manquÃ©e et sortie du support aprÃ¨s
confirmation. Ils utilisent la vraie DLL, les bindings et le routeur d'Ã©vÃ©nements, mais des positions
simulÃ©es : ce ne sont pas des essais de trajectoire balistique ou de rendu dans Minecraft lancÃ©.
Chaque Ã©chec doit libÃ©rer l'agent et les touches, publier un seul Ã©chec et aucun succÃ¨s. Le dernier
scÃ©nario vÃ©rifie explicitement le relÃ¢chement des touches aprÃ¨s confirmation, puis le refus au
premier update suivant, avant le timeout.

Les trois premiers ont reproduit une perte de diagnostic : le systÃ¨me d'actions savait que
l'exÃ©cution avait expirÃ©, mais le service publiait `noPath`. Il conserve maintenant `timedOut`,
transportÃ© comme `TIMED_OUT` en C/Java et dans l'Ã©vÃ©nement Minecraft. Aucun layout ABI ne change.
Le refus gÃ©omÃ©trique d'atterrissage reste distinct (`NO_PATH`). La rÃ©gression native couvre aussi
une action inter-domaines expirÃ©e et la libÃ©ration de son exÃ©cution. Preuves avant/aprÃ¨s :
`build/landing-integration-before.log`, `build/landing-integration-after.log` et `build/landing-*`.
Validation : 57/57 tests natifs, 50/50 en configuration minimale, Clang strict sur l'unitÃ© modifiÃ©e,
build MSVC, 13 tests unitaires Minecraft et six intÃ©grations natives, sans Ã©chec ni test ignorÃ©.

### Suivi d'un MotionPlan sans recopie de ses tableaux

L'activation d'un segment recopiait son `Path` dans `NavigationPathFollower`, alors que le
contrÃ´leur conservait dÃ©jÃ  le MotionPlan propriÃ©taire. `MotionPlan::sharedPath()` produit dÃ©sormais
un alias immuable de ce stockage, sans nouvel objet propriÃ©taire ni copie de buffers.
`NavigationPathFollower::setSharedPath()` conserve cet alias ; le curseur et les distances restantes
restent privÃ©s Ã  chaque suiveur. La validation/prÃ©paration reste O(points), avec un float par point
pour les distances, mais les points, rÃ©visions, discontinuitÃ©s et vues topologiques ne sont plus
dupliquÃ©s lors de l'activation d'un MotionPlan, certifiÃ© ou en fallback discret.

La validation et le calcul des distances sont communs aux sources possÃ©dÃ©es par valeur et aux
sources partagÃ©es. Une entrÃ©e invalide conserve le chemin/cursor actif. La derniÃ¨re rÃ©fÃ©rence du
contrÃ´leur retient aussi les admissions du plan et de ses corridors ; `clear()` libÃ¨re cette rÃ©fÃ©rence
et le tableau de distances. Les sources partagÃ©es doivent rester immuables Ã  travers tous les alias.

Les tests comparent les commandes obtenues par les deux modes de stockage, l'identitÃ© des tableaux,
les curseurs indÃ©pendants, le refus d'un remplacement invalide, un chemin de 10 000 points et la
survie aprÃ¨s destruction du plan d'origine. La copie de route du service, le suivi historique via
`setTrajectory()` et le budget du tableau de distances restent des sujets distincts ouverts.
Aucune accÃ©lÃ©ration CPU ni couverture RSS globale n'est dÃ©duite de cette suppression de copies.
Preuves et mesures : `build/shared-following-*`.

Validation : 57/57 tests natifs, 50/50 en configuration minimale, Clang strict sur les trois unitÃ©s,
build MSVC, bindings Java Linux/Windows et six scÃ©narios d'intÃ©gration Minecraft sans test ignorÃ©.
Memcheck ne dÃ©tecte ni erreur ni octet restant sur `path-following`, `movement-controller` et
`motion-route`. Le fixture Linux de 10 000 points mesure 800 000 octets dans le tableau source,
dont l'adresse est dÃ©sormais identique dans le plan et le contrÃ´leur : cette copie de tableau est
Ã©vitÃ©e. Ã€ cette Ã©tape, le tableau privÃ© de distances occupait encore 40 000 octets ; le lot
`follower-suffix` ci-dessous supprime ensuite ce tableau. Ce relevÃ©
ne constitue ni une mesure de RSS total ni une mesure de performance sur une vraie frame Minecraft.

### FrontiÃ¨re Planning / adaptateurs de navigation

Le contrat `INavigationProvider` ne doit pas embarquer une implÃ©mentation SVO. Il rÃ©side dÃ©sormais
dans `planning/core`, avec ses opÃ©rations par dÃ©faut. `VolumeNavigationProvider` reste dans
`navigation/providers`, comme les implÃ©mentations Ground et Surface dans leurs packages propres.
Le graphe transactionnel, la recherche multi-domaine, la composition des routes et le raccordement
gÃ©nÃ©rique du graphe rÃ©sident dans `planning/multi_domain`. Le contrat gÃ©omÃ©trique de portail reste
dans `world/topology`. Aucun nouveau type abstrait, registre ou wrapper n'est ajoutÃ©.

L'invariant vÃ©rifiÃ© est une dÃ©pendance au contrat, pas aux backends : les exÃ©cutables de test
`multi-domain` et `motion-route` lient directement Foundation/World/Planning, puis Motion pour le
second, sans bibliothÃ¨que produit, providers concrets, Ground ou Engine. Les mÃªmes scÃ©narios
exercent coÃ»ts, transitions, requÃªtes partielles et transactions aprÃ¨s migration. Le validateur
CMake interdit les anciens chemins de contrat/planner/gÃ©nÃ©rateur, y compris un header de forwarding.
Les noms C++, layouts ABI C et API Java ne changent pas ; les includes C++ spÃ©cialisÃ©s migrent.

La comparaison des cinq unitÃ©s de graphe/recherche/composition avant/aprÃ¨s ne relÃ¨ve aucune
diffÃ©rence hors includes et formatage. Ce lot ne revendique aucun gain CPU ou mÃ©moire : il permet
de tester et faire Ã©voluer le planificateur sans embarquer ses adaptateurs. Preuves de build,
frontiÃ¨res, lint et intÃ©gration dans `build/planning-boundary-*`.

Validation du lot : 57/57 tests Linux complets, 50/50 en configuration minimale ; les deux
exÃ©cutables isolÃ©s passent Ã©galement sous MSVC. Les neuf unitÃ©s du contrat/adaptateur/planificateur
passent le lint strict configurÃ©. Bindings Java Linux et Windows verts ; six scÃ©narios Minecraft
ABI/adaptateur rejouÃ©s sans Ã©chec ni test ignorÃ© (positions simulÃ©es, pas physique rÃ©elle).
Memcheck sur `multi-domain` ne dÃ©tecte ni erreur ni allocation restante. La baseline des paramÃ¨tres
contient toujours les mÃªmes 109 candidats ; seuls les chemins et leur ordre ont changÃ©.

Les dépendances constatées lors de ce lot ont été retirées par les migrations
Ground/streaming et cinématique suivantes ; voir l’inventaire courant.

### FrontiÃ¨re Ground / streaming Engine

DÃ©cision : dÃ©placer le lifecycle des tuiles dans `engine/streaming/ground`, conserver la gÃ©nÃ©ration
gÃ©omÃ©trique des portails dans `navigation/ground/topology`. Le backend retourne des connexions ;
l'Engine attribue les identitÃ©s et publie le graphe. Le build initial et le raffinement utilisent la
mÃªme mÃ©thode privÃ©e de publication. Le tri prÃ©alable redondant et le wrapper de publication
intermÃ©diaire sont supprimÃ©s. Aucun gain de temps ou de mÃ©moire global n'est revendiquÃ© : la liste
des connexions prÃ©parÃ©es conserve O(P) donnÃ©es avant publication.

Invariant : seuls les intervalles de frontiÃ¨re rÃ©ellement communs et compatibles en hauteur sont
raccordÃ©s ; les passages sÃ©parÃ©s et Ã©tages ne sont pas fusionnÃ©s. Le test isolÃ© `ground-portals`,
liÃ© sans Engine ni Providers, couvre 16 combinaisons axes/signe/Ã©tages/passages/trous, l'ordre d'entrÃ©e
inversÃ© et les entrÃ©es invalides. Les oracles monolithiques de `ground-streaming` restent verts.

Validation du lot : 58/58 tests complets, 50/50 sans Ground/avoidance, MSVC runtime, bindings Java
Linux/Windows, 6 tests d'intÃ©gration Minecraft, cinq unitÃ©s de compilation au lint strict configurÃ©.
Valgrind `ground-portals` : 7 297 allocations/libÃ©rations, zÃ©ro octet retenu Ã  la sortie, zÃ©ro erreur.
Les logs locaux portent le prÃ©fixe `build/ground-stream-boundary-`. Cela ne valide pas une session
de jeu rÃ©elle. PUB-001 conserve explicitement le dÃ©faut de rollback et d'erreur du raffinement ;
la sÃ©paration des responsabilitÃ©s ne le corrige pas Ã  elle seule.

### Publication Ground : rollback explicite

Le dÃ©faut PUB-001 a Ã©tÃ© reproduit : une suppression suivie d'une exception Ã©tait publiÃ©e par le
destructeur de `GraphTransaction`. Le contrat exige maintenant un `commit()` explicite ; abandon
normal, exception et scope imbriquÃ© abandonnÃ© restaurent le graphe et les politiques automatiques.
La prÃ©paration du snapshot peut allouer ; son Ã©change final et le rollback n'allouent pas.
Les IDs d'un writer abandonnÃ© restent retirÃ©s pour Ã©viter leur aliasing ultÃ©rieur.

Ground prÃ©pare ses mÃ©tadonnÃ©es dans un candidat privÃ© ; le build initial et le raffinement
Ã©changent leurs tuiles/portails uniquement aprÃ¨s validation du graphe. Une exception dans le job
ou son lancement devient un statut, sans sortir de `std::jthread`. La reprise accepte une capture
identique si des tuiles sont encore grossiÃ¨res. Les Ã©critures de synchronisation et l'attente des
jobs sont sÃ©rialisÃ©es ; les lecteurs conservent leur snapshot.

CoÃ»t assumÃ© pour la correction : O(V + E + T) mÃ©tadonnÃ©es de rollback, avec V providers, E transitions,
T tuiles ; les meshes restent partagÃ©s. Ce n'est ni un gain de performance revendiquÃ© ni la fermeture
du budget global. Les tests `multi-domain` et `ground-publication-failure` couvrent les abandons et
les Ã©checs d'allocation successifs jusque dans la publication et le lancement du raffinement.
Les logs locaux sont `build/graph-rollback-*`. Le lot suivant expose le diagnostic dans la faÃ§ade
Engine puis C/Java ; la garantie gÃ©nÃ©rale des mutations hors transaction reste ouverte.

Validation du lot : 59/59 tests natifs complets, 50/50 minimaux, tests d'injection MSVC, bindings
Java Linux/Windows et 6 tests d'intÃ©gration Minecraft. Le lint strict configurÃ© des cinq unitÃ©s
modifiÃ©es passe. Avec `--soname-synonyms=somalloc=libc.so.6`, Valgrind conserve l'allocateur de test :
239 Ã©checs injectÃ©s, 268 589 allocations/libÃ©rations, zÃ©ro octet restant et zÃ©ro erreur. Les
346 882 172 octets allouÃ©s sont un cumul sur les scÃ©narios, pas un pic mÃ©moire. MSVC injecte 300
Ã©checs ; les nombres diffÃ¨rent avec l'implÃ©mentation des conteneurs/allocateurs. Le premier passage
Valgrind sans cette option neutralisait les injections et n'est pas comptÃ© comme une validation.

### Diagnostic live du raffinement â€” ABI 1.26

DÃ©cision : exposer le snapshot natif existant plutÃ´t que reconstruire une progression en Java.
`GroundStream.state()` distingue les tuiles actives/grossiÃ¨res, le batch encore en cours et son
statut. `lastUpdate()` reste le rÃ©sultat historique de capture/synchronisation. Un dÃ©passement
de budget du raffinement ne devient plus un Ã©chec gÃ©nÃ©rique de build et n'invalide pas le coarse.
La premiÃ¨re erreur de build est choisie dans l'ordre des entrÃ©es, pas selon l'ordre des workers.

Les compteurs sont actualisÃ©s pendant la synthÃ¨se de publication dÃ©jÃ  existante ; la lecture
native est O(1), sans allocation, sous verrou de publication. Deux comptages complets redondants
des tuiles sont retirÃ©s. Ce lot ne revendique ni gain chronomÃ©trÃ© ni absence d'attente sur verrou.
Le binding ne contient qu'un appel et le dÃ©codage du contrat versionnÃ© ; les layouts sont comparÃ©s
Ã  ceux compilÃ©s en C++ sur Linux et Windows. Le manifeste des exports inclut la nouvelle fonction.

Validation : 59/59 tests complets, 50/50 sans Ground/avoidance, suite Java rÃ©elle Linux et Windows,
6 tests d'intÃ©gration Minecraft, compilation/Javadoc/format Java et lint configurÃ© des cinq unitÃ©s
natives modifiÃ©es. Le test Java couvre succÃ¨s, rejet du raffinement par budget, conservation coarse,
handle pÃ©rimÃ© et rÃ©gion du mauvais type. Logs locaux : `build/stream-state-*`.
Pas de preuve de fluiditÃ© en jeu ou de benchmark apportÃ©e par ce lot. Le budget des mÃ©tadonnÃ©es
reste ouvert ; le lot suivant traite l'invalidation du cache lors du seul raffinement.

### RÃ©visions de publication et cache coarse â†’ fine

DÃ©faut reproduit par `ground-refinement-cache` : un vrai raffinement terminait, mais le cache
retournait encore le snapshot coarse. Le test retient de l'admission mÃ©moire pour arrÃªter le
worker avant publication, remplit le cache puis libÃ¨re l'admission ; aucun hook n'est ajoutÃ©
au code de production. Le passage rouge est conservÃ© dans `build/refinement-revision-red-tests.log`.

Invariant : la clÃ© locale est `(start, goal, policy, providerRevision)`. Une entrÃ©e de rÃ©vision r
ne correspond jamais Ã  une requÃªte de rÃ©vision r+1. L'admission compare aussi la rÃ©vision aprÃ¨s
calcul et l'epoch d'invalidation ; une requÃªte ancienne terminant aprÃ¨s une nouvelle ne purge
ni ne repeuple la gÃ©nÃ©ration courante. Les tokens sont monotones et non rÃ©utilisÃ©s. Leur lecture
reste hors du verrou de rÃ©tention, car une publication peut rÃ©cupÃ©rer de la mÃ©moire du cache.
Ground publie son token aprÃ¨s commit du raffinement, jamais en cas d'Ã©chec. Surface rÃ©utilise sa
rÃ©vision existante via le mÃªme contrat ; aucune branche Ground/SVO/Surface n'entre dans le cache.

CoÃ»t : deux lectures de rÃ©vision sur un miss admissible, une sur un hit ; O(N) libÃ©ration des
N entrÃ©es de l'ancien provider au premier accÃ¨s constatant la nouvelle rÃ©vision. Le cache reste
bornÃ© en entrÃ©es/octets. Les rÃ©sultats en vol conservent leur ownership ; ceci ne prÃ©tend pas
revalider automatiquement un MotionPlan dÃ©jÃ  suivi. Pas de gain chronomÃ©trÃ© revendiquÃ©.

Les tests `managed-cache` couvrent les hits inchangÃ©s et deux interleavings dÃ©terministes de
publication pendant calcul. `ground-refinement-cache` vÃ©rifie des snapshots de corridor rÃ©ellement
distincts avant/aprÃ¨s et la conservation du hit sur capture identique. Java vÃ©rifie que le token
de publication raffinÃ© dÃ©passe celui de `lastUpdate()`, tandis qu'un Ã©chec le conserve.
Logs de validation : `build/refinement-revision-*`.

Validation du lot : 60/60 tests natifs complets, 50/50 minimaux, trois rÃ©gressions MSVC,
bindings Java Linux/Windows et 6 intÃ©grations Minecraft. Clang passe sur le cache, le raffinement,
Surface et le nouveau test aprÃ¨s correction des includes explicites. Valgrind : zÃ©ro erreur,
zÃ©ro octet restant pour `ground-refinement-cache` (486 allocations/libÃ©rations) et les injections
de publication (268 590 allocations/libÃ©rations, option prÃ©servant l'allocateur de test).

### Provenance des routes et exÃ©cution aprÃ¨s publication

Une rÃ©vision Ã©chantillonnÃ©e seulement aprÃ¨s la recherche pourrait attribuer un ancien corridor Ã 
une nouvelle gÃ©nÃ©ration. `ProviderQueryReadSet` relÃ¨ve donc l'identitÃ©/rÃ©vision au premier appel,
la compare autour des estimations et matÃ©rialisations, puis valide l'ensemble avant assemblage.
L'ajustement des portails partage ce mÃªme read-set. Il ne certifie pas l'optimalitÃ© face Ã  des
alternatives non interrogÃ©es. CoÃ»t attendu O(1) par lookup, O(U) mÃ©tadonnÃ©es temporaires pour U
providers interrogÃ©s. L'admission globale de ce scratch reste ouverte.

Chaque `DomainSegment` transporte une identitÃ© faible et une rÃ©vision. Le dÃ©coupage en marche,
links et transitions conserve ces champs ; les providers remplacÃ©s ne restent pas propriÃ©taires
de leurs meshes Ã  cause de cette surveillance. Le service recontrÃ´le aprÃ¨s fitting et avant marche
les S plages non consommÃ©es, en O(S), sans refaire une recherche quand rien n'a changÃ©. Un autre
objet portant le mÃªme numÃ©ro de rÃ©vision ne satisfait pas le contrat. C'est une invalidation
conservatrice par provider, pas une preuve que chaque courbe ancienne est devenue impraticable.

Si le plan est pÃ©rimÃ©, l'Engine produit une frame `awaitingPath` sans mouvement, puis utilise la
prochaine position observÃ©e pour son recalcul automatique. Le lot `async-publication` ci-dessous
le dÃ©place dans l'ordonnanceur. Les bindings consomment les Ã©tats existants, sans nouvel algorithme hÃ´te.

Une action externe engagÃ©e conserve request/execution jusqu'Ã  son rÃ©sultat. Au succÃ¨s, le support
d'atterrissage d'origine est vÃ©rifiÃ© AVANT le contrÃ´le de publication : changer le mesh ne permet
pas d'accepter un accusÃ© de rÃ©ussite au mauvais Ã©tage. L'Engine recalcule ensuite si les plages
restantes ont changÃ© ; un changement limitÃ© au provider quittÃ© ne dÃ©clenche pas ce recalcul.
Annuler la navigation supprime aussi la rÃ©cupÃ©ration diffÃ©rÃ©e.

RÃ©gressions : publication pendant recherche, pendant suivi, remplacement avec rÃ©vision identique,
recalcul natif, annulation pendant attente, changement pendant action avec/sans notification,
provider dÃ©jÃ  consommÃ©, mauvais Ã©tage malgrÃ© publication et provenance des links dÃ©coupÃ©s.
Les positions synthÃ©tiques pilotent le lifecycle, pas la physique rÃ©elle de Minecraft. Les edits
de transitions sans nouvelle publication de provider restent hors de cette preuve.
Validation : 61/61 tests GCC complets, 51/51 minimaux, trois tests MSVC ciblÃ©s ; suites Java
Linux/Windows et six tests d'intÃ©gration native Minecraft rÃ©ussis. Clang-tidy vÃ©rifiÃ© sur neuf
unitÃ©s modifiÃ©es, aucun diagnostic retenu par la configuration du dÃ©pÃ´t (431 supprimÃ©s : 427 hors
code utilisateur, quatre par filtres). Valgrind : zÃ©ro erreur et zÃ©ro octet restant sur
`route-publication` (1 406 allocations/libÃ©rations) et `provider-link-motion` (4 024).
Le test de durÃ©e de vie vÃ©rifie qu'une route conservÃ©e ne retient pas le provider supprimÃ©.
Logs de validation : `build/route-publication-*`. Aucun gain chronomÃ©trÃ© revendiquÃ© par ce lot.

### PrÃ©paration asynchrone sans verrou de frame sur les requÃªtes

`ServicePlanning` dÃ©finit trois phases privÃ©es communes aux requÃªtes synchrones et asynchrones :
capture sous verrou du propriÃ©taire, recherche/fitting sur donnÃ©es de requÃªte possÃ©dÃ©es, publication
sous verrou. La prÃ©paration ne garde aucun pointeur vers un agent vivant et ne consulte pas ses
rÃ©glages pendant le calcul. Elle utilise le planner synchronisÃ© et les providers query-safe existants.
La publication revalide le handle gÃ©nÃ©rationnel, l'identitÃ© de requÃªte et la provenance du corridor.

Les requÃªtes publiques async, les rÃ©cupÃ©rations aprÃ¨s publication et les Ã©tapes multi-waypoints
partagent `scheduleAgentRequest` et la file prioritaire bornÃ©e. Si la file est pleine, une rÃ©cupÃ©ration
reste en attente sans retomber sur une recherche synchrone. Les frames d'attente n'Ã©mettent aucun
mouvement. Une action engagÃ©e termine toujours son contrat avant cette rÃ©cupÃ©ration.

Une ancienne prÃ©paration peut terminer aprÃ¨s une annulation ou une nouvelle destination, mais ne
peut plus installer de plan. Les tests suspendent rÃ©ellement un appel provider et exigent que les
updates/status et le remplacement restent disponibles avant sa libÃ©ration ; le watchdog est une
protection contre le deadlock, pas un benchmark de latence. Les suites de lifecycle existantes
attendent dÃ©sormais les Ã©tats asynchrones sans transformer l'attente en dÃ©placement simulÃ©.
Une file pleine et l'annulation d'un job encore en file sont Ã©galement couvertes. Les changements
d'Ã©tat terminaux du scheduler utilisent le mutex de sa condition d'attente : le test du prÃ©dicat
et l'endormissement ne peuvent plus manquer une publication concurrente de rÃ©sultat.

Validation : 62/62 tests GCC complets, 52/52 minimaux et cinq tests ciblÃ©s MSVC ; Java Linux/Windows
et six intÃ©grations natives Minecraft rÃ©ussis. Les huit unitÃ©s C++ modifiÃ©es passent Clang-tidy
avec les rÃ¨gles du dÃ©pÃ´t (384 diagnostics supprimÃ©s hors code utilisateur). Valgrind ne signale
ni erreur ni octet restant dans `engine-async-publication` (764 allocations/libÃ©rations) et
`route-publication` (1 621). Logs : `build/async-publication-*`. Ce contrÃ´le mÃ©moire n'est pas un
dÃ©tecteur de data races et ces tests synthÃ©tiques ne remplacent pas une session Minecraft rÃ©elle.
Les deux suites `engine-async-publication` et `route-publication` passent Ã©galement chacune
100 exÃ©cutions consÃ©cutives (`async-publication-repeat.log`).

Limites : les jobs gardent leur scratch jusqu'Ã  la fin du calcul ; les providers doivent coopÃ©rer
Ã  l'annulation. Le budget global de ces temporaires et la latence des publications/rebuilds restent
ouverts. Cette sÃ©paration ne promet pas que toutes les opÃ©rations Engine soient non bloquantes.

### GÃ©nÃ©ration cinÃ©matique : donnÃ©es Navigation, publication Engine

Le lot `kinematic-boundary` conserve les Ã©quations et l'ordre de gÃ©nÃ©ration, mais retire l'accÃ¨s
au graphe du backend. `NavigationKinematicLinkBuilder` reÃ§oit une sÃ©quence de snapshots de volumes
et retourne des `NavDomainTransition` sans ID assignÃ©. Leur type et leur validateur appartiennent
Ã  `planning/core`, pas au moteur de recherche. Les diagnostics sont partagÃ©s entre le lot de
candidats et le rapport de publication ; la limite de paires compte maintenant exactement les
paires examinÃ©es, sans incrÃ©ment supplÃ©mentaire lors du refus de budget.

Le gÃ©nÃ©rateur haut niveau vit dans `engine/routing`. Il capture les snapshots, appelle le builder,
recontrÃ´le les sources observÃ©es puis publie une transaction unique. Un scope externe conserve
le contrÃ´le du commit final. Les paramÃ¨tres et rÃ©sultats gÃ©omÃ©triques restent inchangÃ©s ; les
neuf valeurs historiques de la baseline numÃ©rique ne sont pas prÃ©sentÃ©es comme centralisÃ©es.
Les captures partagent l'Ã©tat immuable de `Volume` ; elles ne copient pas les voxels. Les tableaux
de sources et candidats ajoutent O(V + L) mÃ©tadonnÃ©es pour V sources et L links ; leur admission
dans le budget global reste ouverte. Aucun gain chronomÃ©trÃ© n'est revendiquÃ© par cette migration.

Le test du builder ne lie pas Engine/Runtime. CMake interdit aux backends Providers/Ground les
includes du graphe `planning/multi_domain` ; seul le contrat de donnÃ©es reste consommable.
Les rÃ©gressions couvrent donnÃ©es guidÃ©es et balistiques, dÃ©terminisme, budgets, entrÃ©es invalides
et rollback d'une publication contenue dans un scope abandonnÃ©.

Validation : 63/63 tests GCC complets, 53/53 minimaux, trois tests ciblÃ©s MSVC ; les fixtures
d'architecture acceptent les contrats et refusent le graphe dans Ground/Providers ainsi que
l'ancien chemin du gÃ©nÃ©rateur. Les six unitÃ©s modifiÃ©es, tests compris, passent
Clang-tidy (285 diagnostics supprimÃ©s hors code utilisateur). Le SDK installÃ© compile et exÃ©cute
un consommateur des headers Ã©troits. Java Linux/Windows et six tests d'intÃ©gration native Minecraft
rÃ©ussissent. Valgrind : zÃ©ro erreur et zÃ©ro octet restant pour `kinematic-link-builder`
(86 allocations/libÃ©rations) et `spatial-runtime` (66 419). Logs : `build/kinematic-boundary-*`.

Limite constatÃ©e : le contrÃ´le balistique historique ne couvre pas l'espace entre les deux volumes.
Il ne constitue donc pas une certification globale de collision. Cette dette KIN-001 est distincte
de la sÃ©paration architecturale ; ce lot n'ajoute pas de fly links ni de logique cÃ´tÃ© Minecraft.

### PropriÃ©tÃ© physique World : volumes et requÃªtes spatiales

Le lot `world-boundary` dÃ©place 44 fichiers des anciens packages `navigation/` vers `world/`
dans les arbres publics, privÃ©s et d'implÃ©mentation. Les neuf responsabilitÃ©s concernÃ©es sont
`clearance`, `hierarchy`, `occupancy`, `persistence`, `query`, `raycasting`, `streaming`, `topology`
et `volume`. CMake les associait dÃ©jÃ  au module World ; les chemins reflÃ¨tent maintenant ce contrat.
Foundation reste une dÃ©pendance, Engine conserve orchestration/publication et Planning la recherche.
Les includes, manifests, baseline numÃ©rique et consommateurs sont migrÃ©s sans copies de compatibilitÃ©.
Les symboles et l'ABI C/Java ne changent pas. Aucun algorithme ni rÃ©glage numÃ©rique n'est modifiÃ©.

Le validateur rejette chaque ancien package ; les fixtures nÃ©gatives couvrent les neuf chemins.
Un consommateur du SDK installÃ© inclut directement le builder, le raycaster et la requÃªte spatiale,
sans header parapluie Engine, et construit/interroge un volume vide.
Cette migration ne revendique aucun gain de performance ; KIN-001, SEM-001 et les admissions mÃ©moire
temporaires restent suivies dans `debt.md`.

Validation : 63/63 tests natifs complets, 53/53 minimaux, build MSVC et bindings Java Linux/Windows
rÃ©ussis ; six tests d'intÃ©gration native Minecraft et deux consommateurs du SDK installÃ© rÃ©ussis.
Les 20 unitÃ©s World dÃ©placÃ©es passent Clang-tidy (764 diagnostics hors code utilisateur et huit
suppressions NOLINT dÃ©jÃ  prÃ©sentes) ; le nouveau consommateur passe Ã©galement aprÃ¨s ajout de son
include Foundation explicite. Valgrind : zÃ©ro erreur et zÃ©ro octet restant dans `math-svo`
(10 137 allocations/libÃ©rations) et `snapshot-cow` (274). La comparaison mÃ©canique des 123 fichiers
C++ existants confirme des changements limitÃ©s aux chemins d'include et au formatage ; les
109 entrÃ©es de baseline numÃ©rique sont identiques aprÃ¨s translation des chemins. Les fixtures
d'architecture refusent les neuf anciens packages. Logs : `build/world-boundary-*`.
Le build incrÃ©mental ne recompile aucune unitÃ©. GNU Make signale nÃ©anmoins un dÃ©calage
d'horodatage infÃ©rieur Ã  une seconde sur ses dÃ©pendances gÃ©nÃ©rÃ©es via WSL `/mnt/c` ; les builds
et tests aboutissent, mais cet avertissement d'environnement n'est pas prÃ©sentÃ© comme corrigÃ©.

### ValiditÃ© des transitions indÃ©pendamment des providers

Le lot `transition-revision` reproduit trois commandes de marche encore Ã©mises aprÃ¨s suppression,
dÃ©sactivation ou dÃ©placement du link sÃ©lectionnÃ©. Le contrÃ´le prÃ©cÃ©dent ne voyait que les rÃ©visions
des providers. Le graphe conserve dÃ©sormais une rÃ©vision interne par enregistrement et la reporte
dans chaque occurrence choisie, y compris en sens inverse. Les IDs restent triÃ©s dans le stockage :
le contrÃ´le binaire est O(log T), sans map supplÃ©mentaire, copie de gÃ©omÃ©trie ou allocation au lookup.
Les politiques, endpoints et capacitÃ©s continuent d'appartenir aux donnÃ©es de transition existantes.

Engine vÃ©rifie les dÃ©parts restants du MotionPlan avant dÃ©placement et les rÃ©sultats prÃ©parÃ©s avant
publication. Il ne compare pas un compteur global : un changement hors route ne force pas de replan.
Une action engagÃ©e est terminÃ©e selon son contrat original ; le support d'atterrissage est vÃ©rifiÃ©
avant toute rÃ©cupÃ©ration. La rÃ©vision et la donnÃ©e sont publiÃ©es/restaurÃ©es ensemble par transaction.

La provenance reste native, comme l'identitÃ© faible des providers : ce n'est pas un nouveau token
Ã  entretenir cÃ´tÃ© Java/Minecraft. Les bindings transmettent les commandes/actions Engine et leur
validation reste centralisÃ©e. Les structs C sont converties champ par champ, non par copie du layout
C++ ; leur ABI ne change pas. Les clients C++ doivent Ãªtre recompilÃ©s. Le stockage ajoute un entier
par enregistrement, orientation et dÃ©part ; l'admission gÃ©nÃ©rale des mÃ©tadonnÃ©es reste ouverte.
Ce contrÃ´le n'est ni une certification physique des jumps ni un verrou sur de futures mutations.

Validation : les trois rÃ©gressions suppression/dÃ©sactivation/dÃ©placement Ã©chouent avant correctif
(`transition-revision-before-tests.log`). La suite finale couvre aussi le rollback, le sens inverse,
disable/enable sans rÃ©surrection de token, les publications hors route et pendant prÃ©paration,
ainsi que la suppression du link engagÃ© ou d'un link futur pendant un saut. Les 63 tests complets
et 53 minimaux passent ; build MSVC, Java Linux/Windows, six intÃ©grations natives Minecraft et deux
consommateurs du SDK passent. Les sept unitÃ©s modifiÃ©es passent Clang-tidy (332 diagnostics hors
code utilisateur, aucune nouvelle suppression). `route-publication` passe 100 fois de suite ;
Valgrind rapporte zÃ©ro erreur et zÃ©ro octet restant, pour 3 403 allocations/libÃ©rations. Les tests
de sauts sont des tests de lifecycle, pas une validation de la physique Minecraft. Logs :
`build/transition-revision-*`. Aucun gain de latence ou plafond mÃ©moire global n'est revendiquÃ©.

## Admission du scratch multi-domaine â€” `query-scratch`

Le planner utilise les conteneurs standard avec `BudgetAllocator` pour ses nÅ“uds, records, file de
prioritÃ©, read-set de providers, Ã©tapes et buffers de raffinement des portails. Cet allocateur typÃ©
dÃ©lÃ¨gue Ã  `BudgetMemoryResource`, compatible `std::pmr`, qui rÃ©serve chaque allocation avant de la
transmettre. Sans budget, il utilise directement `std::allocator`. Les reallocations comptent
l'ancien et le nouveau buffer tant qu'ils coexistent : pour les allocations suivies,
`Mledger = Mretained + somme(capacitÃ©s scratch vivantes) <= maximumRetainedBytes`.
Pas de table d'allocations supplÃ©mentaire : chaque ressource possÃ¨de une rÃ©servation agrÃ©gÃ©e,
Ã  usage exclusif d'une requÃªte ; plusieurs requÃªtes partagent le ledger atomique. La destruction
des buffers ou une exception rend leur charge. Le rÃ©sultat public ne garde aucun pointeur PMR.

L'Engine transmet son budget existant au planner. Un refus produit `budgetExceeded`, pas une route
partiellement assemblÃ©e. La rÃ©clamation des caches optionnels est permise hors de leurs verrous,
avec une tentative bornÃ©e ; aucun verrou du ledger n'entoure un callback. Le planner autonome peut
recevoir ce mÃªme budget, ou rester sans admission explicite. Ni second moteur Java, ni nouveau layout C.

La couverture reste partielle : les `Path` imbriquÃ©s, l'assemblage/fitting, les allocations internes
aux providers, le graphe et ses checkpoints ne sont pas convertis ici. Les frais de l'allocateur ne
sont pas comptÃ©s. Il ne faut donc pas interprÃ©ter cette inÃ©galitÃ© comme un plafond de RSS.
Le benchmark multi-domaine conserve son scÃ©nario et sa sortie par dÃ©faut ; `--budgeted` mesure le
mÃªme travail avec admission et vÃ©rifie le retour du ledger Ã  zÃ©ro aprÃ¨s les requÃªtes. La recherche
emprunte les entrÃ©es des providers au snapshot immutable conservÃ© par `findPath`, sans recopier leur
ownership dans chaque contrÃ´le d'orientation ; les appels de validitÃ©/domaine restent effectuÃ©s.

Validation : la rÃ©gression avant correctif invoque le provider alors que le budget est entiÃ¨rement
occupÃ© ; elle passe aprÃ¨s admission du scratch. Les tests couvrent croissance/chevauchement,
alignement, overflow, panne de l'allocateur amont, rÃ©clamation optionnelle, huit jobs concurrents,
exceptions de providers et relance. Les cinq variantes de portails tournent avec et sans budget,
y compris timeout pendant raffinement. Les 64 tests complets et 54 minimaux passent, ainsi que
MSVC, Java Linux/Windows, les six intÃ©grations natives Minecraft et les deux consommateurs SDK.
Clang-tidy passe sur les dix unitÃ©s concernÃ©es ; le test mÃ©moire passe 100 fois. Valgrind :
155 allocations/libÃ©rations, zÃ©ro octet restant et zÃ©ro erreur. Logs : `build/query-scratch-*`.

Mesure finale : baseline isolÃ©e `034d52a8`, GCC 13 Release `-O3 -DNDEBUG`, Ground/avoidance
dÃ©sactivÃ©s, 15 triplets en ordre tournant Ã©pinglÃ©s au CPU 0, 50 requÃªtes par exÃ©cution sur
896 providers et 895 transitions. MÃ©dianes des moyennes par lot : baseline 180,028 Âµs,
nouveau planner sans budget 175,385 Âµs, avec budget 179,483 Âµs. Les 45 exÃ©cutions conservent
50 succÃ¨s, 128 expansions moyennes et checksum 38250 ; le ledger budgÃ©tÃ© revient Ã  zÃ©ro.
Logs : `build/query-scratch-accepted-{old,default,budgeted}.log`. Les Ã©carts finaux (+2,6 %
de rÃ©duction de latence sans budget, +0,3 % avec budget) sont modestes et sensibles au bruit ;
ils ne prouvent pas un gain gÃ©nÃ©ral. Une sÃ©rie antÃ©rieure avec l'allocateur typÃ© donnait
184,430/167,946/173,970 Âµs. Le premier prototype Ã  conteneurs PMR, plus lent, a Ã©tÃ© rejetÃ©.
Ce microbenchmark ne mesure ni p95, ni capture/build de terrain, ni paritÃ© avec Mercuna.

## Couverture balistique et sens des actions â€” `ballistic-coverage`

Le gÃ©nÃ©rateur inter-volumes n'infÃ¨re plus la collision depuis les seuls volumes terminaux.
`generateBallistic` exige un `TrajectoryConstraint` stable couvrant l'ensemble du trajet ; le
contrat existant est rÃ©utilisÃ©, sans nouvelle interface ou copie du kernel dans Java. Les deux
endpoints sont Ã©galement contrÃ´lÃ©s dans les snapshots des providers. L'intÃ©grateur fournit
les donnÃ©es de collision ; le solveur natif calcule les trajectoires et leur validation.

Pour `p(t) = p0 + v0*t + g*tÂ²/2`, l'Ã©cart Ã  la corde sur un intervalle de durÃ©e `dt` est
`g*(t-a)*(t-b)/2` : sa norme maximale vaut `||g||*dtÂ²/8`. Le balayage gonfle donc le rayon de
l'agent par cette borne, l'erreur de conversion/pinning des endpoints et une garde d'arrondi.
Les calculs intermÃ©diaires utilisent des doubles ; les dÃ©passements de reprÃ©sentation sont
rejetÃ©s avant conversion en float. Le rayon transmis est arrondi vers le haut. Diminuer le
nombre d'Ã©chantillons peut devenir conservateur, mais ne doit pas autoriser un obstacle situÃ©
entre la parabole et ses cordes. CoÃ»t : O(arcSamples) appels de collision par candidat temporel,
O(1) stockage temporaire hors oracle, avec les budgets de paires et links existants.

Un link bidirectionnel doit respecter l'enveloppe de lancement dans chaque sens. Le graphe
matÃ©rialise aussi le contrat inverse : `vRetour(0) = -vAller(T)`, directions Ã©changÃ©es/nÃ©gatives,
rail renversÃ©, durÃ©e et accÃ©lÃ©ration inchangÃ©es. Le registre original reste intact et les
consommateurs de routes, y compris C/Java, reÃ§oivent le mÃªme contrat orientÃ©. Il n'y a aucun
changement de layout C ; l'API d'auteur C++ exige dÃ©sormais explicitement l'oracle.

RÃ©gressions : arrivÃ©e occupÃ©e Ã  la frontiÃ¨re (Ã©chec dÃ©montrÃ© avant correction), directions et
rail inversÃ©s (deux Ã©checs dÃ©montrÃ©s avant correction), espace non couvert, obstacle entre
Ã©chantillons pour 2/8/32/128 cordes, mutation du snapshot, vitesse valide seulement Ã  l'aller,
calcul non fini et borne de boucle dÃ©bordante. Les limites KIN-001 restent explicites : sphÃ¨re
dans le modÃ¨le fourni, pas certification du support, du contrÃ´leur Minecraft ou des rails,
ni garantie face Ã  des changements de collision postÃ©rieurs Ã  la publication.

Validation du lot : suites natives complÃ¨tes 64/64 et minimales 54/54 ; bibliothÃ¨que MSVC et
bindings Java Linux/Windows ; six tests d'intÃ©gration native Minecraft sur observations simulÃ©es.
Les six unitÃ©s touchÃ©es passent Clang-tidy sans nouveau NOLINT (285 diagnostics hors code
utilisateur et une suppression prÃ©existante). Le test du gÃ©nÃ©rateur passe 100 fois de suite ;
Valgrind rapporte 261 allocations/libÃ©rations, zÃ©ro octet restant et zÃ©ro erreur. Les tests
de rollback vÃ©rifient dÃ©sormais explicitement la rÃ©ception des exceptions attendues et ne
peuvent plus Ã©craser un Ã©chec antÃ©rieur dans leur boolÃ©en de rÃ©sultat. Logs :
`build/ballistic-coverage-*`, `build/ballistic-reverse-before-test.log`. Aucun gain de latence
ni validation de la physique rÃ©elle Minecraft n'est revendiquÃ©.

## Lifecycle des actions sous Ã©chec d'allocation â€” `action-lifecycle`

Le registre natif partagÃ© par Engine, plugins et actions externes doit rendre sa capacitÃ© mÃªme
si une factory ou une allocation Ã©choue. Le test reproduit le dÃ©faut prÃ©cÃ©dent : aprÃ¨s une
factory en exception ou une publication interrompue, une action suivante ne pouvait plus dÃ©marrer.
Le protocole est maintenant `rÃ©server â†’ prÃ©parer â†’ begin callback â†’ publier` ; avant publication,
tout Ã©chec libÃ¨re la rÃ©servation. Si `begin` a rÃ©ussi, `cancel` compense l'Ã©chec de publication,
hors du verrou du registre. La rÃ©fÃ©rence locale conserve l'exÃ©cution mÃªme si l'insertion dans
la table Ã©choue. Les identifiants consommÃ©s ne sont pas recyclÃ©s. Un refus explicite de `begin`
reste un refus, sans callback `cancel` imposÃ© au handler qui n'a pas commencÃ©.

`NavigationActionContext` est une vue empruntÃ©e de la traversÃ©e immuable, dÃ©tenue par l'exÃ©cution.
La vue ne vaut que pendant le callback ; un client qui veut conserver la traversÃ©e doit en faire
une copie possÃ©dÃ©e, pas seulement copier la vue. Le shared_ptr local et le garde d'exÃ©cution
empÃªchent la destruction pendant les callbacks ; rehash du registre et annulation concurrente
ne dÃ©placent pas la traversÃ©e. Les callbacks ne sont pas invoquÃ©s sous le verrou du registre.

Avant correction, le scÃ©nario guidÃ© de 4 096 points tente une allocation de 49 152 octets par
update, puis peut rester bloquÃ© si cette copie Ã©choue aprÃ¨s activation du garde de callback.
AprÃ¨s correction, update et cancel cÃ´tÃ© registre ne copient plus de rail et n'allouent plus :
travail O(1), hors travail propre au handler. Le stockage persistant du rail reste O(G), et les
snapshots publics possÃ©dÃ©s continuent volontairement Ã  copier leurs donnÃ©es. Ce lot ne prÃ©tend
pas admettre ces allocations persistantes dans le budget mÃ©moire global ni accÃ©lÃ©rer tout le
pathfinding. Les contrÃ´les d'allocation du test couvrent quatre points d'Ã©chec pour un callback,
trois pour une action externe, puis vÃ©rifient la relance et les destructions.

Le contrat de vue C++ nÃ©cessite une recompilation des clients. Le layout C/Java et le contexte
plat des plugins restent inchangÃ©s ; leur conversion ne transporte pas cette rÃ©fÃ©rence C++.
Pour Memcheck, `--soname-synonyms=somalloc=nouserintercepts` conserve l'allocateur d'injection
du test tout en contrÃ´lant les allocations libc, conformÃ©ment au
[manuel Valgrind](https://valgrind.org/docs/manual/manual-core.html). Sans cette option, Valgrind
remplace le shim, neutralise les Ã©checs injectÃ©s et mÃ©lange les familles new/free du test.

Validation : 65 tests natifs complets et 55 minimaux, bibliothÃ¨que MSVC, Java Linux/Windows,
six intÃ©grations natives Minecraft sur observations simulÃ©es et deux consommateurs SDK installÃ©s.
Le consommateur C++ exerce maintenant un vrai callback public avec sa traversÃ©e empruntÃ©e.
Clang-tidy passe sur le registre, le pont plugins et le test ; les remplacements new/delete du
test isolÃ© portent la suppression locale justifiÃ©e de la rÃ¨gle no-malloc, pas le code produit.
Cent rÃ©pÃ©titions passent ; Memcheck avec injection active rapporte 116 allocations/libÃ©rations,
zÃ©ro octet restant et zÃ©ro erreur. Logs : `build/action-lifecycle-*`.
Les rapports Minecraft disponibles les plus rÃ©cents datent du 4 septembre avec ABI 1.15 : ils ne
prouvent ni une rÃ©gression actuelle ni la qualitÃ© du suivi avec la DLL ABI 1.26 reconstruite.

### Longueur restante Ã  stockage constant â€” `follower-suffix`

Le curseur de `NavigationPathFollower` est monotone. Son tableau `distanceToEnd` dupliquait donc
une donnÃ©e calculable par rÃ©currence : `S(i+1) = S(i) - distance(p[i], p[i+1])`. Le suiveur conserve
dÃ©sormais la somme des arÃªtes non consommÃ©es, dans deux doubles, plutÃ´t qu'un float par point.
PrÃ©paration O(N), mÃ©moire auxiliaire O(1), lecture de la distance restante O(1) ; consommer K points
coÃ»te O(K), soit O(N) pour une traversÃ©e complÃ¨te. Le scan du look-ahead reste inchangÃ© et n'est
pas couvert par cette borne amortie : il peut toujours revisiter des points Ã  chaque frame.

Une soustraction naÃ¯ve perd les petites distances aprÃ¨s de grandes arÃªtes. L'addition et le retrait
utilisent la [sommation compensÃ©e de Neumaier](https://doi.org/10.1002/zamm.19740540106), en double,
sur les longueurs d'arÃªte float existantes. L'erreur de cette mesure gÃ©omÃ©trique initiale n'est pas
annulÃ©e. Les opÃ©rations sensibles ne doivent pas Ãªtre rÃ©associÃ©es par fast-math. L'arrivÃ©e sur le
dernier point remet exactement le suffixe Ã  zÃ©ro. Aucune constante de mouvement, sÃ©lection de
waypoint, limite d'accÃ©lÃ©ration ou rÃ¨gle d'action n'est modifiÃ©e.

La rÃ©gression compare le suffixe Ã  une recomposition indÃ©pendante sur 10 000 points de longueurs
variÃ©es, avec sauts de curseur. Elle couvre aussi deux arÃªtes de `1e16` suivies d'un mÃ¨tre, points
rÃ©pÃ©tÃ©s, singleton, clear et refus transactionnel d'un remplacement dont la longueur dÃ©borde.
Avant correction, le tableau accumulait assez d'erreur float pour Ã©chouer Ã  la comparaison et
acceptait une longueur infinie malgrÃ© des coordonnÃ©es finies. Les alias et curseurs indÃ©pendants,
le freinage et les commandes des sources partagÃ©es/possÃ©dÃ©es gardent leurs tests.

Le benchmark CMake `path-following` utilise une source immuable de 10 000 points, effectue 1 000
activations puis 10 000 observations. Le contrat versionnÃ© exige zÃ©ro allocation et zÃ©ro octet
allouÃ© dans **les deux** phases, ainsi que le checksum indÃ©pendant des distances `49 995 000`.
Les temps sont publiÃ©s sans seuil universel : ce scÃ©nario n'est ni une frame Minecraft rÃ©elle,
ni une mesure du build de navmesh. L'instrumentation new/delete reste dans l'exÃ©cutable de mesure.
La prÃ©paration du Path et de ses points est hors de ces phases ; elle n'est pas devenue gratuite.

Mesure avant/aprÃ¨s GCC Release, mÃªme fixture : une activation passait par une allocation de
40 000 octets, contre zÃ©ro dÃ©sormais. L'objet suiveur passe de 368 Ã  360 octets dans ce build x64.
Quinze paires alternÃ©es sur CPU 0, chacune moyennant 1 000 activations, donnent des mÃ©dianes de
103,338 Âµs avant et 84,493 Âµs aprÃ¨s (âˆ’18,2 %). Plages observÃ©es : 101,128â€“111,543 Âµs et
82,503â€“88,372 Âµs. Ce gain concerne uniquement la prÃ©paration d'un suiveur sur ce fixture,
pas la requÃªte, la construction du navmesh ni le temps de dÃ©marrage Minecraft.
Les structures C et les bindings Java restent inchangÃ©s ; les clients C++ doivent Ãªtre recompilÃ©s.
Les captures, MotionPlans, sources possÃ©dÃ©es et snapshots ont toujours leurs propres coÃ»ts : ce
lot retire une charge variable, sans prÃ©tendre fermer le plafond mÃ©moire global ni la qualitÃ© en jeu.

Validation : 65/65 tests natifs avec Ground/avoidance et 55/55 sans, DLL MSVC, Java Linux/Windows,
six intÃ©grations natives Minecraft simulÃ©es, analyse Clang ciblÃ©e. Memcheck `path-following` :
16 allocations/libÃ©rations, aucun octet restant et aucune erreur. Le benchmark et son contrat
passent sur leurs cibles CMake GCC et MSVC ; le test numÃ©rique passe aussi sous MSVC, ainsi que
100 rÃ©pÃ©titions Linux et les deux clients du SDK installÃ©. Le benchmark instrumentÃ© sous Memcheck
avec `somalloc=nouserintercepts` garde ses compteurs nuls et rapporte quatre allocations/libÃ©rations
globales, aucune fuite ni erreur. Preuves : `build/follower-suffix-*`.

### Admission mÃ©moire des exÃ©cutions d'action â€” `action-budget`

`NavigationService` transmet dÃ©sormais Ã  son registre d'actions le mÃªme ledger que celui du
planner et des MotionPlans. Avant ce lot, la rÃ©gression prÃ©parait une route, occupait tout le
budget restant puis constatait que le dÃ©part de l'action Ã©tait tout de mÃªme acceptÃ©.

`begin()` emprunte l'entrÃ©e jusqu'Ã  sa copie : il ne reÃ§oit plus une copie implicite par valeur
dÃ©jÃ  allouÃ©e avant son contrÃ´le. AprÃ¨s validation de l'identitÃ©/capacitÃ©, il rÃ©serve
`sizeof(ActiveExecution) + guidePoints.size() * sizeof(Vec3)` avec contrÃ´le d'overflow, avant de
copier le rail ou d'appeler le handler. La capacitÃ© rÃ©elle du vecteur copiÃ© est rÃ©conciliÃ©e avant
publication ; un Ã©ventuel surdimensionnement du conteneur est refusÃ© s'il dÃ©passe l'admission.
Il ne s'agit pas d'une borne portable des octets transitoires propres Ã  l'implÃ©mentation STL.
L'admission peut rÃ©clamer du cache optionnel hors du mutex du registre. Toute exception restitue
la capacitÃ© ; toute rÃ©serve est attachÃ©e Ã  l'Ã©tat propriÃ©taire et libÃ©rÃ©e aprÃ¨s ses buffers.

Terminer/annuler une action restitue la capacitÃ© du handler mais **pas** sa mÃ©moire persistante :
le snapshot terminal demeure disponible jusqu'Ã  `release()` ou destruction du registre. Deux
registres peuvent partager le mÃªme ledger ; aucun ne reÃ§oit un budget indÃ©pendant implicitement.
Un refus d'admission devient `PathStatus::budgetExceeded` dans le service, sans action engagÃ©e ni
commande de mouvement. Les champs de statut existants de l'Engine/C/Java le transportent ; aucun
layout ABI, valeur de configuration parallÃ¨le ou calcul mÃ©tier Java n'est ajoutÃ©.

La nouvelle signature C++ requiert une recompilation. Elle conserve l'entrÃ©e de l'appelant, y
compris un argument rvalue : les intÃ©grateurs qui fournissaient un temporaire ne doivent plus
compter sur le transfert de son buffer. Le chemin Engine utilise dÃ©jÃ  un dÃ©part immuable du plan ;
sa copie reste unique, mais intervient aprÃ¨s admission au lieu d'avant. Le constructeur sans
ledger reste utilisable pour un registre autonome sans plafond explicite.

Les tests exercent les deux modes, callback et externe : budget saturÃ© avec compteur d'allocations
armÃ© (aucune tentative), aucune factory appelÃ©e au refus, relance aprÃ¨s libÃ©ration, charge terminale,
deux registres concurrenÃ§ant le mÃªme budget et destruction du propriÃ©taire. Le balayage des erreurs
d'allocation existant vÃ©rifie aussi le retour intÃ©gral de la charge, y compris aprÃ¨s begin et avant
publication. La rÃ©gression du service vÃ©rifie le statut mÃ©moire puis un dÃ©part rÃ©ussi aprÃ¨s relance.
Le shim d'injection est non-inlinÃ© sous GCC pour conserver les frontiÃ¨res de remplacement new/delete
et Ã©viter son faux diagnostic de familles d'allocation ; aucun avertissement produit n'est dÃ©sactivÃ©.

Limites explicites : coÃ»t des registrations/factories, nodes/buckets du registre, objets crÃ©Ã©s par
les handlers, copies de snapshots exportÃ©es et mÃ©tadonnÃ©es des allocateurs non admis par ce lot.
Pas de gain de latence revendiquÃ©, de plafond RSS, ni de preuve de navigation Minecraft rÃ©elle.
Les logs de validation et de reproduction sont regroupÃ©s sous `build/action-budget-*`.

Validation : 65/65 tests natifs complets et 55/55 minimaux, DLL Windows reconstruite, tests
`action-lifecycle` et `navigation-service` sous MSVC, bindings Java Linux/Windows, six intÃ©grations
Minecraft simulÃ©es et deux consommateurs du SDK minimal installÃ©. Clang-tidy est vert sur les
quatre unitÃ©s contrÃ´lÃ©es ; format et contrats documentaires passent. Le balayage GCC couvre cinq
allocations callback et quatre externes, contre quatre/trois sous MSVC ; chaque erreur restitue
sa charge. Cent rÃ©pÃ©titions Linux passent. Memcheck avec injection active : 223 allocations et
libÃ©rations, zÃ©ro octet restant et zÃ©ro erreur. Aucune preuve de mouvement Minecraft rÃ©el ni de
gain CPU n'est dÃ©duite de ces validations.

### Look-ahead contraint aprÃ¨s Ã©chec du lissage â€” `fallback-steering`

DÃ©faut reproduit : un corridor Ground en L et un budget de deux Ã©chantillons empÃªchent le fitting.
Le plan conserve son oracle, mais le controller ne le consultait que pour une courbe continue :
le fallback discret visait alors au travers de l'angle absent. La mÃªme rÃ©gression expose une
position sur un autre Ã©tage acceptÃ©e et deux plans connus invalides (gabarit incompatible ou
corridor mal formÃ©) installÃ©s comme s'ils Ã©taient exÃ©cutables.

DÃ©cision : adopter un contrÃ´le commun des cibles de suivi, sans supprimer le fallback utile.
Avant progression du curseur ou arrivÃ©e, un balayage dÃ©gÃ©nÃ©rÃ© vÃ©rifie le corps observÃ©. Le suivi
continu comme discret valide ensuite la corde vers le look-ahead avec le mÃªme oracle retenu.
Si elle est refusÃ©e, il divise par deux la distance le long du parcours, au plus selon
`maximumSteeringRefinements`. Une exhaustion produit une commande invalide, jamais une cible non
vÃ©rifiÃ©e. Les plans connus incompatibles/mal formÃ©s sont refusÃ©s sans remplacer le plan installÃ©.
Leur chemin reste disponible pour le diagnostic, ce qui ne constitue pas une autorisation de marche.

Le helper privÃ© partagÃ© ne possÃ¨de aucun Ã©tat et n'alloue rien. Au plus R+2 appels Ã  l'oracle par
update (support initial et R+1 candidats), sans rÃ©pÃ©ter le contrÃ´le d'une cible dÃ©jÃ  acceptÃ©e.
La recherche discrÃ¨te peut relire les segments Ã  chaque essai : O((R+1)N) hors coÃ»t gÃ©omÃ©trique,
O(1) mÃ©moire supplÃ©mentaire. Le suivi sans oracle garde sa sÃ©mantique historique non certifiÃ©e.
La marge Ground est l'inset supplÃ©mentaire, le gabarit physique Ã©tant dÃ©jÃ  Ã©rodÃ© ; un oracle
volumique reÃ§oit au contraire son rayon complet. Aucun paramÃ¨tre de rÃ©glage supplÃ©mentaire.

Contrats : `motion/following/navigation_path_follower.h`, `motion/control/movement_controller.h`
et helper privÃ© `motion/following/steering_visibility.h`. La signature C++ du follower Ã©volue
(les appels source Ã  trois arguments restent valides via les valeurs par dÃ©faut) ; les consommateurs
C++ doivent recompiler. Aucun layout ou symbole C/Java n'est ajoutÃ©, et aucun calcul n'est dupliquÃ©
dans Minecraft. Son Engine consomme le mÃªme controller pour activer les segments.

RÃ©gressions : `ground-trajectory` teste l'angle en L, la progression autour de l'angle, un budget
de correction nul, l'inset positif, le mauvais Ã©tage et une arrivÃ©e proche mais non supportÃ©e.
Le budget nul est testÃ© sur le follower directement ; la politique Engine conserve sa borne
minimale de un. L'intÃ©gration rÃ©elle C/Java refusait dÃ©jÃ  le corridor non certifiable dans ce lot,
mais son ancien test attendait encore l'activation : il vÃ©rifie maintenant le refus de navigation,
le diagnostic de prÃ©requis et la conservation du chemin source.

Le rejeu Minecraft simulÃ© a rÃ©vÃ©lÃ© une incohÃ©rence de frontiÃ¨re : `contains(p)` acceptait un
atterrissage situÃ© sur une arÃªte Ã©rodÃ©e, mais `permitsSegment(p,p,0)` le refusait. La sonde native
reproduit `valid=1 contains=1 stationary=0 inward=0` avant correction. Pour un inset nul, l'oracle
accepte dÃ©sormais la surface fermÃ©e aprÃ¨s vÃ©rification de couverture et de connectivitÃ© rÃ©elles.
Il ne soustrait aucun epsilon aux distances et conserve le rejet des tubes positifs trop proches,
des trous et des contacts ponctuels entre surfaces dÃ©connectÃ©es. Le scÃ©nario Minecraft passe
sans changement de ses positions, aprÃ¨s correction de l'oracle natif.

Le contrat `path-following` continue de vÃ©rifier l'absence d'allocation du suivi historique.
Ce lot certifie la position observÃ©e et la corde cible, pas le mouvement accÃ©lÃ©rÃ©/jerkÃ© ultÃ©rieur,
les commandes Minecraft, ni la rÃ©ussite du saut en jeu. Aucun gain temporel global n'est revendiquÃ©.
Les logs de reproduction et validation sont regroupÃ©s sous `build/fallback-steering-*`.

Validation du lot : 65/65 tests natifs complets et 55/55 sans Ground/avoidance ; trois tests
de suivi sous MSVC et cent rÃ©pÃ©titions chacun sous Linux ; suites Java 25 Linux/Windows ; six
scÃ©narios Minecraft natifs simulÃ©s sans Ã©chec ni skip ; deux consommateurs SDK installÃ©s.
Clang strict valide les quatre unitÃ©s modifiÃ©es. Memcheck du cas Ground : 7 270 allocations et
libÃ©rations, zÃ©ro erreur et zÃ©ro octet retenu en sortie. Le benchmark historique garde zÃ©ro
allocation pour 1 000 activations partagÃ©es et 10 000 updates ; ses temps collectÃ©s pendant les
builds concurrents ne sont pas utilisÃ©s pour annoncer un gain. Le suivi contraint appelle encore
un oracle qui utilise son propre scratch O(T) : ce lot n'en supprime pas les allocations et ne
ferme pas l'admission mÃ©moire transversale. La fluiditÃ© en jeu reste Ã  vÃ©rifier sur un rapport frais.

### Admission partagÃ©e jusque dans la recherche Surface â€” `surface-scratch`

DÃ©faut reproduit sur une grille de 8 192 triangles : un planner dotÃ© de seulement 32 Kio
acceptait une requÃªte Surface parce que ses tableaux de recherche Ã©taient allouÃ©s hors ledger.
Le budget couvrait les mÃ©tadonnÃ©es multi-domaines, pas le travail du provider appelÃ©.

DÃ©cision : propager le ledger de l'Engine par `QueryControl::memoryBudget`, contexte d'exÃ©cution
possÃ©dÃ© partagÃ©, exclu de `QueryPathPolicy` et des clÃ©s du cache. Le planner utilise son budget
configurÃ© lorsqu'il existe ; sinon il conserve celui reÃ§u. Il ne modifie pas les options du
caller. Les providers reÃ§oivent cette mÃªme identitÃ©, sans registre global/thread-local et sans
recrÃ©er un quota indÃ©pendant. Le contexte C++ change de taille et exige recompilation ; aucune
structure ABI C/Java ne change : `maximumRetainedBytes` de l'Engine pilote dÃ©jÃ  cette admission.

Surface utilise les `BudgetMemoryResource`/`BudgetAllocator` existants pour ses cinq conteneurs
temporaires : records A*, frontier, chaÃ®ne de parents, portails dÃ©pliÃ©s, coins du funnel.
Un refus survient avant l'allocation correspondante, y compris pendant le chevauchement ancien/
nouveau buffer d'une croissance. Une ressource appartient Ã  un appel et survit Ã  ses conteneurs ;
les appels concurrents/nestÃ©s ne partagent que le compteur atomique. Les Ã©ventuelles rÃ©clamations
de cache se font hors du verrou du provider. SuccÃ¨s, refus, interruption et exception libÃ¨rent
les rÃ©servations par destruction ; seul le refus d'admission devient `budgetExceeded`, pas une
allocation systÃ¨me dÃ©faillante dÃ©guisÃ©e en quota. Aucun chemin incomplet n'est publiÃ©.

La gÃ©omÃ©trie, les coÃ»ts, le dÃ©pliage et le funnel ne changent pas. ComplexitÃ© de recherche et de
reconstruction inchangÃ©e ; admission atomique O(1) par allocation/libÃ©ration, hors Ã©ventuelle
Ã©viction de cache. Tests : pression disponible de 0 Ã  512 Kio, identitÃ© transmise, prioritÃ© du
ledger du planner, chemin strictement identique lorsque l'admission rÃ©ussit, annulation avant
allocation et relance aprÃ¨s libÃ©ration. Le test Java parcourt Engine â†’ C â†’ Surface et vÃ©rifie
le diagnostic prÃ©cis de refus dans le provider, distinct d'un Ã©chec de publication ultÃ©rieur.

Le benchmark Surface conserve 50 requÃªtes, 8 192 triangles et la mÃªme erreur de longueur maximale
autorisÃ©e ; il passe maintenant par un ledger de 4 Mio et exige zÃ©ro charge temporaire rÃ©siduelle.
Les temps restent de la tÃ©lÃ©mÃ©trie, pas une accÃ©lÃ©ration revendiquÃ©e. Aucune valeur de configuration
par dÃ©faut ne change. La rÃ©fÃ©rence du schÃ©ma et les contrats C++/C/Java dÃ©crivent la couverture.

Limites : le rÃ©sultat `Path` et ses snapshots, le build du graphe Surface, les autres providers,
les copies de contrÃ´le, le fitting et les mÃ©tadonnÃ©es d'allocateur ne sont pas admis par ces cinq
conteneurs. Les couches de rÃ©tention existantes restent responsables de leurs propres payloads.
Cela Ã©tend le budget commun sans le dÃ©clarer globalement complet. Surface reste point-agent :
le modÃ¨le du corps sur murs/plafonds et son oracle MotionPlan sont encore Ã  dÃ©finir/implÃ©menter.
Preuves et mesures du lot : `build/surface-scratch-*`.

Validation : 65/65 tests natifs complets, 55/55 minimaux, deux rÃ©gressions sous MSVC,
cent rÃ©pÃ©titions des tests Surface/admission sous Linux, suites Java 25 Linux/Windows et six
scÃ©narios Minecraft simulÃ©s sans Ã©chec ni skip. Les deux consommateurs SDK installÃ©s passent,
ainsi que Clang strict sur sept unitÃ©s et les contrÃ´les de configuration/documentation/format.
Valgrind Surface : 72 392 allocations/libÃ©rations, zÃ©ro erreur et zÃ©ro octet retenu en sortie.

Le compteur historique `65350` Ã©tait pÃ©rimÃ© : l'exÃ©cutable prÃ©cÃ©dent du lot `fallback-steering`
retourne dÃ©jÃ  `62150`, confirmÃ© par GCC et MSVC aprÃ¨s changement. La baseline impose dÃ©sormais
ce compteur et les tailles de scÃ¨ne/nombre de requÃªtes au lieu de vÃ©rifier seulement leurs clÃ©s.
Mesure aprÃ¨s changement, cinq exÃ©cutions GCC 13 Release fixÃ©es au CPU 0 : mÃ©diane build 13,8651 ms,
50 requÃªtes 20,5222 ms, soit 410,443 Âµs/requÃªte ; les moyennes des runs vont de 404,777 Ã  413,795 Âµs.
Ces valeurs actualisent la tÃ©lÃ©mÃ©trie, sans comparaison de vitesse avec le binaire prÃ©cÃ©dent Debug
et sans prÃ©tendre mesurer des millions de triangles, le suivi ou le budget global complet.

### Admission des recherches SVO â€” `volume-scratch`

La rÃ©gression initiale reproduit huit contournements du ledger Ã©puisÃ© : A*, Theta*, Lazy Theta*
et A* cinÃ©matique, chacun avec et sans hiÃ©rarchie. La correction rÃ©utilise `BudgetAllocator`
pour les maps, sets et files de prioritÃ©, sans changer les fonctions de coÃ»t ni les rÃ¨gles de
relaxation. L'admission porte sur la capacitÃ© demandÃ©e avant allocation, y compris les buckets
et le chevauchement ancien/nouveau buffer. Une ressource par requÃªte reste vivante pendant la
reconstruction et le repli Ã©ventuel hors corridor hiÃ©rarchique ; elle ne sort jamais dans un Path.
Les quatre algorithmes partagent le mÃªme point de traduction de `MemoryBudgetExceeded` en
`budgetExceeded`, sans confondre un Ã©chec systÃ¨me d'allocation avec un refus de quota.

Les tests comparent le rÃ©sultat admis Ã  la rÃ©fÃ©rence sans budget, point par point, avec mÃªmes
longueur et expansions ; ils vÃ©rifient pression graduÃ©e, libÃ©ration et relance sans rebuild,
annulation aprÃ¨s expansion et prioritÃ© des interruptions dÃ©jÃ  demandÃ©es. Le contrat Engine/C/Java
utilise le rÃ©glage existant `maximumRetainedBytes`, sans nouvelle structure ABI ni algorithme Java.
Les preuves de validation de ce lot sont conservÃ©es sous `build/volume-scratch-*`.

Validation : 65/65 tests natifs complets et 55/55 minimaux, deux consommateurs SDK installÃ©s,
compilation de la DLL MSVC, suites Java 25 Linux/Windows et six scÃ©narios Minecraft simulÃ©s
(zÃ©ro Ã©chec, zÃ©ro skip). Cent rÃ©pÃ©titions du test pathfinding passent ; Valgrind relÃ¨ve
147 530 allocations/libÃ©rations, zÃ©ro erreur et zÃ©ro octet retenu. Clang strict passe sur les
six unitÃ©s modifiÃ©es, ainsi que format, contrats publics et cohÃ©rence de configuration gÃ©nÃ©rÃ©e.
Les benchmarks `kinematic-pathfinding` et `navigation-pipeline` conservent leurs 24 mÃ©triques
dÃ©terministes de rÃ©fÃ©rence. Leurs temps pris pendant les builds concurrents ne prouvent aucun
gain ni rÃ©gression de vitesse ; ces benchmarks n'activent pas encore le ledger de cette rÃ©gression.

Limites : projection/voisinage World, clearance, post-processing et Path retournÃ©s restent hors
de cette admission. Ni plafond RSS ni gain de vitesse ne sont revendiquÃ©s pour ce raccordement.
Le budget transversal reste ouvert dans `debt.md` ; supprimer ces calculs pour passer le test
ne serait pas une fermeture fonctionnelle.

### Voisinages bornÃ©s et projection dÃ©jÃ  libre â€” `world-query-stack`

La collecte des voisins rÃ©utilise un buffer de 26 coordonnÃ©es fourni par l'appelant :
`(2r+1)^3-1 = 26` pour le voisinage immÃ©diat `r=1`. L'ordre z/y/x, les connectivitÃ©s 6/18/26,
leur normalisation historique et le test de traversabilitÃ©/rayon sont inchangÃ©s. Planning rÃ©utilise
ce buffer dans A*, Theta*, Lazy Theta* (y compris rÃ©paration du parent) et A* cinÃ©matique.
Il n'existe plus de variante native allouant un vecteur pour cette collecte. L'API C++ demande
dÃ©sormais le stockage et retourne sa vue ; ses consommateurs doivent Ãªtre recompilÃ©s/adaptÃ©s.
Cette primitive n'est pas exposÃ©e directement en C/Java, dont les layouts ne changent pas.

`closestFree` valide d'abord l'entrÃ©e et le budget de visites, puis retourne directement son
origine si elle est traversable. Une origine bloquÃ©e conserve la recherche BFS bornÃ©e et ses
rÃ¨gles de projection ; rien n'est supprimÃ© de cette exploration. Les tests comparent 504 cas
de voisinage Ã  une rÃ©fÃ©rence sÃ©parÃ©e, avant/aprÃ¨s obstacle, avec sentinelles autour du buffer.

La mesure de rÃ©fÃ©rence du mÃªme benchmark, avant modification, donne pour 10 000 appels :
10 000 allocations/3 120 000 octets demandÃ©s pour les voisins, 40 000 allocations/6 960 000 octets
pour les projections dÃ©jÃ  libres. Le compteur est partagÃ© avec le benchmark de suivi, hors
production, et mesure les appels `operator new` scalaires, pas le RSS. Les nouvelles assertions
du benchmark exigent zÃ©ro allocation pour ces deux cas et prÃ©servent les checksums.
Logs, binaires avant/aprÃ¨s et captures perf/flamegraphs : `build/world-query-*`.

RÃ©sultat : 50 000 allocations deviennent zÃ©ro sur les 20 000 appels locaux Ã  rayon nul,
soit 10 080 000 octets de demandes cumulÃ©es Ã©vitÃ©s, pas une baisse Ã©quivalente du pic RSS.
Quinze paires GCC 13 Release alternÃ©es sur CPU 0, aprÃ¨s la fin des builds, donnent des mÃ©dianes
de 0,59 â†’ 0,40 Âµs pour les voisins et 0,10 â†’ 0,05 Âµs pour l'origine libre ; mÃ©dianes des rÃ©ductions
appariÃ©es d'environ 33 % et 50 %. Ces micro-mesures incluent le compteur d'allocations actif :
son coÃ»t disparaÃ®t aussi avec les allocations supprimÃ©es. Elles ne prouvent donc pas ces mÃªmes
pourcentages de gain en production ni sur un pathfinding complet. Le cas bloquÃ© reste comparable
(11,33 â†’ 11,24 Âµs). Les flamegraphs cycles:u/DWARF capturent 833 et 1 381 Ã©chantillons ; ils
n'isolent pas les allocations trÃ¨s brÃ¨ves des voisins. Leur disparition est prouvÃ©e par le compteur,
pas par une absence supposÃ©e dans les stacks Ã©chantillonnÃ©es. Les binaires conservÃ©s portent les
SHA-256 prÃ©fixÃ©s `fa5d9ec8dec2` (avant) et `8fe62cb051be` (aprÃ¨s).

Validation : 65/65 tests natifs complets, 55/55 minimaux, 504 cas de voisinage, cent rÃ©pÃ©titions
des deux tests World/pathfinding, deux consommateurs du SDK installÃ©, compilation MSVC et suites
Java 25 Linux/Windows. Les six scÃ©narios Minecraft simulÃ©s passent sans Ã©chec ni skip, sans preuve
de jeu rÃ©el. Clang strict passe sur neuf unitÃ©s, ainsi que les contrÃ´les docs/configuration/format
et les contrats des benchmarks World/suivi. Valgrind World : 1 247 allocations/libÃ©rations,
zÃ©ro erreur et zÃ©ro octet retenu. Le compteur partagÃ© est uniquement liÃ© aux deux benchmarks.

Limites : un cache de clearance Ã  rayon positif peut toujours allouer, et la projection bloquÃ©e
utilise encore des conteneurs dynamiques non admis. Cette optimisation ne ferme pas le budget
World complet et ne garantit pas un temps global de gÃ©nÃ©ration/pathfinding infÃ©rieur Ã  20 ms.

### Admission des projections World â€” `projection-scratch`

DÃ©faut reproduit : deux extrÃ©mitÃ©s identiques Ã  l'intÃ©rieur d'un bloc occupÃ© sont projetÃ©es
vers le mÃªme voxel libre avant la recherche. Le chemin trivial pouvait donc rÃ©ussir avec un
ledger Ã©puisÃ©, alors que la BFS avait allouÃ© sa file et son ensemble de cellules visitÃ©es.
La rÃ©gression Ã©choue sur l'ancienne implÃ©mentation avec le message
`blocked endpoint projection must not bypass a full budget via a trivial path`.

La file et l'ensemble utilisent dÃ©sormais une ressource PMR empruntÃ©e Ã  l'appelant. Planning
injecte sa ressource d'admission existante ; World ne dÃ©pend ni de Planning, ni d'un allocateur
privÃ©, ni de l'Engine. Les index du suivi inter-volumes et ses projections de portail partagent
le mÃªme ledger. Le coÃ»t algorithmique et l'ordre BFS restent inchangÃ©s : O(V+E), avec E <= 6V
sur la grille cardinale, et O(V) de mÃ©moire temporaire. Une origine libre conserve son retour
sans allocation ; une origine bloquÃ©e peut produire un refus de quota explicite, jamais un
faux `noPath`. Les allocations systÃ¨me dÃ©faillantes restent distinctes du dÃ©passement de quota.

Les callbacks d'allocation/rÃ©cupÃ©ration s'exÃ©cutent hors verrou Volume. La projection retient
son State partagÃ©, ce qui active le copy-on-write existant si un writer intervient. Elle voit
ainsi une gÃ©nÃ©ration cohÃ©rente sans allouer un nouveau wrapper Volume. Le planner capture la
rÃ©vision avant de projeter ses extrÃ©mitÃ©s et refuse leur mÃ©lange si le monde a changÃ©. Le test
de rÃ©entrance modifie rÃ©ellement le mÃªme volume dans un callback ; le test de rÃ©cupÃ©ration
vÃ©rifie le statut pÃ©rimÃ©, la libÃ©ration des rÃ©servations et la relance sur la nouvelle gÃ©nÃ©ration.

Le contrat C++ ajoute un paramÃ¨tre optionnel Ã  `closestFree` et une ressource optionnelle aux
settings spatiaux : les consommateurs C++ doivent recompiler. Aucun layout C/Java ne change ;
l'Engine utilise son budget existant. La ressource ne s'Ã©chappe pas dans les rÃ©sultats retournÃ©s.
Elle doit vivre pendant l'appel et accepter le modÃ¨le de concurrence de son utilisateur.

Limites : caches de clearance, sorties de batch/Path, sÃ©lection du graphe inter-volumes,
post-processing, copies de mutation concurrente et mÃ©tadonnÃ©es des allocateurs ne sont pas
couverts. Le polling d'annulation Ã  l'intÃ©rieur de la BFS n'est pas ajoutÃ© ici. Ce correctif
d'admission ne revendique pas de gain de vitesse ni de plafond RSS global.

Validation : 65/65 tests natifs complets et 55/55 minimaux ; les tests World/pathfinding passent
25 rÃ©pÃ©titions chacun. Deux consommateurs externes compilent et passent contre le SDK installÃ©.
Java 25 passe sur Linux et Windows avec un refus explicite `volume projection scratch` remontÃ©
de l'Engine. Les six scÃ©narios Minecraft simulÃ©s passent sans Ã©chec ni skip (pas de validation
en jeu rÃ©el). Clang strict passe sur les cinq unitÃ©s de production et les trois unitÃ©s de test/
consommation, ainsi que les contrÃ´les format, documentation et configuration. Valgrind World
observe 3 046 allocations/libÃ©rations, zÃ©ro erreur et zÃ©ro octet encore allouÃ© en sortie.

Quinze paires Release alternÃ©es, sur CPU 0 hors compilation, comparent le binaire prÃ©cÃ©dent
`8fe62cb051be` au nouveau `67a89d82914f` (prÃ©fixes SHA-256). Le cas bloquÃ© passe en mÃ©diane de
11,21 Ã  12,77 Âµs (+1,56 Âµs, environ +14 %) : le port PMR et la rÃ©tention de gÃ©nÃ©ration ont un
coÃ»t mesurable sur cette micro-scÃ¨ne. Les voisins restent Ã  0,39 Âµs et le point dÃ©jÃ  libre Ã 
0,05 Âµs Ã  la prÃ©cision du benchmark ; leurs compteurs restent Ã  zÃ©ro allocation. Les invariants
de connectivitÃ© sont inchangÃ©s (16 384 voxels accessibles, 15 360 retirÃ©s). Ce rÃ©sultat justifie
de conserver la prochaine optimisation du chemin d'allocation comme chantier mesurÃ©, et non
d'annoncer une accÃ©lÃ©ration. Les requÃªtes Engine sous pression et les grands mondes ne sont pas
reprÃ©sentÃ©s par ces micro-temps ; aucune extrapolation globale n'est faite.

### Validation gÃ©omÃ©trique des rails guidÃ©s â€” `guided-collision`

L'audit d'atterrissage distingue trois responsabilitÃ©s : le host observe la rÃ©alisation physique
de l'action, Motion/Engine vÃ©rifient le support de destination et la provenance du plan, et le
gÃ©nÃ©rateur de liens doit contrÃ´ler sa gÃ©omÃ©trie. Minecraft observe dÃ©jÃ  le dÃ©collage puis le
contact au sol ; ajouter un autre automate de contact dans ses bindings ne ferme pas le troisiÃ¨me
maillon. Le helper guidÃ© construisait seulement un descripteur : aucune donnÃ©e de collision ne
pouvait lui Ãªtre fournie. Le test de rÃ©fÃ©rence montre qu'il Ã©met un rail alors que l'oracle de la
scÃ¨ne rejette son segment intÃ©rieur. Il s'agit d'un contrat manquant, pas d'un rayon mal configurÃ©.

`buildGuided` et `addGuided` demandent dÃ©sormais un `TrajectoryConstraint` et acceptent un rayon
d'agent explicite. Le builder valide la polyline exacte, y compris ses extrÃ©mitÃ©s, sans accÃ¨s au
graphe. Si P est l'union de ses segments et B(r) la boule de rayon r, alors
`P + B(r) = union_i (segment_i + B(r))` : vÃ©rifier chaque balayage complet suffit pour cette
gÃ©omÃ©trie, sans Ã©chantillonner approximativement l'intÃ©rieur et sans inflation de courbure.
Le retour est vÃ©rifiÃ© sÃ©parÃ©ment pour un rail bidirectionnel, car le contrat d'oracle n'impose
pas la symÃ©trie. N sommets donnent N tests de couverture et N-1 balayages (2(N-1) bidirectionnels),
O(1) mÃ©moire supplÃ©mentaire hors vector d'entrÃ©e transfÃ©rÃ© et travail interne de l'oracle.

La rÃ©vision de collision est contrÃ´lÃ©e autour de la validation. Engine capture l'identitÃ© et la
rÃ©vision des deux providers, calcule hors verrou writer, puis recontrÃ´le ces provenances et le
stamp de collision avant publication transactionnelle. Un provider qui annonce une rÃ©vision zÃ©ro
doit respecter son contrat d'immuabilitÃ© ou Ãªtre remplacÃ© dans le registre. Les rejets ne publient
pas de lien partiel et n'effacent pas les enregistrements dÃ©jÃ  prÃ©sents. Une modification externe
faite pendant un callback n'est pas annulÃ©e : c'est le nouveau lien devenu pÃ©rimÃ© qui est refusÃ©.

Migration : les consommateurs C++ doivent fournir l'oracle, recompiler et prÃ©ciser le rayon
quand le corps n'est pas ponctuel. Aucun handler physique, registry d'actions, type de collision
parallÃ¨le ou copie du rail n'est ajoutÃ©. Les layouts C/Java ne changent pas : l'enregistrement
authored existant n'est pas requalifiÃ© en validation automatique. Le helper C++ n'est pas encore
exposÃ© avec son oracle retenu en C/Java.

Limites : une spline ou un mouvement rÃ©el qui s'Ã©carte du rail doit Ãªtre validÃ© sÃ©parÃ©ment ; les
coins de la polyline ne prouvent pas le respect des accÃ©lÃ©rations. Corps non sphÃ©riques, support
physique d'atterrissage, validation en jeu et invalidation future de la collision restent ouverts.
Ce lot ne change ni les touches Minecraft, ni le lissage/corridor de sa navigation Ground.

Validation : rÃ©gression rouge avant changement de contrat, puis 65/65 tests natifs complets et
55/55 minimaux. Le builder couvre cinq positions d'obstacle (extrÃ©mitÃ©s/sommets/intÃ©rieurs),
l'espace inconnu, le rayon positif et invalide, l'asymÃ©trie directionnelle, les rÃ©visions et des
rails de 2/3/64/1 024 points avec exactement 2(N-1) balayages bidirectionnels. La publication
couvre collision modifiÃ©e aprÃ¨s validation, provider remplacÃ©/rÃ©visÃ©, prÃ©servation et relance.
Les deux scÃ©narios natifs passent 25 rÃ©pÃ©titions chacun. Valgrind : zÃ©ro erreur et zÃ©ro octet
restant, pour le builder (284 allocations/libÃ©rations) et le runtime minimal (65 720).
Clang strict passe sur les deux unitÃ©s de production, les deux scÃ©narios et le consommateur SDK.
Deux consommateurs externes passent contre les headers/libs installÃ©s ; les suites Java 25
Linux/Windows et les six scÃ©narios Minecraft simulÃ©s passent Ã©galement, sans preuve de jeu rÃ©el.
Le format et les contrÃ´les docs/configuration passent. Aucun gain de temps n'est revendiquÃ© :
les balayages ajoutent un travail nÃ©cessaire, dont l'oracle conserve ses propres coÃ»ts et budgets.

### Raccordement des rails guidÃ©s Ã  l'Engine â€” lot `guided-engine`

`NavigationEngine::connectGuidedRegions` accepte le descripteur complet, un
`TrajectoryConstraint` empruntÃ© et le rayon sphÃ©rique. Le service utilise le mÃªme orchestrateur
transactionnel que les helpers, sans reconstruire les tangentes, vitesses, coÃ»ts ou donnÃ©es hÃ´te.
`validateGuided` est le contrÃ´le commun aux donnÃ©es authored et au builder. Il exige l'Ã©galitÃ©
des endpoints du lien avec ceux du rail : certifier une autre polyline ne serait pas une preuve.

La preuve gÃ©omÃ©trique reste l'union des balayages des segments, avec un appel par orientation
requise, O(N) appels et O(1) mÃ©moire auxiliaire hors descripteur et transaction. Le plan de
publication capture les identitÃ©s/rÃ©visions avant l'oracle puis les recontrÃ´le avant commit.
Les callbacks gÃ©omÃ©triques ne sont pas exÃ©cutÃ©s sous le verrou de prÃ©paration de l'Engine.
Cela ne certifie ni une spline substituÃ©e par l'hÃ´te, ni les accÃ©lÃ©rations/contact physique,
ni l'occupation future. L'oracle n'est pas conservÃ©. L'entrÃ©e authored non validÃ©e reste explicite.

RÃ©gressions : `kinematic-link-builder` contrÃ´le les endpoints divergents ; `spatial-runtime`
contrÃ´le la conservation des mÃ©tadonnÃ©es ; `navigation-engine` contrÃ´le la faÃ§ade, le nombre
exact de balayages, l'obstacle et la suppression d'une rÃ©gion pendant le callback. L'exposition
C/Java de cet oracle reste ouverte : ne pas confondre la faÃ§ade C++ avec la clÃ´ture des bindings.

Validation du lot : 65/65 tests natifs complets et 55/55 minimaux, deux consommateurs du SDK
installÃ© (dont un appel rÃ©el Ã  `connectGuidedRegions`), suites Java 25 Linux/Windows et six
scÃ©narios Minecraft simulÃ©s. Les trois scÃ©narios ciblÃ©s passent chacun 25 rÃ©pÃ©titions. Valgrind
sur `navigation-engine` : zÃ©ro erreur et zÃ©ro octet restant, 2 876 allocations/libÃ©rations.
Clang strict passe sur les quatre unitÃ©s de production, les trois tests et le consommateur SDK ;
les contrÃ´les docs/configuration passent. La DLL Windows a Ã©tÃ© reconstruite. Ces rÃ©sultats ne
prouvent ni l'exÃ©cution en jeu rÃ©el ni un gain de performance ; aucun gain chiffrÃ© n'est revendiquÃ©.

### Oracle guided C/Java â€” `guided-abi`

La faÃ§ade validÃ©e est exposÃ©e par une seule fonction ABI 1.27. Le contrat `TrajectoryConstraint`
reste au kernel ; C transporte trois callbacks synchrones et Java les adapte via FFM. L'adaptateur
C copie le petit descripteur de fonctions et traduit les valeurs, sans approximation gÃ©omÃ©trique
ni nouvelle logique de publication. Le rail passe une seule fois dans le validateur existant.
La gÃ©omÃ©trie doit couvrir tous les segments ; un oracle permissif Ã  tort ne fournit aucune preuve.

Les pointeurs de callback dÃ©signent des valeurs locales, empruntÃ©es uniquement pendant l'appel.
Le cÃ´tÃ© Java les copie immÃ©diatement en valeurs Java et ferme son arena au retour. Toute exception
de callback entraÃ®ne un refus cÃ´tÃ© natif avant publication ; l'exception originale est rÃ©Ã©mise
une fois de retour en Java. La protection de handle commune interdit la fermeture de l'Engine
pendant cet emprunt, sans tenir un verrou Java pendant l'exÃ©cution de l'oracle. Elle ne prÃ©tend
pas rendre le SDK entier multithread-safe. Les anciennes entrÃ©es authored restent distinctes.

Le coÃ»t supplÃ©mentaire est le transport FFM, O(N) callbacks et allocations de valeurs Java selon
la longueur du rail ; aucun gain de performance n'est revendiquÃ©. Pour les grands volumes, un
oracle natif restera prÃ©fÃ©rable Ã  un callback triangle par triangle. Le budget global, la
gÃ©nÃ©ration balistique Ã©trangÃ¨re et la recertification aprÃ¨s mutation future restent ouverts.

RÃ©gressions : `c-api-guided-links` teste les trois erreurs de callback, le refus gÃ©omÃ©trique,
le boolÃ©en invalide, le stamp modifiÃ©, la structure courte, le callback absent, les endpoints
divergents et la relance sans ID intermÃ©diaire publiÃ©. `JavaGuidedLinkTest` teste les mÃªmes
frontiÃ¨res de transport, les exceptions originales, `Error`, le stamp nul, le thread d'appel,
la fermeture rÃ©entrante et la rÃ©utilisation de l'Engine. Les tailles/offsets sont comparÃ©s aux
compilateurs natifs, et les anciennes tables ABI restent soumises aux tests de compatibilitÃ©.

Validation du lot : 66/66 tests natifs complets, 56/56 minimaux, deux consommateurs SDK installÃ©s,
suites Java 25 Linux/Windows avec appels FFM rÃ©els, six scÃ©narios Minecraft simulÃ©s. L'ABI 1.27,
ses offsets et le nouvel export sont vÃ©rifiÃ©s ; les prÃ©cÃ©dents contrats restent valides. Clang
strict, format, Javadoc stricte et contrÃ´les docs/configuration passent. Le test C passe 25
rÃ©pÃ©titions ; Valgrind ne dÃ©tecte aucune erreur ni mÃ©moire restante (189 allocations/libÃ©rations).
La DLL MSVC et son outil de layout ont Ã©tÃ© reconstruits. Aucun essai Minecraft rÃ©el ni comparatif
de vitesse n'est inclus dans cette validation.

### Contact frais Ã  l'atterrissage â€” `landing-contact`

DÃ©faut reproduit dans le rejeu Minecraft : le host confirme un atterrissage, puis perd le contact
avant l'update natif suivant. Une position Ã  seulement 0,01 unitÃ© au-dessus du sol reste compatible
avec la tolÃ©rance du corridor ; elle ne prouve pas un contact physique. La rÃ©gression ajoutÃ©e
Ã©chouait sur la reprise du segment suivant. Le contrat corrigÃ© conserve deux validations distinctes :
contact observÃ© dans la simulation **et** appartenance gÃ©omÃ©trique au support de destination.

`MovementState.support` transporte une observation `unknown/unsupported/supported`. Une politique
`requireLandingSupport`, capturÃ©e au dÃ©but de l'action, impose `supported` quand le kernel consomme
le succÃ¨s. Elle est inactive par dÃ©faut pour ne pas assimiler tous les domaines au sol. Minecraft
l'active sur les links Ground et fournit `PlayerFrame.onGround`, sans rÃ©implÃ©menter l'admission.
Les modes callback et externe utilisent la mÃªme dÃ©cision O(1), sans allocation ; le timeout reste
prioritaire. L'observation invalide n'est ni dÃ©duite d'une vitesse nulle ni rÃ©parÃ©e par projection.

ABI 1.28 et Java exposent observation, politique et exigence capturÃ©e. Un seul dÃ©codeur natif lit
`MovementState` pour le contrÃ´leur autonome et l'Engine. Les anciens prÃ©fixes C restent acceptÃ©s,
avec contact inconnu et politique dÃ©sactivÃ©e lorsqu'ils ne fournissent pas les nouveaux champs.
La table de fonctions reste inchangÃ©e. Tests : matrice de 24 cas callback/externe, exigence active
ou non, trois observations et Ã©chÃ©ance atteinte ou non ; prÃ©fixes C, valeur Ã©trangÃ¨re invalide,
transport Java et sept scÃ©narios Minecraft simulÃ©s. Il s'agit d'une correction de fiabilitÃ©,
pas d'un gain de performance revendiquÃ©. La certification des corps non sphÃ©riques, la stabilitÃ©
future du sol et l'exÃ©cution Minecraft rÃ©elle restent Ã  dÃ©montrer dans KIN-001.

Validation du lot : 66/66 tests natifs complets, 56/56 sans Ground/avoidance, deux consommateurs
du SDK installÃ©, suites Java 25 Linux/Windows avec layout ABI rÃ©el et sept scÃ©narios Minecraft
simulÃ©s. Les deux tests d'actions passent dix rÃ©pÃ©titions chacun. Valgrind ne trouve ni erreur
ni allocation restante dans `action-lifecycle`, `c-api` (prÃ©fixe MovementState allouÃ© sur exactement
68 octets) et `provider-link-motion`. Clang strict sur les neuf unitÃ©s C++ modifiÃ©es et le test C,
format, Javadoc, documentation des 99 headers/14 stratÃ©gies et configuration passent. Le seul
changement de baseline numÃ©rique est le zÃ©ro d'initialisation du nouveau champ d'information ABI,
pas une valeur de rÃ©glage produit. La DLL Windows finale a Ã©tÃ© reconstruite et rejouÃ©e.

### Rails immuables partagÃ©s et admis â€” `link-sharing`

**DÃ©cision : adopter.** Le profil de republication montrait des copies de `Vec3` dans les
enregistrements, checkpoints et orientations avant mÃªme toute recherche. HypothÃ¨se vÃ©rifiÃ©e :
un rail inchangÃ© n'a pas Ã  Ãªtre recopiÃ© lorsqu'un provider est republiÃ©. Le registre transfÃ¨re
son buffer dans un payload immuable unique ; les snapshots/checkpoints partagent son ownership.
Les orientations empruntent le mÃªme payload et ne portent qu'un sens. L'assembleur inverse
uniquement la copie du rail sÃ©lectionnÃ©, avec Ã©change/nÃ©gation des tangentes, sans modifier
l'enregistrement ni les autres lecteurs. Aucun point, sens ou mÃ©tadonnÃ©e n'est supprimÃ©.

Pour T links totalisant P points, une publication conserve O(T) mÃ©tadonnÃ©es, sans O(P) copie de
rails. Une contrainte de rÃ©sultat de K points coÃ»te toujours O(K) : l'API publique restitue une
valeur indÃ©pendante. Le ledger admet `sizeof(payload) + capacity(guidePoints) Ã— sizeof(Vec3)`
avant la nouvelle allocation de payload ; l'entrÃ©e dÃ©jÃ  possÃ©dÃ©e est dÃ©placÃ©e. Un lecteur ancien
conserve sa charge aprÃ¨s remplacement/suppression du link ou destruction du planner. Sous le
verrou du registre, le refus est immÃ©diat, sans callback d'Ã©viction rÃ©entrant. Les coÃ»ts des
conteneurs, control blocks, buffers d'entrÃ©e et rÃ©sultats restent distincts : pas de plafond RSS
revendiquÃ©. La gÃ©nÃ©ration automatique conserve encore son export temporaire de transitions.

ScÃ¨ne reproductible `multi-domain-benchmark --link-publication` : 64 links bidirectionnels de
4 096 points, 30 transactions de remplacement du mÃªme provider, prÃ©paration hors mesure.
Le benchmark vÃ©rifie les 4 096 points dans les deux sens aprÃ¨s publication. La sonde des
allocations C++ scalaires mesure **474 152 880 â†’ 450 240 octets cumulÃ©s** et **10 500 â†’ 1 080
allocations** sur les republications, soit âˆ’99,905 % d'octets. Ce n'est ni le pic mÃ©moire, ni le
temps de construction Ground, ni une mesure de gameplay. Le contrat de rÃ©gression refuse que
ces 30 republications allouent autant qu'une seule copie intÃ©grale des rails ; il ne dÃ©pend pas
de la vitesse de la machine. Il est raccordÃ© aux contrats CTest des benchmarks.

Trois passages Release alternant les binaires avant/aprÃ¨s donnent 195,271â€“199,128 ms contre
0,112â€“0,161 ms pour les 30 publications, avec les mÃªmes compteurs Ã  chaque passage. Le kernel
est compilÃ© en Release et le pilote en `-O2` dans les deux binaires ; la baseline conserve le
kernel de `8b62e897`. En Debug, la mÃªme scÃ¨ne donne 638,91 â†’ 1,484 ms. Ces petits Ã©chantillons
ne constituent pas une distribution de latence en production. Le gain d'allocations est la
mÃ©trique du commit ; le calcul des meshes et les performances Minecraft restent hors mesure.

Les captures `perf` CPU-clock/DWARF et flamegraphs sont sous `build/link-sharing-before.*` et
`build/link-sharing-after.*`. Le profil avant contient 517 Ã©chantillons ; le travail aprÃ¨s Ã©tant
beaucoup plus court, ses 36 Ã©chantillons ne permettent pas une attribution fine des coÃ»ts
restants. Les compteurs d'allocations et l'absence de duplication des buffers sont les preuves
principales, pas la comparaison de la largeur de ces deux flamegraphs.

RÃ©gressions : saturation de l'admission avant insertion/mise Ã  jour, ancien graphe inchangÃ©,
capacitÃ© rÃ©servÃ©e supÃ©rieure Ã  la taille, partage physique des deux sens, checkpoint sans
double charge, rollback, coexistence ancien/nouveau payload et dernier lecteur survivant au
registre. C et Java vÃ©rifient le statut mÃ©moire sur le mÃªme chemin Engine, sans nouveau champ
ABI ni politique dupliquÃ©e. Le timeout des portails est contrÃ´lÃ© sÃ©parÃ©ment de la restitution
du scratch, puis la suppression du portail vÃ©rifie la restitution de sa charge persistante.

Validation : 66/66 tests natifs complets et 56/56 sans Ground/avoidance ; contrat CTest de
republication exÃ©cutÃ© ; trois tests de graphes/portails/links rÃ©pÃ©tÃ©s vingt fois ; deux
consommateurs du SDK installÃ©. Java 25 Linux et Windows passent avec la bibliothÃ¨que rÃ©elle ;
les sept scÃ©narios Minecraft simulÃ©s passent sur la DLL Windows reconstruite. Valgrind ne
signale aucune erreur ni allocation restante dans `multi-domain` (740 allocations/libÃ©rations),
`continuous-portals` (687) et `c-api-guided-links` (233). Le linter strict des neuf unitÃ©s C++
et du test C, la documentation structurÃ©e, Javadoc et les contrÃ´les de configuration passent.
Logs et mesures : `build/link-sharing-*`. Ni exÃ©cution en jeu ni plafond mÃ©moire global validÃ©s
par ce lot ; les exclusions restent consignÃ©es dans PUB-001.

### Mutations isolÃ©es avec rollback commun â€” `graph-mutation`

**DÃ©cision : adopter, correction prÃ©alable Ã  l'admission des mÃ©tadonnÃ©es.** Une allocation ratÃ©e
hors `GraphTransaction` laissait parfois le registre modifiÃ© derriÃ¨re l'ancien snapshot. La
gÃ©nÃ©ration automatique pouvait mÃªme publier le nouveau provider avant l'Ã©chec de ses connexions.
Les appels mutateurs isolÃ©s du planner utilisent dÃ©sormais le scope existant ; ceux d'un batch
explicite le rejoignent sans checkpoint additionnel. La prÃ©paration du rapport retournÃ© prÃ©cÃ¨de
le commit. Un remplacement de domaine incompatible est refusÃ© avant toute suppression des links
gÃ©nÃ©rÃ©s. Les deux branches de gÃ©nÃ©ration immÃ©diate dupliquÃ©es sont retirÃ©es : la rÃ©conciliation
est effectuÃ©e au commit dans les deux modes.

Invariant : aprÃ¨s exception d'un appel isolÃ©, graphes publiÃ©s, registre, providers et propriÃ©tÃ©
des links gÃ©nÃ©rÃ©s restent Ã  l'Ã©tat prÃ©cÃ©dent ; les identifiants consommÃ©s ne sont pas rÃ©utilisÃ©s.
Dans un batch explicite, son propriÃ©taire doit laisser le scope s'abandonner aprÃ¨s exception.
CoÃ»t : O(providers + transitions) de mÃ©tadonnÃ©es de checkpoint pour un appel isolÃ©, payloads
partagÃ©s ; aucun checkpoint supplÃ©mentaire pour ses appels internes ou ceux d'un batch existant.
Ce n'est pas un gain CPU et ces mÃ©tadonnÃ©es restent Ã  admettre dans le ledger global.

`multi-domain-publication` injecte successivement un Ã©chec sur chaque allocation des dix mutations,
avec et sans gÃ©nÃ©ration automatique (20 variantes), contrÃ´le sÃ©parÃ©ment le snapshot et le registre
dans une transaction suivante, puis rejoue l'opÃ©ration. Le remplacement de domaine invalide est
testÃ© seul et dans un batch. Les rÃ©gressions Ã©chouent contre le SDK prÃ©servÃ© de `c5ed616e`.
Le balayage exige une injection effective : Valgrind doit utiliser
`--soname-synonyms=somalloc=nouserintercepts` pour ne pas remplacer le hook de l'exÃ©cutable.
Sans cette option, un passage Â« vert Â» sans panne injectÃ©e n'est pas une preuve du rollback.
Les sources du test restent indÃ©pendantes de Ground et aucun point d'injection n'est ajoutÃ© au kernel.

Le benchmark ajoute `--standalone-publication` Ã  la mÃªme scÃ¨ne de 64 rails Ã— 4 096 points et
30 remplacements. Comparaison des kernels Debug `c5ed616e`/corrigÃ© avec le mÃªme pilote `-O2` :
mode isolÃ© 930 â†’ 1 080 allocations et 398 160 â†’ 450 240 octets cumulÃ©s, soit 1 736 octets
additionnels par remplacement pour son checkpoint. Un passage donne 1,091 â†’ 1,210 ms ; ce
petit Ã©chantillon n'est pas un percentile de production. En batch explicite : 1 080 allocations
et 450 240 octets avant/aprÃ¨s, donc le partage des rails reste intact. Aucun gain de vitesse
n'est revendiquÃ© pour ce correctif ; regrouper les mutations reste le contrat efficace.

Validation : suites natives 67/67 complÃ¨tes et 57/57 minimales ; injections GCC et MSVC ;
Java 25 Linux/Windows et sept scÃ©narios Minecraft simulÃ©s sur la DLL reconstruite. Documentation
structurÃ©e, format et linter strict des unitÃ©s modifiÃ©es passent. Traces de reproduction,
injection, mesures et validation : `build/graph-mutation-*`. Ce lot ne ferme pas l'admission des
mÃ©tadonnÃ©es du graphe dans le ledger, ni l'atomicitÃ© de toutes les mutations Engine/World.
Les deux consommateurs du SDK installÃ© passent Ã©galement. Le contrÃ´le Valgrind final, avec
injection active, compte 42 183 allocations/libÃ©rations, aucune erreur et aucun octet restant.

### RÃ©paration des points de fitting au bord Ground â€” `ground-turn`, 8 septembre 2026

**DÃ©cision : adopter, correctif gÃ©omÃ©trique sans gain CPU revendiquÃ©.** Le fixture
Minecraft `previewPreservesATurnAndTheExplicitDiscreteFallback` est extrait dans
`native/tests/ground_trajectory_tests.cpp::previewGroundTurn`. GÃ©omÃ©trie de quatre
triangles, links dÃ©sactivÃ©s, rayon 0,2, hauteur 1,8, raster 0,25 Ã— 0,1, dÃ©part
`(-3, 0, 0)` et arrivÃ©e `(0, 7, 0)` : le test natif reproduit le refus initial.

L'oracle est cohÃ©rent : le chemin sÃ©lectionnÃ© contient le sommet du bord intÃ©rieur
`(-1.5, 2.25, 0.1)`. Ses segments de rayon nul sont supportÃ©s ; leur enveloppe
cubique, mÃªme rÃ©duite d'environ 0,0108 Ã  0,0000026, touche encore la frontiÃ¨re.
Les douze rÃ©ductions de tangentes gardent ce point fixe. Le corridor, le support
et les prÃ©dicats de collision ne sont donc pas assouplis pour contourner le refus.

Le fitter commun garde le Path source complet et prÃ©pare sÃ©parÃ©ment ses points
internes. Lors d'un Ã©chec, il essaie deux positions sur la bissectrice de jambes
incidentes de mÃªme longueur : d'abord vers l'extÃ©rieur du virage concave, puis
vers l'intÃ©rieur pour un bord convexe. Le dÃ©placement est bornÃ© par la plus
courte jambe source. Chaque point dispose d'une seule paire de candidats non nuls,
dans les itÃ©rations de rÃ©paration existantes ; les extrÃ©mitÃ©s restent exactes.
Les voisins dÃ©jÃ  rÃ©parÃ©s permettent de dÃ©gager les points densifiÃ©s d'un bord droit.
Un dÃ©placement nul ne consomme pas cette tentative. Les deux segments incidents
sont contrÃ´lÃ©s avant de retenir le candidat ; toute la courbe est ensuite refittÃ©e
et recertifiÃ©e, avec une tangente commune Ã  chaque raccord. La rÃ©duction des
tangentes reprend lorsqu'aucun point ne bouge. Aucun rÃ©sultat partiel n'est publiÃ©.

CoÃ»t : scratch O(points source + Ã©chantillons), au plus quatre vÃ©rifications de
segments supplÃ©mentaires par point intÃ©rieur pour la paire de candidats. Le
plafond d'itÃ©rations borne la propagation sur les longs bords ; ce correctif n'est
pas un solveur complet de toutes les courbes gÃ©omÃ©triquement rÃ©alisables. Le
budget d'Ã©chantillons, l'inset corporel, les trous, les Ã©tages et les changements
de stamp gardent leurs refus explicites. Aucun changement ABI ou rÃ©glage produit.
Le contrat normatif est dans `navigation_trajectory.h`.

Validation gÃ©omÃ©trique : 16 L rasterisÃ©s (demi-largeur 2 ou 0,75 ; translation
nulle ou `(64, -32, 4)` ; miroir ou non ; parcours dans les deux sens), plus le
bord convexe synthÃ©tique. Chaque courbe contrÃ´le 2 001 Ã©chantillons : support,
cordes, endpoints exacts, absence de retour en arriÃ¨re et tangentes rÃ©guliÃ¨res.
Sur les L, courbure maximale mesurÃ©e entre 3,672 et 20,584 et produit scalaire
minimal entre tangentes successives supÃ©rieur Ã  0,99863. Ce sont des mesures
spatiales, pas des bornes de jerk ou une preuve de confort physique. La courbe
convexe se simplifie en droite. L'inset impossible conserve `fittingFailed`, et
les 16 budgets de deux Ã©chantillons conservent `sampleBudgetExceeded` avec la route
et le snapshot source intacts. Le test Java n'accepte plus un Ã©chec de fitting
imprÃ©vu dans la branche au budget normal.

Reproduction et rÃ©sultats locaux : `build/ground-turn-before.log`,
`build/ground-turn-probe.log`, `build/ground-turn-variants.log`. Le fixture et ses
assertions sont versionnÃ©s ; les logs ne sont pas nÃ©cessaires pour le rejouer.
La suite native complÃ¨te GCC 13/WSL passe 74/74 tests, et la configuration minimale
Release sans Ground/avoidance passe 64/64 tests. Java 25 passe sa suite ABI rÃ©elle ;
le module Minecraft passe 17 tests natifs et 13 tests ordinaires, zÃ©ro Ã©chec/ignorÃ©.
Le test renforcÃ© exerce bien la branche certifiÃ©e et la branche au budget Ã©puisÃ©.
Le format complet passe sur 496 fichiers avec clang-format 22 ; clang-tidy 22 ne
signale aucun dÃ©faut first-party dans le fitter, l'oracle Ground, le raffinement
des portails et la rÃ©gression. Les 99 headers/14 contrats documentÃ©s sont vÃ©rifiÃ©s.
Preuves : `build/ground-turn-final-tests.log`, `build/ground-turn-minimal-final-tests.log`,
`build/ground-turn-bindings-final.log`, `build/ground-turn-java-tests.log`,
`build/ground-turn-tidy22.log`, `build/ground-turn-format-full.log`.

Les rÃ©gressions `ground-trajectory` et `trajectory-shape` passent aussi comme
exÃ©cutables Windows ARM64, liÃ©s aux kernels sans Engine, avec LLVM-MinGW 20260826
(Clang 23). La compilation de la DLL Engine reste bloquÃ©e par l'absence de
`atomic<shared_ptr>` dans sa libc++ : ni ABI Java Windows ni suite Windows complÃ¨te
annoncÃ©e pour ce lot. Logs : `build/ground-turn-windows-ground.log`,
`build/ground-turn-windows-shape.log`, `build/ground-turn-windows-current.log`.

Cette validation a rÃ©vÃ©lÃ© six promotions float â†’ double implicites, un include
`cstddef` manquant dans le backend avoidance et un contrat printf absent du logger
Ground. Les promotions sont rendues explicites ; l'attribut de format vÃ©rifie les
appels et a permis de corriger `%d` appliquÃ© Ã  un compteur de taille pointeur.
Le compteur est dÃ©sormais transportÃ© en `long long` avec `%lld`, sans troncature.
Deux ordres d'includes de tests ont Ã©galement Ã©tÃ© normalisÃ©s. Aucun warning n'est
dÃ©sactivÃ© pour ces corrections. L'audit global du linter, la validation Minecraft
rÃ©elle et le confort global restent ouverts.

### Reprise Ground partagÃ©e et mÃ©triques de replay â€” `replay-refinement`, 8 septembre 2026

Constat : le client synchronisait une fois les raffinements en attente aprÃ¨s un
Ã©chec de requÃªte ; le runner abandonnait dÃ¨s cet Ã©chec. Son chronomÃ¨tre de requÃªte
incluait en outre copies de route/plan, debug et diagnostic monolithique. Le fichier
historique Ã  211 points n'est pas disponible sur cette machine ; aucune conclusion
sur son corridor natif n'est possible.

DÃ©cision **adopter** : `GroundNavigationQuery` possÃ¨de ce cycle unique cÃ´tÃ©
adaptateur : essai initial, synchronisation seulement aprÃ¨s Ã©chec avec raffinement
en attente, dernier essai. La publication finale et son exception sont conservÃ©es.
Une annulation, une interruption ou une erreur de liaison ne dÃ©clenche aucune
reprise supplÃ©mentaire. Les callbacks conservent l'ownership des agents : toute
tentative Ã©chouÃ©e ferme ses ressources avant la synchronisation. Cette politique
ne fait ni recherche ni fitting Java ; le natif conserve le raffinement et le plan.

Le runner conserve `build_ms` pour les prÃ©parations, raffinement compris, et
`query_ms` pour les seuls appels streaming `agent.navigate`, succÃ¨s ou Ã©chec.
`snapshot_ms` mesure les copies route/MotionPlan, `diagnostic_ms` le debug et la
comparaison monolithique. `query_attempts` rend visible la reprise. La crÃ©ation et
la fermeture d'agent ne sont pas incluses dans ces temps de phase. Le diagnostic
utilise maintenant la mÃªme politique d'atterrissage et le mÃªme contrÃ´leur que le
client ; il ne remplace jamais un rÃ©sultat streaming Ã©chouÃ©. Un Ã©chec de capture
debug n'Ã©crase plus l'exception de la requÃªte.

ScÃ¨ne : deux salles reliÃ©es par six mÃ¨tres de sol Ã©troit, six triangles. La baseline
Ã©chauffÃ©e avec l'ancien runner Ã©choue en coarse tandis que le monolithique trouve
102 points. Le nouveau runner rÃ©ussit ; la tÃ©lÃ©mÃ©trie confirme deux appels sur les
reprises Ã©chauffÃ©es. Le raffinement Ã©tant asynchrone, sa publication peut devancer
le premier appel et permettre un succÃ¨s immÃ©diat. Les rÃ©gressions ne dÃ©pendent donc
pas de la vitesse du scheduler pour imposer cet ordonnancement : la limite de reprise
et les exceptions sont Ã©galement testÃ©es avec des mÃ©tadonnÃ©es contrÃ´lÃ©es.

Validation : 14 tests replay sur la vraie ABI Linux couvrent quatre largeurs de
0,8 Ã  1,1 bloc, succÃ¨s et Ã©chec, cache, annulations, limite stricte et chronomÃ¨tres
avec horloge contrÃ´lÃ©e. Avec links dÃ©sactivÃ©s, un passage de largeur 1 dÃ©placÃ© de
2 blocs conserve la mÃªme longueur en streaming raffinÃ© et en monolithique (tolÃ©rance
0,01), aucune action et des cordes Ã©chantillonnÃ©es contenues dans le sol. Cette
scÃ¨ne d'une tuile ne certifie ni un corps continu, ni les coutures, ni les actions.
Preuves : `build/replay-refinement-probe.log`, `build/replay-refinement-before.log`,
`build/replay-refinement-after.log`, `build/replay-refinement-parity-tests.log`.
La validation finale compte 66 tests : 14 replay ABI, 17 navigation ABI, 13 navigation
et 22 testkit, zÃ©ro Ã©chec/ignorÃ© ; compilation stricte Java 25, Spotless et architecture
verts (`build/replay-refinement-final-tests.log`).
Aucun gain CPU ni validation physique en jeu n'est revendiquÃ© ; les temps avant/aprÃ¨s
ne sont pas comparables, puisque le diagnostic est dÃ©sormais sÃ©parÃ©.

## Corpus de rÃ©fÃ©rence

Ce corpus privilÃ©gie les documentations des produits et les publications originales. Une technique
n'entre pas dans BeyondTheStars parce qu'elle est connue : elle entre si elle gagne sur nos scÃ¨nes,
respecte nos invariants et reste portable.

### Middlewares et moteurs

- Mercuna : [Ground Navigation Features](https://mercuna.com/ground-navigation/features/),
  [Ground UE User Guide](https://mercuna.com/documentation/ground-nav-ue4-user-guide/),
  [3D UE User Guide](https://mercuna.com/documentation/unreal-user-guide/),
  [Any Surface UE User Guide](https://mercuna.com/documentation/any-surface-navigation-ue-user-guide/),
  [3D Navigation Features](https://mercuna.com/3d-navigation/features/).
- Recast/Detour : [architecture, corridor et string-pulling](https://recastnav.com/md_Docs_2__1__Introduction.html),
  [navmeshes tuilÃ©s](https://recastnav.com/),
  [comparaison watershed/monotone/layers dans le code officiel](https://github.com/recastnavigation/recastnavigation/blob/main/RecastDemo/Source/Sample_SoloMesh.cpp).
- Unity : [mise Ã  jour asynchrone, hash des sources et rebuild incrÃ©mental](https://docs.unity3d.com/6000.0/Documentation/ScriptReference/AI.NavMeshBuilder.UpdateNavMeshDataAsync.html).
- Unreal Engine : [Navigation System](https://dev.epicgames.com/documentation/en-us/unreal-engine/navigation-system-in-unreal-engine).

### Recherche de chemin et rÃ©paration

- Hart, Nilsson, Raphael : [A Formal Basis for the Heuristic Determination of Minimum Cost Paths](https://ai.stanford.edu/~nilsson/OnlinePubs-Nils/PublishedPapers/astar.pdf).
- Nash, Daniel, Koenig, Felner : [Theta*: Any-Angle Path Planning on Grids](https://ocs.aaai.org/Library/AAAI/2007/aaai07-187.php).
- Nash, Koenig, Tovey : [Lazy Theta* en 3D](https://ojs.aaai.org/index.php/SOCS/article/view/18152).
- Botea, MÃ¼ller, Schaeffer : [Near Optimal Hierarchical Path-Finding](https://webdocs.cs.ualberta.ca/~mmueller/ps/2004/hpastar.pdf).
- Koenig, Likhachev : [D* Lite](https://aaai.org/papers/00476-aaai02-072-d-lite/).
- Cui, Harabor, Grastien : [Polyanya, chemin euclidien optimal sur navmesh](https://www.ijcai.org/proceedings/2017/70).

### Volumes, index spatiaux et millions de triangles

- Laine, Karras : [Efficient Sparse Voxel Octrees](https://research.nvidia.com/publication/2010-02_efficient-sparse-voxel-octrees)
  et [rapport technique Ã©tendu](https://research.nvidia.com/sites/default/files/pubs/2010-02_Efficient-Sparse-Voxel/laine2010tr1_paper.pdf).
- Karras : [construction parallÃ¨le de BVH, octrees et k-d trees](https://research.nvidia.com/publication/2012-06_maximizing-parallelism-construction-bvhs-octrees-and-k-d-trees).
- OpenVDB : [structure sparse hiÃ©rarchique](https://www.openvdb.org/about/) et
  [topologie, tiles, voxels et accessors](https://www.openvdb.org/documentation/doxygen/overview.html).
- Intel Embree : [kernels gÃ©omÃ©triques CPU](https://www.embree.org/), utilisÃ©s uniquement comme
  candidat/rÃ©fÃ©rence de benchmark avant toute dÃ©pendance.
- NVIDIA OptiX : [build, update et compaction des structures d'accÃ©lÃ©ration](https://raytracing-docs.nvidia.com/optix9/api/group__optix__host__api__acceleration__structures.html),
  candidat GPU volontairement diffÃ©rÃ©.

### GÃ©omÃ©trie, mouvement et avoidance

- Shewchuk : [prÃ©dicats gÃ©omÃ©triques adaptatifs robustes](https://people.eecs.berkeley.edu/~jrs/papers/robust-predicates.pdf).
- Flash, Hogan : [minimum jerk](https://pubmed.ncbi.nlm.nih.gov/4020415/).
- van den Berg et al. : [Optimal Reciprocal Collision Avoidance](https://gamma-web.iacs.umd.edu/ORCA/).

## RÃ¨gle de mise Ã  jour de ce document

Chaque changement de stratÃ©gie doit renseigner : source ou hypothÃ¨se, invariant protÃ©gÃ©, scÃ¨ne de
benchmark, baseline, mesure aprÃ¨s changement et dÃ©cision `adopter/rejeter`. Les chiffres Mercuna non
publiÃ©s ne peuvent jamais servir de baseline ; seules nos mesures reproductibles le peuvent.

## Documentation code-first et extinction de la dette

`strat.md` dÃ©finit les dÃ©cisions transversales et leur ordre. DÃ¨s qu'une stratÃ©gie est implÃ©mentÃ©e,
son contrat normatif vit au plus prÃ¨s du code qui la possÃ¨de, dans le header public C++ ou le contrat
interne de module lorsqu'elle n'est pas exposÃ©e. La documentation Doxygen de chaque stratÃ©gie doit
indiquer obligatoirement :

1. entrÃ©es, sortie et propriÃ©taire du lifecycle ;
2. invariants de correction et de qualitÃ© naturelle ;
3. complexitÃ© temps/mÃ©moire attendue et budgets configurables ;
4. comportement en annulation, budget dÃ©passÃ©, rebuild et fallback ;
5. tests/oracles et benchmark qui autorisent son remplacement.

La rÃ¨gle de cohÃ©rence est `stratÃ©gie -> contrat de code -> test -> mesure`. Une capacitÃ© sans l'un
de ces quatre maillons reste `expÃ©rimentale` et ne peut pas Ãªtre annoncÃ©e comme terminÃ©e. Les docs API
sont gÃ©nÃ©rÃ©es depuis ces contrats. Les anciennes matrices manuelles Mercuna, audits actifs et listes
de fonctionnalitÃ©s sont remplacÃ©es par ce document ; les audits datÃ©s restent des archives historiques
et portent explicitement leur statut non normatif.

La dette est considÃ©rÃ©e Ã©teinte uniquement lorsque les conditions suivantes sont simultanÃ©ment vraies :

- aucun `TODO`, `FIXME`, `HACK` ou fallback silencieux dans le code de production ;
- zÃ©ro warning sur **tous** les kernels propriÃ©taires, Ground inclus, sans lane advisory ;
- zÃ©ro paramÃ¨tre produit cachÃ© hors schÃ©ma/configuration ;
- zÃ©ro responsabilitÃ© algorithmique dupliquÃ©e entre kernel, ABI, Java et les hÃ´tes ;
- aucun chemin chaud monolithique lorsqu'une rÃ©vision locale suffit ;
- aucune allocation non bornÃ©e par une politique de ressource ;
- aucune documentation active contredisant le code ou `strat.md` ;
- chaque public API possÃ¨de ownership, thread-safety, erreurs et version ABI documentÃ©s ;
- format, lint, sanitizers, replays, tests multi-domain, ABI et Java sont verts ;
- les benchmarks vÃ©rifient leur rÃ©sultat et possÃ¨dent des seuils de rÃ©gression temps **et** mÃ©moire.

Supprimer un commentaire, un test ou un rapport ne rembourse jamais une dette. La dette disparaÃ®t
quand la cause est remplacÃ©e, tous les consommateurs migrÃ©s et l'ancien chemin retirÃ©. Chaque lot de
migration reste petit, compilable et rÃ©versible par Git ; une rÃ©Ã©criture globale non mesurable est
interdite.


### Portails Ground sur terrain dÃ©taillÃ© â€” `ground-detail-portals`, 8 septembre 2026

**DÃ©faut Ã©tabli.** Un polygone Ground simplifiÃ© peut couvrir un terrain non planaire.
Interpoler ses seuls sommets au passage de la couture ne donne pas la hauteur du
detail mesh utilisÃ© par les requÃªtes. Le contrÃ´le de projection rejetait alors des
connexions : 310 candidats sur 395 rejetÃ©s pour hauteur sur la publication fine
Recast `undulating`, sans rejet XY dans ce probe. Ce constat concerne ce corpus,
pas le fichier `.btscase` historique absent.

**Correction propriÃ©taire.** `navigation/ground/topology` capture les polygones
marchables via l'extracteur de corridor existant, sans cellules off-mesh ni donnÃ©es
de rendu. Le snapshot immuable fournit les triangles dÃ©taillÃ©s ; leurs intersections
avec le plan de couture produisent les intervalles de hauteur. Les intervalles
exactement colinÃ©aires qui se touchent dans une mÃªme cellule sont coalescÃ©s avant
appariement : une tessellation plane conserve ainsi l'ouverture de son polygone.
Les cellules distinctes, trous positifs et ruptures de hauteur restent sÃ©parÃ©s.
La projection XY/Z et les limites de montÃ©e gardent leurs tolÃ©rances prÃ©cÃ©dentes.
Engine conserve la publication transactionnelle et le choix du corridor ; aucun
fallback de build monolithique n'est ajoutÃ©.

**CoÃ»t et compromis.** La capture recopie O(V+D+C) donnÃ©es des tuiles candidates ;
l'extraction/coalescence est O(D log D) par couture, l'appariement O(A*B) au pire.
Le mesh construit borne les entrÃ©es, mais cette copie n'est pas une nouvelle garantie
d'admission de toute la mÃ©moire du processus. Un Ã©chec d'allocation interrompt la
publication. La sÃ©paration naÃ¯ve de chaque facette rÃ©gressait sur le test existant
qui exige un trajet dÃ©calÃ© continu Ã  travers les coutures ; la coalescence corrige
cette rÃ©gression et son surcoÃ»t de recherche sur le benchmark plan. Les mesures
avant/aprÃ¨s finales sont conservÃ©es dans le rapport ; aucun objectif de latence
Release ni gain gÃ©nÃ©ral n'est dÃ©duit d'une exÃ©cution Debug locale.

**Preuve externe.** Le dÃ©pÃ´t contient les trois OBJ intacts de Recast Navigation
v1.6.0, leur licence, provenance et SHA-256 contrÃ´lÃ©s Ã  la configuration CMake.
`ground-corpus` compare 64 paires dans les deux sens, aprÃ¨s raffinement puis retrait
local de triangles, avec/sans links : 1 536 comparaisons au total. Il conserve les
mÃªmes points et le mÃªme profil pour streaming/monolithique. Le donjon est la
rÃ©gression CTest ; les autres scÃ¨nes restent des audits explicites dont les Ã©checs
sont publiÃ©s. Le test vÃ©rifie la conservation des succÃ¨s monolithiques, les statuts,
la structure des rÃ©sultats et le rebuild local ; il mesure Ã©galement les routes
supplÃ©mentaires, nombres d'actions et ratios de longueur.

**Limites restantes.** L'audit rÃ©vÃ¨le un refus d'extraction verticale sur `undulating`,
des routes supplÃ©mentaires et des diffÃ©rences d'actions. Des probes locaux confirment
aussi des coutures traversÃ©es par une action que la dÃ©couverte d'ouvertures marchables
ne raccorde pas. La validitÃ© corporelle des routes supplÃ©mentaires, l'identitÃ© et
l'exÃ©cution physique des actions, ainsi que le cas historique restent ouverts dans
STREAM-001. Les contrÃ´les structurels ne suffisent pas Ã  les fermer.

Protocole, rÃ©sultats chiffrÃ©s, suites complÃ¨tes, Valgrind et benchmark existant :
[test/fixtures/recast-v1.6.0/VALIDATION.md](test/fixtures/recast-v1.6.0/VALIDATION.md).


### Origine Ground projetÃ©e sur le terrain dÃ©taillÃ© â€” `ground-origin-projection`

Le refus vertical restant sur le corpus externe `undulating` Ã©tait crÃ©Ã© avant le
premier pas. La projection initiale du provider trouvait la bonne hauteur dÃ©taillÃ©e
(3,60645247 m), puis `findStraightPath` utilisait son contrat de bord simplifiÃ© et
remplaÃ§ait cette hauteur par 2,1250968 m. Le premier Ã©chantillon Ã  3,54595947 m Ã©tait
refusÃ© par la limite de 1,3 m, sans marche rÃ©elle correspondante.

Le provider restaure l'origine sur le mÃªme polygone dÃ©taillÃ© aprÃ¨s le funnel et
avant l'estimation ou la matÃ©rialisation. La primitive du kernel conserve son
contrat documentÃ© de hauteur simplifiÃ©e ; aucun consommateur externe de cette
primitive n'est modifiÃ©. Le coÃ»t supplÃ©mentaire est une projection sur le premier
polygone, O(nombre de triangles dÃ©taillÃ©s de cette cellule), avec un tableau de
pile de trois floats et aucune nouvelle allocation. Un Ã©chec de projection reste
un refus explicite. Le contrÃ´le des diffÃ©rences verticales et les enveloppes des
actions restent inchangÃ©s ; les endpoints ordonnÃ©s des links restent exacts.

Les CTest externes `ground-corpus.undulating-walk` et `ground-corpus.undulating-links`
reprennent les 14 premiÃ¨res paires du seed 42, dont la paire 13 fautive, dans les
deux sens et aprÃ¨s Ã©dition locale. L'audit complet conserve 64 paires par scÃ¨ne et
par mode. En complÃ©ment de la structure et de la joignabilitÃ©, le test interpole
indÃ©pendamment les triangles des snapshots pour vÃ©rifier le support des origines
Ã  1 mm prÃ¨s, avec une marge numÃ©rique de 1e-5 sur les coordonnÃ©es barycentriques.
Ces tolÃ©rances de test ne changent aucun prÃ©dicat de production. Ce contrÃ´le du
premier point ne certifie pas les cordes, le gabarit, les sauts ou l'exÃ©cution en jeu.

Le [rapport du lot](test/fixtures/recast-v1.6.0/ORIGIN_VALIDATION.md) conserve le
rejeu rouge avec l'ancien provider, les rÃ©sultats complets et leurs limites.
Les autres dettes de coutures avec actions et de paritÃ© restent dans STREAM-001.

### Admission des observations d'obstacles â€” 8 septembre 2026

Les nÅ“uds et buckets de la map d'observations utilisent la ressource du registre
Engine et son ledger existant. L'insertion refuse avant de publier la nouvelle
observation ; une mise Ã  jour existante n'exige pas un nouveau nÅ“ud. Le retrait
libÃ¨re le nÅ“ud mais conserve la charge des buckets rÃ©utilisables jusqu'Ã  leur
libÃ©ration rÃ©elle. La ressource survit Ã  la map et les accÃ¨s restent sÃ©rialisÃ©s
par `operationMutex`. Le lot `obstacle-owners` Ã©tend cette admission aux tableaux
de propriÃ©taires, objets `NavigationDynamicOcclusion` et entrÃ©es temporaires de
remplacement, avec le mÃªme allocateur pour le tableau publiÃ© et sa prÃ©paration.
Le budget couvre leur coexistence avant le swap transactionnel. Le constructeur
privÃ© du record exige la ressource : l'insertion ne peut pas oublier de la transmettre.

Le lot `obstacle-owners` laissait les voxels et nÅ“uds de retrait diffÃ©rÃ© hors
admission, car ils peuvent survivre Ã  l'Engine. Le lot `occlusion-voxels` ci-dessous
traite cette durÃ©e de vie indÃ©pendamment du registre. Le test de destruction sous allocation refusÃ©e vÃ©rifie que le volume externe
peut encore traiter le retrait et que le snapshot antÃ©rieur reste immuable. Ni le
scratch profond Volume ni la RSS ne sont couverts par cette extension.

### Admission des voxels aprÃ¨s destruction de l'Engine â€” 8 septembre 2026

`occlusion-voxels` rÃ©utilise `SharedBudgetAllocator` pour les nÅ“uds/buckets des
ensembles de voxels et pour l'allocation commune du nÅ“ud de retrait et de son
control block. Le conteneur et l'allocateur de l'allocation partagÃ©e ne retiennent
que l'Ã©tat atomique du ledger. Ils ne retiennent ni Engine ni ressource de registre,
et le nÅ“ud de retrait ne retient pas le Volume : aucun cycle n'est crÃ©Ã©.

Toutes les prÃ©parations reprennent l'allocateur de l'ensemble publiÃ©, y compris
l'ensemble vide de clear/retrait. Le swap final reste sans allocation et le cycle
clear/update ne peut pas remplacer silencieusement le budget par l'allocateur par
dÃ©faut. Les copies publiques conservent leur propre charge jusqu'Ã  leur libÃ©ration,
y compris au-delÃ  de la durÃ©e de vie de l'objet ledger. La liste de retraits garde
un propriÃ©taire logique unique malgrÃ© l'allocation partagÃ©e et sa destruction
itÃ©rative reste nÃ©cessaire pour les longues chaÃ®nes.

L'alias public `OcclusionVoxelSet` remplace le type concret du getter C++ ; un
consommateur du SDK installÃ© vÃ©rifie cette exposition sans racine private/internal.
L'ABI C/Java reste inchangÃ©e. Le scratch de publication et de rÃ©paration des
volumes doit encore Ãªtre admis sÃ©parÃ©ment ; ne pas assimiler ce contrat Ã  la RSS.

### Reprise de maintenance Ground â€” 8 septembre 2026

Une reconstruction n'est achevÃ©e que si chaque `synchronize` retourne un succÃ¨s.
Conserver les bornes sales sur refus, comme sur exception, et continuer les autres
rÃ©gions en cas de refus retournÃ©. Les rÃ©gions publiÃ©es avec succÃ¨s sont rÃ©utilisÃ©es
par le hash/rÃ©vision du stream lors d'une reprise avec la mÃªme gÃ©omÃ©trie.

L'invalidation et l'observation hÃ´te sont les dÃ©clencheurs de reprise ; le worker
ne doit jamais s'auto-alimenter sous budget insuffisant. Distinguer nouvelles
bornes sales et simple demande de reprise : une notification ailleurs peut
reprendre l'ancien travail sans Ã©largir ses bornes. `operationMutex` protÃ¨ge la
fusion et le drapeau de tÃ¢che en file ; il est relÃ¢chÃ© avant de passer de
l'invalidation publique Ã  l'ordonnancement. Une fois la tÃ¢che rÃ©ussie, les mÃªmes
observations/invalidation ne programment plus de reconstruction.

### Synchronisation Ground avec obstacles â€” 8 septembre 2026

Le snapshot hÃ´te et les boÃ®tes d'obstacles sont deux sources distinctes. Une
synchronisation publique doit assembler les deux avant la publication du stream,
exactement comme la maintenance diffÃ©rÃ©e. Ne pas publier d'abord le terrain nu
puis programmer une correction : une requÃªte pourrait traverser l'obstacle entre
ces deux publications, et aucune reprise ne serait due si la maintenance Ã©tait
dÃ©jÃ  au repos.

`TemporaryObstaclePublication::synchronizeGround` porte cet assemblage sous
`operationMutex`. Son fournisseur empruntÃ© visite le snapshot puis les douze
triangles de chaque boÃ®te intÃ©grÃ©e intersectant les bornes ; la partition du
stream applique sa limite au total. Sans obstacle concernÃ©, le chemin contigu
existant est conservÃ©. Le fournisseur ne matÃ©rialise pas de copie supplÃ©mentaire
de tout le terrain ; sa durÃ©e de vie se termine aprÃ¨s la capture synchrone.

La source, les paramÃ¨tres et les bornes Engine ne changent qu'aprÃ¨s rÃ©ussite.
Les boÃ®tes ne sont jamais enregistrÃ©es dans le snapshot hÃ´te : dÃ©placement et
retrait rÃ©assemblent depuis la derniÃ¨re source acceptÃ©e, sans obstacles fantÃ´mes.
Un refus garde la gÃ©nÃ©ration prÃ©cÃ©dente et ses paramÃ¨tres. Le hash du stream
rÃ©utilise la gÃ©nÃ©ration si source et obstacles sont inchangÃ©s. Cette rÃ¨gle couvre
les synchronisations des rÃ©gions existantes ; l'admission de nouvelles rÃ©gions
avec des obstacles dÃ©jÃ  prÃ©sents est traitÃ© dans le lot suivant.

### Chargement Ground/LOD avec obstacles existants â€” 8 septembre 2026

AprÃ¨s la capture de la source hÃ´te, prendre `operationMutex` avant la prÃ©paration
du premier stream et le conserver jusqu'Ã  la publication du lot. La capture hÃ´te
reste hors verrou : son fournisseur est du code externe. Chaque niveau utilise
ensuite `TemporaryObstaclePublication::synchronizeGround` sur le mÃªme Ã©tat des
observations. Sa premiÃ¨re gÃ©nÃ©ration inclut les obstacles, sans tÃ¢che corrective
diffÃ©rÃ©e ni instant intermÃ©diaire oÃ¹ le terrain nu serait interrogeable.

La publication commune accepte le transfert de ce verrou dÃ©jÃ  dÃ©tenu. Les autres
appelants conservent le chemin habituel : prÃ©paration des wrappers puis acquisition
du verrou. Un seul corps de transaction prÃ©pare les handles et le graphe ; ne pas
dupliquer le rollback ni tenter de reprendre un mutex non rÃ©cursif dÃ©jÃ  dÃ©tenu.

Le snapshot source reste partagÃ© entre LOD et exempt de boÃ®tes gÃ©nÃ©rÃ©es. La limite
commune borne sa capture ; chaque stream borne ensuite source + obstacles avec sa
propre limite. Si un niveau refuse, aucun handle du lot n'est publiÃ© et les niveaux
dÃ©jÃ  prÃ©parÃ©s rendent leurs admissions. Les diagnostics gardent la phase `build`,
le niveau refusÃ© et les mises Ã  jour du prÃ©fixe tentÃ©. Le retrait ultÃ©rieur reconstruit
depuis la source hÃ´te et rouvre le passage sans boÃ®te fantÃ´me. Le verrou est dÃ©tenu
pendant la construction synchrone ; ce lot ne promet pas une baisse de latence ni
une admission des obstacles pour les builders Ground monolithiques.

### Marge des obstacles aux frontiÃ¨res â€” 9 septembre 2026

La rÃ©gion concernÃ©e est dÃ©terminÃ©e par la boÃ®te effectivement gÃ©nÃ©rÃ©e, donc aprÃ¨s
application de `geometryPadding`. Utiliser ces mÃªmes bornes pour le chemin rapide
sans obstacle et pour le fournisseur composÃ© ; autrement un obstacle extÃ©rieur
peut Ãªtre ignorÃ© alors que sa marge ferme un passage intÃ©rieur.

Pour une observation modifiÃ©e, fusionner d'abord les anciennes et nouvelles bornes
brutes, puis appliquer la marge une seule fois avant invalidation et ordonnancement.
Le retrait utilise lui aussi les anciennes bornes Ã©largies. Le record garde toujours
les bornes brutes : les rasterisations futures ne doivent pas cumuler les marges.
Avec une marge constante, Ã©largir cette union Ã©quivaut Ã  l'union des deux boÃ®tes
gÃ©nÃ©rÃ©es. Les tÃ¢ches en attente fusionnent ces bornes dÃ©jÃ  Ã©largies sans les Ã©largir
Ã  nouveau ; les autres notifications de monde conservent leurs propres bornes.

La preuve Ground couvre huit cas : axe X/Y Ã— signe positif/nÃ©gatif Ã— obstacle
avant/aprÃ¨s chargement. Le corps brut est hors rÃ©gion ; sa marge coupe une voie
de quatre mÃ¨tres. Les routes sont vÃ©rifiÃ©es dans les deux sens aprÃ¨s intÃ©gration,
synchronisation, dÃ©placement extÃ©rieur, retour et retrait. Cette matrice ne vaut
pas certification physique gÃ©nÃ©rale ni preuve de tous les voisinages LOD/3D.

### Preuves visuelles des mutations Engine â€” 9 septembre 2026

Un test natif dÃ©diÃ© exerce six Ã©tats pour un mur et pour une marge extÃ©rieure :
terrain initial, insertion, source resynchronisÃ©e, refus de capture, dÃ©placement
hors rÃ©gion et retrait. Chaque Ã©tat vÃ©rifie les recherches aller/retour avant
d'Ãªtre conservÃ© comme preuve. L'export optionnel capture le navmesh publiÃ© et
le corridor du rÃ©sultat aller courant ; un Ã©chec exporte une route vide, jamais
l'ancienne route de l'agent. Les images doivent conserver les Ã©tats bloquÃ©s.

Les JSON gzip permettent de rerendre sans changer les chronomÃ¨tres. Le renderer
montre une grille mÃ©trique distincte du maillage, les boÃ®tes brutes et Ã©largies,
les cellules de corridor et le trajet natif. Les mÃ©triques viennent du mÃªme Ã©tat ;
l'attente de maintenance est incluse dans le temps d'opÃ©ration, l'export en est
exclu. La camÃ©ra 3D utilise des bornes communes calculÃ©es depuis les donnÃ©es et
un facteur vertical fixe Ã—4. Relire les images pour dÃ©tecter les chevauchements
de graduations, lÃ©gendes et mesures avant de les livrer.

### GÃ©nÃ©ration automatique des preuves â€” 9 septembre 2026

L'option native `BEYONDTHESTARS_NATIVE_VISUAL_EVIDENCE` ajoute une chaÃ®ne CTest
et une cible de compilation qui exÃ©cutent les assertions natives, exportent les
Ã©tats puis lancent le renderer. Les consommateurs du paquet minimal ne doivent
pas dÃ©pendre de matplotlib. La CI complÃ¨te active cette option et conserve les
artefacts du lot terminÃ© ; un Ã©chec ne doit jamais rÃ©utiliser les anciennes
images. Conserver la configuration et l'hÃ´te avec les captures pour ne pas
attribuer des temps Linux x86_64 Ã  WSL ARM64. L'automatisation valide les donnÃ©es
et la gÃ©nÃ©ration ; la qualitÃ© visuelle reste relue, sans comparaison de pixels
ni revendication de certification physique.

### ArrivÃ©e ordonnÃ©e sur une courbe â€” 9 septembre 2026

Le contrÃ´leur de courbe exige simultanÃ©ment une distance restante sur l'arc et
une distance Ã  l'endpoint infÃ©rieures Ã  la tolÃ©rance d'arrivÃ©e existante. La
proximitÃ© spatiale seule Ã©tait ambiguÃ« sur une boucle : elle validait toute la
feuille et pouvait libÃ©rer l'action suivante dÃ¨s le dÃ©part. Le contrÃ´le de support
reste exÃ©cutÃ© avant la projection et l'arrivÃ©e ; aucun seuil supplÃ©mentaire ni
scan global n'est ajoutÃ©. La vÃ©rification supplÃ©mentaire est O(1), sans allocation.

Les 32 variantes couvrent boucle fermÃ©e/arrivÃ©e voisine, miroir, sens inverse,
translation en XYZ, installation par MotionPlan ou trajectoire directe. Elles
vÃ©rifient attente, progression monotone, arrivÃ©e finale et remise Ã  zÃ©ro aprÃ¨s
remplacement. Le service vÃ©rifie sÃ©parÃ©ment qu'un lien Ground attend la fin de
sa boucle prÃ©fixe. Ces observations Ã©chantillonnÃ©es testent le suivi natif ; elles
ne simulent pas le dÃ©placement physique du joueur. La projection aux croisements
internes reste Ã  auditer. La planche `motion-loop.png` rejoint la chaÃ®ne visuelle
automatique existante, avec mesures natives et environnement conservÃ©.

### Maintenance de cible ancrÃ©e sur le rÃ©sultat acceptÃ© â€” 9 septembre 2026

Le cache du tracker reprÃ©sente la cible effectivement reconstruite, et non la
derniÃ¨re observation. Il ne change qu'aprÃ¨s succÃ¨s du fitter. Un refus reste
donc une demande de replanification lors des observations suivantes, et les
petits dÃ©placements s'accumulent depuis le dernier endpoint acceptÃ© jusqu'au
seuil configurÃ©. Une modification externe de l'endpoint invalide cet Ã©tat avant
de dÃ©cider que la cible est courante. La projection et le contrÃ´le de rÃ©vision
gardent leurs politiques existantes ; le changement n'ajoute pas de conteneur.

Le benchmark `trajectory-retarget` vÃ©rifie chaque statut, l'endpoint conservÃ©
et la rÃ©vision sur 10 000 observations. Il complÃ¨te les anciens benchmarks,
sans remplacer leurs compteurs ni leurs seuils. Les comparaisons historiques
utilisent les exÃ©cutables avant/aprÃ¨s, en ordre alternÃ© sur la mÃªme configuration.
Le coÃ»t d'un recalcul dÃ©sormais effectuÃ© correctement ne doit pas Ãªtre prÃ©sentÃ©
comme une rÃ©gression par rapport Ã  un appel ancien qui dÃ©clarait faussement la
cible courante. Les temps anciens ne sont comparables qu'Ã  travail valide Ã©gal.

### Graphe de code local, complÃ©ment de navigation â€” 9 septembre 2026

`tools/codebase-memory-mcp` contient une installation reproductible Ã©pinglÃ©e et un
clone Git local modifiable. L'index est un artefact d'outillage, indÃ©pendant du
runtime, des builds et des interfaces publiques BeyondTheStars. Les requÃªtes de
symboles, de couverture et de relations ont Ã©tÃ© exercÃ©es via MCP sur le dÃ©pÃ´t
rÃ©el. Les relations heuristiques restent Ã  confirmer dans les sources ; les
exemples manquants/erronÃ©s sont suivis dans TOOL-001. Aucun client global n'est
configurÃ© automatiquement par notre installation.

### Curseur bornÃ© aprÃ¨s raccourcissement â€” 10 septembre 2026

Avant toute projection locale, borner le curseur Ã  `[0, longueur actuelle]` rend
l'intervalle ordonnÃ© aprÃ¨s retarget et Ã©vite la conversion d'un nombre nÃ©gatif de
pas en `size_t`. Le curseur reste monotone sur une mÃªme courbe ; sa borne peut
diminuer quand la nouvelle courbe est plus courte.

La distance utilisÃ©e pour le freinage est `max(longueur - curseur, distance Ã 
l'endpoint)`. La distance euclidienne est un plancher, pas une nouvelle mesure
exacte du trajet : elle Ã©vite l'arrÃªt quand l'arc est Ã©puisÃ© mais que l'observation
de l'agent reste Ã©loignÃ©e. L'arrivÃ©e exige toujours progression d'arc et proximitÃ©
dans la tolÃ©rance existante, avec support et visibilitÃ© vÃ©rifiÃ©s avant commande.
Le coÃ»t ajoutÃ© est constant et sans allocation ; une seule distance Ã  l'endpoint
est partagÃ©e entre arrivÃ©e et freinage. Aucune accÃ©lÃ©ration CPU n'est revendiquÃ©e.
Ce bornage ne remplace pas une future correspondance gÃ©omÃ©trique entre courbes.

### Buffers Ground et Ã©tats fermÃ©s â€” 10 septembre 2026

Les kernels Ground Ã©crivent leurs buffers de sortie avant d'en publier le nombre
d'Ã©lÃ©ments. Le provider conserve les capacitÃ©s configurÃ©es, mais alloue ces
tableaux sans initialiser leurs queues inutilisÃ©es. Toute lecture reste bornÃ©e
au prÃ©fixe Ã©crit ; en particulier, la recherche d'une connexion off-mesh s'arrÃªte
Ã  `corridorCount`, et non Ã  la capacitÃ© allouÃ©e. Les erreurs et budgets sont
contrÃ´lÃ©s avant extraction. Le scratch reste local Ã  l'appel : aucune nouvelle
mÃ©moire partagÃ©e, admission globale ou rÃ©utilisation inter-requÃªtes n'est ajoutÃ©e.

Dans la recherche multi-domaines, un Ã©tat fermÃ© ne peut plus Ãªtre relaxÃ© par
l'algorithme existant. Pour une demande de route complÃ¨te, vÃ©rifier cet Ã©tat
avant l'estimation locale Ã©conomise une requÃªte dont le rÃ©sultat serait Ã©cartÃ©.
Le contrÃ´le d'annulation/deadline reste avant ce raccourci. Lorsque les rÃ©sultats
partiels sont autorisÃ©s, garder l'estimation : son frontier peut servir de rÃ©sultat
final mÃªme si l'Ã©tat de destination du graphe est fermÃ©. La matÃ©rialisation,
les contrÃ´les de rÃ©vision et les capacitÃ©s de recherche gardent leurs contrats.

Les 29 variantes natives avant/aprÃ¨s conservent les mÃªmes routes et corridors.
Les mesures exploratoires justifient une campagne de performance, mais ne ferment
pas le plafond de PERF-001 : WSL a bloquÃ© la sÃ©rie alternÃ©e et les contrats Release.
Le [rapport](test/benchmarks/reports/streaming-query/README.md) conserve les preuves
obtenues, les deux Ã©checs de contrats en Debug et les validations manquantes.

### Publication des requÃªtes Engine sur les STL supportÃ©es â€” 10 septembre 2026

Le pointeur de requÃªte asynchrone d'un agent est une publication d'ownership :
sa lecture doit retenir la requÃªte pendant les contrÃ´les de statut, et son
remplacement ne doit pas libÃ©rer un Ã©tat encore utilisÃ© par un worker.
`AtomicSharedPtr` centralise dÃ©jÃ  ce contrat. Engine l'utilise dÃ©sormais aussi,
avec lecture acquire et Ã©criture release. Sur les bibliothÃ¨ques qui fournissent
la spÃ©cialisation C++20, il emploie `atomic<shared_ptr<T>>` ; sinon, les fonctions
atomiques standard du shared_ptr assurent la mÃªme publication. Aucun verrou
supplÃ©mentaire propre Ã  Engine ni changement de l'identitÃ© des requÃªtes n'est ajoutÃ©.

Les tests de budget doivent admettre leur petite fixture sur chaque STL avant
de vÃ©rifier un refus : libc++ consomme 4 100 octets pour la petite deque de
destinations. Un budget de test de 8 192 octets laisse la construction rÃ©ussir
tout en refusant les 12 288 octets du lot surdimensionnÃ©. Les vÃ©rifications de
rollback, swap sans allocation et retour des charges gardent leur portÃ©e.
Les budgets de production restent inchangÃ©s.

La campagne Windows Release valide 80 tests natifs, 21 contrats et 31 intÃ©grations
Minecraft, avec les quatre rendus automatiques. Elle complÃ¨te les preuves Linux
antÃ©rieures ; elle ne remplace ni la reprise WSL du code courant ni la mesure
alternÃ©e de PERF-001. [Rapport](test/benchmarks/reports/windows-engine/README.md).

### Conversions intentionnelles et encodages bornÃ©s â€” 10 septembre 2026

Une alerte sur un constructeur doit conduire Ã  choisir son contrat, pas Ã 
interdire mÃ©caniquement toutes les conversions. Les allocateurs conservent
leur adaptation implicite de ressource et de type ; les deux adaptateurs publics
de configuration conservent leurs valeurs par dÃ©faut. `explicit(false)` exprime
ces choix et les assertions de convertibilitÃ© prÃ©viennent une rupture de source.
Le snapshot privÃ© `MultiDomainGraph`, qui alloue et retient des providers, exige
au contraire une construction explicite.

Les encodages de masques font leurs dÃ©calages en arithmÃ©tique non signÃ©e, aprÃ¨s
validation des indices. Leur reprÃ©sentation reste identique : tester tout le
domaine fini des octets et des paires rÃ©gion/volume vÃ©rifie les bornes, les
collisions et l'effacement sÃ©lectif. Les corpus externes et les contrats de
performance existants restent les contrÃ´les du comportement des pipelines.
Le lint porte sur tous les fichiers first-party du build configurÃ©, avec un
inventaire des diagnostics restants plutÃ´t qu'une conclusion fondÃ©e seulement
sur les sources modifiÃ©es. [Rapport](test/benchmarks/reports/clang-tidy-23/README.md).

### DÃ©pendances directes des consommateurs â€” 10 septembre 2026

Chaque source inclut le header propriÃ©taire des types qu'elle utilise, sans
dÃ©pendre d'une chaÃ®ne transitive accidentelle. Les consommateurs de
`MemoryBudgetExceeded` nomment ainsi `retained_memory_budget.h` ; les tests Motion
et Ground nomment les contrats de gÃ©omÃ©trie, domaine, chemin et plan utilisÃ©s.
Les includes devenus inutiles sont retirÃ©s. Aucun dÃ©placement de responsabilitÃ©,
nouvel algorithme ou changement de politique d'un monde n'est introduit.

Le noyau reste consommateur de gÃ©omÃ©trie et de capacitÃ©s d'agents indÃ©pendantes
du jeu. Une reproduction issue de Minecraft doit conduire Ã  une correction
gÃ©nÃ©rique ; les identitÃ©s de blocs, rÃ¨gles vanilla et entrÃ©es restent dans
l'adaptateur. Cette frontiÃ¨re ne remplace pas la validation physique des actions.

Le balayage complet supprime les 28 alertes d'includes, avec 222 fichiers propres
sur 265. Les suites natives et les contrats historiques passent sans modifier
leurs seuils ; [preuves du lot](test/benchmarks/reports/clang-tidy-23/includes.md).

### Flags et frontiÃ¨res binaires â€” 10 septembre 2026

Les constantes publiques de flags gardent leur reprÃ©sentation et leur valeur.
Les dÃ©calages et combinaisons utilisent explicitement l'arithmÃ©tique non signÃ©e,
en convertissant les opÃ©randes enum lorsque C les reprÃ©sente par des entiers
signÃ©s. Les prototypes C restent stricts et les symboles chargÃ©s dynamiquement
gardent leur linkage externe ; seuls les helpers rÃ©ellement privÃ©s deviennent
locaux Ã  leur fichier. Une suppression ciblÃ©e du lint doit citer ce contrat et
Ãªtre vÃ©rifiÃ©e par le consommateur existant.

Le lot compare les constantes en C17/C++20 et les noms/ordinaux des cinq DLL
avant/aprÃ¨s, puis rejoue signatures, layouts, plugins et suites d'intÃ©gration.
Les 44 diagnostics traitÃ©s ne changent ni les seuils historiques ni la portÃ©e
des assertions C ; [rapport et inventaire](test/benchmarks/reports/clang-tidy-23/api.md).

### Duplication mesurÃ©e et consolidations propriÃ©taires â€” 10 septembre 2026

Croiser les blocs lexicaux jscpd/CPD avec les corps de fonctions Tree-sitter,
puis lire les contrats et consommateurs. Conserver les cas courts, les surcharges,
les tables et les erreurs de parse dans l'inventaire : un seuil vert ne prouve pas
l'absence de logique rÃ©pÃ©tÃ©e. Les candidats normalisÃ©s perdent volontairement des
diffÃ©rences de noms et de constantes ; leur classification reste manuelle.

L'union et le padding de boÃ®tes appartiennent Ã  `Aabb`, l'appartenance d'un indice
Ã  la gÃ©omÃ©trie de grille, et les deux passes SAT au mÃªme prÃ©dicat Ground local.
Ces consolidations gardent les opÃ©rations, tolÃ©rances, ordres de comparaison et
interfaces hÃ´tes. Les corpus externes et 21 contrats historiques inchangÃ©s passent,
avec 120 000 comparaisons SAT identiques Ã  l'ancienne implÃ©mentation. Aucun gain
de temps n'est revendiquÃ©. Les patterns Ground et validations camÃ©ra encore
rÃ©pÃ©tÃ©s restent dans DUP-001 ; l'audit global demeure ouvert.

Les assertions C partagent Ã©galement un helper limitÃ© aux tests. Ã‰valuer la
condition en argument garantit son exÃ©cution avant l'accumulation, mÃªme si un
Ã©chec a dÃ©jÃ  eu lieu. La suite ABI vÃ©rifie les sÃ©quences de rÃ©sultats et rejette
les mutations qui court-circuitent, rÃ©pÃ¨tent ou effacent un rÃ©sultat. Cela ferme
95 alertes supplÃ©mentaires sans suppression de lint.
[PÃ©rimÃ¨tre, preuves, outils et limites](test/benchmarks/reports/duplication/README.md).

### RÃ©gions Ground â€” 10 septembre 2026

Les partitions monotone et layers produisent les mÃªmes IDs intermÃ©diaires par
parcours de lignes. Partager ce parcours, sa mÃ©moire temporaire et sa publication
finale ; conserver la sÃ©lection du filtre de rÃ©gions ou de couches dans le
propriÃ©taire Ground. Watershed rÃ©utilise le mÃªme peintre de rectangles. L'ordre
des coins, des voisins et des rÃ©attributions reste dÃ©terministe et inchangÃ©.

Comparer chaque ID de span sur les donnÃ©es externes avant/aprÃ¨s, avec bordures
nulles et positives et deux rÃ©glages de filtrage. RÃ©utiliser l'importeur OBJ des
tests de corridors pour Ã©viter de crÃ©er une seconde politique de chargement.
Les refus des premiÃ¨res allocations ne doivent publier ni rÃ©gion ni mÃ©tadonnÃ©e.
Le lot passe 54 cas externes, 83 tests natifs et les 21 contrats historiques ;
aucun gain CPU n'est infÃ©rÃ© d'une mesure isolÃ©e.
[Protocole et rÃ©sultats](test/benchmarks/reports/ground-regions/README.md).

### Contrats de paramÃ¨tres camÃ©ra â€” 10 septembre 2026

La validation finie strictement positive appartient au contrat camÃ©ra partagÃ©
par les intentions et les profils de suivi. Une mÃ©thode en double accepte aussi
les champs float par conversion exacte, sans modifier leur stockage, leurs
constructeurs, leurs messages ni l'ordre de validation. L'amortissement garde
son domaine local non nÃ©gatif, qui accepte les deux zÃ©ros signÃ©s.

VÃ©rifier les constructeurs publics avant et aprÃ¨s extraction : valeurs
subnormales, bornes finies, infinis, NaN et ordre des erreurs. Rejouer les
stratÃ©gies existantes, les consommateurs Java, les intÃ©grations natives et les
contrats historiques. Le noyau C++ reste inchangÃ© ; ce partage ne crÃ©e pas
un utilitaire global pour les rÃ¨gles d'autres domaines. Les surcharges typÃ©es
et les vecteurs de repÃ¨res distincts restent Ã  examiner selon leurs contrats.
[RÃ©sultats et limites](test/benchmarks/reports/camera-validation/README.md).

### Ordre des files de recherche â€” 10 septembre 2026

Le comparateur des recherches classique, cinÃ©matique et hiÃ©rarchique appartient
au module planning/search. Les trois files minimisent le coÃ»t total estimÃ© et,
Ã  Ã©galitÃ©, favorisent le coÃ»t dÃ©jÃ  parcouru le plus Ã©levÃ©. Un comparateur typÃ©
partagÃ© conserve cette rÃ¨gle ; les nÅ“uds, Ã©tats cinÃ©matiques, coordonnÃ©es et
allocateurs restent propres Ã  chaque recherche. Des prioritÃ©s Ã©gales ne sont
pas dÃ©partagÃ©es par un nouvel ordre de coordonnÃ©es ou de cap.

VÃ©rifier l'extraction des files sur toutes les permutations d'un jeu de prioritÃ©s
contenant Ã©galitÃ©s, valeurs adjacentes et extrÃªmes, avant et aprÃ¨s consolidation.
Rejouer les recherches complÃ¨tes et comparer aussi les rÃ©sultats non temporels
des benchmarks historiques : rÃ©ussir leurs seuils ne suffit pas Ã  Ã©tablir
l'identitÃ© des rÃ©sultats. Aucun gain CPU ne se dÃ©duit d'un passage isolÃ©.
[Contrats et rÃ©sultats](test/benchmarks/reports/search-order/README.md).

### Primitives vectorielles Ground â€” 10 septembre 2026

Partager la gÃ©omÃ©trie brute dans un header interne au propriÃ©taire Ground,
indÃ©pendant des types de monde et des politiques de jeu. Builder et query
gardent leurs wrappers et signatures ; les produits, sommes, copies, distances
carrÃ©es et bornes composante par composante utilisent une seule implÃ©mentation.
Conserver l'ordre des expressions et Ã©critures, sans changer la politique de
racine carrÃ©e ni introduire de temporaires qui Ã©largiraient les garanties
d'aliasing du produit vectoriel. Min/max gardent leur sÃ©lection du second
opÃ©rande Ã  Ã©galitÃ© et pour les comparaisons non ordonnÃ©es.

Comparer les bits avant/aprÃ¨s sur trois Ã©chelles et les valeurs limites, avec
les destinations sÃ©parÃ©es ou identiques aux opÃ©randes pour les opÃ©rations qui
le permettent. Conserver aussi les IDs des partitions sur les vrais maillages
et les mÃ©triques non temporelles des benchmarks historiques. Le test consomme
les deux headers directement avec les avertissements stricts : expliciter les
conversions nÃ©cessaires, sans masquer les diagnostics des kernels.
[Preuves et pÃ©rimÃ¨tre](test/benchmarks/reports/ground-vectors/README.md).

### Surcharges typÃ©es et accÃ¨s privÃ©s â€” 10 septembre 2026

Les bornes quantifiÃ©es et flottantes gardent leurs types et leur prÃ©dicat
historique : le contact compte comme chevauchement, et une comparaison non
ordonnÃ©e ne devient pas une nouvelle cause de rejet. Les cinq interfaces endian
conservent leurs signatures ; leur helper Ã©change des octets sur les largeurs
existantes de deux ou quatre octets, sans conversion numÃ©rique des flottants.

IntÃ©grer la validation et le calcul du hash au collecteur de tuiles dÃ©jÃ  partagÃ©.
PrÃ©server la capacitÃ© de sortie, l'ordre de la liste et le filtrage des collisions
pour les accÃ¨s publics const et privÃ©s mutables. Une surcharge const privÃ©e
sans appel rÃ©el doit Ãªtre supprimÃ©e, plutÃ´t que conservÃ©e derriÃ¨re une nouvelle
abstraction ; le lookup de contexte est exercÃ© aprÃ¨s compaction des agents.

Un compteur nul de corps exacts C++ longs ne clÃ´t pas DUP-001 : les blocs
partiels, wrappers courts, tables et rÃ©sultats normalisÃ©s restent Ã  examiner.
Conserver les seuils et publier les limites de couverture avec les rÃ©sultats.
[Contrats et preuves](test/benchmarks/reports/typed-helpers/README.md).

### ValiditÃ© des valeurs Java â€” 10 septembre 2026

Partager le prÃ©dicat de finitude des vecteurs dans le module contracts, sans
fusionner `WorldVector` et `NavigationVector`. La validitÃ© des composantes est
indÃ©pendante du repÃ¨re ; les permutations d'axes et le changement de winding
restent la responsabilitÃ© de l'adaptateur de coordonnÃ©es. Le contrÃ´le ne doit
ni allouer un vecteur intermÃ©diaire ni normaliser les valeurs ou les zÃ©ros signÃ©s.

Les bornes int de configuration peuvent utiliser directement le contrÃ´le long
existant : la promotion est exacte et les messages dÃ©cimaux restent identiques.
Supprimer la surcharge privÃ©e remplacÃ©e ; conserver le contrÃ´le float distinct.
VÃ©rifier les limites et leur voisinage, les extrÃªmes des types, les valeurs
stockÃ©es et l'ordre d'Ã©chec par les constructeurs publics, avant et aprÃ¨s.
[Contrats et preuves](test/benchmarks/reports/java-value-contracts/README.md).


### ClÃ´ture de DUP-001 â€” 10 septembre 2026

Le critÃ¨re de clÃ´ture est la correction des rÃ©pÃ©titions algorithmiques confirmÃ©es,
la dÃ©cision explicite sur les candidats conservÃ©s et la couverture des Ã©checs du
premier parser. Il ne consiste pas Ã  supprimer les faÃ§ades, constantes et oracles
jusquâ€™Ã  obtenir artificiellement un score nul.

Les opÃ©rations de recherche, registre, gÃ©omÃ©trie, construction Ground et lecture
native ont rejoint leurs propriÃ©taires ; les conventions de signe, prÃ©cision,
annulation, RNG et ordre de parcours sont prÃ©servÃ©es. La boucle Morton 3D partage
maintenant un parcours bornÃ© aux bits existants. Une calibration ancienne du test
SDK a Ã©tÃ© corrigÃ©e avec le mÃªme mesureur dâ€™allocations que le contrat C++.

Le registre conserve 965 dÃ©cisions sur 925 fichiers et 4 947 corps. Libclang couvre
les 88 fichiers signalÃ©s par Tree-sitter, dont les erreurs brutes restent visibles.
Le runner et la CI rejettent un candidat ajoutÃ©/modifiÃ©, une dÃ©cision obsolÃ¨te,
un fichier omis ou un rapport pÃ©rimÃ©. Toute nouvelle dÃ©cision demande une revue
explicite des occurrences ; aucun script du dÃ©pÃ´t ne lâ€™accorde automatiquement.

Les 85 tests natifs, 21 benchmarks et 168 mÃ©triques hors temps, le SDK, les 78 tests
Java common et les 31 intÃ©grations passent. Les captures externes Recast, les
vecteurs et les tirages RNG sont identiques avant/aprÃ¨s ; quatre images ont Ã©tÃ©
rÃ©gÃ©nÃ©rÃ©es. Les 94 diagnostics LINT-002 sont inchangÃ©s et restent un point distinct.
[ClÃ´ture, mÃ©thode et limites](test/benchmarks/reports/duplication-closure/README.md).


### Masques Ground et hiÃ©rarchie â€” 11 septembre 2026

Convertir les octets, champs de bits et coordonnÃ©es vers le type non signÃ© avant
les opÃ©rations bit Ã  bit. Une conversion du rÃ©sultat ne corrige pas les promotions
intermÃ©diaires. Conserver les types stockÃ©s et les valeurs de format ; prÃ©fÃ©rer
l'arithmÃ©tique ordinaire pour les indices qui ne reprÃ©sentent pas un champ de bits.

Partager le calcul des indices locaux entre reconstruction et mise Ã  jour de la
hiÃ©rarchie, puis comparer les deux chemins Ã  un oracle indÃ©pendant de voxels.
Rejouer aussi les corpus Recast et les 21 benchmarks historiques : les conversions
ne doivent dÃ©placer ni les partitions, ni les routes, ni les valeurs sÃ©rialisÃ©es.
Les 61 alertes de ce lot sont closes ; les 33 diagnostics LINT-002 restants sont
inventoriÃ©s sÃ©parÃ©ment. [Preuves](test/benchmarks/reports/packed-masks/README.md).


### ClÃ´ture PERF-001 â€” 11 septembre 2026

Les mesures de performance utilisent le preset Release dÃ©diÃ© et attendent la fin
des compilations. Chauffer chaque exÃ©cutable, alterner l'ordre avant/aprÃ¨s et
conserver toutes les paires avec les compteurs de validitÃ©. Comparer les routes
exactes avant de conclure sur le temps ; conserver les rÃ©sultats Memcheck dans
leur mode d'exÃ©cution propre.

La campagne WSL ARM64/GCC 13 valide le code dÃ©jÃ  intÃ©grÃ© : huit mesures sur huit
sous 320 ms pour 32 requÃªtes, mÃ©diane 282,0985 ms contre 353,536 ms (âˆ’20,2 %),
21 contrats Release et 29 variantes identiques. Aucun seuil n'est assoupli.
PERF-001 est clos ; les objectifs de pipeline complet et de percentiles restent
distincts. [SÃ©rie, image et rejeu](test/benchmarks/reports/perf-001/README.md).

### Garde-fou des changements de performance â€” 11 septembre 2026

Pour une modification native, reconstruire le commit de rÃ©fÃ©rence et le candidat
avec le mÃªme compilateur Release. Conserver les anciens tests CTest, vÃ©rifier leur
exÃ©cution effective dans JUnit, puis rejouer les contrats de benchmark historiques
et les tests visuels/Recast. Les nouveaux scÃ©narios s'ajoutent Ã  cette couverture.

Comparer les compteurs fonctionnels et les ressources avant les temps. Mesurer
huit paires alternÃ©es aprÃ¨s chauffe, sans compilation concurrente : la mÃ©diane de
chaque exÃ©cutable ne doit pas dÃ©passer la rÃ©fÃ©rence de plus de 10 % ou 5 ms de
bruit de dÃ©marrage. Les 32 requÃªtes streaming gardent leur plafond de 320 ms et
leur contrÃ´le relatif de 10 %, aprÃ¨s comparaison exacte des 29 variantes de routes.

Le contrÃ´le Ã©choue si des mÃ©triques sont invalides, si une baseline historique ou
sa charge change, ou si un ancien test est retirÃ©/ignorÃ©. Une Ã©volution lÃ©gitime de
contrat demande une revue et une rÃ©fÃ©rence adaptÃ©e ; aucun seuil ne doit Ãªtre
assoupli simplement pour faire passer le code. Les fins de ligne Git sont
normalisÃ©es pour comparer les sources Windows/Linux, les valeurs restent intactes.

La CI conserve les rapports d'Ã©chec et vÃ©rifie le garde-fou lui-mÃªme avec des
rÃ©sultats corrompus et deux copies compilÃ©es du benchmark rÃ©el, l'une incorrecte,
l'autre ralentie. Ce contrÃ´le couvre les scÃ©narios retenus ; il ne remplace pas les
sanitizers, les autres plateformes ni les objectifs de percentiles encore ouverts.
[Commande, seuils et portÃ©e](tools/test/NATIVE_REGRESSION.md).

Validation locale : 86/86 tests par version, 21/21 contrats, 20 benchmarks comparÃ©s
et 29 variantes identiques. Les dÃ©fauts compilÃ©s et le vrai ancien binaire PERF-001
sont rejetÃ©s. [Rapport de clÃ´ture REG-001](test/benchmarks/reports/native-regression/README.md).

### Assemblage modulaire des rÃ©gressions â€” 11 septembre 2026

SÃ©parer le moteur de campagne, l'adaptateur CMake/CTest, les comparaisons communes
et les contrÃ´les spÃ©cialisÃ©s. Le moteur n'importe aucun adaptateur Ground ou
avoidance ; les profils JSON dÃ©clarent leurs commandes et leurs preuves attendues.
La configuration effective et son empreinte accompagnent chaque rapport.

Le profil `native-all` assemble les 21 entrÃ©es natives, les 29 variantes streaming
et les 20 scÃ©narios des deux catalogues avoidance. Le profil `native-core` rÃ©utilise
le mÃªme moteur avec les modules Ground/avoidance dÃ©sactivÃ©s. Les profils hÃ©ritent
des seuils communs ; les variantes avec arguments sont dÃ©clarÃ©es dans l'inventaire.

Les ratios de progression du laboratoire sont des rÃ©sultats fonctionnels, comparÃ©s
exactement, et non de la tÃ©lÃ©mÃ©trie de vitesse. Les catalogues existants conservent
leurs contrÃ´les natifs de dÃ©terminisme, de collision, de progression et de limites
spatiales. Leurs scÃ©narios sont comparÃ©s avant/aprÃ¨s aprÃ¨s chauffe.

Une extension doit produire un nouveau JSON avec une approbation boolÃ©enne explicite.
Les politiques mal formÃ©es, clÃ©s dupliquÃ©es, cycles d'hÃ©ritage, seuils invalides et
preuves pÃ©rimÃ©es Ã©chouent. [Profils, extension et rejeu](tools/test/NATIVE_REGRESSION.md).

Assemblage validÃ© : 86 tests par version et 21 benchmarks pour `native-all`,
65 tests et 17 benchmarks pour `native-core`, 20 scÃ©narios de catalogues en huit
paires et 29 variantes streaming identiques. Les 21 tests du framework passent
sous Windows/WSL et les dÃ©fauts compilÃ©s restent rejetÃ©s.
[Rapport](test/benchmarks/reports/modular-regression/README.md).

### PortabilitÃ© des index Morton â€” 11 septembre 2026

VÃ©rifier les promotions entiÃ¨res des kernels avec les largeurs rÃ©elles des types
de chaque plateforme. Une alerte lint peut cacher un rÃ©sultat faux sans diagnostic
UBSan : le dÃ©codeur LUT 2D Ã©tendait le signe d'un intermÃ©diaire de 32 bits lorsque
la coordonnÃ©e rapide Linux faisait 64 bits. Convertir avant le dÃ©calage corrige
la valeur, sans changer les tables ni les codes spatiaux.

Le contrat `morton-lut` confronte les encodeurs et dÃ©codeurs Ã  un oracle arithmÃ©tique
indÃ©pendant sur 2 525 824 cas ; les faÃ§ades de 32 bits conservent ce domaine mÃªme
si leur type rapide est plus large. Garder le test historique des dÃ©codeurs 3D,
les corpus externes et les benchmarks dans la campagne avant/aprÃ¨s.
[Reproduction, mesures et limites](test/benchmarks/reports/morton-lut/README.md).

### ContrÃ´les du chronomÃ©trage â€” 11 septembre 2026

Encadrer chaque exÃ©cution mesurÃ©e du candidat par deux exÃ©cutions de la rÃ©fÃ©rence,
en alternant l'ordre des deux rÃ´les de rÃ©fÃ©rence. Garder huit paires, une chauffe
et les seuils existants de 10 % / 5 ms. Comparer les mÃ©dianes des deux rÃ´les de
rÃ©fÃ©rence dans les deux sens : si ce contrÃ´le dÃ©passe la tolÃ©rance, dÃ©clarer la
mesure `inconclusive` et bloquer la campagne. Le contrÃ´le ne relÃ¨ve jamais le
plafond du candidat ; un rÃ©sultat fonctionnel erronÃ© reste un Ã©chec.

Partager l'ordonnancement et les comparaisons avec une commande de calibration
sur le mÃªme exÃ©cutable. Elle parcourt l'inventaire natif complet avec un nombre
de mesures fixÃ© avant exÃ©cution, conserve tous les refus et ne relance rien.
Conserver l'environnement, les mesures brutes et leur dispersion dans le rapport.
Ce diagnostic porte sur les durÃ©es de processus ; les contrÃ´les spÃ©cialisÃ©s des
requÃªtes streaming et des catalogues gardent leurs mesures et plafonds propres.

Le 14 septembre, appliquer aussi ce contrÃ´le aux temps internes de chaque
scÃ©nario des catalogues d'Ã©vitement. Partager l'ordre des rÃ´les et l'Ã©valuation
des mÃ©dianes avec le moteur gÃ©nÃ©ral ; ne pas copier une seconde politique de
bruit dans l'adaptateur. Conserver les chauffes et les rÃ©sultats des trois rÃ´les,
vÃ©rifier Ã©galement l'identitÃ© fonctionnelle du contrÃ´le, puis collecter tous les
refus de temps sur l'inventaire fixÃ©. Les erreurs fonctionnelles restent fatales.
Les empreintes identiques sont un diagnostic, jamais une exemption de seuil.
[Protocole et preuves](test/benchmarks/reports/catalog-controls-20260914/README.md).

Pour isoler une phase, le calibrateur peut sÃ©lectionner un timer Ã©mis en
millisecondes et vÃ©rifier chaque observation contre un plafond explicite,
chauffe comprise. Les mÃ©dianes stables du processus ne doivent pas masquer un
pic interne. La collecte facultative de compteurs Linux reste une observation
du processus complet, sans effet sur le verdict.

Ne pas assimiler temps CPU et temps Ã©coulÃ© sans vÃ©rifier leurs horloges. Le
diagnostic du 14 septembre observe environ 9 % d'Ã©cart entre temps Ã©coulÃ© WSL et
Windows, Ã©galement avec OpenSSL et une attente sans calcul ; la sonde de requÃªte
annonce davantage de CPU de thread que de temps Ã©coulÃ©. Conserver les horloges,
les marqueurs et leurs limites ; aucun recalage empirique des temps ou des
baselines n'est autorisÃ© par cette observation. La cause des pics n'en dÃ©coule
pas. [ExpÃ©riences indÃ©pendantes](test/benchmarks/reports/stream-diagnostic-20260914/README.md).

Des mÃ©dianes cohÃ©rentes ne prouvent pas l'absence de bruit. REG-002 reste ouverte
pour caractÃ©riser les machines de rÃ©fÃ©rence ; aucun seuil n'est recalibrÃ©
automatiquement Ã  partir d'une sÃ©rie favorable.
[Fonctionnement et commande](tools/test/NATIVE_REGRESSION.md#reference-controls-and-machine-calibration).
[Validation locale et preuves](test/benchmarks/reports/timing-controls/README.md).

### SÃ©lection des projections Ground â€” STREAM-001, 11 septembre 2026

Une position demandÃ©e peut appartenir aux halos de plusieurs providers dont les
surfaces diffÃ¨rent. SÃ©lectionner les projections avant la recherche Ã©vite qu'un
trajet moins coÃ»teux gagne en dÃ©plaÃ§ant son arrivÃ©e sur un autre Ã©tage.
Le planner expose cette politique en option ; Ground streaming l'active, les
autres utilisateurs conservent leur politique actuelle.

Comparer les intervalles d'incertitude des deux rasterisations, indÃ©pendamment de
la connectivitÃ© et de l'ordre d'enregistrement. Ground borne chaque incertitude
par la diagonale d'une cellule et le quart de la hauteur corporelle de construction.
Les lectures des projections participent au suivi de rÃ©visions de la requÃªte.
Pour une estimation ponctuelle, la projection dÃ©taillÃ©e suffit : aucun corridor
ni buffer de funnel n'est nÃ©cessaire. Les limites des portails/actions restent
inchangÃ©es ; ce choix ne certifie pas physiquement les routes.

La preuve fonctionnelle couvre le tÃ©moin Recast et un terrain Ã  deux Ã©tages,
plus le corpus complet. Le [rapport](test/fixtures/recast-v1.6.0/endpoint-projection-20260911/README.md)
conserve aussi les approches rejetÃ©es, les sept variantes historiques modifiÃ©es
et les dÃ©passements de temps. La validation globale reste ouverte : ne pas
rÃ©initialiser silencieusement une baseline pour absorber le changement de contrat.

Le 14 septembre, des assertions natives reprennent la configuration du benchmark
pour Ã©tablir ce contrat : projections de bord proches, statuts de budget pour les
destinations couvertes, refus prÃ©coce des destinations non couvertes et frontiÃ¨res
partielles explicites. Elles rejettent la rÃ©fÃ©rence antÃ©rieure et acceptent le
correctif `6051ec89`. Ce correctif devient donc la rÃ©fÃ©rence comportementale des
comparaisons suivantes ; l'ancienne rÃ©fÃ©rence reste conservÃ©e pour la preuve rouge.
Le comparateur d'Ã©galitÃ© n'acquiert aucune exception et les plafonds restent fixes.

Une configuration propre expose aussi la limite de taille dÃ©passÃ©e du provider.
DÃ©placer l'algorithme de requÃªte et ses helpers privÃ©s dans une unitÃ© dÃ©diÃ©e,
textuellement identique, maintient la limite de 600 lignes. La faÃ§ade conserve
construction/destruction et points d'entrÃ©e publics ; le module et l'ABI restent
inchangÃ©s. [Preuves](test/fixtures/recast-v1.6.0/projection-contract-20260914/README.md).

Une estimation Ground sans lien de traversÃ©e conserve seulement son coÃ»t et son
endpoint : accumuler les distances dans l'ordre du funnel, avec la mÃªme rÃ¨gle de
dÃ©duplication, Ã©vite de construire un tableau temporaire de `PathPoint`. Une
projection ponctuelle garde un coÃ»t nul. Les buffers de recherche restent requis ;
les estimations contenant des actions conservent l'extraction dÃ©taillÃ©e et ses
contrÃ´les avant de produire leur rÃ©sumÃ©. Le chemin matÃ©rialisÃ© reste inchangÃ©.
L'ancien test de projection ponctuelle a dÃ©tectÃ© l'initialisation implicite Ã 
l'infini lors de cette transformation ; son Ã©chec est conservÃ© et son assertion
reste inchangÃ©e dans les [preuves du lot](test/benchmarks/reports/ground-estimates-20260914/README.md).


### Audit du support discret â€” STREAM-001, 14 septembre 2026

Partager lâ€™interpolation indÃ©pendante de lâ€™origine avec les contrÃ´les des arrivÃ©es
et points intermÃ©diaires, en conservant ses tolÃ©rances. Le test corpus expose
`--audit-support` : captures des extras dans les deux sens, premiÃ¨re divergence de
support par phase, positions demandÃ©es/rÃ©elles et compteurs explicites. Le mode
strict retourne un Ã©chec sur un point non couvert par les triangles de sa plage ;
le mode historique conserve ses obligations prÃ©cÃ©dentes. Une mutation de couverture
limitÃ©e Ã  lâ€™origine doit Ãªtre refusÃ©e par la nouvelle rÃ©gression.

Ne pas confondre support dâ€™un Ã©chantillon, attribution dâ€™une plage et support de la
corde ou du corps. Les 1 330 rejets dâ€™undulating imposent dâ€™examiner les connecteurs
hors plages adjacentes et la prÃ©cision prÃ¨s des arÃªtes Ã  grandes coordonnÃ©es.
Le lot ne change pas le planner et ne transforme pas les six extras en Ã©quivalence
prouvÃ©e ; les preuves rouges et les limites temporelles restent conservÃ©es.
[Rapport et images](test/fixtures/recast-v1.6.0/support-audit-20260914/README.md).


### IdentitÃ© des jonctions â€” 14 septembre 2026

Deux positions proches ne sont pas une identitÃ© topologique. `PathComposer`
partage un index uniquement pour une position exactement Ã©gale dans le mÃªme
volume ; il ne dÃ©place plus une arrivÃ©e dâ€™action retenue et ne supprime plus un
connecteur distinct. Lâ€™ajout de points ne crÃ©e pas de support de corridor :
lâ€™audit strict conserve les refus supplÃ©mentaires. RÃ©gression rouge/verte,
campagne globale et [preuves](test/benchmarks/reports/junction-endpoints-20260914/README.md).

### Suivi du mur utilisateur â€” EDIT-001 / KIN-001, 14 septembre 2026

Le gabarit est dÃ©jÃ  transmis au bake, aux requÃªtes, au plan et aux audits Jolt.
Le rapport rÃ©el `support_exit` rÃ©vÃ¨le une autre frontiÃ¨re : la corde vers une
cible visible ne certifie pas le dÃ©placement aprÃ¨s accÃ©lÃ©ration et jerk.
Conserver les coins nÃ©cessaires au support, freiner le fallback discret vers
sa cible et valider le pas final avec l'oracle retenu. Une correction numÃ©rique
bornÃ©e peut choisir un endpoint reprÃ©sentable sur la corde, mais doit prouver
progression et respect des limites originales ; sinon refuser la commande.
Ni epsilon de support Ã©largi ni rayon du corps diminuÃ©.
La borne R+2 historique de `fallback-steering` est Ã©tendue par les vÃ©rifications
des coins (au plus R+1 points suivants par coin examinÃ©) et du pas final
(un test puis au plus 216 candidats). MÃ©moire auxiliaire constante, aucun
nouveau stockage allouÃ© pendant `update`. La campagne `native-all` du 15 septembre
passe ses 21 comparatifs, 29 variantes streaming et 20 cas de catalogues ;
aucun gain CPU ni profil exhaustif du pire cas Ã  216 candidats n'est revendiquÃ©.

Le suivi ordinaire de l'Ã©diteur fournit l'accÃ©lÃ©ration rÃ©ellement observÃ©e et intÃ¨gre aux pieds avant
de resynchroniser le centre ORCA. Il contrÃ´le encore le dÃ©placement aprÃ¨s
Ã©vitement et les balayages corporels Jolt. Le suivi des courbes conserve sa
politique de vitesse ; le correctif de freinage concerne le fallback discret.
Un point de visÃ©e qui change d'indice ne rÃ©initialise pas le suivi du corps.
Une approche plus courte que le checkpoint peut adapter celui-ci ; une lente
dÃ©rive aprÃ¨s blocage ne constitue pas une rÃ©cupÃ©ration franche.

Le cas utilisateur est conservÃ© comme contrat natif seul et Ã©diteur, avec
Ã©dition et deux sens. [Diagnostic, rapports et limites](test/benchmarks/reports/editor-wall-20260914/README.md).
Ne pas extrapoler Ã  la physique de contact, Ã  toutes les mutations ni au
confort universel : KIN-001 et EDIT-001 demeurent partiels.

## Ã‰diteur PC â€” EDIT-001

### FluiditÃ© et gabarits â€” 15 septembre 2026

Le contrÃ´leur applique une seule fois les limites de dynamique au suivi contraint.
Une cible mobile de courbe n'est pas un point d'arrÃªt ; la courbure du dernier
knot ne plafonne pas indÃ©finiment le retour vers l'arrivÃ©e. Les programmes sans
pause conservent leur vitesse entre Ã©tapes. Les rÃ©parations de courbe visitent
les subdivisions dans les deux sens ; les dÃ©placements dus aux seuls arrondis
ne consomment pas leur unique tentative. L'oracle gÃ©omÃ©trique reste inchangÃ©.

L'hÃ´te ajoute une contrainte corporelle retenue : corridor Ground et sweeps Jolt
du terrain source doivent tous deux accepter le mouvement. La hauteur de marche
autorisÃ©e borne la correction des points, sans autoriser un lien interdit. Le
plan conserve le corps et le terrain immuable ; le rapport garde la route source.
Les contacts rasants utilisent une convergence Jolt plus prÃ©cise, avec la mÃªme
tolÃ©rance de pÃ©nÃ©tration de 1 mm. Ce modÃ¨le reste cinÃ©matique.

Le runner de l'Ã©diteur exÃ©cute les cartes de test. Une politique JSON indÃ©pendante
compare leurs durÃ©es et leur fluiditÃ© ; les traces nÃ©gatives restent archivÃ©es.
Les assertions de variantes complÃ¨tent les contrats Recast et les benchmarks,
sans les remplacer ni changer leurs seuils.

### ExÃ©cution reproductible â€” 15 septembre 2026

Le produit graphique et `editor-report` lient le mÃªme `bts_editor_model`.
`RunExecution` possÃ¨de le budget et l'arrÃªt du rejeu ; la cadence de rendu peut
dÃ©couper le travail sans modifier le pas fixe. Le preset `editor-headless` omet
entiÃ¨rement les bibliothÃ¨ques et tests graphiques. La campagne Python orchestre
les processus et conserve les preuves ; elle ne simule aucun mouvement.

Les scÃ¨nes Ã©ditables du catalogue sont les entrÃ©es de test. Leur sÃ©rialisation
utilise les valeurs float32 rÃ©ellement consommÃ©es par le moteur : les diffÃ©rences
insignifiantes entre les libm des hÃ´tes ne modifient plus les hashes. Les rapports
observÃ©s ne sont jamais arrondis pour rendre une comparaison verte. La paritÃ©
GUI/headless vÃ©rifie tous les champs hors temps de calcul, y compris les Ã©checs.

`SceneJob` prÃ©pare un document isolÃ© et son runner ; la publication vÃ©rifie la
rÃ©vision sur le thread GUI. Une erreur de lecture garde l'ancien document. Un
terrain valide dont le build natif est refusÃ© garde son diagnostic et reste
modifiable. Les phases d'import, dÃ©tail Ground, maillages agents, debug, collision
et planification sont mesurÃ©es ; le partage des futurs caches doit prÃ©server
les droits individuels et les rÃ©visions. [RÃ©sultats et limites](test/benchmarks/reports/port-navigation-20260915/README.md).

Les tests de dÃ©marrage rÃ©els sont rejouables avec `tools/editor/tests/launcher_smoke.py` ; ils vÃ©rifient les captures et les codes de sortie Windows/Bash. [HÃ´tes vÃ©rifiÃ©s](test/benchmarks/reports/editor-launcher-hosts-20260915/README.md).

Le lanceur Windows rÃ©utilise les outils locaux et un build Ã©diteur appartenant
Ã  ce checkout. Les rÃ©fÃ©rences dÃ©tachÃ©es de validation ne sont ni des builds
Ã  sÃ©lectionner automatiquement ni des branches de dÃ©veloppement. Un dossier
explicitement choisi garde son gÃ©nÃ©rateur et ses compilateurs.
[Reproduction et lancements](test/benchmarks/reports/editor-launcher-20260915/README.md).

L'Ã©diteur reste un consommateur du moteur : `Document` possÃ¨de la scÃ¨ne, `Runner`
les providers/plans/contrÃ´leurs/ORCA, l'interface et le rendu ne recalculent pas la
navigation. C++20 Ã©vite une seconde API de bindings ; ImGui docking et Sokol isolent
Direct3D/OpenGL/Metal avec des sources tierces Ã©pinglÃ©es et vÃ©rifiÃ©es. Deux vues
partagent la scÃ¨ne et conservent des camÃ©ras et cibles GPU indÃ©pendantes.
Elles occupent dÃ©sormais deux onglets. Les objets restent paramÃ©triques ; une seule
transformation affine sert au bake, au picking et aux poignÃ©es ImGuizmo Ã©pinglÃ©es.
La surface et les objets sont assemblÃ©s Ã  la frontiÃ¨re du provider, sans introduire
de type de bloc propre Ã  un jeu dans le moteur. Les rÃ©gions exposent les IDs Recast
retenus lors du bake (deux octets par polygone, comptabilisÃ©s dans le budget natif).
OBJ et gÃ©omÃ©trie procÃ©durale
sont mutualisÃ©s avec les anciens tests. Images de test prises dans le framebuffer.
L'Ã©diteur existant est le point d'entrÃ©e visuel. Rerun est retirÃ© Ã  la demande de
l'utilisateur ; le laboratoire conserve directement ses preuves JSON/NDJSON,
selon [l'audit](tools/editor/TOOL_AUDIT.md). Conserver les contrÃ´les de rÃ©gression
automatisÃ©s et les renderers scientifiques qui remplissent un autre rÃ´le.

### Clipping des arÃªtes partagÃ©es â€” STREAM-001

Les deux faces doivent calculer l'intersection avec une arÃªte depuis la mÃªme
origine, puis rÃ©tablir leur orientation. Conserver des intervalles stricts plutÃ´t
que masquer l'Ã©cart d'arrondi par un epsilon. Le cas capturÃ© par une boucle du
runner devient un contrat natif indÃ©pendant de l'Ã©diteur.
[Rouge/vert et mÃ©triques](test/benchmarks/reports/ground-shared-edge-20260914/README.md).

### Corps, programmes et Ã©dition contextuelle â€” EDIT-001

Les objectifs d'un programme restent des donnÃ©es ; chaque Ã©tape appelle le moteur
depuis la position observÃ©e, sans tÃ©lÃ©portation. Les corps capsule/boÃ®te utilisent
les formes natives ORCA, avec une enveloppe de navigation conservatrice adaptÃ©e.
La popup d'agent possÃ¨de propriÃ©tÃ©s et points ; celle d'objet possÃ¨de sa transformation.
`scene_input` traduit la souris, `scene_edit` conserve l'ancrage d'un glissement et
le checkpoint unique des objets. La sculpture rÃ©utilise l'historique de gÃ©omÃ©trie
avec un checkpoint par geste. Les paramÃ¨tres procÃ©duraux sont sauvegardÃ©s.
Parcours demandÃ©, route calculÃ©e et trace exÃ©cutÃ©e ont des couleurs distinctes.
Les anciens inspecteurs fixes et chemins d'interaction remplacÃ©s sont retirÃ©s ;
les [preuves](test/benchmarks/reports/editor-agents-20260914/README.md) conservent
les tests historiques et neuf vues natives par plateforme. Physique, timeline,
streaming/hiÃ©rarchie et validation macOS restent les prochaines intÃ©grations.

L'onglet Navigation observe l'exÃ©cution ; la modification et le picking d'agents
dans l'Ã©diteur utilisent toujours leur dÃ©part documentÃ©. Le point d'entrÃ©e de souris
fait respecter cette frontiÃ¨re avant toute mutation. `application_state` partage
ces rÃ¨gles avec un exÃ©cutable de contrats alimentÃ© par les vrais Ã©vÃ©nements ImGui.
Le dÃ©marrage vide est explicite ; les documents d'exemple des tests restent disponibles.
`file_dialog` isole la dÃ©pendance portable-file-dialogs Ã©pinglÃ©e : requÃªte asynchrone,
poll non bloquant, annulation sans mutation, conversion UTF-8 Ã  la frontiÃ¨re OS.

### Surfaces de debug et lisibilitÃ© â€” EDIT-001

Le renderer utilise la triangulation dÃ©taillÃ©e native, jamais un Ã©ventail des seuls
contours Recast. `debugSurface()` est une capture explicite rÃ©utilisant l'extraction
canonique des corridors ; les appels historiques Ã  `debugSnapshot()` restent inchangÃ©s.
`region_mesh` associe les IDs aux triangles par rÃ©fÃ©rence de polygone, indÃ©pendamment
de l'ordre des cellules. Le runner garde cette gÃ©omÃ©trie jusqu'Ã  la prochaine
reconstruction ; les Ã©tapes, reset et mises Ã  jour de trace ne la recopient pas.
Les trois prÃ©rÃ©glages visuels isolent trajet, rÃ©gions et maillage. Le corridor
translucide reprend les surfaces de la route retenue ; ses arÃªtes dÃ©taillÃ©es sont
optionnelles. Les Ã©tiquettes de dÃ©part/cible rÃ©utilisent les matrices du viewport,
sans changer l'Ã©chelle des axes. Les autres agents restent visibles mÃªme lorsque
le filtre limite les routes au seul agent sÃ©lectionnÃ©.

### Rapports, chronologie et droits â€” EDIT-001

Navigation Studio est l'atelier de reproduction des problÃ¨mes du moteur : source
importÃ©e/Ã©ditÃ©e, politiques d'agents, observations et preuves doivent rester liÃ©s.
`BodyAudit` utilise les balayages/chevauchements Jolt sur le terrain source, sans
rÃ©utiliser le navmesh comme oracle de collision. Les acteurs sont testÃ©s en mouvement
relatif, y compris entre deux poses libres. La tolÃ©rance de contact de 1 mm est
indÃ©pendante des cellules Recast. Cette vÃ©rification ne simule ni gravitÃ© ni rÃ©ponse
aux contacts : les rapports n'annoncent jamais une rÃ©ussite physique globale.
Le premier Ã©chec reste retenu mÃªme pendant une poursuite de debug.

L'audit des poses initiales est aussi une barriÃ¨re d'admission du runner : un
chevauchement corporel, un Ã©tat non fini ou une erreur d'audit interdit tout
premier pas, indÃ©pendamment de la pause d'interface. Les poses projetÃ©es et les
immobiles sont contrÃ´lÃ©s ensemble avant publication d'un mouvement ; un reset
refait ce contrÃ´le. Conserver les poses et rapports invalides pour diagnostic,
sans inventer une tÃ©lÃ©portation de dÃ©gagement. [Validation](test/benchmarks/reports/editor-start-20260914/README.md).

`RunReport` sÃ©pare rÃ©sultats de navigation et contrÃ´les corporels, avec mesures,
code de cause, pas et position. `documentJson`/`writeJson` mutualisent scÃ¨ne et
rapport atomique ; le rapport contient la scÃ¨ne pour sa rÃ©importation. `RunTimeline`
retient les poses/vitesses et partage une route immuable par Ã©tape ; une borne
de 18 001 images/64 Mio de donnÃ©es comptabilisÃ©es limite la conservation. Les
archives temporelles servent uniquement Ã  l'observation : le contrÃ´leur vivant ne
reprend pas depuis un ancien index. Le retour au direct est explicite.

`AgentCapabilities` applique les limites de pente/marche Ã  des bakes partagÃ©s par
configuration et les permissions saut/chute aux discontinuitÃ©s retenues. La
reprojection d'une cible sur un Ã©tage diffÃ©rent ne doit pas contourner une capacitÃ©
interdite. Ce filtre final est conservateur et ne garantit pas la recherche de toutes
les alternatives permises. Le C++ natif et ses identitÃ©s d'actions restent gÃ©nÃ©riques.

### ExÃ©cution des franchissements dans l'Ã©diteur â€” EDIT-001

`ActionSession` rÃ©utilise `NavigationService` pour la recherche multi-domaines,
les segments de MotionPlan, les dÃ©parts et les acquittements. `ActionTrajectory`
possÃ¨de seulement le mouvement de l'hÃ´te : arc sous gravitÃ© constante ou rail
guidÃ© associÃ© Ã  un objet. Le contrÃ´le Jolt utilise le corps rÃ©el avant admission
et balaie chaque frame exÃ©cutÃ©e. ORCA ne dÃ©forme pas ces trajectoires ; une
collision avec un acteur mobile refuse la frame entiÃ¨re avant publication.
Les forces de contact, l'adhÃ©rence et les prises physiques ne sont pas simulÃ©es.
Les vitesses/accÃ©lÃ©rations mesurÃ©es restent distinctes des garanties dynamiques.

EntrÃ©e/sortie des passages sont exprimÃ©es dans le repÃ¨re local de l'objet et
suivent ses transformations et son historique d'Ã©dition. Les droits et vitesses
sont individuels. Le rÃ©glage de hauteur de saut borne l'apex au-dessus du dÃ©collage.
Le contrÃ´le d'interface est partagÃ© avec le test ImGui rÃ©el ; la popup n'affiche
que commandes, propriÃ©tÃ©s et unitÃ©s. Les dÃ©tails de validitÃ© restent dans les
rapports et la documentation. Les rails/arcs immuables partagent le budget de
la chronologie. [Preuves](test/benchmarks/reports/editor-actions-20260914/README.md).

## Configuration fluide â€” ARCH-002

Le point d'entrÃ©e possÃ¨de l'opÃ©ration : `engine.agent(configure)` ou
`engine.connect(from, to, configure)` ; la configuration locale n'exige aucun
appel terminal. MÃªme principe pour Ground, Surface et Volume. Les setters ne
rÃ©pliquent pas les rÃ¨gles de validation des settings/records et ne construisent
aucun algorithme de navigation. Les politiques complÃ¨tes restent rÃ©utilisables.
Une connexion guidÃ©e peut fournir un snapshot collision au contrÃ´le natif existant ;
la gravitÃ© et les enveloppes ne remplacent pas l'exÃ©cuteur physique du jeu.

Le lot ARCH-002 est validÃ© : 85 contrats natifs par hÃ´te Windows/Linux, 108 comparaisons Recast par hÃ´te, SDK minimal et suite Java/ABI. Les setups rÃ©utilisent les politiques et les opÃ©rations existantes ; snapshots collision et exÃ©cution hÃ´te gardent leurs contrats. [Preuves et revue de duplication](test/benchmarks/reports/setup-api-20260915/README.md).

### Autorisation de vol et choix de dÃ©placement â€” EDIT-001

`NavigationAgentProfile.domains` reste la source unique des permissions. Le
builder `flight()` ajoute Volume sans toucher aux autres domaines ; `domains(...)`
remplace les permissions. Les listes C/Java conservent les mÃªmes identifiants,
sans nouveau boolÃ©en ABI. La prÃ©sence d'un provider ne confÃ¨re pas son droit Ã 
un agent. Les hÃ´tes gardent la politique de disponibilitÃ© du monde et des liens.

L'Ã©diteur conserve sÃ©parÃ©ment `navigationDomain` pour le programme de chaque
acteur. Les builds Ground excluent les gabarits volants ; les domaines nÃ©cessaires
sont construits ensemble. ORCA partage les voisins, puis chaque acteur valide son
pas contre son support et le terrain source. La contrainte globale de voxels ne
s'applique pas aux marcheurs d'une scÃ¨ne mixte. Les transitions automatiques entre
ces programmes restent Ã  intÃ©grer, sans les confondre avec l'autorisation de vol.

Les commandes d'exÃ©cution appartiennent Ã  Chronologie, avec Timeline/Bilan/Mesures.
Les calques ne contiennent que la visibilitÃ© ; les erreurs d'import restent prÃ¨s
du projet. Les captures et les clics ImGui rÃ©els vÃ©rifient cette organisation.

### Intentions et avoidance natives, bindings communs — lot du 15 septembre 2026

Les intentions sont des évaluations natives sans état, composées avec le port
`ISteeringAgents`. ORCA et ContextSteering partagent les observations et la
commande préférée, mais conservent leurs règles de pas et de récupération.
Le handle C visite le solveur concret ; `AvoidanceSystem` en Java partage
la durée de vie et les buffers sans recopier de solveur. Les cinq politiques
restent typées, leurs defaults viennent du schéma commun, et leurs builders
configurent directement les appels. Les capacités absentes sont refusées.
Le garde-fou de déclarations vérifie toutes les entrées C et les paramètres
d’avoidance, en complément du layout natif et des simulations FFM. Cela ne
remplace pas l’inventaire des fonctionnalités C++ sans ABI C ni la composition
physique Ground/avoidance ; voir les limites KIN-001 et les preuves du lot.


Le lissage comfort compare une courbe rounded certifiée à une courbe dont les
nœuds sont optimisés en 3D, avec un objectif partagé de longueur, courbure et
clairance. Chaque candidate respecte le même rayon et les mêmes budgets de
validation ; les endpoints et la route source restent conservés. Une candidate
moins bonne ou non certifiable ne remplace pas la référence valide. Les plans
de vitesse ORCA sont individuels : le suivi Ground conserve la composante
verticale demandée, tandis qu'un agent volant garde les trois degrés de liberté.

Le rejeu global du 16 septembre après redémarrage d'Ubuntu valide ce lot contre
`4f1eb070` : 95 tests candidat, 21 benchmarks, 29 variantes streaming et les
20 scénarios des catalogues. Le contrôle géométrique supplémentaire reste
différé après quatre pas conservatifs pour préserver le coût des segments courts.
Les seuils et workloads historiques sont conservés ; le refus temporel initial
et le blocage de référence restent dans les preuves. REG-002 reste distinct de
cette comparaison acceptée. La suite porte sur la matrice exhaustive des
capacités C++/C/Java et l'inspection des topologies et corridors.

## Inspection commune — 16 septembre 2026

Les providers adaptent leurs données vers `NavigationInspection` : géométrie possédée,
capacités disponibles, sources/révisions et limites explicites. Engine, streaming et
repères mobiles conservent ce contrat ; le rendu et les rapports ne génèrent pas de
géométrie de substitution. C et Java partagent ses structures et ses paramètres.
Ground conserve les colonnes raster uniquement sur demande. Les surfaces, régions
et cellules volumiques gardent leur sémantique native : une option absente est signalée.
Ce contrat ne remplace ni les corridors de requête ni la certification de mouvement.
Voir [contrat](docs/navigation_inspection.md) et [preuves](test/benchmarks/reports/inspection-20260916/README.md).

## Enveloppe des sauts projetés — 16 septembre 2026

La projection raster n'augmente pas les capacités physiques. La sélection des
liens Ground et l'extraction des actions partagent une enveloppe stricte sur
les endpoints projetés : distance horizontale, montée et chute. Filtrer avant
le regroupement laisse les alternatives valides concourir ; refuser seulement
le résultat final aurait pu masquer un passage réalisable. Le runner conserve
ses contrôles de capacité, d'arc et de corps. Les tests couvrent le départ décalé,
les deux sens et trois échelles ; [preuves](test/benchmarks/reports/jump-range-20260916/README.md).


### Corridors communs et requêtes Java — 16 septembre 2026

Ground/Surface/Volume conservent leurs données spécialisées et publient le même
snapshot de cellules/sommets/faces. Le type surface/volume empêche de prendre
une face de voxel pour un support Ground. Les identités source/révision et
repère/révision restent disponibles en C++/C/Java ; les transformations copient
une fois chaque snapshot partagé et le recalage publie uniquement après succès.
La capture Volume suit le trajet existant, avec limite de cellules par provider ;
zéro conserve le comportement historique. L'éditeur l'active à 4096 par agent.
Cette limite n'est pas un ledger global de mémoire ou de travail.

Java partage le contrat QueryableNavigation et le marshalling NativeQueries ;
les adaptateurs choisissent l'entrée native propre à leur source. Engine garde
son opération de démarrage d'exécution. ABI 1.34 conserve 138 entrées et distingue
explicitement les layouts async v1/v2, sans heuristique fondée sur la seule taille.

Windows complet 137/137, minimal 77/77, Java complet/minimal, corpus et images
passent. Le comparatif conserve son refus 20/21 : +24 octets par snapshot pour
les trois identités 64 bits ; aucun seuil n'est relâché. Les régions natives
Volume/Surface, la matrice des options, les budgets transversaux et la revue
globale restent ouverts. [Preuves](test/benchmarks/reports/corridors-20260916/README.md).

### Régions et admission d'inspection — 16 septembre 2026

L'inspection conserve les topologies natives : régions Recast, composantes Surface
et cellules libres maximales de la hiérarchie Volume. Elle partage les primitives,
identités, statuts et quotas ; aucune connectivité ou sûreté corporelle commune
n'est inventée. Le parcours Volume reste proportionnel aux nœuds visités ; Ground
lit directement ses tuiles ; Surface admet son classement temporaire avant allocation.
Les repères mobiles consomment le même quota pour transformer les points retenus,
y compris quand le tampon est exactement plein. Le streaming partage le travail
restant entre ses enfants. Sortie et scratch sont des limites distinctes.

L'ABI 1.35 conserve les préfixes C historiques et les constructeurs Java existants.
Le cache de régions Ground dans l'éditeur est supprimé ; rendu, export, headless et
copie de scène utilisent les mêmes données/configurations. La comptabilité globale
de publication reste PUB-001. [Preuves](test/benchmarks/reports/regions-20260916/README.md).


### Congestion et réservations — PLAN-001, 22 septembre 2026

La congestion ajoute des coûts via `NavigationQueryPolicy`. Les observations
sont bornées, amorties puis expirées. Les captures sont immuables : portée
publication locale ou portée monde avec génération partagée invalidable.
Le corpus streaming interdit de confondre un monde avec une seule publication
locale. L'hôte reste responsable d'avancer la génération du monde.

Les réservations partagent des points temporisés et des sphères, avec collision
relative continue sur les segments. L'admission, le remplacement et la recherche
de départ différé sont atomiques ; l'attente au départ fait partie de l'occupation.
Une recherche épuisée ne prouve pas une impossibilité. Ce scheduler prioritaire
de route fixe prépare la coordination, sans être CBS ou MAPF.

La congestion est comparée à une politique hôte indépendante appliquant la même
densité, en conservant les budgets. Les refus high-level sous coûts augmentés
restent visibles ; une parité de refus n'est pas une arrivée. Raccorder les
exécuteurs et observations Engine/Studio avant de clore ces points.
Voir [contrats et limites](docs/navigation_coordination.md).

### Planification avancée — 21 septembre 2026

Les fonctionnalités demandées sont suivies dans PLAN-001. Composer les nouvelles
politiques avec les contrats actuels ; ne pas multiplier les moteurs ou copier
la navigation dans Java et l'éditeur. Une requête en lot conserve les résultats
et statuts de ses requêtes unitaires. La résidence du terrain décide des données
à conserver, le routage de congestion choisit un coût global et l'avoidance reste
un contrôle local. Les réservations fournissent le contrat temporel commun à
MAPF et aux formations ; les recherches incrémentales et les flow fields doivent
invalider leur état sur changement de topologie. Le GPU est un backend optionnel,
à mesurer avec transferts et publications inclus, avec contrat CPU de référence.
La marge de confort ne modifie pas les certificats de collision ni les capacités
physiques ; elle ne remplace pas le carving géométrique.


### Confort aux bords — KIN-001, 21 septembre 2026

`preferredRoom` conserve son contrat commun de préférence souple. Ground mesure
la distance XY aux frontières de son union, après validation du support/rayon,
sans gonfler la sphère dans la bande verticale. Volume conserve sa distance
spatiale aux voxels. Le même optimiseur comfort consomme ces deux mesures.
Le fitter commun gère le contact exact d'un endpoint avec la frontière par une
courte portion droite certifiée, puis l'arrondi intérieur. Deux points privés au
maximum, sous budget ; aucune suppression du contrôle de collision. Les stratégies
hôtes restent inchangées, comme le chemin source et les endpoints. La correction
est disponible dans les API et l'éditeur via les réglages comfort existants.
[Régressions, image et limites](test/benchmarks/reports/edge-comfort-20260921/README.md).

### Admission du terrain — PLAN-001, 21 septembre 2026

Volume et Surface utilisent le même calcul interne d'intérêt : distance minimale
parmi les invokers dont le rayon demande effectivement le terrain, puis identifiant
stable pour les égalités. Les résidents utilisent leur rayon de déchargement ; les
nouveaux candidats leur rayon de chargement. Les quotas sont consommés seulement
après une publication réussie. Un refus laisse donc le candidat suivant admissible
dans la même mise à jour. Le tri coûte O(N log N), après O(N I) tests pour N terrains
et I invokers ; aucun bénéfice temporel n'est revendiqué. L'hystérésis conserve les
résidents et ne constitue pas une éviction adaptative. Les loaders et publications
restent propres aux domaines ; aucun changement ABI ni nouveau réglage public.
[Contrats et preuves](test/benchmarks/reports/residency-admission-20260921/README.md).

### Lots natifs — PLAN-001, 22 septembre 2026

`NavigationPathBatch` orchestre les providers existants et retient leurs politiques.
Une file atomique distribue les requêtes à un nombre borné de workers ; les résultats
gardent leurs indices, indépendamment de l'ordre de fin. La révision du provider
encadre le lot ; une mutation invalide tous ses résultats. Le quota de sortie est
réparti également, pour une admission déterministe, et vérifié après le retour du
backend : il ne constitue pas une limite de mémoire de pointe. Les budgets de
recherche restent indépendants. Un seul worker par défaut, sans promesse de gain
pour de courtes recherches. Les façades C/Java utilisent cette orchestration native.

Ground loue son scratch existant par un drapeau atomique. Une requête concurrente
ou réentrante alloue un scratch privé, après admission par le budget disponible.
Les callbacks ne traversent aucun mutex bloquant et la reconstruction C++ reste
à sérialiser contre les requêtes. L'intégration des lots aux commandes Engine et
éditeur reste distincte du service autonome livré.
[Contrat](docs/path_batches.md), [mesures et preuves](test/benchmarks/reports/path-batches-20260922/README.md).

### Résidence adaptative — PLAN-001, 22 septembre 2026

Volume et Surface utilisent la même politique publique opt-in. Les pins précèdent
la demande courante, qui précède la prédiction ; distance corrigée et identifiant
stable départagent chaque classe. Une boîte balayée couvre le déplacement prévu,
avec surchargement possible dans les diagonales. Les résidents soustraient une
distance de conservation et un poids de coût de reconstruction fourni par l'hôte.
Ce biais freine les permutations pour de petits gains. Les pins ne dépassent
jamais les quotas et restent libérés par l'hôte, sans lease automatique.

Le plan d'éviction ne modifie aucun résident avant le chargement réussi du
remplaçant. Le bookkeeping est préparé avant toute publication. Volume publie le
monde résultant en une transaction ; Surface groupe ajout du provider et retrait
des victimes dans la transaction existante du planner. Les snapshots
retenus restent indépendants. Les limites portent sur les estimations résidentes,
pas sur le pic transitoire. Les codecs C/Java et les deux runtimes réutilisent
les contrats communs ; les algorithmes de recherche restent inchangés.
[API et complexité](docs/terrain_residency.md), [preuves](test/benchmarks/reports/adaptive-residency-20260922/README.md).

### Algorithmes de lissage et approche précise — KIN-001, 22 septembre 2026

Séparer l’optimisation des points, le choix de courbe, la certification et la loi
temporelle. Les 12 compositions sont encodées dans le champ de mode existant,
sans agrandir les structures ABI. Les builders C++/Java exposent des choix
indépendants ; l’éditeur utilise les mêmes identifiants dans ses scènes.

Catmull–Rom emploie le paramétrage centripète. La spline naturelle résout un
système tridiagonal paramétré par longueur de corde ; ses limiteurs gardent les
tangentes orientées vers l’avant et évitent les dépassements sur intervalles
courts. Les ajustements de collision peuvent réduire la continuité à G1 :
aucune garantie universelle de C2 après réparation. La descente de gradient
locale utilise des différences centrales, une projection bornée et un pas
décroissant. Elle ne se présente pas comme CHOMP.

Les nouveaux interpolateurs et les pipelines optimisés compactent les points
collinéaires seulement avec accord de l’oracle. Les réparations de bord essaient
huit amplitudes au maximum et respectent l’enveloppe de déplacement ; Hermite
seul conserve son contrat historique. La sélection compare une référence et
une candidate certifiées, en intégrant la courbure dans les spans adaptatifs.

L’approche des endpoints emploie d^(2/3), à la place d’une loi proportionnelle à
d qui rampait vers un décollage précis. Cette loi idéale atteint la destination
en temps fini avec accélération tendant vers zéro et jerk fini ; le contrôleur
conserve ses limites discrètes et son oracle. L’éditeur garde pour l’instant
son arrêt cinématique à l’atterrissage : le transfert d’élan entre actions n’est
pas livré par ce correctif. Les routes d’actions restent découpées.

[Choix, algorithmes étudiés et exemples](docs/smoothing_algorithms.md).

La comparaison explicite des 32 verdicts Recast détecte ce que l'ancien contrat
« corps vérifié » ne garantissait pas : conserver les arrivées réussies. Deux
refus introduits par l'approche plus rapide sont corrigés en anticipant les
courbures terminales, même pour Hermite seul. Le test impose les deux cas ciblés
et au moins les 22 réussites de référence. Les six routes indisponibles et quatre
replays incomplets restent visibles. [Preuves du lot](test/benchmarks/reports/smoothing-algorithms-20260922/README.md).

### LPA* et flow fields — PLAN-001, 22 septembre 2026

Un seul solveur incrémental inverse, à heuristique nulle, retient les coûts du
graphe de connectivité. Le même état produit des routes individuelles et des
champs vers un but commun. La capture bornée est cohérente ; g/rhs et le tas
indexé se réparent après édition, avec reprise sur budget et refus des générations
périmées. Le nombre de passages départage les coûts égaux et empêche les cycles
sur les connexions gratuites. Depuis le 23 septembre, D* Lite partage cet état avec une source mobile, une heuristique géométrique admissible et des clés réévaluées paresseusement.
Les directions restent grossières : les providers assurent encore la géométrie,
le corps et les transitions. Les adaptateurs Engine/Studio et le profilage restent
à faire. Voir [contrat](docs/incremental_routes.md) et les preuves du lot.

### Publication des rapports — REG-002, 22 septembre 2026

La publication JSON du framework garde l'ancien rapport complet pendant une
reprise bornée du renommage refusé par un lecteur Windows. Un refus permanent
reste fatal ; les benchmarks eux-mêmes ne sont pas relancés par ce mécanisme.

### Identité des états high-level — PLAN-001, 22 septembre 2026

La continuation dépend du provider et de la position exacte. Le lien entrant
appartient au meilleur prédécesseur, pas à l’identité du nœud. Un index compact
à sondage linéaire, chargé au plus à moitié, évite une allocation par état ;
les collisions comparent les clés complètes. Les coordonnées proches ne sont
pas fusionnées. [Validation et coût mesuré](test/benchmarks/reports/coincident-states-20260922/README.md) ; les refus sous congestion
ne sont pas résolus par cette équivalence exacte.

### CBS borné — PLAN-001, 22 septembre 2026

Un arbre de contraintes CBS orchestre les recherches A* temporelles par agent.
La capture de connectivité, les statuts, l'interruption et le prédicat continu
de collision sont partagés avec les autres services. Les étapes conservent
l'index du portail publié et sa génération pour éviter une reconstruction ambiguë
par l'hôte. Les corps sphériques et vitesses diffèrent par agent ; départs et
attentes utilisent des ticks, avec occupation du but jusqu'à l'horizon.
Les quotas d'étapes sont admis avant allocation, sans prétendre couvrir la mémoire
globale en octets. CBS produit des horaires grossiers ; les adaptateurs fins et
Engine/Studio restent nécessaires. [Contrat](docs/multi_agent_planning.md) et
[preuves positives/négatives](test/benchmarks/reports/mapf-20260922/README.md).

### Affectation des formations — PLAN-001, 22 septembre 2026

Séparer disposition et appariement des cibles de la navigation effective.
Le solveur hongrois reçoit des coûts Euclide/vitesse ou une matrice de chemins
calculée par l’hôte/LPA*. Identités stables et pénalité de réaffectation évitent
les permutations gratuites. Repère, interruption et cycle des jobs réutilisent
les contrats existants. Les sphères de capacité disjointes certifient les cibles,
pas le mouvement entre elles. Ne pas présenter le resserrement par largeur
fournie comme une mesure automatique du corridor. [Contrat](docs/formations.md),
[preuve native et corpus](test/benchmarks/reports/formation-20260922/README.md).

### Déduplication CBS — PLAN-001, 22 septembre 2026

Une branche est identifiée par l’ensemble ordonné de ses interdictions
(agent, sommet source, portail, tick). La topologie et les vitesses sont fixes
pour la capture ; cet ensemble détermine donc le même sous-problème quel que
soit l’ordre d’insertion. L’index conserve aussi les sous-problèmes épuisés,
et refuse les duplications avant de consommer un nouveau nœud ou de recalculer
un chemin. Le plafond existant s’applique aux ensembles distincts.
[Régression externe avant/après](test/benchmarks/reports/cbs-dedup-20260922/README.md).

### Capture de congestion par Engine — PLAN-001, 23 septembre 2026

L’Engine retient le service existant au lieu de recopier son algorithme. Une seule
préparation compose la capture avec la politique de requête pour sync, async et
replan. La configuration originale conserve uniquement la politique hôte, évitant
l’empilement de pénalités aux recalculs. Une source vide conserve le chemin rapide
sans politique et ses identités de cache. L’observation de vide est synchronisée ;
une mise à jour ultérieure est prise en compte par une prochaine demande.

Le choix porte sur les coûts au début de planification, pas sur une boucle de
replan à chaque changement de pression. Le monde et son horloge restent sous
l’autorité de l’hôte. Raccorder ensuite collecte, hystérésis de routes et Studio,
puis les horaires aux contrôleurs physiques. Aucune conversion arbitraire d’un
chemin en temps constants ne certifierait l’exécution des sauts/courbes/attentes.
[Validation et limites](test/benchmarks/reports/engine-congestion-20260923/README.md).

### Suivi sans locomotion — ARCH-001, 23 septembre 2026

Les intégrations visuelles réutilisent la planification et l’invalidation de
l’Engine, sans imiter un mouvement ni acquitter artificiellement une action.
`noLocomotion()` supprime le fitting et l’exécution ; le suivi projette les positions
observées sur le suffixe du chemin en O(N), sans allocation par mise à jour.
La récupération géométrique réutilise la requête asynchrone existante. Les permissions
et dimensions restent celles de l’agent. La simulation physique Studio reste un
consommateur distinct ; cette option SDK ne certifie aucun déplacement externe.
[Contrat et exemples](docs/navigation_observation.md).

### Réparation mobile et séparation CBS — PLAN-001, 23 septembre 2026

`IncrementalAlgorithm` reste distinct des recherches ponctuelles : LPA* inverse
est le défaut, D* Lite conserve les coûts avec une source mobile et des clés
paresseuses. L'heuristique est réduite selon tous les arcs dirigés, y compris les
liens gratuits ; `flowField()` désactive l'heuristique et conserve le même état.
Ce choix est exposé dans les configurations chaînées C++ et Java et dans l'ABI C.

CBS partitionne la présence/absence d'un mouvement. Une contrainte positive
s'applique aussi aux autres corps, avec collision continue partagée. Les attentes
finales partitionnent la date d'arrivée et occupent le but jusqu'à l'horizon.
Le bypass remplace seulement une route de même coût et moins conflictuelle,
sans réduire l'ensemble admissible du parent. Aucun budget n'est augmenté.
La préparation de chemins physiques et l'exécution Engine/Studio restent séparées
du contrat des horaires sur le graphe grossier. Voir les
[preuves et limites](test/benchmarks/reports/coordination-completion-20260923/README.md).

### Échanges CBS difficiles — PLAN-001, 23 septembre 2026

Conserver CBS pour les problèmes faiblement couplés ; pour un job de deux agents
qui produit huit conflits, fusionner la recherche et repartir sans contraintes
artificielles. L'état joint garde les mouvements en cours et leurs durées propres.
La somme des durées déjà engagées, plus les distances inverses exactes, fournit
une borne admissible sur la somme des arrivées finales. Les buts ne sont occupés
définitivement qu'après un choix explicite ; les départs temporaires restent
possibles. Collision continue et admission des plans sont partagées avec CBS.

Le redémarrage libère l'arbre mais ne réinitialise pas les compteurs de travail.
Ne pas généraliser cette livraison à la fusion arbitraire de sous-groupes ou à
l'exécution physique : celles-ci restent distinctes. Le corpus atteint 38/40
horaires aux quotas existants ; les deux refus restants sont des absences de
chemin dans l'horizon après édition. [Preuves](test/benchmarks/reports/mapf-pair-merge-20260923/README.md).

### Recherche globale sous coûts dirigés — PLAN-001, 23 septembre 2026

Une politique de coût générique peut aussi diminuer un coût : la distance
à vol d’oiseau ne constitue donc pas une borne inférieure générale. Les requêtes
complètes avec cette politique utilisent désormais deux fronts de Dijkstra.
L’expansion inverse énumère les prédécesseurs et interroge toujours le provider
dans le sens réel du trajet ; elle n’inverse ni les actions ni les coûts locaux.
La phase d’amélioration partage équitablement ses expansions entre les fronts,
indépendamment de leurs densités, coûts et nombres d’entrées en attente.

Sur un graphe trop grand pour pouvoir régler tous les états dans le quota,
chercher d’abord un trajet réalisable par guidage géométrique. Cette préparation
prend un quart du quota, avec un minimum de 1 et un plafond de 256 expansions,
dans le même compteur global. Ses segments sont calculés avec la vraie politique ; sa distance
géométrique ne sert jamais de borne de coût. Les états sont ensuite rouverts avec
leurs coûts réels pour améliorer l’incumbent. Comme auparavant, une route complète
connue peut être rendue quand le quota est atteint, sans certificat d’optimalité.
Les requêtes partielles gardent leur recherche de frontière avant ; les algorithmes
locaux des providers restent inchangés. L’extraction des segments est commune.

Toutes les métadonnées des deux fronts utilisent le ledger de scratch existant.
L’API ne gagne ni enum ni réglage à synchroniser : les configurations C++/C/Java
existantes sélectionnent la même implémentation native. Le solveur CBS a aussi
été réparti entre service, recherche de conflits et recherche de paires pour
respecter la limite CMake existante de 600 lignes par unité, sans changer CBS.

Le rejeu compare les identifiants et coordonnées des 96 demandes, exige l’arrivée
sous congestion et refuse une hausse de coût sur un ancien succès. Choisir les
échantillons sans politique empêche une régression du chemin de référence de
faire disparaître silencieusement un cas. Les captures et la validation finale
sont conservées dans les [preuves](test/benchmarks/reports/congestion-recovery-20260923/README.md).

### Publication temporelle commune — PLAN-001, 23 septembre 2026

Publier chaque frame de densité en une transaction ; retirer les identités absentes
et conserver la mémoire EWMA seulement dans la même génération. Engine fournit
des boîtes d’influence autour de ses ancres ; Studio connaît les bornes des corps.
Les deux alimentent le même service natif, sans dupliquer le calcul des coûts.

Les horaires d’un groupe remplacent ensemble leurs versions précédentes, puis
se contrôlent contre les autres groupes. Pour le suivi, borner la distance à
l’horaire sur chaque intervalle linéaire : sa distance au carré est convexe, donc
les extrémités et tous les points de rupture suffisent. Exposer ce contrat en
C++/C/Java ; le branchement physique doit ajouter les contraintes terrain et
cinématiques et arrêter/replanifier le groupe en cas de déviation.

[Contrats du lot](test/benchmarks/reports/traffic-runtime-20260923/README.md).

### Consommation des réservations — PLAN-001, 23 septembre 2026

Contrôler le déplacement après le calcul du contrôleur ordinaire, jamais en
remplaçant ses dérivées pour rejoindre artificiellement un horaire. Partager
`checkStep` avec le service autonome pour vérifier tout l’intervalle et ses
ruptures. Le centre de la sphère enveloppante est fourni par l’hôte avec un
écart fixe à l’ancre ; il ne dépend pas d’une convention de pieds ou de pelvis.

Conserver la réservation après erreur, annulation et destruction logique :
aucune de ces opérations ne prouve l’absence du corps physique. Le contrôle
s’exécute avant publication de la commande, et les routes à actions sont refusées
avant activation d’un exécuteur. Les identités sont exclusives au sein du service.
L’hôte sérialise horloge, publication et application des commandes, et préserve
l’unicité des propriétaires entre services.

Prochain lot : produire des horaires compatibles avec la dynamique réelle,
organiser attentes/freinages et récupération coordonnée, puis raccorder ces
consommateurs au runner Studio commun au GUI/headless. L’incrémental fin, les
flow fields, les formations/CBS physiques et le GPU restent distincts de ce garde.

### PLAN-001 — horaires physiques et Studio, ABI 1.80, 23–24 septembre 2026

La référence temporelle est le contrôleur installé, rejoué sur une copie de son
curseur et de son état de progression. Prévision et exécution appliquent les
mêmes vitesse, accélération, orientation et pas fixe. L’arrivée temporelle est
le repos complet ; la proximité utilisée pour l’arrivée ordinaire ne suffit pas.
Le service partagé reste dans Motion afin que Studio et Engine ne recopient ni
les attentes ni le contrôle continu d’une réservation.

L’allocation conserve les corps initialement immobiles avant d’admettre un
trajet. Une arrivée renouvelle son occupation ; un échec ne la libère pas.
La chronologie partage un horaire par révision du trajet et comptabilise sa
mémoire. Elle ne remplace pas l’ancien horaire par celui de la pose courante.

L’allocation prioritaire de départ prépare l’intégration physique de CBS sans
se présenter comme CBS. Prochain travail : remplacement atomique des horaires
de groupe, récupération avec freinage réalisable, puis prévisions des actions
et modèles dynamiques. Un changement de terrain invalide la simulation ; aucun
recalage implicite ne prétend certifier les nouveaux obstacles.
[Contrat](docs/navigation_coordination.md#horaires-physiques--abi-180),
[preuves](test/benchmarks/reports/physical-reservations-20260924/README.md).

La préparation d’un pas réservé est transactionnelle : ne confirmer les curseurs
et le moniteur de progression qu’après l’admission temporelle. Le checkpoint ne
contient que l’état mutable du suivi, jamais les données du chemin. Cette garantie
locale prépare la reprise ; elle ne rend pas toute une image multi-agents
transactionnelle. [Régression](test/benchmarks/reports/reservation-rollback-20260924/README.md).

### PLAN-001 — reprise des horaires depuis le monde observé, ABI 1.81

Séparer trois phases : observations au même instant, prévision bornée du groupe,
puis publication atomique. Le contrôleur courant est copié pour la prévision ;
le pas rejeté a déjà restauré sa progression. Après admission, conserver sa
vitesse et son accélération observées. Un corps arrêté peut publier une attente,
mais un corps mobile ne peut pas être figé pour contourner un conflit.

Réutiliser cette orchestration native dans Engine et Studio, avec les mêmes
configurations C++/C/Java. Refuser avant publication tout buffer C insuffisant ;
une opération mutante n'autorise pas une première exécution pour connaître la
taille. Le caller sérialise la table, le monde et les commandes physiques.
Les prévisions retournées après refus servent au diagnostic uniquement.

Le runner observe une déviation avant d'avancer le premier agent et conserve
les révisions de la timeline après succès. Les replans de terrain, séquences
d'actions et manœuvres de freinage nécessitent encore leurs contrats propres ;
ne pas assimiler l'admission de tubes cinématiques à une garantie physique de
ces scénarios. [Preuves](test/benchmarks/reports/coordinated-recovery-20260924/README.md).


Lot PLAN-001 du 24 septembre : le profilage de 64 agents isole les recherches
de dégagement dans un volume vide. Le raccourci statique/dynamique vérifié réduit
la récupération médiane de 162,208 à 47,546 ms, mêmes 9 864 points et arrivées.
21 comparatifs et 15 contrats ciblés passent ; aucun ticket clos.
[Preuves et portée](test/benchmarks/reports/empty-clearance-20260924/README.md).


### PLAN-001 — freinage collectif, ABI 1.82, 24 septembre 2026

Une admission de freinage prévoit les commandes du contrôleur réel ; le mode du
groupe ne change qu'après publication atomique. Les positions, vitesses et
accélérations observées sont conservées, et l'arrêt n'est pas une arrivée.
Studio renouvelle l'occupation et propose freinage après conflit ou commande
manuelle ; la reprise reste soumise à une nouvelle admission. Les temps d'arrêt
volontaire sont séparés des ralentissements involontaires dans les rapports.
202/202 tests Windows, 131/131 minimal, Java et trois comparatifs passent.
Recast : 26/32 arrivées, 22 freinages/reprises, six refus historiques conservés.
Reste à résoudre la reprise temporelle des routes toujours conflictuelles, puis
mutations/actions/modèles et les autres intégrations PLAN-001. Aucun ticket clos.
[Preuves](test/benchmarks/reports/coordinated-braking-20260924/README.md).

Lot PLAN-001 ABI 1.83 du 24 septembre : `.delay(true)` autorise la reprise du
groupe au repos avec départs alignés sur le pas, attentes et buts occupés, quotas
et publication atomique. Studio repart après un freinage de conflit ; Java/C++
exposent la même option chaînée. Windows 203/203, minimal 131/131, Java, 13 unités
clang-tidy et trois comparatifs temporels passent. Recast conserve 26/32 arrivées
et 22 freinages/reprises ; les six routes indisponibles et les quatre clones
d'imports Java restent explicites. Prochaine action : mutations, replans
géométriques et exécuteurs d'actions, puis autres intégrations PLAN-001.
[Preuves et limites](test/benchmarks/reports/temporal-recovery-20260924/README.md).


Lot PLAN-001 ABI 1.84 du 24 septembre : replans géométriques atomiques Engine
C++/C/Java depuis les observations, invalidation des routes Volume après édition
et arrivée reconnue pendant le dwell réservé. Windows 204/204, minimal 132/132,
Java et trois comparatifs temporels bornés passent. Le rejeu physique externe
révèle 22 arrivées, 19 refus du contrôleur complet, 35 routes avec transitions
non prises en charge et 20 refus au premier mouvement. Ces refus restent à
corriger ; les contrats verts ne certifient pas 96 arrivées. Studio après mutation,
actions, modèles, arbitrage et autres intégrations PLAN-001 restent ouverts.
[Preuves](test/benchmarks/reports/reservation-replan-20260924/README.md).


### PLAN-001 — continuation Studio et précision du contrôleur, 24 septembre 2026

Le worker reçoit une capture immuable des observations et objectifs du groupe.
La configuration ordonnée des agents est comparée avec le codec de persistance
partagé ; les noms seuls ne servent pas d'identité. Une reconstruction prépare
un runner privé puis admet les corps, routes et horaires avant remplacement.
Le même appel headless conserve le runner antérieur sur refus. L'horloge continue,
mais rapports et timeline commencent une nouvelle génération de géométrie ;
`report_start_s` borne les métriques de cet épisode. Actions, modèles physiques,
groupes non réservés et politiques externes restent explicitement hors reprise.

La marge numérique du suivi doit rester une perturbation de la dynamique : au
plus 1/32 des budgets d'accélération et de jerk est préalloué à l'arrondi. Une
erreur plus grande laisse le budget au pilotage et passe par la certification
exacte ou le refus, sans figer le corps par saturation de la réserve. Une petite
marge et le pas nominal sont deux candidats du même calcul partagé ; ni les
limites physiques ni l'oracle de support ne sont relâchés. Au repos terminal,
un déplacement sous l'ULP ne force plus un pas supplémentaire hors tolérance.

Lot PLAN-001 ABI 1.85 : `.delay().orders(n)` essaie des priorités bornées sans
changer les routes ni publier un groupe partiel. C++/C/Java, Studio, persistance,
rapports et headless sont raccordés. Deux/trois agents se dégagent dans les deux
sens ; la cancellation est revérifiée avant publication. Windows 205/205 puis
10/10 contrats concernés, minimal 132/132, Java/publication, 12 unités clang-tidy
et trois comparatifs bornés passent. Les quatre clones d'imports Java et 157
erreurs AST restent visibles. Les autres chemins, actions/modèles, arbitrage de
congestion, adaptateurs fins, formations/CBS et GPU restent ouverts ; aucun ticket
clos. [Preuves](test/benchmarks/reports/priority-orders-20260924/README.md).

Lot PLAN-001 ABI 1.86 : prévision physique courte, bornée par agent en
C++/C/Java/Studio. La même loi de commande est projetée sans publier ses curseurs ;
un refus futur déclenche l'anticipation de courbure. Dungeon arrive dans les deux
sens, avant/après édition, sans assouplir support, dynamique ou budgets Studio.
Windows 206/206 puis 16/16 contrats ciblés après optimisation ; minimal 132/132,
Java/publication, neuf unités clang-tidy et trois comparatifs bornés passent.
Le corpus historique passe de 40 à 41 arrivées sur 96 : zéro refus pendant le
suivi, mais 20 refus initiaux et 35 routes à transitions non exécutées demeurent.
Les quatre clones d'imports Java et 157 erreurs AST restent visibles. Prochaine
action : compléter les consommateurs de coordination, actions/modèles, arbitrage,
adaptateurs fins, formations/CBS et GPU ; aucun ticket clos.
[Preuves](test/benchmarks/reports/motion-prediction-20260924/README.md).

### PLAN-001 — publication des objectifs de groupe, ABI 1.87

Préparer les nouvelles files avec le ledger Engine avant toute publication.
Réutiliser le replan partagé pour routes, contrôleurs et horaires ; les identités
de requête ne sont consommées qu'au succès. Affectation de formation et admission
physique restent deux contrats : une affectation géométrique n'est pas une preuve
de chemin accessible. Raccorder ensuite les coûts fins et les consommateurs
Studio sans contourner cette transaction. [Contrat](docs/group_navigation.md),
[validation](test/benchmarks/reports/group-navigation-20260924/README.md).

### PLAN-001 — affectation par coûts physiques, ABI 1.88

Partager les dispositions et l'affectation hongroise entre service autonome et
Engine. Chaque paire admissible reçoit une route fine et la durée de son contrôleur ;
projection hors de la place, corps trop grand ou mouvement non exécutable interdisent
la paire. Révisions, quotas et annulation encadrent tout le calcul ; seule une
admission globale réussie publie les objectifs. Les plans sélectionnés sont recalculés
pour éviter de retenir N×M plans. Ce calcul exact est actuellement trop lent
(86–106 s à 16 agents) : profiler avant optimisation, conserver les preuves physiques.
[Validation et limites](test/benchmarks/reports/formation-routing-20260924/README.md).

Correction du coût any-angle, 24 septembre : conserver DDA pour la couverture de
collision, mais utiliser la longueur euclidienne pour un segment sans pondération.
Ne pas ajouter un cache pour masquer cette incohérence de coût. Les politiques
personnalisées gardent leur évaluation. Les formations conservent tous leurs états
physiques ; leur affectation descend à environ 1,7 s pour 16 agents. Les deux
algorithmes de réparation/recherche s'améliorent : surveiller leur travail propre,
pas un classement relatif supposé invariant. [Preuves](test/benchmarks/reports/any-angle-cost-20260924/README.md).


### PLAN-001 — arbitrage de trafic par agent, ABI 1.89

La décision commune `compareTrafficRoutes` compare deux prévisions du contrôleur
réel depuis la même observation et avec une seule capture immuable de congestion.
Le score additionne durée physique et préférence de trafic ramenée à la vitesse
maximale ; les callbacks de coût hôte restent dans la recherche, sans conversion
implicite en secondes. Gain absolu et relatif, puis cooldown, évitent les
remplacements marginaux. La publication conserve demande et observation ; tout
refus laisse le trajet actif intact. Engine et Studio partagent ce kernel.

Ce calcul est synchrone et opt-in. Le traitement collectif des réservations,
actions et modèles, ainsi que la réconciliation asynchrone, restent ouverts.
Lazy Theta* doit comparer le coût du raccourci visible à celui de l’arête
ordinaire, même sous pénalités spatiales ; la visibilité seule ne justifie pas
le remplacement. [Contrat](docs/traffic_routing.md).

### PLAN-001 — parallélisme des coûts fins de formation

Le thread propriétaire stabilise les agents et publie le groupe ; une file
atomique distribue les couples agents–places à des consommateurs temporaires
bornés par `workerCount`. Ils restent distincts de la file Engine pour éviter
d'attendre des jobs qui attendraient eux-mêmes le verrou propriétaire. Tous
terminent avant affectation et publication. Le lanceur est partagé avec les lots
de chemins ; chaque consommateur garde sa politique d'erreur. Le plus petit
indice de paire refusée détermine le statut, indépendamment de l'ordre de fin.
Les évaluations comptent la matrice admise, y compris en cas de refus.
Deux workers gagnent 10,4 % sur le scénario mesuré, sans changement du CSV exécuté.
Ne pas augmenter le défaut ni promettre un facteur proportionnel aux threads.
[Preuves](test/benchmarks/reports/formation-parallel-20260924/README.md).

### PLAN-001 — dispositions et exécution Studio, ABI 1.90

La génération des places est un service natif partagé, indépendant de leur
accessibilité. Studio calcule les coûts avec les providers et contrôleurs des
agents, puis réutilise l'affectation native et l'admission des réservations.
Le worker prépare la scène candidate ; un refus de reprise conserve les poses,
vitesses et affectations publiées. GUI et headless utilisent le même runner.
Les lignes de la matrice portent les identifiants d'agents, même lorsque des
agents désactivés ou immobiles sont exclus de l'affectation.

Les endpoints exacts doivent rester exécutables : préserver les extrémités des
portails lors de l'interpolation Ground et ajouter un connecteur Volume certifié
lorsque le centre du voxel ne peut pas être remplacé directement. Une borne de
clairance pessimiste ne prouve pas une collision ; une vérification continue peut
lever ce doute. Inversement, un point effectivement en collision suffit à refuser
immédiatement le segment, sans payer une deuxième preuve complète dans la recherche.
L'arrêt exact des résidus flottants respecte les limites d'accélération et de jerk.

La formation rejoint des places finales ; la forme rigide en mouvement, les
alternatives après conflit, les actions et modèles réservés restent à intégrer.
[Contrat du consommateur](docs/studio_formations.md).

### PLAN-001 — arbitrage collectif, ABI 1.91

Comparer deux horaires réalisables depuis les mêmes observations, la même table
et le même trafic. Compter les attentes de départ dans la somme des temps
jusqu'à l'arrivée ; les occupations finales protègent les buts mais n'augmentent
pas ce score. La comparaison pure ne publie rien. L'admission finale revérifie
les tiers et les générations, puis installe le groupe sans allocation supplémentaire.
Les horloges d'hystérésis Engine appartiennent aux agents afin qu'un groupe
chevauchant ne contourne pas le délai du précédent.

La capture du contrôleur conserve curseurs, progression et freinage ; le code
est partagé par les prévisions physiques et le worker Studio. L'interface reste
rendue pendant le calcul ; le temps simulé attend. Les captures GUI et headless
doivent conserver les mêmes pas réels : une attente ne consomme pas de budget
d'exécution. Ne pas confondre ce modèle avec une réconciliation sur une pose
plus récente, ni avec la simulation d'un actionneur externe.

Prochaine extension : un contrat de prévision sans effet de bord pour les actions
et modèles, puis consommation des mêmes horaires par leur exécuteur. Ne jamais
appeler les callbacks d'action réels pendant une exploration de candidats.
[Contrat public](docs/traffic_routing.md).

### Pilotage physique partagé — 25 septembre 2026

Le solveur d’actionneurs de Studio est déplacé dans `motion/models`. Le SDK et le
runner utilisent `driveMotionModel`, ses quotas et ses poids issus du schéma
commun. L’adaptateur propre à l’éditeur a été retiré. Les callbacks de modèle
sont purs ; aucune prévision ne doit déplacer un objet réel. [Contrat](docs/motion_driver.md).
La prévision et l’exécution réservées partagent désormais chaque pas réel du
modèle, une observation complète et l’admission atomique (ABI 1.94). Le parking
est une capacité explicite de l’hôte ; une vitesse cible n’est pas une preuve
de tenue de pose. Vérifier le déplacement intégré contre le terrain et l’horaire,
et restaurer le contrôleur sur refus. Les callbacks de modèle restent purs.
Studio capture cet état dans ses continuations et compare les routes sur worker
sans faire avancer le temps simulé. L’orchestration Engine et les actions demandent
encore des adaptateurs dédiés au même contrat. [Contrat](docs/driven_motion.md),
[preuves](test/benchmarks/reports/driven-motion-20260925/README.md).


Lot PLAN-001 ABI 1.94 : modèles physiques raccordés au cycle de vie des agents
Engine, aux reprises/objectifs/formations réservés et à l’arbitrage individuel
et collectif C++/C/Java. Studio accepte les modèles dans ses affectations et
arbitrages ; les observations gardent orientation, vitesses, rapport et commandes.
201/201 tests fonctionnels et 143/143 minimaux passent avant le dernier raccord
Studio ; les quatre consommateurs concernés passent ensuite. Java FFM,
build/publication et les 21 comparaisons contrôlées passent, seuils inchangés.
Le garde couvre 477 entrées et 46 configurations. Les trois clones d’imports
Java et 167 fichiers AST partiellement parsés restent visibles.
Suite : prévision pure des actions, adaptateurs fins incrémentaux/flow fields,
formations mobiles, CBS physique et GPU. Aucun ticket clos.
[Preuves](test/benchmarks/reports/engine-driven-20260925/README.md).


Lot PLAN-001 ABI 1.95 : courbes d’actions pures balistiques/guidées partagées
C++/C/Java et Studio. Stratégies séparées, configuration chaînée et état analytique
sans callback réel. La configuration des liens est indépendante d’Engine ; son
ancien include reste compatible. 202/202 contrats complets et 144/144 minimaux
passent ; Java FFM/build/publication et neuf unités clang-tidy passent. Quatre
rejeux échelle/parkour dans les deux sens gardent leurs durées, actions et phases
lentes. Aucun ticket clos : composer les actions dans les réservations, puis
adaptateurs fins incrémentaux/flow fields, formations mobiles, CBS physique et GPU.
[Contrat](docs/action_trajectories.md), [preuves](test/benchmarks/reports/action-trajectories-20260925/README.md).


Lot REG-002 du 25 septembre : boucle de développement incrémentale configurable,
sélection automatique prudente et compilation Java unique via Gradle nativeTest.
Neuf contrats ciblés + toute la suite Java passent en 45,86 s au premier passage,
13,18 s à chaud (publication comprise), 14,11 s après modification du test natif.
Les 62 tests Python passent ; les campagnes complètes restent nécessaires selon
le changement. Aucun résultat de test recyclé, aucun seuil réduit. L’horloge WSL
et les pics historiques restent ouverts. [Commande](tools/test/DEVELOPMENT.md),
[mesures et limites](test/benchmarks/reports/development-loop-20260925/README.md).


Lot PLAN-001 ABI 1.96 : stratégies de courbes continues personnalisées exposées
en C/Java, avec rétention commune, refus des états invalides, échantillonnage
concurrent et remontée des exceptions Java sans empoisonner l’appel suivant.
Neuf contrats ciblés et Java FFM/check/publication passent ; le dernier ajout
d’ownership passe les trois contrats natifs/ABI, et les deux contrats minimaux
ont passé avant ce dernier ajout de test. Les cinq unités modifiées passent
clang-tidy après correction du test. Le garde couvre 481 entrées / 46 familles ;
jscpd conserve trois clones d’imports Java préexistants. Suite : composition des
actions réservées, puis adaptateurs fins, formations/CBS et GPU ; aucun ticket clos.
[Contrat](docs/action_trajectories.md),
[preuves](test/benchmarks/reports/action-callbacks-20260925/README.md).


Lot PLAN-001 ABI 1.97 : prévision d’actions isolées et pas de lecture partagés
C++/C/Java/Studio, reprise depuis le temps local, contrôles de quota avant callback
et aucun arrêt final inventé. Les horaires continus peuvent omettre leur attente
pour être composés ; la récupération de groupes conserve une attente positive.
9 contrats ciblés + Java/publication, 8 consommateurs dont corpus Recast, 3 minimaux
et 14 unités clang-tidy passent. Les quatre replays échelle/parkour aller-retour
gardent durées et actions ; deux comparaisons historiques contrôlées passent.
483 fonctions / 46 familles contrôlées. Suite : composer marche/action/contact et
leur reprise réservée dans Engine/Studio ; les autres intégrations PLAN-001 restent
ouvertes. [Preuves](test/benchmarks/reports/action-schedules-20260925/README.md).


Lot PLAN-001 ABI 1.98 : admission native d’un pas d’action réservé depuis la pose
observée, exposée C++/C/Java avec le binding chaîné commun de réservation. Un refus
ne publie aucun pas et ne consomme pas l’horloge ; les sorties C restent intactes.
Les contrôles couvrent déviation, génération périmée, traversée trop longue et
moment final avant contact. 9 contrats ciblés + Java FFM/check/publication passent
en 29,77 s ; le dernier enrichissement du contrat natif passe séparément, ainsi
que 3 contrats minimaux et 5 unités clang-tidy. 491 fonctions / 46 familles.
Suite : composer les phases de déplacement/action/contact dans le même exécuteur
et sa prévision Engine/Studio, puis les autres intégrations PLAN-001. Aucun ticket
clos. [Contrat](docs/action_trajectories.md),
[preuves](test/benchmarks/reports/reserved-actions-20260925/README.md).


Lot PLAN-001 ABI 1.101 : les agents Engine exécutent des propositions physiques
externes sous réservation C++/C/Java. Un refus conserve l’horloge et l’acquittement ;
les callbacks à effets réels sont refusés avant leur factory. Deux routes composites
aller/retour reproduisent exactement le mouvement hôte sans réservation ; les
contrats Java couvrent aussi les liens Ground. Les 9 contrats ABI/actions et la
suite Java FFM/check/publication passent en 25,43 s ; 10 consommateurs existants,
le nouveau contrat Engine et 3 contrôles minimaux passent. Studio conserve la
reprise temporelle collective des actions livrée en ABI 1.100.
Suite : composition automatique des prévisions Engine et reprise géométrique des
actions ; intégrer les services incrémentaux/flow fields, formations/CBS et GPU.
Aucun ticket clos. [Preuves et limites](test/benchmarks/reports/engine-action-execution-20260925/README.md).


Routage retenu Engine (ABI 1.103) : contextes LPA*/D* Lite/champ complet
raccordés aux segments fins des providers, aux capacités et aux replans des agents,
avec chaînes C++/Java et ABI C. Le partage conserve les actions et les révisions.
Restent les graphes fins internes aux terrains, Studio et les mesures multi-agents,
puis formations/CBS physiques et GPU. Aucun point clos.
[Contrat](docs/incremental_routes.md), [preuves](test/benchmarks/reports/domain-routing-20260925/README.md).

Prévision composée (ABI 1.104) : le natif déroule maintenant la route complète
sur une lecture isolée, avec modèle pur des actions C++/C/Java et configuration
chaînée. Rejeu réservé exact, captures en action et après acquittement validés ;
la reprise/reconstruction automatique des groupes Engine, le freinage des actions,
les graphes fins incrémentaux, Studio, formations/CBS physiques et GPU restent
ouverts. [Preuves](test/benchmarks/reports/playback-schedule-20260925/README.md).


Reprise collective avec actions (ABI 1.105) : les observations Engine portent
un prédicteur pur par agent, exposé C++/C/Java. Le groupe mixte est prédit puis
publié atomiquement ; une action en cours garde son horloge et ne peut pas être
retardée artificiellement. Refus du second agent, exception et quotas conservent
les routes et réservations du groupe. Six contrats natifs, le corpus Recast,
le profil minimal et les bindings/publication passent. Replan géométrique,
freinage en action, reprise d'un exécuteur déjà échoué et composition avec un
modèle dynamique restent ouverts ; puis adaptateurs fins incrémentaux,
formations/CBS physiques et GPU. [Preuves](test/benchmarks/reports/action-group-recovery-20260925/README.md).


Recalcul composé Engine (ABI 1.106) : `replanReservations` et
`navigateReservations` utilisent les prédicteurs des observations pour préparer
les routes complètes avant publication atomique. Buts/requêtes/réservations restent
intacts si un membre refuse. Les actions engagées ne sont jamais remplacées en
vol. Campagne Windows complète : 228/228, Python, Java et publication réussis en
8 min 03 s (83 s de compilation) ; deux contrats du profil minimal réussis.
Reconstruction Studio avec actions, freinage en action, modèles composés,
arbitrage composite et les autres intégrations PLAN-001 restent ouverts.
[Preuves](test/benchmarks/reports/action-group-replan-20260925/README.md).


Studio : reconstruction des routes avec actions avant engagement et entre deux
actions validée sur échelle/parkour aller-retour. Pose, vitesse, accélération,
temps et compteurs d'actions sont conservés ; une édition refusée laisse la scène
active intacte. Le test échoue sur la version précédente puis passe avec le
correctif ; six contrats Studio, dont le corpus de reconstruction externe,
passent. Les actions engagées gardent leur reprise temporelle et ne sont pas
remplacées géométriquement. [Preuves](test/benchmarks/reports/studio-action-replan-20260925/README.md).


Formations avec actions (ABI 1.107) : Engine C++/C/Java évalue les routes
composites par prévision pure, puis publie objectifs et réservations ensemble.
Studio utilise sa capture physique partagée, avec les capacités individuelles.
Les callbacks Java peuvent venir des workers ; ownership et erreurs sont contrôlés
après leur jonction. Deux régressions échouent avant correction, puis passent ;
les douze variantes Studio et les anciens contrats/corpus sont conservés.
Alternatives d'affectation, forme maintenue en mouvement, CBS physique, graphes
fins incrémentaux et GPU restent ouverts.
[Preuves](test/benchmarks/reports/formation-actions-20260925/README.md).


Arbitrage composite Engine (ABI 1.108) : les prévisions pures des actions portent
une provenance par segment et partagent l'admission atomique C++/C/Java.
Une alternative avec un autre lien est réellement exécutée ; le refus avant
correction est retenu. Windows 229/229, Python 62, Java/publication passent en
6 min 33 s ; minimal 2/2, onze unités clang-tidy et deux comparatifs contrôlés
passent. Les trois anciens clones d'imports restent. Prochaine action : ce
comparateur dans Studio, puis graphes fins incrémentaux, formations/CBS et GPU.
[Preuves et limites](test/benchmarks/reports/action-traffic-20260925/README.md).


PLAN-001, ABI 1.109 : un hôte peut fournir des horaires physiques déjà calculés
et leur provenance par arête. La comparaison et l'admission utilisent la même
transaction native que les contrôleurs ; ne pas recopier le solveur dans Studio
ou Java. Comparer les destinations demandées, pas les positions finales qui
dépendent de la tolérance d'arrivée. Aligner l'horloge du propriétaire avant la
capture. Une publication peut supprimer le dernier exécuteur devenu inutile,
mais doit conserver les compteurs d'actions terminées.
[Validation](test/benchmarks/reports/studio-action-traffic-20260926/README.md).


PLAN-001, arrêt composite : conserver le mode de freinage lors du passage au
segment suivant et dans les captures sans contrôleur actif. Ne jamais inventer
un arrêt au milieu d’une action ; utiliser le prédicteur hôte jusqu’au contact,
puis le contrôleur. Une occupation réservée change par admission atomique,
y compris à l’arrêt. L’arbitrage ne vaut pas demande de reprise. La session déjà
arrivée conserve une prévision stationnaire. [Preuves](test/benchmarks/reports/composite-braking-20260926/README.md).


PLAN-001, graphes fins (ABI 1.111) : chaque domaine capture un graphe immutable,
projette les endpoints puis matérialise les arêtes certifiées avec ses noyaux
existants. Le solveur commun ne dépend ni des voxels ni des polygones. Volume
réutilise voisinage, coûts, reconstruction et corridors ; les wrappers Engine
conservent compatibilité corporelle, coût de sélection et rétention. Le mode
`fineGraph` est explicite pour préserver les anciennes configurations. Studio
partage les contextes entre acteurs compatibles, bornés par les acteurs vivants.
Suite : adaptateur Ground et support Surface, réparation des captures Studio,
mesures de foule, formations/CBS physiques et backend GPU profilé.
[Contrat](docs/incremental_routes.md), [preuves](test/benchmarks/reports/fine-volume-routing-20260928/README.md).


### PLAN-001 — graphe fin Ground, 28 septembre 2026

Ground capture le vrai graphe de polygones/liens dans une génération retenue.
Projection et matérialisation passent par les mêmes noyaux que les requêtes
ordinaires. Le graphe minimise des coûts fixes centre–portail–centre ; le funnel
reste responsable du chemin final. Cela ne promet pas une identité d'objectif
avec l'A* ordinaire dépendant du point d'entrée. Les identités géométriques
survivent à une renumérotation ; un objectif modifié réinitialise ses coûts.
Réutiliser les services ProviderRoutes/DomainRoutes et les chaînes C++/C/Java,
sans ajouter un second solveur ni copier l'algorithme dans Studio ou Java.
Recalculer la hauteur après réparation XY sur le même triangle détaillé, puis
reprendre cette hauteur dans les contrôles suivants. Les anciennes tolérances
restent inchangées. Suite : Surface, réparation Studio et vue des champs.
[Preuves](test/benchmarks/reports/fine-ground-routing-20260928/README.md).


### PLAN-001 — graphe fin Surface, 28 septembre 2026

Partager calcul des coûts et matérialisation intrinsèque entre la recherche
ordinaire et les routes retenues. Le graphe représente les triangles actifs ;
son identité géométrique inclut la normale. Le funnel déplie les triangles avant
de reconstruire chaque pli. Les directions du champ sont des indications de
graphe, jamais des vitesses ou une preuve corporelle. Le point Surface est pris
en charge, les rayons positifs restent explicitement refusés. Les identifiants
64 bits restent entiers jusque dans les lecteurs des preuves visuelles.
Ne pas exiger une identité d'objectif stable quand une projection ambiguë sur
une frontière choisit un autre triangle après réordonnancement.
[Preuves](test/benchmarks/reports/fine-surface-routing-20260928/README.md).


PLAN-001, 28 septembre, ABI 1.112 : copies indépendantes des coûts/frontières
C++/C/Java, reprise des champs compatibles par le worker Studio, calque des
directions et export headless partagé. Les quotas modifiés restent applicables
et le contexte de la scène active reste intact. Aucun ticket global clos.
Suite : charges de foule et budgets, puis formations/CBS physiques et GPU ;
les limites des actions réservées restent suivies dans remaining.md.
[Preuves et limites](test/benchmarks/reports/studio-retained-routing-20260928/README.md).


PLAN-001 / STREAM-001, 28 septembre : campagnes de routes partagées jusqu’à
256 requêtes sur Dungeon/Undulating, mondes modifiés et deux sens. Deux
défauts de support Ground corrigés sans élargir le contrôle à 1 mm : hauteur
au XY final et départ hors triangle détaillé. Windows 241/241, Python/Java,
trois unités clang-tidy et cinq comparatifs historiques passent. Les trois
clones historiques d’imports Java restent. Suite : réduire la copie des
topologies immuables (17,20 Mo alloués sur Dungeon Volume), puis compléter
foule, actions réservées, formations/CBS physiques et GPU. Aucun ticket clos.
[Preuves et limites](test/benchmarks/reports/retained-load-20260928/README.md).


PLAN-001, 28 septembre : publications de graphes et topologies de solveur
partagées immuables ; chaque copie garde ses coûts et sa frontière propres.
Copie Dungeon Volume : 17,20 → 0,341 Mo alloués, captures identiques sur
huit alternances par corpus. Windows 241/241 après reprise du crash,
minimal 4/4, Python/Java, quatre unités clang-tidy et cinq comparatifs
historiques passent. L'imputation mémoire est livrée dans le lot ABI 1.113
ci-dessous ; foule/actions réservées, formations/CBS physiques et GPU restent ouverts. Les trois clones d’imports Java et REG-002 restent ouverts.
[Preuves et limites](test/benchmarks/reports/shared-routing-topology-20260928/README.md).


PLAN-001 / PUB-001, 28 septembre, ABI 1.113 : graphes retenus, indices et états
de recherche imputés au budget partagé, configuration C++/C/Java et plafond
Studio persisté. Les copies et générations coexistantes sont admises ensemble.
10 784 demandes Recast conservent leurs résultats ; minimal 6/6, 18 unités
clang-tidy, Python/Java/publication et cinq comparatifs historiques passent.
Campagne complète 240/241 (inventaire du nouveau défaut C), puis correction
validée par 11/11 ciblés. Le refus à deux agents sur la même destination est
conservé : poursuivre la foule, les actions réservées, formations/CBS physiques
et GPU. Ce lot ne ferme ni PLAN-001, ni PUB-001, ni REG-002.
[Preuves et limites](test/benchmarks/reports/retained-routing-budget-20260928/README.md).

PLAN-001, 28 septembre, ABI 1.114 : affectations alternatives par partitions de
Murty et matcher hongrois partagé, exposées C++/C/Java. Engine/Studio essaient
les places dans l'ordre des coûts et publient uniquement un groupe admis.
Les quotas, délai et annulation couvrent l'énumération ; le premier placement
ne calcule pas les suivants. Quatre replays Studio occupés Ground/Volume,
aller/retour, arrivent sans déplacer l'agent immobile. Campagne 241/242 (liste
d'exports C), puis correction et 10/10 ciblés, Python/Java/publication ; minimal
8/8, quinze unités clang-tidy et cinq comparatifs historiques passent.
Les trois clones d'imports Java sont inchangés. Prochaine action : modèles
dynamiques avec actions réservées, puis maintien des formations/CBS physiques
et GPU ; aucune clôture globale. [Preuves](test/benchmarks/reports/formation-alternatives-20260928/README.md).

Complément PLAN-001 du 28 septembre : les 43 allocations du premier matching et
du candidat suivant sont refusées une à une ; chaque refus termine le job avec
`budgetExceeded`, sans cibles partielles. Régression négative conservée, puis
10/10 ciblés avec Python/Java/publication, minimal et trois unités clang-tidy
passent. [Preuves](test/benchmarks/reports/formation-alternatives-20260928/README.md#refus-mémoire).


### PLAN-001 — coordination physique, ABI 1.115

Partager le callback pur d’action sur l’état complet du modèle entre exécution,
prévision et reprise. Partager la frontière CBS et les contrôles des prévisions
préparées ; séparer sélection de route et recherche des départs. Les formations
séparent la largeur rigide/adaptative de la continuité temporelle ; un progrès
commun respecte les limites de tous les membres. Ne pas annoncer la continuité
des virages à partir des horaires avec arrêt aux nœuds. Les contrats et limites
sont retenus dans les [preuves](test/benchmarks/reports/physical-coordination-20260928/README.md).

### PLAN-001 — capture fine Volume, 29 septembre 2026

Lot du 29 septembre : la capture fine Volume certifie le dégagement une seule fois par cellule. Les six comparatifs 8³/32³/64³, avant/après édition, passent huit alternances et leurs contrôles ; gain médian de 19 à 26 %, topologie inchangée. Le refus mémoire direct est explicite et le stockage retenu est libéré. Les foules physiques, les autres intégrations PLAN-001 et les postes mémoire hors buffers restent ouverts ; [preuves](test/benchmarks/reports/fine-volume-capture-20260929/README.md).
