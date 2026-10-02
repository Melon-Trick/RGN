# Stratégie de navigation

PLAN-001, 2 octobre : la fermeture des contraintes temporelles CBS devient
incrémentale après chaque ajout : 4 097 opérations à 64 participants, contre
262 144 triplets auparavant. Les 2 688 insertions comparées au recalcul complet
conservent matrices et refus. [Preuve](test/benchmarks/reports/cbs-closure-20261002/README.md).
Les catalogues physiques 12/24 restent ouverts ; aucun lot global clos.

PLAN-001, 2 octobre : partage de terrain et durée de vie des variantes corrigés ;
**76/76 arrivées** sur douze nouveaux replays Studio. Les bornes CBS éliminent les
estimations dominées et distinguent cache partiel/exact : croisement **50 162 →
28 593 expansions**, mêmes trajectoires. **21 benchmarks historiques, 14 contrats
CBS, 34 contrats coordination, Java et trois suites Studio passent** ; huit tests
CPU/GPU ont aussi validé le partage de topologie. Le profil court `cbs-bounds`
prend environ sept secondes ; les corpus étendus restent requis avant livraison.
Restent les catalogues Volume 12/24 : 26/4 admissions mais refus au plafond original
de 1 000 000 expansions, ainsi que les neuf blocages Ground et les limites des lots
ci-dessous. Prochaine action : poursuivre la coordination des grands catalogues.
Aucun des quatre lots clos. [Topologie](test/benchmarks/reports/routing-topology-20261002/README.md),
[captures CBS](test/benchmarks/reports/catalog-memory-20261002/README.md),
[bornes et contre-tests](test/benchmarks/reports/cbs-bounds-20261002/README.md).

PLAN-001, 2 octobre : séparer la faisabilité cinématique d'un essai de timing
et sa certification géométrique. Le précontrôle est borné par les pas du rollout,
avec interruption et quota par échantillon ; chaque requête terrain et chaque
contrôle de séparation conservent leurs quotas existants. Seul un essai arrivé
au repos est certifié, intégralement, avant publication. Les points provisoires
sont retirés lors d'un refus dynamique ; aucun verdict terrain/collision n'est
mémorisé. Les anciennes trajectoires restent identiques ; le retour Volume 28
entre désormais dans le budget original, sans garantie universelle de progression.
[Contrats et preuves](test/benchmarks/reports/formation-budget-20261002/README.md).

PLAN-001, 2 octobre : qualifier les corrections avec des transformations de
la scène entière (terrain, bornes, corps, directions et destinations), puis des
effectifs intermédiaires, à budgets constants. Une transformation rigide doit
préserver le problème physique ; elle ne garantit pas une trajectoire identique
avec discrétisation et départage numériques. Conserver les variantes refusées.
Les matrices tournées et les groupes 20/28 montrent qu'une réussite 24/32 ou
l'absence de collision ne suffit pas à conclure à la généralité du planificateur.
[Résultats](test/benchmarks/reports/generality-20261002/README.md).

ARCH-001, 1er octobre : les pas physiques et les propositions de déformation
utilisent désormais le même certificat de corps balayés. Le repère des décalages
est explicite dans la vue empruntée ; la durée de vie du scratch reste celle du
consommateur, sous le budget partagé. Aucun changement C++ public/C/Java.
[Contrats, oracles et mesures](test/benchmarks/reports/formation-certification-20261001/shared-certification.md).
Les empreintes de groupe doivent être vérifiées avant de conclure à un défaut
du planificateur ; conserver les contre-exemples et comparer le même runner
avec l'ancienne bibliothèque. La permutation spatiale du certificat est réutilisée,
mais chaque boîte et chaque ordre sont revérifiés ; un tri interrompu invalide
la permutation. Aucun verdict de collision n'est mémorisé.
Après refus du repère mobile, les mêmes stratégies peuvent travailler entre
positions traduites dans le premier repère. La projection C2 partagée retire la
translation déjà incluse et préserve les raccords du centre ; préfiltre et pas
physiques recertifient ce mouvement. Les extrémités hors support refusent le repli.
La matrice 24/32 passe depuis à 8/8 avec les corrections ci-dessous.
[Preuves](test/benchmarks/reports/formation-translated-staging-20261001/README.md).

Les dispositions contractées hors support peuvent être translatées par pas de
placement, dans une recherche bornée, avant toute recherche de déformation.
Cela certifie seulement les extrémités ; les mouvements complets restent audités.
Après les propositions historiques, les variantes 3D séparent les conflits
projetés par coloration gloutonne, puis essaient montée et descente avec chemins
direct/longitudinal/transversal. Chaque variante a son unité ; construction des
couches et certificats sont partagés. Une surface qui refuse le déplacement
vertical continue de le refuser ; aucun domaine n'est transformé en vol.
Les adaptateurs C/Java/Studio utilisent le même noyau ; aucun enum public nouveau.
[Preuves et limites](test/benchmarks/reports/formation-support-20261001/README.md).

PLAN-001, 1er octobre : les graphes fins capturent une fois les coûts dans
un stockage compact puis allouent exactement les portails. CBS partage les
matrices immuables entre partitions de routes ; seule une branche temporelle
alloue et ferme une nouvelle matrice. Les budgets communs et comparaisons par
valeur restent obligatoires ; aucune duplication d'algorithme dans les bindings.
Vulkan reste explicite : les huit replays passent sur Adreno, mais le profilage
ne justifie pas de sélection automatique. La construction terrain et la réparation
restent CPU. [État, preuves et prochaine action](tickets.md).

PLAN-001, 1er octobre : **18/27 foules** passent désormais (15/27 avant).
L’ellipse atteint 128/128 dans les trois ordres ; les cinq autres scènes déjà
réussies restent vertes. Les détours locaux sont bornés, soumis au freinage complet,
aux corps balayés et au terrain ; tous les agents proposent d’abord leur mouvement
normal avant les alternatives, pour éviter leur privation de budget. Aucun seuil
ni délai augmenté. Le catalogue Studio reste à **24/24** ; contrats natifs/Java,
replays synchrones/asynchrones et clang-tidy passent.
Restent **trois dispositions bloquées** dans les trois ordres : passage (23–25/64),
contournement du vide (0/64) et flux opposés (0/64). Cette campagne locale
reste différée ; conserver les 27 cas pour la reprise. Aucun lot clos.
[Preuves, contrôles négatifs et images](test/benchmarks/reports/crowd-maneuvers-20261001/README.md).
[Comparaison aux publications](docs/crowd_navigation_research.md) : séparer sécurité
locale et progression collective ; conserver une manœuvre et une priorité, avec
positions de dégagement atteignables et réservations réellement exécutées.
Les cas 18/27 isolent l’évitement ; trafic et réservations y sont désactivés.

Le suivi conserve maintenant son état après une commande refusée et essaie un
freinage certifié sans déclarer d’arrivée. Les 18 variantes ciblées passent ; le
vide reste ensuite bloqué collectivement. Matrice toujours **18/27**, catalogue
**24/24**, deux ports et scène mixte réussis. Douze essais ORCA/trafic/réservations
prioritaires n’ont pas résolu les trois dispositions. Suite : dépendances prédites,
priorités et dégagements atteignables persistants, avec les mêmes certificats.
[Preuves de récupération et comparaison](test/benchmarks/reports/crowd-tracking-recovery-20261001/README.md).
[Contre-test de commandes couplées](test/benchmarks/reports/crowd-coupled-proposals-20261001/README.md) :
la sélection gloutonne restreint 18/36 demandes pourtant certifiables ensemble.
L’essai d’admission simultanée est rejeté : passage 23 → 20 arrivées, aucun des
neuf échecs résolu. Sources livrées restaurées, catalogue 24/24 revérifié.


ARCH-001, 1er octobre : raccourcissement et Catmull–Rom uniforme Volume
séparés derrière un catalogue typé. Évaluation des segments, admission du coût,
validation finale et rollback restent partagés ; réglages C++/C/Java inchangés.
Huit contrats ciblés et Java FFM passent, ainsi que six unités clang-tidy.
[Preuves et portée](test/benchmarks/reports/post-processing-strategies-20261001/README.md).
Cette extraction architecturale ne corrige pas les blocages de foule PLAN-001.

**Priorité : PLAN-001, un lot à la fois, sur main et sans sous-agents.**

La référence diagnostique du 1er octobre conserve **15/27** et les quatre
échecs initiaux, dont l’ellipse désormais corrigée. Les relevés avant/après
restent consultables ; aucun échec de référence effacé.
[Référence](test/benchmarks/reports/crowd-matrix-20261001/README.md).

1er octobre : le blocage **118/128 est corrigé** en arrêt collectif. Les quatre
permutations conservées atteignent 128/128 en **4,45 à 4,62 s**, contre 15,07 s
pour l'ancien ordre initial. Les premiers arrivants encore mobiles proposent un
dégagement à l'intérieur de leur région commune, sans déplacer les corps déjà
immobiles, franchir un préfixe de boucle ni remplacer un freinage explicite.
Chaque pas reste certifié ; tous les balayages, vitesses, accélérations et jerks
sont vérifiés. Le délai de blocage et les budgets sont inchangés.
[Preuves et portée](test/benchmarks/reports/crowd-arrival-20261001/README.md).

**Les quatre lots restent ouverts.** Prochaine action du premier lot : étendre
les combinaisons actions/modèles et les observations récentes aux foules et
aux passages contraints. Les quatre permutations ne prouvent pas la résolution
de toute destination occupée. Puis :
1. Congestion/réservations : observations récentes, grandes foules et combinaisons
   actions/modèles non encore couvertes.
2. LPA*/D* Lite/flow fields : progression des foules, destinations occupées,
   grands volumes fins et mesures.
3. Formations/CBS : groupes plus grands, capacités mixtes et réorganisation.
4. GPU : Vulkan de champs en lots livré ; gain non démontré sur Adreno ARM64,
   autres plateformes/charges à valider. Build et réparation incrémentale restent CPU.
ARCH-001 reste ouvert ; les contrats et stratégies séparés s’appliquent à chaque lot.

ARCH-001, 1er octobre : politiques LPA* inverse, D* Lite et Bellman–Ford en
lots séparées derrière `SearchPolicy` et un catalogue typé ; réparation,
quotas et publication restent partagés. Règle permanente dans AGENTS/CODE_REVIEW.
21 contrats, corpus externes, Java et cinq unités clang-tidy passent.
[Preuves](test/benchmarks/reports/incremental-strategies-20261001/README.md).
L'audit transversal reste ouvert ; aucun lot PLAN-001 clos par cette extraction.

**ARCH-001 reste ouvert.** Jobs, construction, rendu et admission Studio ont des
frontières séparées et testées. Dernier contrôle : **21/21**, 144 rapports natifs
équivalents hors durées ; [preuves](test/benchmarks/reports/studio-reconstruction-20260930/README.md).
Commandes depuis découplées d’Application via `ISelectionHost` : sept contrôles
ciblés supplémentaires passent. Suite : responsabilités de session et audit transversal. [Carte et portée des tranches](docs/architecture_refactor.md).

Ordre fixé le 30 septembre : [refonte transversale ARCH-001](docs/architecture_refactor.md)
en premier, avec contrats et propriétaires de fonctionnalités, seul et par
tranches intégrables. Puis terminer successivement congestion/réservations,
incrémental/flow fields, formations/CBS et GPU. Cette décision remplace les
anciennes priorités qui faisaient avancer les quatre intégrations en parallèle.

Java `internal` : propriétaires par fonctionnalité, dépendances explicites et
acycliques dans `bindings/java/internal-packages.json`. Le framework technique
ne dépend pas de l'API métier ; les codecs géométriques communs évitent de coupler
les callbacks à une vue concrète de terrain. Les packages restent non exportés.

Kernel natif : `bts_framework` ne dépend d'aucune fonctionnalité. Les registres
de providers, les observateurs de requête et les réservations de navigation
restent dans leurs domaines ; seuls leurs mécanismes réellement génériques sont
partagés. Les anciens includes publics réexportent les contrats canoniques sans
dupliquer leurs définitions ni changer leurs types C++. Les identifiants typés
et la file prioritaire appartiennent au kernel ; le scheduler de requêtes
conserve ses politiques, ses annulations et ses transitions dans Engine.
Le polling coopératif et l’assemblage des signaux appartiennent au kernel.
La vue emprunte les propriétaires existants, sans allocation ni copie de `shared_ptr` ;
planning conserve observateurs, diagnostics et traduction des statuts. L’annulation
garde priorité sur l’échéance et les champs publics de `QueryControl` restent identiques.

Studio : la scène agrège une configuration d’acteurs et des options de vue ;
elle ne définit plus ces contrats. Les captures temporelles consomment l’état
des acteurs sans importer le Runner. Collisions et géométrie des actions ne
dépendent plus du document ; les gardes suivent aussi leurs includes indirects.
Édition et persistance de scène appartiennent à `bts_editor_scene`, sans Runner
ni Jolt. Le chargeur possède le document non publié pendant le décodage : une
erreur détruit le candidat, sans publier une scène partiellement décodée.
Les formes corporelles et objets utilisent `bts_editor_geometry`, sans dépendance
inverse vers leurs consommateurs ; sa boîte réutilise celle du laboratoire sans
importer le terrain procédural ni la persistance des scénarios.
Les pinceaux suivent le même contrat de stratégie : admission dans la façade,
préparation spécifique dans l’algorithme, déformation commune des sommets. Leur
sélection est unique par geste, sans branche de mode à chaque sommet.

Projection physique, 30 septembre : une marge de recherche n'est pas une
contrainte corporelle. Si son intérieur disparaît, réessayer les contraintes
originales avec le budget restant et le même certificat strict. Une passe
déterministe au même point double ne mérite pas de répéter le calcul jusqu'au
plafond. Les contraintes anticipées de continuation restent distinctes de ce
correctif et doivent être examinées sur le groupe dense de 128 agents.

Décisions appliquées le **29 septembre** : libérer les derniers propriétaires
hôtes hors des verrous après publication atomique ; préadmettre le stockage de
retrait lorsque le nettoyage ne doit pas allouer. Les registres modèles, slots,
actions et volumes possèdent des preuves de réentrance. Les familles Studio
réutilisent la table immuable de la fondation et séparent validation, composition
et implémentations. La [matrice de revue](docs/architecture_review_findings.md)
distingue désormais faits observés, corrections et couverture restant à établir.
Ces règles ne remplacent pas les critères fonctionnels des quatre lots PLAN-001.

Les frameworks et helpers ont un [index commun](docs/frameworks.md). Le transport
C suit des souspackages métier ; seuls ses mécanismes partagés de cycle de vie,
copie bornée et exécution appartiennent à `ffi/framework`. Cette couche adapte
le moteur et ne peut pas servir de fondation aux algorithmes natifs. Le transport
ABI de version/dispatch n'inclut aucun handle métier ; chaque adaptateur importe
ses handles et conversions propres, sans header central de réexportation. Le
kernel technique est extrait depuis ses responsabilités réelles avec
compatibilité des headers publics ; aucun package universel `helpers`.

Les contrats privés synchrones des stratégies doivent emprunter leurs entrées
immuables quand leur durée de vie couvre l'appel. L'extraction ORCA avait ajouté
cinq copies de vecteurs par paire ; les références constantes suppriment ce coût
sans fusionner les implémentations ni changer les équations. La non-régression
historique passe de nouveau, avec mesures et contrôles conservés.

L'admission d'intentions est une transaction locale au port `IntentRuntime` :
caches, décision de prévision, préparation et publication restent séparés.
Le pas différé ABI 1.120 conserve le candidat réactif déjà certifié et vérifie
les mutations du solveur à l'admission. Chaque propriétaire n'accepte que son
dernier ticket courant, invalidé par mutation, même avec restauration des valeurs.
Les deux chemins partagent les règles de repli et la publication certifiée.
Studio reprend une unique frame sans recalculer ses commandes : `FramePublication`
retient ses métadonnées terminales et `RunnerIntentStep` possède le travail natif.
Le rendu continue pendant l'attente ; le temps simulé ne rattrape pas le temps
mural perdu. L'annulation joint le worker avant de libérer ses propriétaires.
Le headless utilise les mêmes phases, exécutées sur son thread. Ne pas relancer
le solveur pour recréer après coup un repli différent.


## Règle permanente d'architecture — 29 septembre 2026

Les déformations de formation séparent propositions géométriques (`DeformationBuilder`),
certification commune, paramétrage et politiques de temps (`ProgressTiming`).
La table de candidats est immuable ; aucun candidat ne publie de mouvement.
La restauration optionnelle est une transaction sur un résultat encore privé ;
son rollback conserve les quotas consommés. Les endpoints, identités et corps
ne sont jamais ajustés pour transformer un refus en succès.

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
la capture propriétaire ABI 1.119 est livrée C++/C/Java, avec préparation initiale
dans le job Studio. Les prévisions froides ultérieures restent synchrones. Cette
capture peut être calculée par un worker uniquement si les contrats du monde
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

BeyondTheStars doit fournir une navigation plus simple à intégrer que les middlewares spécialisés,
sans sacrifier la qualité des chemins, la diversité des domaines ni le passage à l'échelle. Le
produit cible n'est pas « Detour avec davantage d'options » : c'est un kernel qui transforme une
description du monde et d'un agent en un mouvement continu, explicable et directement exécutable.

La comparaison avec Mercuna sert de référence fonctionnelle, pas de preuve automatique de qualité.
Mercuna documente publiquement un Ground hybride quadtree/polymesh, le streaming par invokers, les
reconstructions locales, le pathfinding hiérarchique, les chemins asynchrones, les courbes
polynomiales, le look-ahead, l'évitement et les mises à jour de chemins. Leurs algorithmes internes,
leurs budgets exacts et leur pipeline de QA ne sont pas publics. Nous devons donc mesurer nos propres
résultats au lieu de prétendre à une parité invérifiable.

## Décision structurante : cinq pipelines propriétaires

| Package | Transformation | Responsabilités exclusives |
|---|---|---|
| `world` | données hôte → snapshot spatial | géométrie normalisée, chunks, index spatiaux, obstacles, révisions, zones sales |
| `navigation` | snapshot + forme d'agent → données navigables | Ground, Surface, SVO, régions, tuiles, LOD, portails, links automatiques |
| `planning` | données navigables + politique → corridor | recherche, hiérarchie, coûts, filtres, funnel/string-pulling, multi-domain |
| `motion` | corridor + capacités → plan de mouvement | splines, vitesse, courbure, look-ahead, transitions, steering, avoidance, recovery |
| `engine` | requête produit → lifecycle atomique | sessions, jobs, cache, streaming, publication, diagnostics, façade et ABI |

Les forks Recast/Detour et les stockages SVO sont des backends de `navigation`, pas des couches du
produit. `bindings/java` transporte les contrats et possède les ressources natives.
L’hôte capture le monde, fournit les observations physiques et applique les commandes natives.
Le SDK Java reste un binding maintenu, indépendant des intégrations applicatives.
Java et les applications hôtes ne doivent jamais réimplémenter une recherche, une trajectoire générique ou un
état de progression déjà connu du kernel.

La dépendance autorisée suit strictement le flux :

```text
world -> navigation -> planning -> motion -> engine -> ABI/bindings/platform
```

Une interface partagée descend dans le package qui possède son sens. Aucun `common`, `utils` ou
`internal` global ne peut devenir une frontière implicite. Les utilitaires numériques restent près
de leur algorithme, sauf lorsqu'au moins deux pipelines partagent réellement le même contrat.

## Les quatre représentations d'une route

Les problèmes visuels et les erreurs de suivi actuels viennent principalement de représentations
confondues. Le kernel publiera quatre objets distincts :

1. `NavigationCorridor` : polygones, portails, clearance, domaines et transitions ordonnés.
2. `GeometricPath` : coins issus du funnel/string-pulling, toujours contenu dans le corridor.
3. `MotionPlan` : courbes continues, enveloppe de vitesse et actions physiques explicites.
4. `MotionCommand` : direction, facing, vitesse et action à appliquer pendant la frame courante.

Les échantillons de rasterisation et les croisements de chaque polygone sont des diagnostics. Ils ne
doivent piloter ni le joueur ni le rendu `medium`. Cette séparation reproduit le principe visible
dans Mercuna : la recherche trouve un chemin, puis une courbe lissée est produite et suivie.


## Invariant produit : mouvement toujours naturel

Un chemin techniquement valide mais visuellement robotique est un échec. Toute route publiée pour
exécution doit sembler fluide, intentionnelle et prévisible pour un observateur : pas de zigzag issu
de la tessellation, pas de mini-boucle, pas de demi-tour sans gain réel, pas de rotation brutale vers
un point trop proche et pas d'arrêt à chaque waypoint.

Les portions continues visent au minimum une continuité de tangente `C1`; les profils qui le
nécessitent visent une courbure continue `C2` et un jerk borné. Les discontinuités ne sont admises
qu'aux actions physiques explicites (`jump`, `fall`, changement de domaine), avec anticipation avant
l'action et reprise progressive après l'atterrissage. Le chemin le plus court n'est choisi que parmi
les solutions exécutables et naturelles selon la fonction de coût multi-critère.

La caméra suit une cible de look-ahead continue, filtrée dans le temps et distincte de la cible de
déplacement. Elle peut anticiper un virage, mais ne doit ni osciller avec les points du mesh ni
modifier les touches nécessaires au suivi physique.

## Stratégies algorithmiques

### World : traiter moins de géométrie

- snapshots immuables et révisions monotones ;
- partition spatiale indépendante du découpage de l’hôte ;
- hash de géométrie et de configuration par tuile ;
- invalidation des seules tuiles touchées et de leur bordure de raccordement ;
- capture priorisée autour des agents et du corridor prévisionnel ;
- publication coarse-to-fine atomique ;
- stockage compact et coordonnées locales rebasables pour les mondes immenses.

Cette stratégie correspond aux avantages documentés des nav invokers et des reconstructions locales
de Mercuna. Elle permet le facteur de vitesse le plus important : un monde inchangé ne doit provoquer
aucune reconstruction.

### Navigation : une représentation adaptée à chaque domaine

- Ground : polymesh pour la recherche globale, index hiérarchique compact pour les requêtes spatiales
  détaillées, tuiles raccordées par portails stables ;
- Volume : SVO/octree sparse multi-résolution, sans « fly links » entre cellules voisines ;
- Surface : graphe orienté par normales et transitions de domaine explicites ;
- LOD superposés choisis automatiquement selon l'agent et la distance ;
- links Ground générés depuis la géométrie, projetés sur le navmesh final, regroupés et dédupliqués ;
- transitions spéciales conservées comme actions, jamais absorbées par le lissage.

Mercuna documente un Ground hybride quadtree/polymesh et un octree sparse pour la 3D. Nous adoptons
la même séparation de responsabilités, sans imposer la même structure interne lorsque nos mesures
montrent qu'un BV-tree, un quadtree ou une autre hiérarchie est préférable.

### Planning : produire un corridor propre avant de lisser

- A* standard, recherche hiérarchique et recherche cinématique sélectionnées par politique ;
- funnel/string-pulling déterministe par portion continue ;
- suppression des doublons et cycles de coût nul ;
- coûts de hauteur, clearance, transitions et changement de direction configurables ;
- filtres composables, sans constantes métier dispersées ;
- chemins partiels terminés sur le véritable frontier ;
- réparation locale du suffixe après une modification au lieu d'un recalcul global.

Le corridor est l'oracle : une optimisation ou une spline ne peut jamais sortir de son enveloppe.
Une route plus courte n'est pas meilleure si elle ajoute une transition fragile, une rotation inutile
ou une clearance insuffisante.

### Motion : obtenir la qualité visible dans les captures Mercuna

`NavigationTrajectory` devient indépendante du stockage Volume grâce à un contrat
`TrajectoryConstraint`. Les implémentations sont la clearance du corridor Ground, les raycasts SVO,
la projection Surface et, si nécessaire, une combinaison de contraintes.

Les stratégies de courbe sont sélectionnées selon l'agent :

- piéton : Hermite/Bézier corridor-aware avec vitesse limitée par la courbure ;
- animal : tangentes plus longues et virages amples, avec réduction locale près des passages serrés ;
- véhicule : courbe bornée par le rayon de braquage, accélération, freinage et marche arrière ;
- vol : courbe 3D avec pitch, roll anticipation et accélération ;
- jump/fall/transition : segment balistique ou action dédiée entre takeoff et landing exacts.

La validation est adaptative : subdivision selon longueur de corde et erreur de courbe, puis réduction
locale des tangentes si une contrainte est violée. Si le lissage échoue, seul le span concerné revient
à une ligne droite valide ; le chemin complet n'est pas détruit.

La progression utilise la longueur d'arc du `MotionPlan`. Les index du chemin brut, du corridor et du
plan restent séparés. Un jump ne devient terminé que lorsque l'état et la position d'atterrissage le
confirment. Le look-ahead de déplacement et celui de caméra sont exprimés en distance ou en temps,
jamais en « nombre de nodes » dépendant de la densité du mesh.

### Engine : presque rien à faire côté utilisateur

Le workflow public cible est :

```text
engine.world().submit(geometry/change)
engine.createAgent(profile)
engine.navigate(agent, destination)
engine.update(agent, state, dt) -> MotionCommand
```

`navigate` orchestre automatiquement sélection du domaine/LOD, corridor, trajectoire et cache. Les
requêtes sont asynchrones et annulables. La publication est atomique : un ancien plan valide reste
actif jusqu'à ce que son remplacement soit complet. Le C ABI expose des handles opaques et des accès
bulk ; le binding Java ne reconstruit pas les objets point par point lorsque cela peut être évité.

## Comparaison vérifiable avec Mercuna

| Capacité publiquement documentée | BeyondTheStars actuel | Stratégie retenue |
|---|---|---|
| Ground quadtree + polymesh | polymesh, BV-tree, streaming Ground | mesurer BV-tree/quadtree puis garder l'index le plus compact et rapide |
| courbes polynomiales lisses | trajectoire Volume et Ground continu certifié ; MotionPlan multi-spans/actions exposé C/Java ; suivi raccordé à l’agent Engine | vérifier le naturel en jeu et compléter la présentation des courbes |
| look-ahead temporel | look-ahead natif et hôte partiellement séparés | progression en longueur d'arc, anticipation mouvement/caméra configurables |
| recherche asynchrone | disponible dans Engine | unifier build/query/repair dans le scheduler Engine |
| hiérarchie grande distance | disponible, streaming encore à fiabiliser | portails stables, LOD superposés, réparation de suffixe |
| invokers et rebuild local | Ground stream persistant et zones sales | capture prédictive, priorité agent/corridor, zéro rebuild sur cache hit |
| mise à jour automatique des chemins | invalidation et repath présents | validation de spans puis petit ajustement ou repath borné |
| obstacles stationnaires intégrés | promotion temporaire disponible | lifecycle Engine unique et invalidation locale |
| multi-waypoints | exposé dans Engine/ABI | continuité de trajectoire et append sans arrêt de l'agent |
| ORCA/context steering | les deux existent | composer avoidance et trajectoire dans `motion`, sans modifier le corridor global |
| debug spécialisé | snapshots complets mais trop bruyants | rendu sémantique `low/medium/high` décrit ci-dessous |

Mercuna reconnaît aussi publiquement certaines limites de Surface Navigation, notamment les escaliers,
les liens automatiques et les invokers. Notre architecture multi-domain peut dépasser cette limite si
les transitions restent des contrats communs et si l’hôte fournit correctement ses observations physiques. Cela
reste un objectif à prouver, pas une victoire acquise.

## Audit du kernel actuel

Cet inventaire est fondé sur le code présent dans le dépôt, pas sur l'architecture souhaitée.

| Brique existante | Preuve | Verdict |
|---|---|---|
| politiques de recherche typées, validées et comparables par valeur | [`query_options.h`](native/include/beyond_the_stars/planning/core/query_options.h) regroupe A*, Theta*, Lazy Theta*, A* cinématique, clearance, post-process, hiérarchie, annulation et deadline | **conserver** : c'est une bonne base de contrat et de cache |
| configuration centralisée | [`navigation_defaults.h`](native/include/beyond_the_stars/navigation/configuration/navigation_defaults.h) alimente déjà une grande partie des budgets et presets | **renforcer** : finir la migration des tunables encore locaux |
| hiérarchie Volume sparse et mises à jour incrémentales | [`volume_hierarchy.cpp`](native/src/world/hierarchy/volume_hierarchy.cpp) stocke masks de feuilles/enfants et répare les ancêtres modifiés | **conserver l'incrémental**, **refaire le full build** pour éviter les `unordered_set` répétés par niveau |
| snapshots immuables, révisions et clearance mise en cache | [`volume.h`](native/include/beyond_the_stars/world/volume/volume.h) expose snapshot stable, révision, archive, hiérarchie et statistiques | **conserver** : fondation saine pour jobs asynchrones |
| Ground persistant, tuilé et synchronisable | [`navigation_engine.h`](native/include/beyond_the_stars/engine/navigation_engine.h) expose stream, LOD, synchronisation et remplacement stable | **renforcer** : l'assemblage aux coutures doit devenir identique au build monolithique |
| Engine asynchrone, prioritaire, annulable et caché | [`navigation_engine_scheduler.cpp`](native/src/engine/navigation_engine_scheduler.cpp) et [`managed_navigation_provider.cpp`](native/src/engine/managed_navigation_provider.cpp) | **conserver** : bonne couche d'orchestration, à couvrir par tests de charge |
| invalidation locale, repath, obstacles temporaires et multi-waypoints | [`navigation_engine_world_updates.cpp`](native/src/engine/navigation_engine_world_updates.cpp) et [`navigation_engine.h`](native/include/beyond_the_stars/engine/navigation_engine.h) | **conserver le contrat**, **durcir les invariants** et les replays |
| trajectoire Hermite adaptative, collision-checkée, longueur d'arc et courbure | [`navigation_trajectory.cpp`](native/src/motion/trajectory/navigation_trajectory.cpp) | **généraliser** : les mathématiques sont bonnes, la dépendance exclusive à `Volume` ne l'est pas |
| réparation locale bornée avec fallback global | [`navigation_dynamic_replanner.cpp`](native/src/planning/dynamic/navigation_dynamic_replanner.cpp) | **remplacer l'algorithme interne** par une vraie recherche incrémentale si les benchmarks D* Lite/LPA* gagnent ; garder le contrat d'escalade |
| ORCA et context steering | [`local_avoidance.cpp`](native/src/motion/avoidance/local_avoidance.cpp) et [`context_steering.cpp`](native/src/motion/avoidance/context_steering.cpp) | **conserver**, puis composer avec `MotionPlan` au lieu de corriger le corridor global |
| suite de benchmarks multi-domain | [`native/benchmarks`](native/benchmarks) couvre Ground, Volume, trajectoire, streaming, Engine, avoidance et scalabilité | **refaire les scènes et seuils**, pas l'infrastructure : ajouter corpus réel, cold/warm/dirty et contrôles de résultat |

Le kernel a donc une base avancée. Sa dette principale est une dette de **composition** : plusieurs
briques correctes ne partagent pas encore le même corridor, le même plan de mouvement et les mêmes
oracles. Ce diagnostic est préférable à une réécriture globale qui jetterait des composants valides.

## Fondations mathématiques

### Une fonction objectif explicite

La qualité ne sera plus confondue avec la seule distance. Pour une trajectoire `r(s)` et une suite de
transitions `a`, le planificateur minimise une fonction normalisée du type :

```text
J = wL L + wT T + wC ∫ φ(clearance(s)) ds
  + wK ∫ κ(s)² ds + wJ ∫ ||d³r/dt³||² dt
  + Σ transitionPenalty(a) + Σ riskPenalty(a)
```

avec contraintes dures : position dans le corridor, clearance de l'agent, collisions, pente,
rayon de braquage, accélération et validité des actions. Les poids sont dimensionnés et regroupés
dans un profil d'agent ; aucun poids métier ne doit rester caché dans un `.cpp`. Cela empêche un
petit gain de distance de justifier un saut fragile, un demi-tour ou un passage sans marge.

### Recherche et optimalité

- A* ordonne par `f(n) = g(n) + w h(n)`. Avec `w = 1` et une heuristique admissible/consistante, la
  recherche conserve l'optimalité sur le graphe. `w > 1` est un mode explicitement sous-optimal,
  réservé aux profils qui acceptent ce compromis.
- Theta* et Lazy Theta* sont pertinents dans le Volume : ils retirent la contrainte artificielle des
  directions de la grille par des tests de ligne de vue. Lazy Theta* reporte ces tests, avantageux en
  3D où ils sont nombreux. Ces implémentations existent déjà et doivent rester.
- Le Ground cherche d'abord une bande de polygones adjacents. Le funnel maintient les deux chaînes
  gauche/droite des portails et n'émet un coin que lorsque l'entonnoir s'inverse. Chaque point produit
  doit donc appartenir à la fermeture du corridor : c'est un invariant testable, pas un effet visuel.
- Polyanya calcule un plus court chemin euclidien optimal en ligne sur un navmesh de polygones
  convexes. Il doit devenir un **benchmark de référence Ground** face à A* + funnel avant toute
  adoption ; il ne remplace pas automatiquement les coûts sémantiques ni les transitions.
- La hiérarchie réduit l'espace exploré : les portails inter-régions donnent un corridor grossier,
  puis la recherche fine est bornée à ce corridor. HPA* publie un gain pouvant atteindre 10× dans
  ses scènes pour des chemins à moins de 1 % de l'optimal ; ce chiffre est une piste, pas notre budget.
- Pour un monde modifié localement, D* Lite/LPA* réutilise les valeurs de la recherche précédente.
  Notre replanificateur actuel réutilise des points, mais pas encore l'état de recherche : il faut
  comparer les deux sur les replays `dirty-tile`.

### Corridor, courbe et commande

Une courbe cubique Hermite existante suit :

```text
r(t) = (2t³-3t²+1)p0 + (t³-2t²+t)m0
     + (-2t³+3t²)p1 + (t³-t²)m1,  t ∈ [0,1]
```

Sa courbure est `κ = ||r' × r''|| / ||r'||³`. Une enveloppe physique simple impose
`v(s) ≤ sqrt(a_lat_max / max(κ(s), ε))`, puis une passe avant/arrière applique accélération et
freinage. Le code calcule déjà Hermite, longueur d'arc et courbure ; il manque le contrat Ground et
une optimisation explicite du jerk aux raccords. Une quintique minimum-jerk sera benchmarkée pour
les agents/caméras qui en bénéficient, sans la forcer sur les transitions balistiques.

Le look-ahead est continu : `s_target = clamp(s + max(d_min, v τ), 0, L)`. Le mouvement et la caméra
ont des horizons `τ` différents, filtrés en temps et bornés par les prochains virages/actions. Il ne
dépend jamais d'un nombre de points, puisque leur densité est un détail de tessellation.

### SVO/octree et grands volumes

- La mémoire doit être proportionnelle aux nœuds matérialisés, pas au volume englobant. Les masks
  `64-bit` des feuilles et `8-bit` des enfants existants vont dans ce sens.
- Codes de Morton + tri radix permettent de construire les feuilles et niveaux parents par plages
  contiguës. Le full build actuel par `unordered_set` à chaque niveau est correct mais devient la cible
  principale à remplacer par une construction triée, compacte et parallèle.
- Les nœuds uniformes stockent une valeur de tuile et permettent de sauter les grands espaces vides
  ou pleins. OpenVDB valide industriellement cette séparation topologie/valeur et les accessors
  locaux cachés ; on emprunte ces principes sans importer toute la bibliothèque.
- NanoVDB/LBVH GPU restent des expériences isolées. Les transferts, la topologie dynamique et la
  portabilité peuvent annuler leur gain ; aucune dépendance GPU n'entre dans le kernel sans benchmark.

### Triangles, terrain et robustesse numérique

Pour `T` triangles et `K` tuiles, balayer chaque triangle pour chaque tuile coûte `O(TK)`. Un binning
par AABB calcule une fois les tuiles recouvertes et vise `O(T + Σ overlaps)`, puis chaque job rasterise
un span contigu de références. Les triangles axis-aligned de Minecraft gardent leur chemin rapide ;
les formes générales passent par le test triangle/boîte.

Les trois partitionnements du fork Ground restent des politiques mesurées : `layers` pour les petites
tuiles dynamiques, `watershed` pour une qualité précalculée, `monotone` pour une preview très rapide.
Recast avertit que monotone produit parfois des polygones longs et fins et donc des détours : il ne
doit pas devenir le preset haute qualité.

Les décisions topologiques critiques (orientation, croisement, triangulation, fusion de contours)
doivent utiliser un filtre flottant rapide puis un prédicat adaptatif exact seulement près de zéro.
Les travaux de Shewchuk montrent pourquoi un simple epsilon peut inverser une orientation et casser
un mesh. Cette stratégie cible directement les triangles solitaires, coutures et dégénérescences sans
faire payer l'arithmétique exacte au cas général.

### Millions de triangles sans explosion mémoire

Mercuna ne publie ni son nombre de triangles par seconde, ni le layout exact de ses allocations.
Les faits publics sont toutefois suffisants pour identifier son modèle : le Ground conserve le
détail dans un quadtree compact et utilise un polymesh comme accélérateur de pathfinding ; les nav
invokers ne gardent que des patches autour des agents ; les patches inutiles sont retirés derrière
eux ; les octrees 3D sont chunkés, streamés et purgés au déchargement ; les grands espaces homogènes
sont compressés ; un LOD grossier peut être construit avant le plein détail ; un même octree gère
plusieurs tailles d'agent. Leur vitesse apparente vient donc surtout de la réduction du **working
set**, pas d'une conservation permanente des triangles sources.

BeyondTheStars adopte le lifecycle borné suivant :

```text
geometry source
  -> batch transient borné
  -> binning AABB vers les seules tuiles recouvertes
  -> raster/voxel compact local
  -> contours + polymesh/quadtree/SVO persistant
  -> libération immédiate des triangles et buffers intermédiaires
```

La mémoire de pointe doit respecter `Mpeak = Mpersistent + J×Mscratch + Mpending`, où `J` est le
nombre de jobs simultanés. Les trois termes ont des budgets explicites. Les arenas scratch sont
réutilisées, les références de triangles sont des indices compacts, les sommets identiques sont
partagés localement et aucun `TriangleSoup` global n'est recopié pour chaque tuile ou LOD.

Pour ne jamais abîmer un chemin actif, une tuile n'est pas modifiée en place :

1. capturer le snapshot/révision actuellement utilisé par les routes ;
2. construire la nouvelle tuile dans un buffer privé ;
3. valider topologie, portails, clearance et corridors actifs affectés ;
4. publier par remplacement atomique de snapshot ;
5. réparer uniquement les suffixes touchés et conserver les autres routes ;
6. libérer l'ancienne tuile lorsque plus aucune requête ou route ne la référence.

Mercuna documente les rebuilds locaux et le recalcul des chemins proches après publication, mais pas
son protocole atomique interne. Le protocole ci-dessus est donc notre conception, fondée sur des
snapshots immuables/ownership partagé déjà présents dans le kernel. Son oracle est strict : une route
non intersectée reste bit-identique ; une route intersectée garde son préfixe exécuté et reçoit un
suffixe valide sans frame intermédiaire vide.

### Low-memory dans chaque pipeline

Le low-memory est un invariant du produit, pas une optimisation tardive. Chaque type persistant doit
documenter sa taille, son propriétaire, sa révision, sa condition d'éviction et son maximum. Chaque
allocation temporaire appartient à une arena bornée par job ou par thread.

| Pipeline | Stratégie mémoire obligatoire |
|---|---|
| `world` | ingestion par batches, meshes indexés, coordonnées locales quantifiables, déduplication des sommets et aucun miroir global de la géométrie hôte |
| `navigation` | arrays contigus/SoA, bitsets et masks pour occupancy, tuiles indépendantes, detail mesh optionnel, LOD fins uniquement dans le working set actif |
| `planning` | arena réutilisable par worker, records de recherche sparse, generation stamps plutôt que remise à zéro de grands tableaux, corridor compact sans copie des polygones |
| `motion` | segments et coefficients de courbe conservés, samples denses produits à la demande, table de longueur d'arc adaptative et bornée |
| `engine` | snapshots copy-on-write, anciennes versions libérées après les lecteurs, caches limités en **octets** et non seulement en nombre d'entrées |
| C ABI/Java | handles opaques, remplissage de buffers bulk fournis par l'appelant ou vues natives à durée contrôlée ; aucune reconstruction objet-par-objet inutile |
| observabilité | compteurs toujours disponibles, primitives lourdes seulement si demandées, ring buffers bornés et zéro allocation de debug lorsque le niveau est désactivé |

L'éviction suit une politique pondérée : routes et tuiles actives sont épinglées, puis sont
évincés d'abord diagnostics, résultats de query, detail meshes lointains et LOD fins inactifs. Une
pression mémoire ne peut jamais supprimer une donnée encore référencée ni invalider silencieusement
un chemin ; elle provoque une dégradation explicite de LOD ou un statut `budgetExceeded`.

### Scanner très vite sans sacrifier la géométrie

Le contrat géométrique natif doit accepter plusieurs formes de source dans un même `GeometryBatch` :

- `AabbPrimitive` pour les blocs pleins et obstacles orthogonaux ;
- `VoxelColumnRun` pour une suite verticale ou horizontale homogène ;
- `IndexedTriangleMesh` pour les formes arbitraires sans répéter les sommets ;
- `HeightPatch` pour les terrains représentables comme champ de hauteur ;
- attributs sémantiques séparés de la position afin de ne pas dupliquer la géométrie par agent.

L’hôte fournit la primitive la plus compacte correspondant à la collision réelle. Le kernel
choisit automatiquement le rasterizer spécialisé ; la triangulation générale reste le fallback exact.
Ainsi, un cube plein n'est plus obligatoirement matérialisé en douze triangles, sans perdre les
escaliers, dalles, coins de blocs ni collision particulière.

La chaîne rapide est :

```text
revision/hash reject
  -> broadphase AABB hiérarchique
  -> binning Morton/radix par tuile
  -> classification de primitives en batches homogènes
  -> kernels axis-aligned/SIMD ou fallback triangle
  -> merge déterministe des sorties locales
```

Les accélérations prioritaires sont :

1. **zéro travail inchangé** grâce aux hashes de sources, révisions et settings ;
2. **culling spatial avant lecture détaillée** par AABB de chunk/source/meshlet ;
3. **suppression des faces internes** entre voxels/blocs adjacents avant toute triangulation ;
4. **batches homogènes** pour éviter branchement virtuel et dispatch triangle-par-triangle ;
5. **données contiguës** et ordre Morton pour localité cache ;
6. **workers locaux sans contention**, chacun avec scratch arena, puis merge stable ;
7. **calcul coarse-to-fine**, le LOD grossier ouvrant rapidement la navigation tandis que le détail
   se construit uniquement là où il apporte une nouvelle traversabilité ;
8. **débit adaptatif**, limité par temps de frame et pression mémoire sans publier un demi-résultat.

Une optimisation de scan n'est acceptée que si la soupe de référence et les primitives compactes
produisent la même occupancy, les mêmes contours, les mêmes portails et le même corridor à tolérance
définie. Le chemin naturel final reste l'oracle principal.

### Avoidance

ORCA transforme chaque interaction proche en demi-plan de vitesses admissibles et choisit la vitesse
la plus proche de la vitesse préférée par un petit programme linéaire. Le module existant est donc une
bonne fondation locale. L'avoidance peut déformer temporairement la commande, jamais réécrire le
corridor ; une violation durable remonte au replanificateur.

## Conserver, refaire, supprimer

### Conserver et consolider

- `QueryOptions`/`QueryPathPolicy`, les providers, handles générationnels et snapshots immuables ;
- A*, Theta*, Lazy Theta*, A* cinématique et la hiérarchie coarse-to-fine ;
- Ground raster/contours/polymesh, mais derrière des stages et contrats BTS stables ;
- masks SVO, mise à jour incrémentale, clearance cache et archive ;
- scheduler, requêtes asynchrones, annulation, cache, LOD, multi-waypoints et obstacles temporaires ;
- Hermite adaptatif, longueur d'arc, courbure, ORCA et context steering ;
- ABI versionnée et accès bulk.

### Refaire derrière les contrats existants

1. **Ground streaming** : portails de couture N-vers-N, références stables et oracle d'équivalence
   streamé/monolithique. Le plafond de deux portails est supprimé : les intersections de polygones
   avec la frontière commune déterminent désormais les passages, sans raccordement par proximité.
   Les portails continus autorisent maintenant un funnel suivi d'une validation par provider.
   Pour les actions traversant une couture, le halo inclut la portée et les supports raster
   des endpoints. Des relais sans déplacement dans le recouvrement permettent au provider
   d'exécuter son link dirigé ; l'extracteur doit conserver takeoff et landing même colinéaires.
   Les 64 comparaisons dédiées, l'audit externe et les captures maillage/corridor sont décrits
   dans [ACTION_VALIDATION.md](test/fixtures/recast-v1.6.0/ACTION_VALIDATION.md).
   Les halos et endpoints supplémentaires accroissent le travail : aucune amélioration de
   performance n'est déduite de cette correction de connectivité.
   Restent les références stables après édition locale et la sélection globale de corridor ;
   l'équivalence de longueur streamé/monolithique n'est pas acquise.
2. **Corridor Ground** : objet canonique `polygons + ordered portals + clearance + actions`, validé
   avant tout funnel ou lissage.
3. **Motion** : `TrajectoryConstraint` et `MotionPlan` multi-domain, enveloppe de vitesse, actions et
   progression en longueur d'arc.
4. **Replanification** : état incrémental réutilisable, invalidation par révision et preuve que le
   suffixe conservé reste dans un corridor valide.
5. **Full build SVO** : construction Morton/radix compacte ; garder la réparation incrémentale.
6. **Build Ground** : binning de triangles par tuiles, buffers de travail réutilisés, tâches par
   stage, hash stable de géométrie/configuration, budgets mémoire du working set et publication
   transactionnelle avec conservation du snapshot actif.
7. **Prédicats géométriques** : remplacer les tests topologiques sensibles à epsilon par le schéma
   rapide + adaptatif exact.
8. **Configuration** : migrer `maximumSubdivisionDepth`, budgets de réparation, limites de coutures,
   batch sizes et tolerances qui influencent le produit. Garder locaux uniquement constantes
   mathématiques, formats binaires et tailles imposées par la représentation.
9. **Benchmarks** : scènes million-triangles, longues distances, tuiles sales, canopée, diagonales,
   goulets, LOD et foules ; chaque run vérifie aussi la validité du résultat.

### Supprimer, mais seulement après remplacement et test de non-régression

- toute conversion directe d'un `pathPointIndex` brut vers un index du plan simplifié ;
- les chemins de production qui reconstruisent un Engine ou un navmesh complet par requête ; le
  build monolithique reste toutefois comme **oracle de test**, pas comme hot path ;
- les variantes de smoothing et de cache dupliquées entre providers après migration vers les
  contrats communs ;
- les packages poubelles `common`, `utils` ou `internal` transversaux. Un helper reste local ou
  monte dans le pipeline propriétaire seulement après deux usages sémantiquement identiques ;
- les limites arbitraires silencieuses et les fallback qui changent la qualité sans diagnostic.

Rien n'est supprimé parce que son origine est externe ou parce que son fichier est ancien. On retire
uniquement une implémentation dominée après preuve fonctionnelle, benchmark et migration de ses appels.
Les avis de licence requis ne sont pas une dette d'architecture et ne font pas partie de ce nettoyage.

## Contrat visuel

| Niveau | Contenu |
|---|---|
| `none` | rien |
| `low` | trajectoire finale, objectif, action active |
| `medium` | low + corridor translucide, arcs de transition, vitesse/courbure, look-ahead |
| `high` | medium + polymesh, portails, raw path, links acceptés/rejetés et étapes de build |

Le corridor sera un ruban translucide ou l'empreinte balayée de l'agent. Les jumps seront des arcs
physiques. Les milliers de candidats de links, triangles bruts et cellules ne seront jamais rendus en
`medium`.

## Pourquoi cette stratégie convient au projet

1. Elle place chaque décision dans le kernel tout en laissant à l’hôte uniquement les faits qu'il
   est seul à connaître : blocs, attributs physiques, touches et caméra.
2. Elle fonctionne pour Ground, Surface et Volume sans tripler la trajectoire, le cache ou le suivi.
3. Elle rend les optimisations sûres : chaque pipeline possède un input, un output et des oracles de
   non-régression indépendants.
4. Elle permet les grands mondes par suppression de travail, streaming et hiérarchie, plutôt que par
   micro-optimisation d'un rebuild global.
5. Elle explique les erreurs : le report peut dire si l'échec vient du snapshot, du navmesh, du
   corridor, de la courbe, de l'action ou de l'actuation.
6. Elle évite la dette d'intégration : ABI et Java transportent les mêmes concepts que le C++, au lieu
   d'inventer une deuxième navigation côté hôte.

La stratégie n'est considérée « parfaite pour nous » que si les preuves suivantes restent vertes.
Une ressemblance visuelle avec Mercuna ne suffit pas.

## Preuves et budgets d'acceptation

### Admission des métadonnées — lot en validation au 7 septembre 2026

`graph-budget` étend l'allocateur d'admission existant aux conteneurs du registre et des snapshots
multi-domaines, aux adjacences, aux identifiants générés et aux checkpoints. Les allocations et leur
chevauchement ancien/nouveau sont comptés avant allocation ; chaque snapshot possède sa ressource,
sans réclamation sous verrou. Le rail immuable reste partagé. Les plafonds incluent le coût des
conteneurs vides propre à la bibliothèque standard : un budget nul peut refuser la construction.
L'Engine doit distinguer un bake réussi d'une registration refusée et restituer un statut de budget.
Les tests isolés Linux/Windows et les suites C/Java passent. Les limites précises et le
raccordement encore manquant du batch LOD Java restent dans PUB-001
de `debt.md`. Aucun gain de temps ni plafond RSS global n'est revendiqué par cette extension.

Première mesure reproductible sur le fixture de partage existant (64 rails de 4 096 points,
30 publications, driver GCC `-O2`, kernel Debug identique) : 1 080 allocations avant/après ;
450 240 → 454 320 octets alloués cumulés, soit +136 octets par publication pour les propriétaires
de comptage. Les 4 096 points sont vérifiés dans les deux sens. Ce n'est ni un pic RSS ni un gain CPU.
Le scénario avec ledger de 16 Mio, 896 providers et 895 transitions réussit 50/50 requêtes ;
547 216 octets restent avant/après requêtes pour le graphe admis, sans scratch retenu. Les logs
`build/graph-budget-benchmark-{before,after,admitted}.log` conservent les observations locales ;
ces mesures ne prouvent pas une accélération et n'incluent pas les coûts du registre Engine.

Le rejeu sous saturation a ensuite révélé un rollback LOD compensatoire qui pouvait échouer et
laisser une région. `lod-transaction` prépare désormais tous les niveaux avant une seule publication
graphe/handles, partagée avec la registration unitaire. Les handles sont staged hors de la vue des
lecteurs et le commit/abandon du registre n'alloue pas ; les callbacks const voient l'ancien état.
Les injections d'allocation, le rejeu exact, Valgrind et le lint passent ; la suite Linux compte
70 tests réussis, les bindings passent sous Linux et Windows et les sept scénarios d'intégration
Minecraft passent. La configuration minimale passe 60/60 et les deux consommateurs du SDK
installé passent également. Ces validations ne remplacent pas un essai visuel en jeu.
Le test C de suppression a également reproduit un arrêt du processus sur exception de quota ;
la protection commune transforme maintenant cet échec en statut récupérable, vérifié via FFM.
Le lot suivant `lod-abi` retire la boucle Java de construction/rollback : l'ABI 1.29 transporte
un batch natif unique, les réglages Ground complets et les diagnostics de phase/niveau. Le
préfixe d'updates décrit des builds privés, jamais des régions partiellement publiées. Une
capture globale n'invente pas de niveau fautif. Le lot passe 71/71 tests Linux complets, 61/61
en configuration minimale, trois tests ciblés MSVC, les bindings Linux/Windows, sept scénarios
d'intégration Minecraft et deux consommateurs installés. Le test C et les 365 injections
d'allocation natives passent sous Valgrind sans erreur ni fuite. Les diagnostics supplémentaires
ne ferment pas le budget mémoire global : ses charges restantes sont suivies dans PUB-001.

Avant d'admettre les tables de handles dans ce budget, `registry-cleanup` supprime une
allocation de retrait reproduite sous panne : la capacité de recyclage est préparée lors de
l'insertion et partagée par `erase`, `clear` et l'abandon d'un batch. Le vidage ne crée plus un
second tableau. La croissance reste amortie et les générations empêchent la résurrection des
handles après réutilisation. Les validations et les limites de cette garantie sont dans PUB-001 ;
ce changement n'admet pas encore les payloads du registre et ne revendique aucun gain CPU.
Le lot `agent-publication` applique ensuite le même staging aux agents : préparer les ressources
avant l'enregistrement Service, puis publier le handle sans allocation. Le rejeu d'un échec tardif
reproduit auparavant un agent inaccessible. La réservation géométrique commune conserve une
croissance amortie pour les petites publications de régions/agents au lieu de recopier leur table
à chaque ajout ; son test couvre refus d'allocation et conservation des données. L'admission
globale de ces tables était un chantier séparé, suivi dans PUB-001 avec les preuves de validation.

Le lot `registry-budget` raccorde les slots Engine, listes de handles et staging au ledger
existant, avec une seule ressource dont la durée de vie et la sérialisation sont explicites.
La capacité réutilisable reste une charge réelle ; suppression/abandon ne réclament pas une
nouvelle allocation. Les tests saturent le budget partagé et conservent un état publié utilisable.
Un refus de retrait a aussi révélé que restaurer une copie ne restaure pas nécessairement la
capacité initiale. Le checkpoint garde donc les conteneurs d'origine et le writer utilise des
copies : rollback = restitution des buffers originaux. Pour un vecteur de taille `n` et capacité
`c`, la copie demande `min(c, 2n)` emplacements (calcul saturé), afin de garder une marge amortie
sans doubler un ancien pic creux. L'original reste vivant jusqu'au commit/abandon et les deux
allocations sont admises simultanément. Les tests vérifient les données et le cas creux ; aucun
gain CPU ni plafond RSS n'est déduit de cette seule borne. Les tables Service et payloads imbriqués
restent à admettre ; les validations et limites sont détaillées dans PUB-001.

`service-budget` étend ensuite le même ledger à la table d'agents du Service et à leurs objets
à ownership unique. La fabrique privée s'appuie sur `BudgetAllocator` : admission avant
construction, alignement conservé, libération après destruction et rollback sur exception.
Les slots recyclés admettent eux aussi chaque nouvel objet ; ils ne constituent pas une exemption
de quota. Déplacer le profil déjà possédé supprime la copie supplémentaire du chemin recyclé.
Les allocations imbriquées des profils, routes et messages restent distinctes de la taille de
l'objet lui-même et ne sont pas déclarées couvertes par cette étape. PUB-001 garde les preuves
et la liste des charges restantes ; aucun gain temporel n'est revendiqué sans mesure.

Pour les objets partagés dont le dernier propriétaire peut disparaître hors du thread Engine,
`shared-agent-budget` utilise un allocateur rebindable qui conserve directement l'état atomique
du ledger. `allocate_shared` fournit la taille effective de son bloc objet/contrôle : aucune
estimation de `sizeof(T)` ni table d'adresses n'est nécessaire. Les références faibles prolongent
la charge jusqu'à la libération réelle du bloc. La règle d'admission atomique reste commune aux
réservations existantes ; elle ne déclenche pas de callbacks sous les verrous participants.
`AgentRuntime` est le premier consommateur ; les buffers imbriqués et les autres objets doivent
être raccordés explicitement. Les tests de propriété, concurrence et refus sont suivis dans PUB-001.

`scheduler-budget` raccorde les requêtes Engine, leurs jetons indépendants, le registre actif,
la file et le tableau de workers au même allocateur partagé. Pour un tas de `n` travaux, insertion
et extraction conservent un coût `O(log n)` ; l'extraction déplace les captures et n'effectue aucune
allocation. La priorité décroissante et le numéro de soumission croissant donnent l'ordre stable.
La file ne publie aucun travail avant que ses métadonnées soient préparées, et un refus annule
l'insertion du registre sous le même verrou. Les workers sont joints avant destruction de l'état
qu'ils observent. L'erreur d'allocation possède une issue typée sans diagnostic alloué, y compris
si c'est la construction du diagnostic initial qui échoue. Cette garantie n'admet pas implicitement
les captures, résultats, piles de threads ou l'autre scheduler autonome ; PUB-001 les conserve
ouverts, avec les frontières de remplacement détaillées dans PUB-001. Aucun gain de débit
ou plafond mémoire processus n'est inféré de la seule suppression des copies de tâches.

L'annulation utilisateur et le shutdown n'ont pas la même portée : `cancelAll()` de l'Engine
arrête les agents et leurs recherches, sans supprimer les mises à jour du monde. La maintenance
reste dans le tas avec sa priorité et son ordre initiaux ; elle ne repasse pas par l'admission.
La primitive de suppression sélective compacte le vecteur puis reconstruit le tas en O(n), sans
allocation ni copie des captures. L'arrêt du scheduler réutilise cette primitive pour tout retirer,
puis joint les workers. Le rejeu obstacle Ground + worker bloqué vérifie une véritable nouvelle
révision du navmesh après annulation, et pas seulement un compteur de tâches.
L'annulation abandonne également les destinations restantes : une route conservée pour diagnostic
n'est pas une intention de repartir. Les invalidations ignorent les files de destinations vides.
Les replays natifs et C/Java vérifient qu'aucun replan ne ressuscite un déplacement arrêté ; seul
un nouvel ordre explicite relance le suivi.

Pour les remplacements asynchrones, préparer les destinations et les réglages avant de demander
une place au scheduler. L'acceptation précède un commit sans allocation sous le verrou Engine :
swap de la queue préparée, déplacement des réglages et annulation de l'ancien travail. Une
soumission refusée ne change donc ni l'intention de récupération ni les waypoints suivants.
Le cas à un waypoint emprunte exactement ce chemin, sans étape intermédiaire. Les propriétaires
de résultats FFI doivent être préparés avant l'appel publiant la requête ; les résultats acceptés
ne peuvent pas dépendre d'une allocation C tardive. Les tests incluent une vraie pression par
handles publics retenus, pas seulement un quota approximatif.

La même frontière vaut pour l'admission synchrone : `ServicePlanning::begin` prépare toutes
les copies d'entrée avant de réinitialiser la requête vivante. Son retour par move ne peut pas
allouer. L'Engine prépare d'abord les destinations/réglages, appelle `begin`, puis seulement
annule l'ancien calcul asynchrone et publie l'intention complète sans allocation. Recherche et
fitting restent dans `prepare`, la pose du plan dans `publish` : pas de second kernel pour les
appels synchrones ou Java. Les erreurs de calcul après acceptation restent distinctes des refus
d'admission ; aucune conservation du plan précédent n'est déduite dans ce cas (PUB-001).
Elles sont capturées dans le travail préparé puis publiées avec son identité et les mêmes gardes
d'obsolescence. L'échec mémoire, l'échec du provider et l'annulation ne peuvent pas laisser un agent
en préparation indéfiniment ni conserver un segment partiellement activé. Les textes diagnostiques
sont de la télémétrie facultative : leur allocation ne conditionne ni l'arrêt ni l'observation de
l'état terminal. Les limites des copies publiques et du budget global restent explicites.

Les destinations ordonnées utilisent le même allocateur partagé : blocs du deque et table de
pointeurs interne sont admis avant allocation, y compris pendant la préparation d'un remplacement.
La publication échange ensemble stockage et ledger sans allouer. Une file non vide n'est remplacée
qu'après préparation complète ; un refus laisse ses valeurs intactes. `clear()` peut conserver de
la capacité, toujours comptée : libération logique et libération physique ne sont pas synonymes.
Le token de préparation Service utilise `allocate_shared` avec ce ledger ; son bloc de contrôle
reste compté jusqu'au dernier propriétaire faible, même après destruction du Service.
Ces admissions atomiques n'appellent aucun récupérateur sous les verrous des propriétaires.
Le Navigator autonome sans ledger, les captures, les réglages imbriqués et les résultats restent
hors de cette fermeture ciblée. Aucun plafond RSS ni gain de vitesse n'en est déduit.

Aux frontières étrangères, contenir toute exception d'une opération fallible avec la protection
ABI existante. Une observation qui copie un diagnostic prépare cette copie avant d'écrire les
champs de sortie ; son échec ne consomme pas le résultat conservé. Tester l'injection dans les
objets de production, puis les consommateurs réels de la DLL/SO. Distinguer cette garantie de
confinement des exceptions de l'atomicité des mutations. L'inspection des routes pour invalidation
emprunte maintenant le chemin source sous le verrou Service, sans copie ni allocation. Elle conserve
le prédicat conservateur des AABB de segments, sans prétendre certifier le volume balayé du plan.
Sans corridor publié, une requête en file ou en calcul est détachée et annulée si une région
enregistrée est touchée ; son résultat tardif ne peut plus être publié. Les destinations/réglages
restent disponibles pour le prochain update, sans ressusciter une intention explicitement annulée.
Ce choix peut recalculer une requête qui aurait évité la zone ; il privilégie la validité tant que
ses dépendances spatiales ne sont pas connues. La préparation des occlusions et des reconstructions
Ground exige encore une stratégie native transactionnelle de propagation/reprise (PUB-001).

Les mutations d'occupation Volume suivent la même frontière : préparer une génération privée
avec les conteneurs paginés existants, réparer ensemble occupation/hiérarchie/clearance, puis
publier par échange de pointeur sans allocation. Un simple verrou ne suffit pas : il faut aussi
laisser l'ancien état cohérent quand une allocation échoue. L'ancienne optimisation « modifier
sur place si aucun snapshot n'existe » est retirée ; elle pouvait publier une page incomplète.
La propagation lit les voisins avant de demander un accès mutable pour ne copier que les pages
qui reçoivent effectivement une mise à jour. Conserver les mêmes critères de distance et d'ordre.
Mesurer les mutations sans snapshots en plus du premier write partagé : le coût COW supplémentaire
est réel, et l'admission de ces générations dans le ledger global reste à compléter. Cette primitive
mono-Volume constitue la base de la transaction d'obstacles multi-volumes décrite ci-dessous.
Le lot `volume-atomic` mesure explicitement son prix : cinq triplets GCC Release sur CPU 0,
scène snapshot-cow à 8 192 voxels occupés, 128 éditions sans snapshot de la génération active.
Le coût médian passe de 522,731 à 556,302 µs/édition. Les inspections en lecture réduisent de
61 560 832 à 56 315 904 les octets cumulés alloués par la version transactionnelle, mais l'ancienne
version en place n'en allouait que 37 168. Ne pas confondre cet allègement du staging avec un gain
global sur la version non sûre. Réduire les copies de métadonnées/pages et admettre le stockage
temporaire reste nécessaire avant de revendiquer un budget mémoire complet ou une latence bornée.

Pour les obstacles, composer les deltas par Volume réel avant d'appliquer cette primitive. Acquérir
les verrous dans un ordre total, préparer toutes les générations et tous les propriétaires, puis
publier par échanges sans allocation. Ne pas utiliser clear/destruction comme rollback : leur
propre mutation peut échouer. `obstacle-atomic` retire la voie de remplacement destructrice et
réutilise la même publication privée pour les appels unitaires et l'Engine. L'observation et son
compteur restent inchangés si la préparation échoue ; l'invalidation suit le commit sous le verrou
Engine. Ground reste une reconstruction séparée après publication des occupations Volume.
Revoir une même observation ne doit ni rerasteriser ni avancer la révision. Comparer également
les handles/identités des volumes, car le streaming peut changer les destinataires sans changer
les bounds. Le fixture exige zéro allocation pour ce chemin et teste la réconciliation des régions.
Cela n'impose pas une cohérence globale aux snapshots capturés séparément autour d'un commit.
Les budgets de préparation restent à compléter.

`occlusion-release` conserve aussi le retrait lorsque clear échoue pendant une destruction ou
une affectation move autonome. Chaque owner réserve le nœud portant ses cellules avant toute
publication, sans second conteneur de secours. En cas de panne, ce nœud passe au Volume sans
allocation et sans cycle de
propriété. Les accès à l'état passent par deux portes privées communes (lecture/écriture) qui
vident la file sous verrou exclusif, via la même mutation transactionnelle. Un refus de préparation
remonte à l'appelant et conserve la file ; il ne doit pas retourner un obstacle fantôme comme état
courant. Les snapshots déjà capturés restent sur leur génération. La publication multi-volumes
fusionne ces retraits à ses deltas avant commit, puis libère les nœuds. À la destruction du Volume,
la file est simplement libérée itérativement : aucune reconstruction d'un monde sans lecteur.
La vérification inclut panne persistante, chevauchement, move, retry, accès C et lecteurs concurrents.
Le chemin sans retrait ajoute un test de pointeur sous le verrou existant ; aucune promesse de
gain de temps. Le nœud réservé par owner, les cellules en attente et le staging restent à admettre
au ledger global ; ce mécanisme ne ferme ni la limite RSS ni la reconstruction Ground.

Le contrat de génération est également partagé par Service et les registres Engine : une
génération retirée augmente strictement jusqu'à `UINT32_MAX`, puis devient zéro définitivement.
Zéro est déjà invalide dans les handles publics. La fonction privée de Foundation n'alloue rien ;
chaque propriétaire doit exclure les slots épuisés de ses candidats de réutilisation. Cela ferme
le retour à 1 du Service, qui pouvait aliaser un ancien handle, et unifie erase/clear/rollback sans
faire dépendre Runtime de Registry. Les tests de borne et les validations sont dans PUB-001.

### Qualité

- 100 % des reports rejouables deviennent des tests déterministes ;
- aucun saut, step, fall ou changement de domaine ne peut être ignoré par le curseur ;
- zéro cycle de coût nul et zéro sortie du corridor validé ;
- continuité `C1` sur tous les spans ordinaires, avec courbure/jerk bornés selon le profil ;
- réduction mesurée de variation d'angle, courbure maximale, jerk, marche arrière, arrêts et
  nombre d'actions ;
- aucun zigzag, mini-boucle ou changement de direction causé uniquement par la tessellation ;
- comparaison visuelle automatisée et replay temps réel pour détecter une route valide mais
  perceptuellement mauvaise ;
- scénarios dédiés : plaine, virage étroit, escalier, jump diagonal, drop, canopée, frontières de
  tuiles, LOD, obstacle ajouté et destination mobile.

### Performance

- distinguer capture, normalisation, rasterisation, régions, contours, polymesh, detail mesh, links,
  query, corridor et motion plan ;
- publier pour chaque stage temps, débit, octets persistants, pic scratch, allocations et octets
  copiés ;
- cible chaude : monde inchangé = zéro rebuild ;
- cible scan inchangé : rejet par révision/hash sans parcourir triangles ou blocs ;
- cible scan modifié : travail proportionnel aux primitives recouvrant les tuiles sales, jamais à
  la taille totale du monde chargé ;
- cible dirty-tile : publication locale sous 20 ms au p95 sur la machine de référence ;
- cible query locale : sous 2 ms au p95 ;
- cible `MotionPlan` : sous 1 ms au p95 ;
- la cible 250 000 triangles sous 20 ms est un objectif de pipeline mesuré, pas une promesse de cold
  build tant que capture et construction ne sont pas séparées dans les résultats ;
- mémoire, allocations et débit sont mesurés sur des scènes de millions de triangles streamées, pas
  sur un unique mesh monolithique irréaliste.
- chaque cache possède un budget en octets, un taux de hit, un coût d'éviction et une preuve qu'une
  entrée active reste épinglée ;
- le benchmark publie octets par mètre carré navigable pour Ground, octets par nœud actif pour SVO,
  octets par route et pic total du working set.

Chaque optimisation issue d'un flamegraph doit conserver les oracles fonctionnels et produire un
commit `[TICKET-ID] perf(flamegraph): <amélioration> <gain mesuré> et cause`, selon
[convention.md](convention.md). Une suppression de travail est valide
uniquement si elle retire un calcul redondant, jamais une capacité.

## Ordre d'exécution

### État vérifié au 5 septembre 2026

Le durcissement des kernels Ground est en cours. Le lot contours sépare traçage, simplification,
raccordement des trous et publication transactionnelle. Son contrat est porté par
`ground_builder_contours_internal.h` et `btsGroundBuildBuildContours`; les régressions dédiées sont
dans `ground_contour_tests.cpp`. Ce lot concerne la correction et la gestion des allocations; il
ne démontre aucun gain de latence ni l'achèvement des étapes produit ci-dessous.

Le lot coutures remplace le plafond de deux raccords et le fallback de proximité par des intervalles
de largeur positive sur la frontière commune. La condition de hauteur est
`|zA(t) - zB(t)| <= maximumClimb`, avec interpolation linéaire sur chaque intervalle et vérification
des projections sur les deux providers. Les contacts ponctuels et les trous sans surface ne créent
pas de raccord. Les voisins sont recherchés par coordonnées triées (O(T log T)), puis les
intersections compatibles sont conservées sans quota arbitraire par couture.

Les régressions `ground_streaming_tests.cpp` comparent la connectivité au build monolithique : trois
passages séparés, couture Y en coordonnées négatives, trois étages superposés, trou d'un bloc, dans
les deux sens, et absence de connexion entre passages/étages indépendants. L'ancien code perdait le
passage central des trois premières scènes et traversait à tort le trou de la dernière. Une
synchronisation identique conserve maintenant le graphe, la révision et le chemin sans publication.
Elle partitionne encore la géométrie : ce n'est pas encore le rejet O(1) par révision hôte.

Ce lot ne termine pas le corridor canonique : le snapshot de debug
sert encore à extraire les polygones pour la découverte des portails, et une édition locale reconstruit encore toute la topologie
des portails. La stabilité des références lors des remplacements/affinages et l'équivalence de
qualité streamé/monolithique restent à prouver. Aucun gain de temps n'est revendiqué ici.

Validation du lot sous WSL : suites Ground, streaming, contours et contrat de dette réussies ;
clang-tidy 18 sans diagnostic utilisateur sur les trois unités modifiées ; format clang-format 22
vérifié. Valgrind sur `ground-streaming` : zéro erreur, zéro octet restant, 12 409 allocations et
libérations. Ce périmètre ne remplace ni une validation Minecraft en jeu ni un passage Windows/CI.

Le lot suivant introduit `NavigationTransitionPortal` : deux segments orientés de même projection XY
décrivent la largeur franchissable. Le graphe conserve ses représentants stables ; un funnel propose
des traversées continues sur la route sélectionnée, puis chaque provider revalide ses tronçons.
Une portion n'est remplacée que si longueur et coût n'augmentent pas. Les actions restent des
ancrages fixes, les chemins partiels/projetés ailleurs sont rejetés et les délais sont propagés.
Les suites `continuous-portals`, `ground-streaming` et `multi-domain` passent : le détour artificiel
d'une route plane décalée disparaît, sans prétendre à un optimum global ni à un gain de latence.
Contrat et complexité : `multi_domain_portal_refinement.h`. Les passages non améliorés conservent
leur route validée ; le funnel n'est pas utilisé comme preuve de collision.

`TrajectoryConstraint` fournit maintenant l'oracle commun de validation des segments balayés,
avec un adaptateur Volume et un stamp de snapshot vérifié avant publication. Le fitter borne
la déviation de toute la courbe via les points de contrôle Bézier, y compris les courbes en S
dont le milieu seul ne détectait pas les excursions. Ses six paramètres viennent du schéma
partagé C++/C/Java. Validation : 44/44 tests natifs, suite Java contre ABI native, lint ciblé
et Valgrind sur trajectory-shape (0 erreur, 226 allocations/libérations). Ces tests ne prouvent
pas encore, à ce stade historique, la qualité des courbes sur les corridors Ground réels.
Le premier lot du cache exact Engine introduisait deux limites simultanées : nombre d'entrées et payload
retenu en octets (`runtime.engine.maximumCachedPathBytes`, initialement 8 Mio par provider,
zéro = désactivé). Ce n'est pas un plafond global RSS : l'allocateur, les snapshots providers
et les résultats appartenant aux appelants sont exclus. Les buffers de `Path` sont comptés
par capacité, pas seulement par taille ; un résultat trop gros reste retourné mais non conservé.
Un epoch empêche une requête en vol de repeupler un cache invalidé, et deux misses identiques
ne conservent qu'une entrée. En l'absence d'un certificat complet des dépendances de recherche,
une modification invalide tous les chemins du provider touché : se limiter à l'AABB de l'ancien
trajet manque les ouvertures de raccourcis. Les autres providers restent inchangés.
Contrat : `managed_navigation_provider.h` ; tests : `managed-cache` ; budget et compteur
exposés en C++/ABI 1.16/Java. Validation : 45/45 tests natifs, suite Java contre ABI native
(dont budget zéro et compteur en octets), lint ciblé et Valgrind managed-cache
(0 erreur, 640 allocations/libérations). Les benchmarks Engine et trajectoire réussissent
leurs oracles fonctionnels ; aucune comparaison temporelle avant/après n'a été effectuée pour
ce lot, donc aucun gain de vitesse annoncé. Le plafond global de mémoire des snapshots,
jobs en vol et caches de tous les providers restait à construire. Le partage du plafond de cache
entre régions est traité dans le lot du 6 septembre ci-dessous ; les autres enveloppes restent ouvertes.

Le résultat C++ de chaque requête Ground matérialisée conserve désormais sa topologie propre
(`NavigationCorridorSnapshot`, `Path::topology`) : polygones dans l'ordre du corridor, frontières,
triangles détaillés et cellules de transition explicites. La capture lit directement les références
de la requête, indépendamment du dernier debug et de sa désactivation dans le streaming.
Elle copie uniquement les cellules sélectionnées dans deux buffers contigus préalloués, en
O(cellules + sommets + triangles), sans retenir le mesh complet. Le snapshot immuable survit
à une autre requête, à un rebuild et à la destruction du provider ; son identifiant source est
local au processus et ne constitue pas une identité d'archive stable.

L'assemblage rebase les plages de points et partage les snapshots ; le suivi natif conserve leurs
plages lors de l'activation d'un segment. Le cache charge conservativement leur payload une fois
par plage, sans allocation de déduplication. Une erreur indépendante de composition est corrigée :
des échantillons Ground de positions différentes ne sont plus fusionnés parce que leurs identifiants
voxel sont tous nuls. À position réellement identique, la clairance la plus restrictive est conservée.

Contrats : `navigation_corridor.h`, `ground_corridor_capture.h` ; régressions : `path-composition`,
`ground` et `ground-streaming`. Validation sous WSL : 46/46 tests natifs, suite Java contre la
bibliothèque reconstruite et lint ciblé réussis. Valgrind : zéro erreur et zéro octet restant sur
`path-composition`, `ground` et `ground-streaming` (respectivement 21, 4 054 et 15 481 allocations
et libérations). Ces totaux d'allocations ne sont pas une mesure du pic mémoire ; aucun gain de
latence ni validation Minecraft en jeu n'est revendiqué pour ce lot. Ce stockage n'est **pas**, à lui
seul, un oracle de collision : `valid()` vérifie les indices, la propriété exhaustive des buffers et
les données finies. Les getters ABI/Java de topologie et le corridor-ribbon restent à implémenter.

### Lot Ground continu / MotionPlan actif — 5 septembre 2026

`GroundTrajectoryConstraint` travaille sur le détail du corridor retenu par la requête, sans trace
debug ni pointeur emprunté au provider. Les triangles sont reliés par leurs arêtes 3D exactes ; une
union d'intervalles XY ne suffit pas, car elle relierait des étages proches sans passage réel.
La couverture de tout le segment est obtenue par clipping linéaire et parcours des adjacences.
Les arêtes internes sont supprimées de la frontière ; la distance de toute la corde à cette
frontière doit excéder le rayon demandé. Les fissures ne sont jamais refermées par un epsilon.

Pour une surface de pente maximale `L`, la majoration de l'erreur verticale d'un tube de rayon `r`
est `r * sqrt(1 + L²)` (Cauchy-Schwarz). Elle est retranchée de la tolérance de support avant de
valider la corde. Avec la borne Bézier du fitter, cela certifie une **enveloppe du corridor**,
pas une projection exacte sur le sol, une simulation de saut ou une nouvelle preuve de headroom.
Les dimensions de l'agent doivent être couvertes par celles du bake. L'inset du fitter est
supplémentaire : le rayon physique n'est pas appliqué une deuxième fois. Le stamp distingue à la
fois le build et la tolérance de support ; une tolérance plus stricte invalide l'ancien certificat.
Le snapshot conserve aussi la résolution verticale du bake. La bande verticale effective est cette
résolution plus la tolérance configurée : sur le fixture réel, le sol physique est à z=0 alors que
le détail rasterisé est à z=0,200000048. Ignorer cette provenance refusait un bon atterrissage et
la première corde de suivi. Aucun seuil Minecraft ne corrige cet écart ; il est porté par le natif.
Cette bande ne prétend pas borner toutes les autres erreurs de simplification géométrique.
Prétraitement O(T log T), mémoire O(T), validation d'une corde O(T), budgets explicites.

`MotionPlan` est maintenant construit par le service et consommé par le contrôleur de l'Engine.
Le calcul initial ne tient pas le verrou de cancellation ; une annulation interdit sa publication.
L'API C++ et l'ABI 1.17/Java exposent une capture immuable du **segment provider actif**, sa courbe,
son statut et son chemin source. Il ne s'agit pas encore d'un plan multi-domain complet. Le suivi
utilise la longueur d'arc et valide aussi la corde directe vers le look-ahead ; une cible qui coupe
un virage est raccourcie, jamais acceptée parce que la courbe seule était valide. Après un succès
d'action hôte, la reprise sur un segment Ground certifié exige une position dans sa surface de
support. L'état physique d'atterrissage reste confirmé par l'hôte, pas inventé depuis une position.

Les fallbacks sont explicites et conservent la route : snapshot absent/incomplet, body incompatible,
surface non certifiable, échec du fitter ou nécessité de séparer les actions. Les T-junctions non
raccordées restent conservatrices. Un parcours avec off-mesh links n'est **pas** encore découpé en
spans lissés ; les transitions ne sont pas effacées. Surface/Volume conservent leur suivi antérieur
dans l'Engine ; le fitter Volume spécialisé reste disponible. Les réglages sont issus du schéma
et configurables en C++ ; leur personnalisation C/Java est raccordée depuis le lot ABI 1.18 ci-dessous.

Régressions : Ground réel capturé, tessellation entre cellules, trous, fissures sous-échantillonnées,
pentes, marches, étages superposés (y compris tolérances qui se chevauchent), bons et mauvais atterrissages,
body incompatible, changements de stamp et conservation des captures après cancellation.
Le benchmark `trajectory` ajoute une nappe plane de 128 triangles détaillés et 16 waypoints :
il vérifie 20 plans certifiés et leurs échantillons, puis mesure séparément leur construction.
C'est une mesure de motion, pas un replay Minecraft ni un benchmark de millions de triangles.
Validation WSL Debug : 47/47 tests natifs, dont contrats de configuration, architecture, exports
et signatures ABI. La suite Java 25 passe contre la vraie bibliothèque native ; les contrats,
le format et la Javadoc stricte passent également. Clang-tidy ciblé sur les unités modifiées ne
rapporte pas de diagnostic first-party ; cela ne remplace pas une nouvelle passe complète du dépôt.
Memcheck sur `ground-trajectory` : zéro erreur et zéro bloc conservé à la sortie.

Baseline Release (`-O3 -DNDEBUG`), même machine WSL, 30 exécutions sous `perf cpu-clock` : médiane
des moyennes de construction de **2,25 ms**, plage **2,06–3,35 ms**. Chaque exécution construit
20 plans ; ce n'est donc pas un p95 individuel. Après ajout de la résolution verticale du bake,
une nouvelle exécution Release confirme **2,29 ms** par construction (moyenne de 20 plans).
Le snapshot final de 128 triangles occupe **9 832 octets**,
hors index du certificat, courbe et allocations temporaires. Le profil de 2 987 échantillons,
sans perte, attribue 30,67 % du temps propre au contrôle `covers` et 10,78 % à `permitsSegment`
sur le benchmark combiné Volume/Ground. Le clipping de triangles reste la prochaine cible mesurée ;
aucun facteur de gain ni respect du budget p95 de 1 ms n'est présumé.

Artefacts locaux : `build/motion-plan-release-repeated.svg`,
`build/motion-plan-perf-repeated-report.log`, `build/motion-plan-complete-tests.log`,
`build/motion-plan-valgrind.log` et `build/motion-plan-java-final.log`. Reproduction du scénario :
construire la cible `beyond-the-stars.trajectory-benchmark` en Release puis exécuter le binaire ;
le scénario et ses vérifications sont versionnés dans `native/benchmarks/trajectory_benchmark.cpp`.

Restent : MotionPlan multi-spans/actions et migration physique vers cinq packages,
budget mémoire global (providers + caches + jobs + plans), puis profils et optimisations comparées.
La validation en jeu, Windows et CI n'est pas remplacée par les tests WSL.

### Alignement obligatoire des bindings Java

Chaque contrat natif livré doit traverser l'ABI C puis Java sans réimplémentation de l'algorithme :
configuration, unités, diagnostics, données de sortie, annulation et durée de vie des captures.
Une simple méthode Java qui appelle le natif ne suffit pas à déclarer cette migration terminée.
Les réglages ne doivent pas exister sous forme de configurations Java inutilisées ou de valeurs
par défaut parallèles : le schéma reste leur source et un test doit vérifier leur effet natif.

Premier nettoyage appliqué au lot MotionPlan : un codec de trajectoire privé au package décode les
métadonnées/échantillons communs et valide les distances finies non négatives. Les records publics
ne portent plus le décodage FFM. Les statuts MotionPlan sont décodés par valeurs ABI explicites,
sans dépendance à l'ordinal Java ni allocation d'un tableau à chaque lecture ; une valeur inconnue
reste `UNKNOWN`, jamais une certification implicite. La sémantique du champ hérité `volumeRevision`
est documentée lorsqu'il transporte le stamp Ground, sans le présenter comme une révision du monde.

Régressions Java : toutes les valeurs de statut connues et inconnues, distances négatives/NaN/infinies
sur les deux API, accès après fermeture, fermeture idempotente, captures lisibles après destruction
de l'Engine et de ses providers. Ces tests doivent passer contre la vraie ABI, en plus des contrats
Java seuls, du vérificateur de layout et de la Javadoc stricte.

Le lot ABI 1.18 expose les réglages MotionPlan C/Java à la création d'agent : `MotionPlanConfig`
réutilise `TrajectoryConfig`, ajoute les trois limites du schéma, et s'insère avec
`MovementControllerConfig.withMotionPlan(...)`. Les constructeurs courts délèguent aux mêmes
valeurs générées. Le marshalling réutilise le writer de fitting et initialise les deux headers
imbriqués ; tailles et offsets sont confrontés au compilateur natif. Deux scénarios Java exigent
un effet natif observable : budget de corridor insuffisant -> `INVALID_CORRIDOR`, budget de samples
insuffisant -> `FITTING_FAILED`, sans perdre le chemin d'origine. Les anciens préfixes C sont testés
sur une allocation réellement plus petite ; un nouveau tail incomplet est refusé.
Validation de ce lot : **48/48 tests natifs**, suite Java contre l'ABI 1.18, contrats Java,
vérification du layout, format et Javadoc stricte réussis. Memcheck du test C de politique :
zéro erreur, zéro fuite. Les conversions fitting/agent/mouvement ont été séparées du fichier
central dans `native_api_movement_policy.cpp`, en conservant le contrôle de taille des sources.
Le lint ciblé de ces conversions et des tests associés passe sans diagnostic first-party.
Les logs sont `build/motion-policy-native-tests.log`, `build/motion-policy-java-native.log`,
`build/motion-policy-java-quality.log` et `build/motion-policy-valgrind.log`.

Le lot ABI 1.19 ajoute `MotionPlan.diagnostics()` : état du fitter explicitement distinct du statut
de repli, avec `NOT_ATTEMPTED` lorsque les prérequis échouent, et identité domain/source/revision
de la contrainte effectivement soumise. Le C++ utilise un résultat optionnel : ne pas avoir tenté
un lissage n'est plus assimilé à `invalidPath`. Ce lot conservait seulement la petite identité après
échec. Depuis la scission des actions décrite plus bas, le support est également retenu pour valider
l'atterrissage, même sans courbe. La présence du stamp n'est jamais une preuve de certification, et la
révision Ground décrit une politique, pas une révision du monde Minecraft. Les valeurs Java sont
immuables, sans lecture différée dans la mémoire native. La table C est étendue sans changer ses
anciens préfixes ni les structures de sortie déjà publiées.

Validation ABI 1.19 : 48/48 tests natifs et suite Java contre la bibliothèque compilée réussis,
avec contrôle des tailles/offsets, contrats, format et Javadoc. Le lint ciblé Clang 22 passe ; sa
nouvelle règle interdisant `#pragma once` est explicitement exclue car ce choix d'en-têtes est
supporté par nos trois compilateurs cibles (Clang/GCC/MSVC), sans retirer les autres contrôles de
portabilité. Les scénarios distinguent absence de tentative, budget de samples épuisé, points hors
corridor et chord traversant un trou. Le test C vérifie les sorties nulles, versions invalides,
allocation de préfixe réellement courte, extension sentinelle et absence de stamp résiduel.
Valgrind du test C complet termine avec zéro erreur et zéro fuite. Il avait révélé un délai de test
asynchrone trop court sous instrumentation ainsi qu'un nettoyage manquant sur ses sorties d'échec :
seul le budget du test a été adapté, pas les limites de production.
Preuves : `build/motion-diagnostics-tests.log`, `build/motion-diagnostics-java-native.log`,
`build/motion-diagnostics-java-quality.log`, `build/motion-diagnostics-tidy22-final.log` et
`build/motion-diagnostics-valgrind-final.log`. Windows et Minecraft en jeu restent non validés ici.

Le lot ABI 1.20 prépare maintenant **tous les segments de providers** avant publication du plan.
Le suivi réutilise les feuilles déjà construites au changement de provider ; il ne refait plus
le fitting dans `update()`. Chaque feuille garde son certificat ou son repli explicite. Le parent
multi-provider porte `COMPOSITE`, sans courbe fictive à travers une action. Un trajet à un seul
provider partage directement le Path de sa feuille, sans deuxième copie intégrale dans le parent.

Les descriptions de routes, segments et contraintes physiques vivent dans le contrat de planning
`navigation_domain_route.h`, sous le registre des providers : MotionPlan n'introduit pas de
dépendance remontante vers le planner multi-domain. `extractPathRange` préserve les révisions,
métadonnées, indices rebasés et snapshots partagés ; une topologie voisine qui touche seulement
une extrémité n'est pas présentée comme une seconde surface traversée par la feuille.

C et Java exposent les captures indépendantes des segments et leurs départs : identité, coût,
positions, directions, vitesses, gravité et points de guidage. Le connecteur de sortie peut avoir
un indice distinct du point d'atterrissage du provider quand leurs métadonnées de volume diffèrent.
La préparation contrôle l'annulation et l'échéance entre les fits bornés ; aucun plan partiel
n'est publié. Les coûts non finis et les associations de providers incohérentes sont refusés.

Validation : **49/49 tests natifs**, suite Java contre la vraie ABI 1.20 et contrôle des layouts,
contrats Java, format et Javadoc réussis. Le lint ciblé Clang 22 passe. Les tests couvrent deux
surfaces Ground certifiées séparées par une action, les captures après destruction du parent,
les indices hors limites et un trajet Volume guidé traversant entièrement C/Java. Memcheck sur
le test C et le plan multi-provider : zéro erreur et zéro fuite. Preuves locales :
`build/motion-route-tests.log`, `build/motion-route-java-native.log`,
`build/motion-route-java-quality.log`, `build/motion-route-tidy-final.log`,
`build/motion-route-valgrind-c.log` et `build/motion-route-valgrind-plan.log`.

Le lot ABI 1.21 expose les snapshots de corridor sélectionnés par la requête jusqu'à Java,
indépendamment des dernières traces debug. La capture partage le payload natif sans recopier le
navmesh ; les lecteurs bulk paginés transfèrent sommets, vrais triangles de détail et cellules
ordonnées, avec discontinuités explicites. Indices, source, plage de points et dimensions du bake
restent disponibles. La validation refuse une plage invalide avant toute écriture. Les buffers
Java plats limitent les objets par primitive ; leur taille reste choisie par l'appelant.

Validation ABI 1.21 : **50/50 tests natifs**, suite Java réelle, layouts, contrats, format,
Javadoc et lint ciblé réussis ; Memcheck du test C corridor sans erreur ni fuite. Régressions :
pages partielles, dépassements/overflow, préfixe C réellement court, extension sentinelle, capture
après destruction du provider et après une autre requête/debug. Preuves locales :
`build/corridor-abi-tests.log`, `build/corridor-java-native.log`,
`build/corridor-java-quality.log`, `build/corridor-abi-tidy.log`, `build/corridor-abi-valgrind.log`.
Complexité : validation O(cellules + triangles + sommets) à la capture, partage O(1) du payload,
lecture O(taille de page) sans allocation native. Ces coûts ne sont pas un benchmark de performance.

Minecraft consomme maintenant ces captures sur son worker via `SelectedCorridorMapper`, puis un
événement indépendant des snapshots debug publie des buffers plats immuables. Les coordonnées
subissent seulement l'échange Z-up/Y-up. En medium, le rendu affiche les contours sélectionnés ;
en high, les arêtes des **vrais** triangles de détail. Les anciens éventails centre-vers-sommets
ont été supprimés. Une transition reste une discontinuité, pas un polygone ni une courbe de saut
physiquement certifiée. Lorsqu'une route sélectionnée est disponible, les flags de la dernière
requête debug ne peuvent plus choisir ses polygones ou ses links visuels.

Les primitives sélectionnées sont construites paresseusement et réutilisées lors des frames
suivantes ; quitter high libère son cache de détails. Changer de cible remplace les captures,
et les événements d'anciennes requêtes sont ignorés. La déduplication d'arêtes par indices empêche
de dessiner deux fois l'arête partagée de deux triangles du même snapshot. Les autres primitives
debug dynamiques ne sont pas toutes optimisées, et aucun gain FPS n'est annoncé sans mesure.

Validation Windows : DLL MSVC de `minecraft-runtime`, outil de layout MSVC et compilation Fabric
26.1 réussis. Suite Java complète contre cette DLL, contrats, layout, format et Javadoc réussis.
Tests des modules Minecraft navigation, presentation, runtime et diagnostics, formats et contrôle
d'architecture réussis. Les tests du nouveau rendu couvrent géométrie immutable, vraie diagonale,
transition sans polygone, données sans debug, événements périmés et réutilisation des primitives.
Preuves locales : `build/corridor-java-windows-native.log`, `build/corridor-windows-native-build.log`,
`build/minecraft-corridor-windows-tests.log` et `build/minecraft-corridor-fabric-compile.log`.
Une vérification visuelle **en jeu** reste nécessaire ; une compilation Fabric ne la remplace pas.

Reste à livrer : scission des actions **internes** à un provider Ground et migration du suivi/lissage
Minecraft vers le MotionPlan natif. Le budget mémoire global et la migration physique restent ouverts.
Ces lots n'établissent ni zéro dette des bindings ni un gain de performance mesuré.

Préalable à cette scission : `NavigationCorridorView` borne une suite contiguë de cellules sans
recopier le snapshot. Chaque portion continue peut ainsi exclure les cellules de saut et les sols
des portions voisines de son certificat. La validation et le budget du fitter portent seulement
sur les cellules/sommets/triangles sélectionnés, pas sur tout le snapshot partagé. Les contrôles
de structure des vues et du snapshot complet réutilisent le même contrat interne.
La capture C rebase les indices de triangles et de cellules vers les buffers locaux, sans changer
l'ABI 1.21 ; son coût mémoire annoncé reste celui du backing conservé. Le stamp Ground incorpore
la sélection des cellules et la tolérance : c'est une provenance hashée, pas un identifiant de
sécurité. La preuve repose sur la géométrie immuable effectivement retenue.

Les régressions `corridor-view` couvrent deux sols séparés par un link, le partage sans copie,
la certification indépendante, les indices C d'une vue ne commençant pas à zéro, la durée de vie
autonome et les plages/indices invalides. Cette infrastructure ne génère pas encore les portions
d'action automatiquement et ne remplace pas l'exécution physique Minecraft.

Validation du lot vues : **51/51 tests natifs**, suite Java contre la bibliothèque WSL, Clang 22
ciblé et Memcheck (`corridor-view`, zéro erreur et zéro fuite). La DLL MSVC compile également,
et la suite Java passe contre cette DLL (`build/corridor-view-java-windows.log`).
Preuves : `build/corridor-view-tests-final.log`, `build/corridor-view-java-native.log`,
`build/corridor-view-tidy.log`, `build/corridor-view-valgrind.log`,
`build/corridor-view-windows-build.log`. Les bornes de complexité ci-dessus ne sont pas des gains
chronométrés et ne concluent pas le chantier du budget mémoire global.

Le producteur Ground conserve désormais `Path::discontinuities` : source du build, référence de
la cellule-link sélectionnée et deux indices adjacents d'entrée/sortie dans l'ordre d'exécution.
Les endpoints physiques exacts ne sont plus déplacés par la déduplication des samples du sol.
Le contrat commun `validPathDiscontinuities` contrôle identités, indices et ordre sans chevauchement.
Composition, extraction inclusive et comptabilité de stockage préservent ces occurrences ; une
portion qui touche seulement l'entrée ou la sortie ne réexécute pas l'action. Les plages invalides
sont rejetées avant mutation et le fitter continu signale explicitement `requiresActionSplit`.

La simplification et le réparateur **mono-volume** refusent les corridors providers et les actions
au lieu de perdre leurs métadonnées. Cela ne désactive pas le replanificateur Engine : ces outils
n'ont pas le contrat nécessaire pour prouver un saut Ground. Leurs routes Volume sans ces données
restent couvertes par les tests de simplification et de réparation partielle.

Il s'agit de provenance géométrique, **pas encore** d'une commande physique ou d'un `NavTransitionId`
enregistré : les identités locales de polygones ne doivent jamais entrer en collision avec les
transitions inter-providers. Restent la construction des feuilles/actions à partir de ces occurrences,
leur exposition complète dans MotionPlan C/Java et leur exécution par l'Engine/Minecraft.

Validation des occurrences : **51/51 tests natifs** (gaps, steps, descentes, diagonales,
composition/extraction, rejet atomique des plages invalides et des optimiseurs non compatibles),
Clang 22 ciblé, Memcheck Ground sans erreur/fuite, suite Java réelle WSL et compilation DLL MSVC.
Preuves : `build/path-discontinuity-tests-final.log`, `build/path-discontinuity-tidy.log`,
`build/path-discontinuity-valgrind.log`, `build/path-discontinuity-java-native.log`,
`build/path-discontinuity-windows-build.log`. La suite Java passe aussi contre cette DLL Windows
(`build/path-discontinuity-java-windows.log`). Aucun gain de temps ni résultat en jeu n'est inféré.

La scission automatique utilise désormais ces occurrences pour produire le plan d'exécution :
`motion_route_layout` associe chaque link choisi à sa cellule, vérifie ses endpoints ordonnés,
puis crée des portions marchables à géométrie partagée. La provenance absente ou contradictoire
est un échec explicite, pas une inférence par proximité. Toutes les portions sont préparées avant
publication ; aucun fitting n'est déplacé dans `update`. Une arrivée réduite à un point conserve
son support Ground sans inventer une courbe. Une courbe ratée n'efface plus la contrainte de support.

Le service suit le découpage du MotionPlan, et non le nombre initial de providers. Une action locale
possède un `NavigationProviderLink` (domaine/source/référence/endpoints), jamais un faux identifiant
de transition globale. Elle exige la capacité `navigation_actions::groundLink` et un handler physique
enregistré pour le domaine Ground. L'absence de handler ou de capacité échoue explicitement ; le
contrôleur isolé refuse de marcher sur un plan qui exige encore une scission. Après le succès du
handler, le service vérifie l'observation d'atterrissage contre le support de la prochaine portion.

L'ABI 1.22 et Java transportent cette origine optionnelle dans les départs MotionPlan. Le préfixe
C historique reste accepté, les nouvelles données ne sont écrites que si la structure les contient.
L'API C++ permet l'enregistrement du handler physique. À la fin du lot 1.22, le protocole de
demande/acquittement C/Java restait à livrer ; le lot 1.23 ci-dessous le complète. La consommation
Minecraft reste ouverte : exposer des données n'est pas encore exécuter les touches du jeu.

Le support conservé après un échec de fitting prolonge la durée de vie de l'index O(T) de la portion,
borné par `maximumCorridorTriangles`. C'est nécessaire à l'admission d'atterrissage ; ce coût devra
être porté au ledger mémoire global, qui reste ouvert. La géométrie des corridors n'est pas copiée
par la scission. Le coût géométrique du saut reste dans la route Ground d'origine et n'est pas
facturé une deuxième fois comme pénalité de départ.

Validation du lot actions locales / ABI 1.22 : **52/52 tests natifs**. Les régressions couvrent deux
links successifs dans un provider, leur composition avec une transition inter-provider, les
identités/endpoints falsifiés, une arrivée à un point, la durée de vie des feuilles, les capacités,
les handlers absents, la protection des handlers actifs, les collisions de namespaces et le rejet
d'un mauvais atterrissage.
Le préfixe C court est testé avec une allocation réelle de 152 octets sous Memcheck (zéro erreur,
zéro fuite). Clang 22 ciblé, suites Java natives Linux/Windows, layouts, contrats, format et Javadoc
passent. Les tests Minecraft navigation/presentation, sa compilation Fabric et son contrôle
d'architecture passent également ; cela ne valide pas encore le comportement visuel en jeu.
Preuves : `build/provider-actions-tests-release.log`, `build/provider-actions-valgrind-release.log`,
`build/provider-actions-tidy-final.log`, `build/provider-actions-tidy-motion-final.log`,
`build/provider-actions-tidy-layout-release.log`, `build/provider-actions-java-quality-final.log`,
`build/provider-actions-java-native-final.log`, `build/provider-actions-java-windows-verified.log`,
`build/provider-actions-windows-build-verified.log`, `build/provider-actions-minecraft-check.log`.

#### Actions externes : ownership et acquittement natifs

Le mode `NavigationActionRegistration::external(capacity, timeoutSeconds)` permet à un hôte
de consommer une demande d'action sans fabriquer un objet callback C++. Il réutilise le même
registre et le même lifecycle que les handlers natifs : aucune machine d'état de navigation
supplémentaire côté Java. Une registration reste explicite, et les capacités de l'agent restent
obligatoires. Le timeout est défini dans le schéma partagé (`runtime.action.timeoutSeconds`),
surchargeable par registration ; le système bas niveau accepte aussi une surcharge par exécution.

`NavigationEngine::pendingAction(agent)` retourne une copie de l'action active, identifiée par
agent générationnel, requête et exécution. Lire n'avance ni l'action ni son horloge.
`completeAction(agent, execution, request, succeeded/failed)` met en attente un seul résultat.
Il refuse les callbacks classiques, les doubles réponses et les identités périmées ou étrangères.
Une annulation invalide également une confirmation déjà en attente.

L'unique point de consommation reste `update` : le timeout natif a priorité sur une confirmation
tardive, puis la nouvelle observation de position doit appartenir au support Ground d'arrivée.
« L'hôte dit réussi » ne signifie donc ni « téléporter l'agent », ni « ignorer le corridor ».
Le temps utilisé est celui des updates valides, pas une horloge murale ; un hôte qui suspend les
updates suspend aussi cette horloge. La physique et les touches restent la responsabilité du jeu.

L'acquittement utilise une recherche moyenne O(1), sans copie de géométrie ni fitting. Le mode
externe n'alloue aucun handler ; il conserve un état par exécution comme le mode callback.
Un poll copie les métadonnées de transition, donc O(G) si celle-ci contient G points guides.
La capacité de registration borne les actions simultanément actives ; les états terminaux du
système bas niveau exigent `release`, que le service effectue automatiquement. Cette capacité
ne remplace pas le budget mémoire global restant à implémenter.

Ce lot prépare le contrat C++/Engine, transporté depuis le lot 1.23 ci-dessous. Son branchement aux
vraies touches Minecraft reste ouvert. Les régressions simulent des observations et ne constituent pas une
validation en jeu ; aucune accélération mesurée n'est revendiquée pour cette évolution de contrat.

Validation : **52/52 tests natifs**, régressions du service et de l'Engine pour les réponses en
double, la mauvaise requête/le mauvais agent, l'agent détruit, l'expiration prioritaire, l'annulation
et les deux links consécutifs avec admission d'atterrissage. Memcheck : zéro erreur, zéro fuite.
Les trois unités de production modifiées passent Clang 22 ; le build MSVC et les suites Java
contre les bibliothèques natives Linux/Windows passent. Configuration générée, audit numérique,
contrats Java, format Java et Javadoc passent. Les scénarios Minecraft en jeu restent non validés.
Preuves : `build/external-actions-tests-final.log`, `build/external-actions-valgrind.log`,
`build/external-actions-tidy-final.log`, `build/external-actions-windows-build.log`,
`build/external-actions-java-native.log`, `build/external-actions-java-windows.log`,
`build/external-actions-java-quality.log`, `build/external-actions-config-check.log`,
`build/external-actions-numeric-audit.log`.

#### ABI 1.23 : demandes d'actions complètes jusqu'à Java

Le natif capture maintenant atomiquement l'exécution active et les endpoints exacts des portions
du MotionPlan. Cela couvre les links locaux et les transitions entre providers : le client n'a pas
à deviner les endpoints d'une transition guidée. `NavigationPendingAction` est un snapshot, pas une
nouvelle machine d'état. Les registres action/domaine/transition restent distincts ; une registration
spécifique de transition prime sur son fallback d'action. Les identités C sont scoped à l'Engine.

Le contrat C expose enregistrement, retrait, capture possédée, métadonnées, copie paginée des guides,
destruction et acquittement. Les captures survivent à l'Engine, mais leurs confirmations périmées
sont refusées. Les checks de version/taille, plages sans overflow et sorties nulles sur échec
suivent les autres contrats ABI. Le préfixe court de `BtsMotionPlanActionInfo` reste utilisable.
Son encodeur est partagé entre les départs de plan et les actions actives, sans divergence de format.

Côté Java, `engine.actions().register(target, identity, policy)` configure l'exécution externe.
`agent.pendingAction()` retourne un snapshot entièrement Java et détruit sa capture C temporaire,
même en cas d'erreur de décodage. Les guides sont transférés en bloc, sans un downcall par point.
`agent.completeAction(request, outcome)` garde les identités natives et refuse aussi une demande
appartenant à un autre objet agent/Engine Java. Le codec d'enveloppe est commun à MotionPlan et aux
demandes actives ; aucun lissage, timer de navigation ou décision d'atterrissage n'est ajouté à Java.

L'hôte doit reconnaître une demande répétée par son `executionId`, et ne démarrer son action physique
qu'une fois. Il acquitte uniquement après avoir observé la réussite ou l'échec physique, jamais
immédiatement à la capture. L'update suivante apporte l'état récent utilisé par le natif. L'actuation
Minecraft doit employer les touches du jeu ; les déplacements instantanés des tests sont des
observations simulées, pas une implémentation proposée pour le jeu.

Coût : capture O(G) pour G guides et métadonnées, copie paginée O(nombre de points demandés),
acquittement moyen O(1). Aucune géométrie de corridor ni courbe n'est dupliquée par cette interface.
L'appelant C possède la durée de vie de ses captures et doit les détruire ; ce contrat ne remplace
pas le ledger mémoire global restant. Ce lot ne revendique ni gain mesuré de vitesse ni parité
Mercuna, et ne termine pas la migration du suivi Minecraft.

Validation du lot : **52/52 tests natifs**, Memcheck sans erreur ni fuite, signatures et layouts
C/Java vérifiés, suites Java contre les bibliothèques Linux et Windows, contrats/format/Javadoc
Java verts. Les scénarios couvrent les deux links Ground successifs, les transitions guidées,
la priorité d'une registration de transition sur son fallback, les captures conservées après
destruction de l'Engine, les doubles confirmations, les mauvaises requêtes et l'appartenance
Java à un autre agent/Engine. Les six unités natives modifiées passent Clang 22.
Minecraft : tests navigation et compilation Fabric verts ; aucune validation en jeu dans ce lot.
Preuves : `build/action-abi-tests-final.log`, `build/action-abi-valgrind.log`,
`build/action-abi-tidy-release.log`, `build/action-abi-java-native-release.log`,
`build/action-abi-java-windows.log`, `build/action-abi-java-quality-release.log`,
`build/action-abi-windows-build.log`, `build/action-abi-windows-layout.log`,
`build/action-abi-minecraft-check.log`.

Les huit sources d'outils du manifeste
`tools/profiling/analysis-tools.lock` sont présentes dans `tools/profiling/.cache/sources`.
Clang-tidy, perf, Valgrind, heaptrack et Hotspot ont été localisés dans WSL. La récupération des
sources de Tracy, Bloaty, Samply, IWYU et Google Benchmark ne vaut pas validation de leur compilation,
de leur intégration ni de leur utilisation effective. Le passage à une stratégie optimisée reste
conditionné aux preuves fonctionnelles et aux mesures décrites plus haut.


### Migration physique en cours — World, 5 septembre 2026

Premier lot : les 20 fichiers de géométrie d'entrée et de primitives spatiales sont déplacés dans
`world/geometry` et `world/spatial`, symétriquement dans les headers publics, privés et les sources.
Les consommateurs C++, tests, benchmark Engine et laboratoire utilisent les nouveaux includes ;
aucun header de compatibilité n'est ajouté. Les algorithmes, identités C++ et contrats C/Java ne
changent pas. Il s'agit d'une migration de propriété physique, pas d'une optimisation mesurée.

Le registre CMake déclare désormais des chemins de packages complets. Son validateur résout le
propriétaire par ancêtre déclaré, contrôle les nouvelles racines et vérifie aussi les includes entre
guillemets. Des configurations de régression isolées prouvent le rejet d'un package inconnu, d'une
mauvaise cible de compilation, d'une dépendance inverse et d'une fuite de header privé, avec et sans
guillemets. Les headers parapluies publics sont des exceptions nommées, pas une exemption générale.
Le reste de la migration vers cinq pipelines et le budget mémoire global restent ouverts.

Validation de ce lot : suites natives complète 53/53 et minimale 49/49 ; DLL Windows reconstruite ;
suite Java 25 et deux tests d'intégration Minecraft réussis ; consommateur C++ du SDK installé
compilé et exécuté sans headers internes. La variante minimale a révélé des helpers Engine/ABI
Ground compilés à tort sans ce backend : ils sont maintenant conditionnés avec leurs consommateurs.
Les tests ABI à allocations courtes partagent une copie de préfixe bornée, sans agrandir les
allocations testées. Memcheck ne relève aucune erreur ni fuite sur ces trois tests.

Preuves locales : `build/world-package-final-tests.log`, `build/world-package-minimal-tests.log`,
`build/world-package-java.log`, `build/world-package-consumer.log` et
`build/world-package-minecraft-final.log`. Ce dernier confirme également que la modification du
contenu de la DLL, au même chemin, invalide maintenant le résultat Gradle du test natif.
Clang vérifie les unités déplacées et les variantes avec/sans Ground ; les tests ABI ont une
suppression locale documentée pour la copie C standard, dont les tailles source/destination sont
contrôlées. Cette validation ciblée ne constitue ni un audit Clang de tout le dépôt ni une preuve
de gain de performances.

### Plafond de cache partagé — 6 septembre 2026

Le réglage existant `runtime.engine.maximumCachedPathBytes` borne maintenant la somme des payloads
de chemins retenus par toutes les régions d'un même Engine. Sa valeur par défaut reste 8 Mio ;
zéro désactive la rétention. Le nombre maximal d'entrées reste régional. Cette modification de
sémantique est répercutée dans le schéma, C++, C et Java sans changer la disposition de l'ABI.

Hypothèse adoptée : le streaming ne doit pas multiplier implicitement le plafond de cache par le
nombre de régions. Un compteur partagé et une liste des providers non vides sont protégés par le
même verrou que les caches. Chaque accès promeut son provider ; sous pression, on retire l'entrée
la plus ancienne du provider le moins récemment utilisé. Il s'agit d'un LRU par groupe, **pas**
d'un LRU global exact des entrées. Recherche O(entrées locales), promotion O(1), éviction O(entrées
retirées). Le calcul du chemin reste hors verrou ; les copies de résultats sont encore sous verrou.
Une région invalidée ou détruite restitue sa charge. Deux Engines ont des enveloppes indépendantes.
L'échec d'allocation d'une admission facultative ne supprime pas le résultat déjà calculé.

Invariant : somme des charges retenues <= plafond, y compris lors d'admissions concurrentes.
Les capacités des buffers et les snapshots de corridor sont comptés conservativement ; le partage
de certains snapshots peut donc être surcompté. **Ce n'est toujours pas un budget mémoire global** :
navmeshes/providers, métadonnées de l'allocateur, copie temporaire d'admission, jobs et plans appartenant
aux appelants ne sont pas inclus. Les résultats évincés restent disponibles chez leurs propriétaires.

Mesure reproductible dans `managed-cache` : 16 providers, un chemin identique demandé à chacun,
plafond de deux entrées équivalentes. Anciennes enveloppes indépendantes : **17 152 octets** ;
enveloppe partagée : **2 144 octets**, soit **−87,5 % de payload retenu sur cette scène synthétique**.
Les chemins vérifiés ne changent pas. Ce n'est ni une réduction de RSS mesurée ni un gain de vitesse :
la contrepartie est davantage de misses sur les régions évincées et un verrou de cache commun.

Validation : 53/53 tests natifs, 30 passages consécutifs du test concurrent, tests de suppression
de régions et d'isolation entre Engines, suites Java 25 Linux et Windows/MSVC contre l'ABI réelle
avec 16 régions Volume. Les deux tests d'intégration Minecraft passent contre la DLL reconstruite ;
ils simulent les observations du joueur et ne certifient pas la fluidité en jeu.
Memcheck ne relève aucune erreur ni fuite sur le cache et sur le cycle de vie Engine. Clang 22
passe sur les quatre unités modifiées contrôlées. Helgrind reste **non vert** : ses cinq contextes
signalés concernent les accès internes de `std::barrier` dans le harnais ; ce résultat n'est pas
présenté comme une certification d'absence de races. Aucune suppression ajoutée au kernel.

Preuves locales : `build/shared-cache-tests-final.log`, `build/shared-cache-repeat.log`,
`build/shared-cache-memcheck.log`, `build/shared-cache-engine-memcheck.log`,
`build/shared-cache-helgrind.log`, `build/shared-cache-lint.log`, `build/shared-cache-java.log`,
`build/shared-cache-java-windows.log`, `build/shared-cache-windows.log` et
`build/shared-cache-minecraft.log`.
Le générateur de configuration conserve également les fichiers et dates inchangés : une correction
de description ne doit plus déclencher une reconstruction de tous les consommateurs des constantes.

### Continuité Ground entre snapshots — 6 septembre 2026

Défaut reproduit : le contrôleur ralentissait à chaque fin de segment et le service rendait une
commande vide pendant son changement de segment. Une frontière de stockage devenait donc un arrêt,
même sans action physique. `provider-link-motion` échoue avant correction sur la continuité de la
vitesse, le look-ahead traversant la frontière et l'arrivée finale (`continuous-seam-before.log`).

Décision : `MotionPlan::buildRoute` essaie une seule union par séquence maximale de vues Ground
contiguës, d'un même provider et sans action. Si le lissage de l'union est certifié, cette séquence
devient un segment continu ; sinon les segments locaux et leurs preuves de support sont conservés.
Les transitions physiques et les frontières entre providers restent explicites. Aucun nouveau
contrôleur Java et aucune modification directe de la position/vitesse Minecraft ne sont ajoutés.

Stratégie géométrique, documentée dans `GroundTrajectoryConstraint` :

- les arêtes 3D exactement partagées établissent les voisinages ; les recouvrements entre sources
  doivent être coplanaires avec intersection d'aire positive ou arête commune de longueur positive ;
- les tests d'axes séparateurs et le clipping par demi-plans identifient ces recouvrements ; seules
  les portions d'arêtes intérieures sont retirées, après union de leurs intervalles en double ;
- les intervalles retirés sont arrondis vers l'intérieur : on préfère conserver trop de mur que
  supprimer une bordure. Pas d'epsilon pour raccorder un vide ou deux étages ;
- la couverture d'une corde suit le graphe de voisinage réel, puis contrôle la distance aux
  frontières restantes et la marge verticale tenant compte des pentes ;
- les triangles identiques entre sources sont dédupliqués, pas ceux répétés dans une source
  malformée. Les snapshots originaux restent détenus séparément, même après destruction de l'Engine.

Ce sont des calculs géométriques en double, pas une preuve formelle de robustesse numérique pour
toutes les coordonnées flottantes. Les bandes de recouvrement partielles des tuiles réelles sont
couvertes : leur raccordement n'exige pas une égalité des contours externes.

Budget : la somme des triangles d'entrée consomme `maximumCorridorTriangles` avant déduplication.
Les examens de paires sont plafonnés à trois fois cette limite. Avec T triangles, C examens et
P paires acceptées, construction O(T log T + C + P log P), stockage O(T+P), corde O(T+P).
L'épuisement refuse l'union facultative, jamais le chemin initial ; sa mémoire est relâchée avant
de construire les segments de repli. Une seule tentative évite des ajustements répétés sur chaque
suffixe. Ce lot améliore la continuité, **pas un gain de vitesse chiffré**.

Régressions : jonctions exactes et en T, bandes entières et partielles, ordre inversé des sources,
coins seuls, petits vides, étages proches, budget épuisé, sources dupliquées et actions distinctes.
Les 18 routes du test Ground streamé demandent un segment certifié, dans les deux sens, sur les axes
X/Y et des étages superposés. Java exerce le véritable Engine streamé avec les réglages Ground par
défaut, un look-ahead franchissant la tuile et un plan conservé après destruction de l'Engine.

Validation finale : 53/53 tests natifs ; suites Java 25 Linux et Windows/MSVC ; 2/2 tests Minecraft
contre la DLL reconstruite, sans tests ignorés. Memcheck : zéro erreur et zéro octet retenu à la
sortie des tests `ground-trajectory`, `provider-link-motion` et `ground-streaming`. Clang 22 passe
sur les cinq unités modifiées ; cela ne remplace pas un audit lint complet du dépôt.
Preuves locales : `build/continuous-seam-verified-tests.log`, `build/continuous-seam-verified-lint.log`,
`build/continuous-seam-memcheck-{ground,motion,streaming}.log`, `build/continuous-seam-java.log`,
`build/continuous-seam-java-windows.log` et `build/continuous-seam-minecraft.log`.

Limites ouvertes : unions non certifiables (notamment certains raccords non coplanaires), frontières
inter-providers et repli discret peuvent encore produire une rupture. La fluidité réelle du joueur
et de la caméra n'est pas démontrée par les observations simulées des tests. Les trajectoires
Surface/Volume, la migration restante et le budget mémoire global restent à traiter. Disposition
C ABI inchangée ; Java expose le plan et toutes ses sources sans réimplémenter le kernel.

### Migration physique Motion — 6 septembre 2026

Les trajectoires et le suivi ne sont plus rangés dans le moteur de recherche ; les contrôleurs,
profils, actions et modèles physiques ne sont plus noyés dans le lifecycle runtime. Les 45 fichiers
concernés (publics, privés et implémentations) vivent maintenant sous `motion/` : `trajectory`,
`following`, `control`, `agent`, `actions`, `models` et `avoidance`. `bts_motion` est un vrai module
compilé, dépendant des contrats inférieurs Foundation/World/Planning/Providers. Runtime, Engine et
les adaptateurs le consomment ; Planning et les providers ne peuvent pas remonter vers Motion.
L'avoidance garde ses deux cibles optionnelles, sous ce même package physique, sans devenir une
dépendance obligatoire du contrôleur.

Hypothèse adoptée : une responsabilité doit avoir le même propriétaire dans l'arborescence et dans
le graphe de compilation. Ce lot change les chemins et les propriétaires, pas les algorithmes, les
valeurs de configuration, le format ABI ou la logique Java. Aucun header de compatibilité n'est
ajouté ; les consommateurs C++ utilisent directement les nouveaux chemins. Les notices du backend
avoidance sont conservées et leurs références de chemin mises à jour.

Le validateur interdit également de réintroduire les anciens chemins de mouvement sous les parents
`navigation/pathfinding` et `navigation/runtime` encore existants. Les tests d'architecture exercent
ce rejet et une dépendance ascendante interdite vers Motion. Le consommateur installé World est
étendu en un seul `native/tests/cmake/sdk_consumer` : World, contrôleur, plan, actions, modèles et,
si activée, avoidance ; aucun include source/interne ajouté à ce projet externe.

Le garde-fou des constantes parcourt désormais toute l'API publique au lieu du seul ancien dossier
`navigation`. Les 40 entrées déplacées restent suivies. Les 17 candidats supplémentaires découverts
à la racine sont des initialisations d'en-têtes/version, de compteurs vides ou de descripteurs C/plugin,
pas de nouveaux réglages comportementaux. Les valeurs générées restent contrôlées par leur schéma.
Cette migration ne démontre aucun gain de performance ; elle rend les responsabilités vérifiables.
Le déplacement physique de Planning/Engine et des autres responsabilités restantes n'est pas terminé.

Validation : 53/53 tests natifs complets et 49/49 sans Ground/avoidance ; Clang 22 sur les 21 unités
de mouvement déplacées ; suites Java 25 Linux et Windows/MSVC ; 2/2 tests d'intégration Minecraft
sur la DLL reconstruite. Le même consommateur C++ externe compile et s'exécute contre les deux SDK
fraîchement installés, complet et minimal. La comparaison des 45 fichiers déplacés ne trouve aucun
changement hors includes et espaces de formatage. Les constantes restent identiques.
Preuves locales : `build/motion-package-tests-final.log`, `build/motion-package-minimal-tests.log`,
`build/motion-package-lint.log`, `build/motion-package-java.log`, `build/motion-package-java-windows.log`,
`build/motion-package-minecraft.log`, `build/motion-package-consumer.log` et
`build/motion-package-minimal-consumer.log`. Les erreurs de l'audit numérique du premier passage
ont conduit à étendre son périmètre, pas à retirer du baseline les politiques déplacées.

### Capture Ground bornée et partagée — 6 septembre 2026

**Décision : adopter.** Les niveaux créés par `buildGroundLod` retiennent désormais une seule
capture immuable. Pour L niveaux et T triangles, le payload source retenu passe de
`L * T * sizeof(Triangle)` à `T * sizeof(Triangle)` ; les navmeshes restent propres à chaque LOD.
Une synchronisation remplace la capture du seul niveau concerné. Les captures précédentes
restent vivantes tant qu'un autre niveau les utilise.

La politique existante `maximumInputTriangles` s'applique avant la partition, dès la capture.
Les triangles finis comptent même hors des bounds ; les non-finis sont ignorés comme auparavant
par le provider C++. L'ABI C conserve son rejet des triangles non-finis et refuse les comptes
trop grands **avant** conversion, sans inspecter leurs éléments. Les paramètres et pointeurs
sont validés d'abord. Un lot LOD applique la plus petite limite demandée avant publication.
Un refus de capture ne remplace pas une région existante.

Coût : deux passages O(T) sur une source contiguë, un passage sur un provider à callbacks,
O(min(T, budget)) éléments temporaires. Le callback ne permet pas d'interrompre son producteur :
le temps d'énumération côté hôte n'est donc pas plafonné. Ce changement ne constitue pas un
budget mémoire global et ne plafonne ni RSS, ni scratch de build, ni buffers Java/C appelants.

Scène `engine_ground_memory_tests` : huit LOD d'un sol de 32 × 32 cellules, 2 048 triangles,
72 polygones cumulés avant/après (kernel de référence `2fe951b`). Le payload source retenu passe de 589 824 à 73 728 octets
(−87,5 %). Massif mesure un pic de heap de 4 883 335 puis 4 565 556 octets (−6,51 %).
Les petits cas de validation ajoutés après la baseline s'exécutent après suppression des huit
LOD ; cette mesure reste une observation de cette scène, pas un seuil CI ni un gain de latence.
Les logs/profils locaux portent le préfixe `build/engine-geometry-`.

Régressions : captures contiguës et callbacks, non-finis, paramètres invalides avant capture,
refus de synchronisation sans perte du provider existant, refus du lot LOD avant publication,
retrait indépendant des niveaux, dépassement et pointeur nul dans l'ABI C. Le partage physique
est établi par l'ownership du code et le profil mémoire ; le test fonctionnel ne compte pas
les allocations internes. Le budget global de toutes les représentations reste à réaliser.

Validation du lot : 54 tests natifs complets, 49 sans Ground/avoidance, bindings Java 25 Linux
et Windows, deux tests d'intégration Minecraft sans skip, Memcheck Ground/C sans erreur ni fuite.
Le linter strict des fichiers modifiés passe après ajout des dépendances directes manquantes.
Ces contrôles ne constituent pas un test de fluidité en jeu. Le pic Massif est bien situé dans
la construction LOD avant/après ; son plus gros poste restant est la réserve anticipée des
candidats de traversal, à traiter séparément sans modifier leur sélection.

### Stockage des liens proportionnel au résultat — 6 septembre 2026

**Décision : adopter pour la mémoire ; aucun gain CPU revendiqué.** Le profil Massif du lot
précédent montrait une réserve de 65 536 candidats même sur un sol sans saut. Les six tableaux
coordonnés (extrémités, rayon, flags, aire, direction, identifiant) consommaient 36 octets par
slot : 2 359 296 octets réservés sans résultat utile. La génération augmente maintenant leur
capacité géométriquement, uniquement lorsqu'un candidat entre dans le réservoir, sans demander
plus que sa limite. Aucun rayon, test de collision, hash ou choix de remplacement ne change.
Pour n candidats retenus : O(n) stockage, O(1) insertion amortie, O(log n) agrandissements ; zéro
tableau de liens pour n=0. Les anciennes allocations peuvent coexister brièvement avec les
nouvelles pendant un agrandissement : ce n'est pas un plafond global d'allocateur.

La sélection connaît déjà sa taille finale après projection, regroupement et tri. Son buffer
de sortie est donc réservé exactement à cette taille, après ces étapes, au lieu de réserver
`maximumGeneratedLinks` dès l'entrée. Les diagnostics de rejet restent disponibles.

Preuves sur le kernel de référence `22b60d2` et le patch de ce lot :

- test mémoire ajouté puis exécuté avant correction : échec attendu sur les capacités ;
- 25 cas (plat, marche, trou, escaliers, plafond bas × limites 0/1/3/17/65 536), comparaisons
  avant/après identiques de l'empreinte de **tous** les tableaux de candidats ;
- contrôle CI des capacités de chacun des six tableaux, répétabilité et sortie vide ;
- 55/55 tests natifs, 54/54 scénarios Ground ; Memcheck du nouveau test sans erreur ni fuite ;
- scène huit LOD, 2 048 triangles : pic heap Massif **4 565 556 → 2 206 260 octets (−51,68 %)**,
  avec les mêmes 72 polygones cumulés. Ce résultat n'est ni du RSS ni un plafond général.

Flamegraphs CPU, cinq répétitions chacun, dans `build/profiling/runs/` :
`20260906T013433Z-22b60d22d896` avant et `20260906T013928Z-22b60d22d896` après (patch non
committé lors de la mesure). Les sorties non temporelles sont identiques : 294 liens sur le
slalom, 2 003 sur le stress, 94 sur les 250 000 triangles, chemin de 771 points et checksum
9 030 000. Médianes de build sous profiler : slalom 25,52 → 24,94 ms, stress 53,65 → 54,34 ms,
250k 128,46 → 130,11 ms. Les plages se recouvrent ; cette série ne prouve pas une accélération.
La cible <20 ms reste non atteinte. Logs complémentaires : `build/traversal-memory-*`.
Le build MSVC, les bindings Java 25 Windows et les deux tests d'intégration Minecraft passent
également sur la DLL reconstruite. Aucun contrat ABI ou algorithme côté Java n'a été ajouté.

### Migration physique Planning et Engine — 6 septembre 2026

Les 81 fichiers des frontières existantes sont déplacés sans changer leurs algorithmes :

- `planning/core`, `planning/search`, `planning/queries`, `planning/dynamic`,
  `planning/post_processing`, `planning/semantic`, `planning/tactical` ;
- `engine/` pour la façade, sa configuration, son état privé, les builds Ground et les providers
  gérés. Le contrat compilé des requêtes rejoint `planning/queries`.

Les targets `bts_planning` et `bts_engine` possèdent ces arborescences. Leurs dépendances compilées
restent inchangées, sans nouvel accès ascendant. Le validateur refuse les anciens fichiers sous
`navigation/{engine,pathfinding,planning,semantic,tactical}` ; aucun forwarding header n'est
conservé. Tous les includes consommateurs, manifests, contrôles de documentation et références
du registre de valeurs sont migrés. La dette sémantique SEM-001 reste ouverte : déplacer son enum
ne le rend pas extensible.

Le consommateur SDK installé utilise maintenant directement le header Engine et crée/détruit
un agent, en plus de ses contrats World/Motion. Les fixtures négatives vérifient les anciens
emplacements et interdisent une dépendance World → Planning/Engine. Les signatures, namespaces
C++, layouts C et packages Java ne changent pas ; seuls les chemins d'include C++ changent.

Cette étape ne termine pas toute la migration des responsabilités : `navigation/runtime`,
les registres et l'observabilité doivent encore être distribués dans les pipelines propriétaires,
et les dépendances actuelles providers → planning ne prouvent pas encore le flux cible strict.
Les snapshots, régions et policies conservent leurs propriétaires runtime actuels ; aucun coût
mémoire ou gain CPU n'est revendiqué pour ce déplacement physique.

Validation : 55/55 tests natifs complets, 49/49 minimaux, consommateurs des SDK installés complet
et minimal, build MSVC, Java 25 Linux/Windows et deux tests Minecraft sans skip. Le linter strict
a analysé les 40 unités C++ déplacées : quatre implémentations de recherche incluent désormais
leur déclaration commune, et six annotations de complétude d'interface restent attachées à leur
include après tri. Aucun warning utilisateur ne reste dans ce lot. Le registre conserve ses
109 entrées numériques, avec neuf chemins déplacés et aucun nouveau défaut accepté.
Logs de preuve : `build/planning-engine-*`. La comparaison des fichiers déplacés avant/après,
hors includes et espaces, a confirmé l'absence de changement algorithmique avant ces correctifs
d'include. Cette validation ne clôture ni SEM-001 ni le budget mémoire global.

### MotionPlan Volume raccordé à l'Engine — 6 septembre 2026

Le provider Volume fournit désormais une contrainte géométrique possédée par le plan, capturée sur
un snapshot COW dont l'identité et la révision doivent correspondre à la route. Le décorateur de
cache transmet ce contrat ; le service l'utilise pour préparer les courbes avant publication.
Le contrat géométrique commun appartient à `world/geometry`, sans dépendance provider → Motion.
Surface peut fournir le même contrat, mais son oracle natif reste à implémenter : aucun statut
continu n'est inventé en son absence. Les actions et transitions restent des segments distincts.

Le contrôle Volume utilise la distance exacte aux boîtes de voxels occupés et aux limites du volume.
Cette distance est 1-Lipschitz : avancer de moins de `distance - rayon` prouve le dégagement de tout
le segment balayé. La demi-marge conserve une réserve numérique ; le budget de requête spatiale
borne les itérations, avec rejet conservateur à épuisement. Cela évite de confondre dégagement au
centre d'un voxel et dégagement à la position réelle. Mémoire auxiliaire O(1), hors snapshot/cache
de distance conservés ; aucune nouvelle reconstruction ni recherche de chemin dans ce contrôle.

Volume utilise le rayon physique demandé plus la marge de fitting. Ground conserve sa marge
supplémentaire, son gabarit étant déjà intégré au mesh. Look-ahead et admission d'atterrissage
utilisent ce même rayon. Les atterrissages Ground de rayon supplémentaire nul restent autorisés
sur les bords appartenant au corridor. L'ABI 1.24/Java ajoute `CERTIFIED_PROVIDER`, sans changement
de layout ; les getters existants exposent courbe, domaine, identité, révision et résultat du fitter.

Les régressions `volume-motion` couvrent coins, limites, rayon physique, mauvais domaine, révisions
contradictoires/périmées, mutation COW et destruction des propriétaires. Le benchmark Engine exige
désormais dix plans Volume continus, et non dix seules routes discrètes. Pas de gain CPU revendiqué
pour ce travail supplémentaire de certification ; le suivi Surface, la preuve en jeu et le budget
mémoire global restent ouverts.

Validation du lot Volume : **56/56 tests natifs complets**, **50/50 minimaux**, Java 25 Linux et
Windows contre les bibliothèques réelles, build MSVC et deux intégrations Minecraft sans skip.
Clang strict passe sur les sept unités de production touchées et le benchmark ; Memcheck du
scénario Volume retourne zéro erreur et zéro octet conservé en sortie. Baseline numérique :
109 entrées inchangées. Logs : `build/volume-motion-*`.

Mesure de contrôle, pas optimisation revendiquée : le benchmark Engine lié au kernel minimal
Release (GCC 13, pilote compilé `-O3`) produit dix courbes certifiées sur 37 unités de volume libre
en 3,77–4,39 ms/navigation selon cinq exécutions, médiane des moyennes 4,24 ms. Capture, recherche
et préparation MotionPlan sont incluses ; le build initial est mesuré séparément. Les cinq runs
conservent `svo_certified_queries=10` et `svo_route_checksum=30`. Ce cas ne mesure ni des millions
de triangles, ni une scène dense, ni la fluidité réelle ; il ne prouve pas l'objectif global <20 ms.

### Séquence produit

1. Corriger le raccordement Ground streamé encore divergent du build monolithique.
2. Introduire `TrajectoryConstraint` et valider les courbes Ground contre leur corridor.
3. Créer `MotionPlan` avec spans continus et transitions explicites, puis l'exposer en C++/C ABI/Java.
4. Faire posséder automatiquement le plan par Engine et supprimer le lissage générique de Minecraft.
5. Ajouter progression en longueur d'arc, look-ahead temporel et validation d'atterrissage.
6. Implémenter le corridor-ribbon et les vues sémantiques de debug.
7. Migrer physiquement les modules vers les cinq packages, une frontière et un commit à la fois.
8. Reprendre les flamegraphs et optimiser chaque pipeline jusqu'aux budgets mesurés.

### Reconstruction Surface sur son support — 6 septembre 2026

L'ancien trajet `départ → centres des triangles → arrivée` coupait les plis en espace libre et
laissait `Path.length` à zéro. Le provider reconstruit désormais le chemin dans le corridor choisi :
triangles dépliés par isométrie autour de leurs arêtes communes, funnel dans ce plan, puis remontée
en 3D de **chaque** franchissement de portail. Deux croisements successifs sont dans un même triangle
convexe : leur segment reste sur ce support. La proximité seule ne permet pas d'effacer un pli.
Les sommets soudés utilisent une position canonique commune, et l'ordre des voisins/ex aequo de
recherche est stable. Les arêtes stockent leur indice local, pas deux nouvelles positions 3D.

Cette reconstruction est intrinsèque au provider, pas un lissage Java ou un raccourci 3D générique.
Elle améliore la route **dans la bande choisie** ; la sélection A* par centres ne prouve toujours pas
le plus court chemin géodésique global. Le gabarit positif et le MotionPlan continu Surface restent
ouverts : les triangles capturés sont une preuve de support, pas un certificat de collision du corps.

La route possède un snapshot immuable de ses seules cellules sélectionnées, accessible par les
getters de corridors C/Java existants, sans nouveau layout ABI. Mémoire de sortie O(corridor) ; la
recherche conserve O(patches + arêtes) de scratch. Les reprises du funnel ont un plafond de travail
indépendant réutilisant `maximumExpandedNodes`. Annulation/deadline couvrent aussi reconstruction,
remontée et capture ; un échec ne publie pas une route tronquée.

Régressions : sol-mur-plafond (longueur intrinsèque `sqrt(26)`), changement rigide d'axes, virage
concave dans les deux sens, pli inférieur à l'ancien seuil de dédoublonnage, soudure et captures
survivant aux changements/destructions du provider. Le test Java traverse l'Engine et l'ABI réelle.
Le benchmark Surface vérifie désormais longueur et corridors conservés, pas seulement le succès :
50/50 requêtes sur 8 192 triangles, erreur maximale de longueur observée 0,0000611 unité. Aucun gain
CPU n'est revendiqué à partir de cette exécution Debug ni face à l'ancienne baseline Release.
Décision : adopter la reconstruction sur support ; ne pas annoncer le suivi Surface complet.

Validation : 56/56 tests natifs complets, 50/50 minimaux ; Java 25 Linux/Windows et deux tests
d'intégration Minecraft sans skip. Clang strict passe les six unités Surface/benchmark modifiées ;
Memcheck retourne zéro erreur et zéro octet retenu en sortie. Logs : `build/surface-corridor-*`.
Le lanceur de benchmarks sauvegardés réutilise maintenant le même validateur que CTest : l'ancien
contrôle de seules clés ne savait ni lire ni faire respecter les seuils `<=`, `>=` et `==`.

### Enveloppe locale du fitter commun — 6 septembre 2026

Une droite de rayon 0,01 dans une bande de demi-largeur 0,02 était rejetée si la déviation maximale
configurée valait 0,25 : le fitter ajoutait ce maximum à chaque contrôle, même avec une courbe droite.
La régression a échoué avant correction (`build/curve-envelope-before-test.log`). Chaque subdivision
utilise maintenant la distance maximale de ses contrôles Bézier au segment. Une capsule étant convexe,
contenir ces contrôles contient leur enveloppe convexe et donc toute la portion cubique, y compris les
excursions opposées d'un S. Le rayon physique/inset reste ajouté ; l'inflation positive est arrondie
vers l'extérieur. Le plafond de déviation reste un critère de subdivision, pas une marge imposée.

Le contrôle intervient directement à la feuille de subdivision : pas de stockage supplémentaire par
échantillon ni de seconde passe de collision. Rejet, budget d'échantillons et contrôle de révision
restent explicites ; aucune courbe partiellement validée n'est publiée. Les tests opposent droite
étroite, corps trop large, S avec deux tolérances, corridor Ground déjà érodé et inset demandé trop grand.

L'évaluation Hermite et ses dérivées sont exprimées avec `fin - début`, en coordonnées locales.
C'est la même expression algébrique, sans annulation de deux grands termes mondiaux : un axe constant
reste constant. Le test de translation à un million d'unités reproduisait des oscillations avant cette
réécriture, puis vérifie 1 001 positions/tangentes. Ce n'est pas une preuve que tout jitter Minecraft
venait de là, ni une certification générale de précision absolue aux limites des flottants.

Ce correctif bénéficie au fitter Ground/Volume existant. Il ne fournit pas encore le gabarit/oracle
Surface orienté et ne ferme ni le suivi Surface ni le budget mémoire global. Pas de changement ABI.

Validation : 56/56 tests natifs, 50/50 minimaux, Java Linux/Windows, Minecraft 2/2 sans skip,
clang-tidy strict et Memcheck (zéro erreur, zéro octet retenu en sortie). Le benchmark conserve
1 455 échantillons moyens, checksum 200808, 20 plans Ground certifiés et 9 832 octets de corridor.
Les deux mesures Debug non isolées donnent respectivement 16,41 s puis 15,73 s pour 100 constructions
Volume, mais 34,93 puis 36,64 ms/plan Ground : elles ne prouvent pas un gain CPU. C'est un correctif
de qualité, pas une optimisation chronométrée revendiquée. Preuves : `build/curve-envelope-*`.

### Budget partagé des données retenues — 6 septembre 2026

Le cache de requêtes et les captures sources Ground de l'Engine utilisent maintenant le même
registre d'admission `RetainedMemoryBudget`. Une réservation déplaçable suit le propriétaire du
stockage et n'est libérée qu'après ses buffers. Les alias d'une capture entre plusieurs LOD ne
multiplient pas sa charge. Les réservations distinctes sont utilisables concurremment ; leurs
compteurs atomiques évitent le dépassement par addition concurrente ou débordement arithmétique.
La croissance échouée laisse la réservation existante intacte. Une admission est O(1) hors
contention ; récupérer du cache est O(nombre d'entrées évincées).

`runtime.engine.maximumRetainedBytes` vaut par défaut 512 Mio. Le plafond plus spécifique
`maximumCachedPathBytes` reste applicable au cache. Sous pression, les entrées facultatives sont
évincées avant de refuser une capture. Les sources encore utilisées sont épinglées : remplacer
une région exige de pouvoir conserver l'ancien et le nouveau snapshot jusqu'à publication.
Un refus conserve la région précédente et expose `budgetExceeded`, avec une cause explicite.
Zéro interdit les captures Ground retenues et la mise en cache, sans interdire les providers
qui ne passent pas par ces stockages. Aucun algorithme n'est recopié dans les bindings.

L'ABI 1.25 ajoute `maximum_retained_bytes` et `retained_payload_bytes` en fin des structures C.
Les préfixes historiques restent bornés par `struct_size`. Java expose le réglage et la mesure ;
`withMaximumRetainedBytes` permet de changer le plafond sans recopier toute la configuration.
Le compteur inclut les captures en cours, pas seulement les régions publiées ; ce n'est pas un
snapshot transactionnel de toutes les autres statistiques sous concurrence.

**Limite non résolue :** ce budget ne couvre pas les navmeshes, les jobs, les MotionPlans,
les allocations temporaires de construction/réallocation, la conversion FFI, les résultats
appartenant aux appelants ni les métadonnées de l'allocateur. Ce n'est ni un plafond RSS ni
la fermeture du chantier mémoire global. L'admission concerne le payload retenu, pas le pic
transitoire de toutes les allocations. Aucun gain CPU n'est revendiqué pour ce lot.

Les régressions couvrent les réservations concurrentes et transférées, la libération du dernier
alias LOD, la compétition entre régions, le remplacement refusé sans perte de l'ancien snapshot,
l'éviction du cache au profit d'un propriétaire épinglé et les contrats C/Java correspondants.
Les preuves de validation de ce lot sont conservées sous `build/retained-budget-*`.

Validation : 56/56 tests natifs complets, 50/50 minimaux, suites Java Linux/Windows et deux
intégrations Minecraft sans skip ; lint strict des six unités natives touchées. Memcheck donne
zéro erreur et zéro octet conservé en sortie pour les scénarios cache et captures Ground.
La scène conserve ses huit LOD, 2 048 triangles et checksum de 72 polygones ; les 73 728 octets
de triangles sources ne sont stockés qu'une fois. Le scénario cache de 16 régions conserve
les chemins calculés sous pression (2 192 octets retenus avec le plafond de deux entrées).
Ces chiffres vérifient le contrat de rétention ; ils ne mesurent pas le pic mémoire du build.

### Migration physique de l'orchestration Engine — 6 septembre 2026

Les 67 fichiers de runtime, événements, diagnostics, registres et plugins quittent leurs anciens
répertoires `navigation/*`. Ils rejoignent les sous-packages `engine/session`, `agents`, `routing`,
`scheduling`, `world`, `streaming`, `persistence`, `events`, `diagnostics`, `registry` et `plugins`.
`engine/world` possède la publication des données navigables et les snapshots de requête ; il ne
remplace pas `world/geometry`, propriétaire de la géométrie brute. La compilation conserve ses
sous-modules runtime/registry/plugins/observability/façade et son graphe acyclique. Les algorithmes,
types publics et formats C/Java ne sont pas modifiés par ce déplacement.

Le contrôle de dépendances résout le propriétaire le plus proche pour les sous-packages imbriqués.
Le fait de vivre dans `engine/` ne donne donc pas aux registres ou au runtime les dépendances de la
façade. Les tests exercent une imbrication permise et une dépendance ascendante interdite.
Les anciens chemins sont refusés, et les deux derniers headers de redirection sont supprimés :
observateur directement dans `planning/core`, compilation des registres dans `engine/registry`.
Le marqueur de compatibilité ne permet plus de contourner les frontières ; un test négatif le
vérifie. Les exemples, includes, manifestes et baseline numérique suivent les propriétaires.

Cette étape ne certifie ni les trajectoires Surface à gabarit positif, ni la fluidité en jeu,
ni le plafond mémoire global. Elle retire la dette de classement de ces modules, sans nouvelle
abstraction d'exécution ni gain CPU annoncé. Preuves de validation : `build/engine-packages-*`.

Validation : 56/56 tests natifs complets, 50/50 minimaux, 34 unités de production au lint strict,
Java Linux/Windows, build MSVC et Minecraft 2/2 sans skip. Les 109 entrées de la baseline numérique
gardent leurs valeurs ; seuls les chemins et leur ordre changent. Un SDK minimal installé dans un
préfixe neuf compile et exécute les consommateurs C/C++ et leur plugin, sans chemin `internal`
ni anciens headers de redirection. La revue du déplacement ne montre aucun changement des corps
d'algorithmes : les différences C++ sont les includes et la suppression des redirections.

### Validation des requêtes Surface — 6 septembre 2026

La validation locale de Surface recopiait seulement une partie de `QueryOptions::valid()`.
Une régression a reproduit six politiques invalides acceptées (recherche, traversée, post-traitement,
vitesse, hiérarchie, cinématique), ainsi qu'un callback d'heuristique voxel ignoré. Surface appelle
désormais le contrat commun, sans maintenir sa propre copie des règles numériques ; les callbacks
voxel non applicables sont refusés explicitement. La validation reste O(1), sans allocation.
Les demandes de rayon positif gardent un refus explicite : ce correctif ne fournit ni gabarit
Surface, ni oracle de courbe, ni algorithmes voxel/cinématiques sur triangles. Aucun changement ABI
ou gain CPU annoncé. Reproduction et validations : `build/surface-policy-*`.

### Ground : ownership transactionnel et diagnostic de l'échec original

Deux défauts ont été reproduits par injection d'un échec d'allocation C++ après la création du
buffer navmesh sérialisé. Le builder perdait ce buffer si la création de son propriétaire levait
`std::bad_alloc`. Le streaming relançait ensuite une construction pour expliquer l'échec : une
panne transitoire pouvait donc être rapportée comme `status=success, message=none`.

Le buffer est désormais détenu par RAII avant toute allocation C++ suivante, puis transféré au
navmesh uniquement après son adoption réussie. Chaque résultat de tuile conserve le statut,
message ou exception de sa tentative réelle ; produire le diagnostic ne reconstruit rien.
L'ancienne génération reste navigable si le remplacement échoue. Les limites de triangles
remontent comme `budgetExceeded`, sans publication partielle. Le stockage du diagnostic est
O(nombre de tuiles + messages conservés), sans copie supplémentaire de géométrie.

La régression `ground-build-ownership` vérifie la libération du buffer, la conservation du chemin
et de la révision précédents, ainsi que le refus de budget. Sur son échec forcé, le diagnostic
effectuait 16 allocations permanentes Ground Query ; il n'en provoque plus de nouvelles et la
tentative reste à une seule allocation permanente. Ce compteur ne mesure ni un gain CPU normal
ni le pic mémoire. Ce lot n'étend pas le budget global aux navmeshes ou aux allocations scratch.

Validation : 57/57 tests natifs avec Ground, 50/50 sans Ground, régression d'allocation également
compilée et exécutée avec MSVC, bindings Java Linux/Windows et
deux tests d'intégration Minecraft (positions simulées, pas une validation de physique en jeu).
Memcheck : zéro erreur et zéro octet restant sur la régression injectée. L'option
`--soname-synonyms=somalloc=libstdc++.so*` conserve l'opérateur `new` du test ; sans cette option,
Valgrind le remplace et le test échoue car la panne n'est plus injectée. Clang vérifie les trois
unités de production modifiées ; la suppression locale documente seulement le transfert du
buffer déjà adopté. Reproductions et validations : `build/ground-ownership-*`.

### Admission partagée des générations Ground conservées

Le registre `RetainedMemoryBudget` est désormais un contrat Foundation commun, utilisé par les
caches Engine, les sources Ground et les générations de navmesh. Il ne dépend pas de l'Engine.
Une génération possède sa réservation jusqu'à la libération de ses buffers : un snapshot qui
garde un ancien provider vivant continue donc de consommer le budget, même après remplacement
ou retrait de sa région.

Les octets admis incluent le stockage du provider, les données sérialisées adoptées par le mesh,
les tables de tuiles, les deux pools de recherche, la file ouverte et la capacité des diagnostics
de liens rejetés. Le calcul est O(nombre de tuiles du mesh), sans copie ni allocation. Les
réservations concurrentes utilisent le même registre atomique. La construction privée précède
l'admission ; une admission refusée détruit le candidat et ne remplace pas la génération publiée.
Les builds directs, remplacements, tuiles et raffinements créés par l'Engine utilisent ce contrat.
Le statut `budgetExceeded` est conservé jusqu'au statut C/Java existant, sans changement de layout
ABI. Deux LODs partagent leur source, mais paient chacun leur propre représentation navigable.

Les tests `engine-ground-memory` couvrent le plafond exact, le remplacement refusé avec maintien
de l'ancienne génération, la durée de vie prolongée par un second propriétaire, le rollback d'un
lot LOD et le partage de source sans exemption des meshes. `JavaEngineCacheTest` vérifie aussi
l'admission d'un build direct et son statut de refus via l'ABI.

Limites restant ouvertes : l'admission n'est pas un plafond du pic de construction. Les graphes
de streaming, traces de requête, résultats, MotionPlans, tâches, buffers temporaires et métadonnées
d'allocateur ne sont pas encore comptés. Un provider externe enregistré directement conserve
sa propre politique mémoire. L'admission baked participe désormais à l'éviction des caches
facultatifs décrite ci-dessous, sans évincer les générations encore vivantes. Aucun gain CPU ou RSS
global n'est déduit de ce lot. Mesures et validations : `build/ground-retention-*`.

Validation de ce lot : 57/57 tests natifs complets, 50/50 sans Ground, Java Linux/Windows et
deux tests d'intégration Minecraft à positions simulées. Les cinq unités d'intégration et les
deux unités de comptage du kernel passent Clang en warnings-as-errors. Memcheck ne détecte ni
erreur ni octet restant sur `engine-ground-memory` et `ground-build-ownership`. La scène à
huit LODs/2 048 triangles conserve 72 polygones : 73 728 octets de triangles partagés et
747 704 octets admis au total sur Linux x64. La calibration plane à deux triangles retient
83 160 octets baked seuls et 83 288 octets avec sa capture Engine. Ce sont des octets de
payload suivi, pas des mesures RSS, et leurs valeurs dépendent de l'architecture/ABI C++.

### MotionPlan : réservations par propriétaire et priorité sur les caches facultatifs

Chaque propriétaire immutable de plan/segment conserve une réservation après sa préparation et
avant publication. Les copies de plan et les getters C/Java partagent cette réservation. Un segment
exporté garde son propre stockage admis après destruction du parent, sans immobiliser les autres
segments. Le comptage inclut les capacités privées des chemins, courbes, échantillons, tableaux
de segments/ranges/départs et guides d'action. Les tableaux de `Path` utilisent un calcul commun
à Planning, Motion et aux caches ; ce calcul ne copie pas leurs données.

L'admission de tous les segments est transactionnelle : si le plafond refuse un segment, les
réservations déjà obtenues et les buffers privés du plan entier sont libérés. Aucun plan partiel
n'est exécutable. L'Engine propage `budgetExceeded` par les requêtes synchrones/asynchrones et
l'ABI existante ; la valeur explicite 9 de MotionPlanStatus signifie un refus d'admission, jamais
une courbe certifiée. Java transporte ce statut sans dépendre de l'ordre de ses enums.

Les admissions obligatoires (sources, meshes, plans) peuvent maintenant libérer les caches
facultatifs les moins récemment utilisés. Le contrat Foundation sépare `tryReserve` atomique,
utilisable sous le verrou d'un cache, de `reserve` avec reclamation sur pression seulement.
Le registre Engine est référencé faiblement par la politique de reclamation : aucune boucle
d'ownership ne retient un Engine détruit. Les réservations obligatoires ne sont jamais évincées.
Le coût est O(segments + guides) pour le comptage et O(entrées évincées) en cas de pression.

Les tests `motion-route` vérifient les copies, le segment exporté et le rollback d'une admission
partielle. `navigation-engine` et `JavaEngineCacheTest` réservent deux entrées de cache plus un
plan calibré, puis traversent seize régions sans modifier les résultats ; les admissions de plans
doivent évincer le cache excédentaire. Un plafond nul rejette explicitement le plan d'une requête
Volume pourtant géométriquement valide, y compris via C/Java.

À la validation initiale de ce lot, les snapshots de corridor n'étaient pas encore comptés hors
cache ; leur admission partagée est traitée dans le lot suivant. Les implémentations des contraintes
retenues par un plan, la copie de route du service, les copies du suivi historique par trajectoire et les
allocations temporaires de fitting restent hors budget. Aucun plafond global RSS ni gain de temps
n'est revendiqué. Reproductions et validations : `build/motion-retention-*`.

Validation : reconstruction native cohérente puis 57/57 tests complets, 50/50 sans Ground,
bindings Java Linux/Windows et deux tests d'intégration Minecraft sans test ignoré (positions
simulées, pas un oracle de physique en jeu). Clang est vérifié sur les six unités modifiées ;
la correction de visibilité de la politique de reclamation est validée séparément dans
`motion-retention-reclamation-lint.log`. Memcheck : zéro erreur et zéro octet restant pour
`motion-route` et `navigation-engine`. Les premiers binaires intermédiaires mélangeaient les
layouts antérieur et nouveau du registre mémoire ; la trace GDB conserve cette cause et les
validations finales utilisent la reconstruction complète `motion-retention-clean-*`.

### Admission des corridors partagés

Les snapshots immuables conservent leur géométrie et leur adresse. Foundation fournit une admission
par identité : un registre faible rend des `shared_ptr` aliasés sur un propriétaire qui possède la
réservation et le snapshot original. Tous les chemins, vues et plans admis par un même Engine
partagent cette réservation. La dernière référence admise libère les octets et retire l'entrée du
registre, même après destruction du cache ou de l'Engine. Les références originales détenues par
un fournisseur externe ne sont pas une promesse de comptabilité du RSS de ce fournisseur.

Le coût est O(1) moyen par snapshot dans le registre et O(spans) pour l'admission d'un chemin,
sans copie des sommets/triangles. Le plafond global compte une fois les capacités du snapshot et
le payload fixe de son propriétaire/entrée ; les buckets et métadonnées d'allocateur restent exclus.
Le plafond propre au cache conserve son estimation conservatrice par entrée. Deux plafonds ne
doivent donc pas être confondus : `cacheRetainedBytes` n'est pas une composante à additionner
directement au compteur global dédupliqué.

Une requête avec cache désactivé doit également faire admettre son corridor avant retour. Un refus
produit `budgetExceeded`, sans chemin exécutable non compté. MotionPlan admet ses snapshots avant
fitting et conserve le rollback de l'ensemble des propriétaires privés en cas de refus. La
reclamation des caches ne s'exécute jamais sous le verrou du registre partagé.

Les régressions `managed-cache` couvrent huit admissions concurrentes à capacité exacte, les tailles
contradictoires, le débordement arithmétique, les vues survivantes, le nettoyage répété du registre,
le cache désactivé et l'éviction sous pression. `motion-route` vérifie qu'un segment exporté garde
son seul corridor après destruction du parent. Validation et mesures : `build/corridor-retention-*`.
La préparation des requêtes du service est séparée du suivi des agents dans `engine/session` ;
l'état partagé reste privé. Cette séparation rétablit la limite de taille sans changer le lifecycle.

Validation : 57/57 tests complets et 50/50 en configuration minimale ; Java Linux/Windows,
build MSVC et deux tests d'intégration Minecraft (positions simulées, zéro test ignoré).
Les six unités de production modifiées passent Clang strict. Memcheck ne détecte aucune erreur
et aucun octet restant pour `managed-cache` et `motion-route`. Le test concurrent a également
passé 100 répétitions. Le transfert requête → MotionPlan vérifie l'identité du propriétaire partagé,
pas seulement l'égalité des adresses de géométrie.

Relevé du fixture Linux `sharedCorridorCaching` : une entrée conservatrice de 2 784 octets,
2 888 octets admis globalement avec son propriétaire partagé ; deux entrées comptent 4 032 octets
globalement contre 5 568 dans le plafond conservateur du cache. Après invalidation, 1 744 octets
restent admis tant qu'une route exportée référence le corridor, puis zéro après sa destruction.
Ce relevé démontre la correction du comptage et du lifecycle, pas une baisse identique du RSS :
les sommets étaient déjà partagés. Aucune accélération du pathfinding n'est revendiquée par ce lot.

### Atterrissage : observations physiques et diagnostic de timeout

La frontière reste explicite : Minecraft fournit les touches et confirme un départ observé puis
un contact au sol proche de la cible à la hauteur attendue. Cette confirmation ne déplace pas
l'agent et ne suffit pas à reprendre le suivi. L'update natif suivant vérifie sa nouvelle position
contre le support certifié du segment destination ; une confirmation devenue obsolète entre deux
frames ne permet pas de marcher sur un autre étage. Aucun moniteur concurrent de progression
n'est ajouté côté Java.

Quatre scénarios d'intégration complètent le saut réussi et l'annulation : absence de départ
observé, contact au mauvais étage, arrivée horizontalement manquée et sortie du support après
confirmation. Ils utilisent la vraie DLL, les bindings et le routeur d'événements, mais des positions
simulées : ce ne sont pas des essais de trajectoire balistique ou de rendu dans Minecraft lancé.
Chaque échec doit libérer l'agent et les touches, publier un seul échec et aucun succès. Le dernier
scénario vérifie explicitement le relâchement des touches après confirmation, puis le refus au
premier update suivant, avant le timeout.

Les trois premiers ont reproduit une perte de diagnostic : le système d'actions savait que
l'exécution avait expiré, mais le service publiait `noPath`. Il conserve maintenant `timedOut`,
transporté comme `TIMED_OUT` en C/Java et dans l'événement Minecraft. Aucun layout ABI ne change.
Le refus géométrique d'atterrissage reste distinct (`NO_PATH`). La régression native couvre aussi
une action inter-domaines expirée et la libération de son exécution. Preuves avant/après :
`build/landing-integration-before.log`, `build/landing-integration-after.log` et `build/landing-*`.
Validation : 57/57 tests natifs, 50/50 en configuration minimale, Clang strict sur l'unité modifiée,
build MSVC, 13 tests unitaires Minecraft et six intégrations natives, sans échec ni test ignoré.

### Suivi d'un MotionPlan sans recopie de ses tableaux

L'activation d'un segment recopiait son `Path` dans `NavigationPathFollower`, alors que le
contrôleur conservait déjà le MotionPlan propriétaire. `MotionPlan::sharedPath()` produit désormais
un alias immuable de ce stockage, sans nouvel objet propriétaire ni copie de buffers.
`NavigationPathFollower::setSharedPath()` conserve cet alias ; le curseur et les distances restantes
restent privés à chaque suiveur. La validation/préparation reste O(points), avec un float par point
pour les distances, mais les points, révisions, discontinuités et vues topologiques ne sont plus
dupliqués lors de l'activation d'un MotionPlan, certifié ou en fallback discret.

La validation et le calcul des distances sont communs aux sources possédées par valeur et aux
sources partagées. Une entrée invalide conserve le chemin/cursor actif. La dernière référence du
contrôleur retient aussi les admissions du plan et de ses corridors ; `clear()` libère cette référence
et le tableau de distances. Les sources partagées doivent rester immuables à travers tous les alias.

Les tests comparent les commandes obtenues par les deux modes de stockage, l'identité des tableaux,
les curseurs indépendants, le refus d'un remplacement invalide, un chemin de 10 000 points et la
survie après destruction du plan d'origine. La copie de route du service, le suivi historique via
`setTrajectory()` et le budget du tableau de distances restent des sujets distincts ouverts.
Aucune accélération CPU ni couverture RSS globale n'est déduite de cette suppression de copies.
Preuves et mesures : `build/shared-following-*`.

Validation : 57/57 tests natifs, 50/50 en configuration minimale, Clang strict sur les trois unités,
build MSVC, bindings Java Linux/Windows et six scénarios d'intégration Minecraft sans test ignoré.
Memcheck ne détecte ni erreur ni octet restant sur `path-following`, `movement-controller` et
`motion-route`. Le fixture Linux de 10 000 points mesure 800 000 octets dans le tableau source,
dont l'adresse est désormais identique dans le plan et le contrôleur : cette copie de tableau est
évitée. À cette étape, le tableau privé de distances occupait encore 40 000 octets ; le lot
`follower-suffix` ci-dessous supprime ensuite ce tableau. Ce relevé
ne constitue ni une mesure de RSS total ni une mesure de performance sur une vraie frame Minecraft.

### Frontière Planning / adaptateurs de navigation

Le contrat `INavigationProvider` ne doit pas embarquer une implémentation SVO. Il réside désormais
dans `planning/core`, avec ses opérations par défaut. `VolumeNavigationProvider` reste dans
`navigation/providers`, comme les implémentations Ground et Surface dans leurs packages propres.
Le graphe transactionnel, la recherche multi-domaine, la composition des routes et le raccordement
générique du graphe résident dans `planning/multi_domain`. Le contrat géométrique de portail reste
dans `world/topology`. Aucun nouveau type abstrait, registre ou wrapper n'est ajouté.

L'invariant vérifié est une dépendance au contrat, pas aux backends : les exécutables de test
`multi-domain` et `motion-route` lient directement Foundation/World/Planning, puis Motion pour le
second, sans bibliothèque produit, providers concrets, Ground ou Engine. Les mêmes scénarios
exercent coûts, transitions, requêtes partielles et transactions après migration. Le validateur
CMake interdit les anciens chemins de contrat/planner/générateur, y compris un header de forwarding.
Les noms C++, layouts ABI C et API Java ne changent pas ; les includes C++ spécialisés migrent.

La comparaison des cinq unités de graphe/recherche/composition avant/après ne relève aucune
différence hors includes et formatage. Ce lot ne revendique aucun gain CPU ou mémoire : il permet
de tester et faire évoluer le planificateur sans embarquer ses adaptateurs. Preuves de build,
frontières, lint et intégration dans `build/planning-boundary-*`.

Validation du lot : 57/57 tests Linux complets, 50/50 en configuration minimale ; les deux
exécutables isolés passent également sous MSVC. Les neuf unités du contrat/adaptateur/planificateur
passent le lint strict configuré. Bindings Java Linux et Windows verts ; six scénarios Minecraft
ABI/adaptateur rejoués sans échec ni test ignoré (positions simulées, pas physique réelle).
Memcheck sur `multi-domain` ne détecte ni erreur ni allocation restante. La baseline des paramètres
contient toujours les mêmes 109 candidats ; seuls les chemins et leur ordre ont changé.

Les dépendances constatées lors de ce lot ont été retirées par les migrations
Ground/streaming et cinématique suivantes ; voir l’inventaire courant.

### Frontière Ground / streaming Engine

Décision : déplacer le lifecycle des tuiles dans `engine/streaming/ground`, conserver la génération
géométrique des portails dans `navigation/ground/topology`. Le backend retourne des connexions ;
l'Engine attribue les identités et publie le graphe. Le build initial et le raffinement utilisent la
même méthode privée de publication. Le tri préalable redondant et le wrapper de publication
intermédiaire sont supprimés. Aucun gain de temps ou de mémoire global n'est revendiqué : la liste
des connexions préparées conserve O(P) données avant publication.

Invariant : seuls les intervalles de frontière réellement communs et compatibles en hauteur sont
raccordés ; les passages séparés et étages ne sont pas fusionnés. Le test isolé `ground-portals`,
lié sans Engine ni Providers, couvre 16 combinaisons axes/signe/étages/passages/trous, l'ordre d'entrée
inversé et les entrées invalides. Les oracles monolithiques de `ground-streaming` restent verts.

Validation du lot : 58/58 tests complets, 50/50 sans Ground/avoidance, MSVC runtime, bindings Java
Linux/Windows, 6 tests d'intégration Minecraft, cinq unités de compilation au lint strict configuré.
Valgrind `ground-portals` : 7 297 allocations/libérations, zéro octet retenu à la sortie, zéro erreur.
Les logs locaux portent le préfixe `build/ground-stream-boundary-`. Cela ne valide pas une session
de jeu réelle. PUB-001 conserve explicitement le défaut de rollback et d'erreur du raffinement ;
la séparation des responsabilités ne le corrige pas à elle seule.

### Publication Ground : rollback explicite

Le défaut PUB-001 a été reproduit : une suppression suivie d'une exception était publiée par le
destructeur de `GraphTransaction`. Le contrat exige maintenant un `commit()` explicite ; abandon
normal, exception et scope imbriqué abandonné restaurent le graphe et les politiques automatiques.
La préparation du snapshot peut allouer ; son échange final et le rollback n'allouent pas.
Les IDs d'un writer abandonné restent retirés pour éviter leur aliasing ultérieur.

Ground prépare ses métadonnées dans un candidat privé ; le build initial et le raffinement
échangent leurs tuiles/portails uniquement après validation du graphe. Une exception dans le job
ou son lancement devient un statut, sans sortir de `std::jthread`. La reprise accepte une capture
identique si des tuiles sont encore grossières. Les écritures de synchronisation et l'attente des
jobs sont sérialisées ; les lecteurs conservent leur snapshot.

Coût assumé pour la correction : O(V + E + T) métadonnées de rollback, avec V providers, E transitions,
T tuiles ; les meshes restent partagés. Ce n'est ni un gain de performance revendiqué ni la fermeture
du budget global. Les tests `multi-domain` et `ground-publication-failure` couvrent les abandons et
les échecs d'allocation successifs jusque dans la publication et le lancement du raffinement.
Les logs locaux sont `build/graph-rollback-*`. Le lot suivant expose le diagnostic dans la façade
Engine puis C/Java ; la garantie générale des mutations hors transaction reste ouverte.

Validation du lot : 59/59 tests natifs complets, 50/50 minimaux, tests d'injection MSVC, bindings
Java Linux/Windows et 6 tests d'intégration Minecraft. Le lint strict configuré des cinq unités
modifiées passe. Avec `--soname-synonyms=somalloc=libc.so.6`, Valgrind conserve l'allocateur de test :
239 échecs injectés, 268 589 allocations/libérations, zéro octet restant et zéro erreur. Les
346 882 172 octets alloués sont un cumul sur les scénarios, pas un pic mémoire. MSVC injecte 300
échecs ; les nombres diffèrent avec l'implémentation des conteneurs/allocateurs. Le premier passage
Valgrind sans cette option neutralisait les injections et n'est pas compté comme une validation.

### Diagnostic live du raffinement — ABI 1.26

Décision : exposer le snapshot natif existant plutôt que reconstruire une progression en Java.
`GroundStream.state()` distingue les tuiles actives/grossières, le batch encore en cours et son
statut. `lastUpdate()` reste le résultat historique de capture/synchronisation. Un dépassement
de budget du raffinement ne devient plus un échec générique de build et n'invalide pas le coarse.
La première erreur de build est choisie dans l'ordre des entrées, pas selon l'ordre des workers.

Les compteurs sont actualisés pendant la synthèse de publication déjà existante ; la lecture
native est O(1), sans allocation, sous verrou de publication. Deux comptages complets redondants
des tuiles sont retirés. Ce lot ne revendique ni gain chronométré ni absence d'attente sur verrou.
Le binding ne contient qu'un appel et le décodage du contrat versionné ; les layouts sont comparés
à ceux compilés en C++ sur Linux et Windows. Le manifeste des exports inclut la nouvelle fonction.

Validation : 59/59 tests complets, 50/50 sans Ground/avoidance, suite Java réelle Linux et Windows,
6 tests d'intégration Minecraft, compilation/Javadoc/format Java et lint configuré des cinq unités
natives modifiées. Le test Java couvre succès, rejet du raffinement par budget, conservation coarse,
handle périmé et région du mauvais type. Logs locaux : `build/stream-state-*`.
Pas de preuve de fluidité en jeu ou de benchmark apportée par ce lot. Le budget des métadonnées
reste ouvert ; le lot suivant traite l'invalidation du cache lors du seul raffinement.

### Révisions de publication et cache coarse → fine

Défaut reproduit par `ground-refinement-cache` : un vrai raffinement terminait, mais le cache
retournait encore le snapshot coarse. Le test retient de l'admission mémoire pour arrêter le
worker avant publication, remplit le cache puis libère l'admission ; aucun hook n'est ajouté
au code de production. Le passage rouge est conservé dans `build/refinement-revision-red-tests.log`.

Invariant : la clé locale est `(start, goal, policy, providerRevision)`. Une entrée de révision r
ne correspond jamais à une requête de révision r+1. L'admission compare aussi la révision après
calcul et l'epoch d'invalidation ; une requête ancienne terminant après une nouvelle ne purge
ni ne repeuple la génération courante. Les tokens sont monotones et non réutilisés. Leur lecture
reste hors du verrou de rétention, car une publication peut récupérer de la mémoire du cache.
Ground publie son token après commit du raffinement, jamais en cas d'échec. Surface réutilise sa
révision existante via le même contrat ; aucune branche Ground/SVO/Surface n'entre dans le cache.

Coût : deux lectures de révision sur un miss admissible, une sur un hit ; O(N) libération des
N entrées de l'ancien provider au premier accès constatant la nouvelle révision. Le cache reste
borné en entrées/octets. Les résultats en vol conservent leur ownership ; ceci ne prétend pas
revalider automatiquement un MotionPlan déjà suivi. Pas de gain chronométré revendiqué.

Les tests `managed-cache` couvrent les hits inchangés et deux interleavings déterministes de
publication pendant calcul. `ground-refinement-cache` vérifie des snapshots de corridor réellement
distincts avant/après et la conservation du hit sur capture identique. Java vérifie que le token
de publication raffiné dépasse celui de `lastUpdate()`, tandis qu'un échec le conserve.
Logs de validation : `build/refinement-revision-*`.

Validation du lot : 60/60 tests natifs complets, 50/50 minimaux, trois régressions MSVC,
bindings Java Linux/Windows et 6 intégrations Minecraft. Clang passe sur le cache, le raffinement,
Surface et le nouveau test après correction des includes explicites. Valgrind : zéro erreur,
zéro octet restant pour `ground-refinement-cache` (486 allocations/libérations) et les injections
de publication (268 590 allocations/libérations, option préservant l'allocateur de test).

### Provenance des routes et exécution après publication

Une révision échantillonnée seulement après la recherche pourrait attribuer un ancien corridor à
une nouvelle génération. `ProviderQueryReadSet` relève donc l'identité/révision au premier appel,
la compare autour des estimations et matérialisations, puis valide l'ensemble avant assemblage.
L'ajustement des portails partage ce même read-set. Il ne certifie pas l'optimalité face à des
alternatives non interrogées. Coût attendu O(1) par lookup, O(U) métadonnées temporaires pour U
providers interrogés. L'admission globale de ce scratch reste ouverte.

Chaque `DomainSegment` transporte une identité faible et une révision. Le découpage en marche,
links et transitions conserve ces champs ; les providers remplacés ne restent pas propriétaires
de leurs meshes à cause de cette surveillance. Le service recontrôle après fitting et avant marche
les S plages non consommées, en O(S), sans refaire une recherche quand rien n'a changé. Un autre
objet portant le même numéro de révision ne satisfait pas le contrat. C'est une invalidation
conservatrice par provider, pas une preuve que chaque courbe ancienne est devenue impraticable.

Si le plan est périmé, l'Engine produit une frame `awaitingPath` sans mouvement, puis utilise la
prochaine position observée pour son recalcul automatique. Le lot `async-publication` ci-dessous
le déplace dans l'ordonnanceur. Les bindings consomment les états existants, sans nouvel algorithme hôte.

Une action externe engagée conserve request/execution jusqu'à son résultat. Au succès, le support
d'atterrissage d'origine est vérifié AVANT le contrôle de publication : changer le mesh ne permet
pas d'accepter un accusé de réussite au mauvais étage. L'Engine recalcule ensuite si les plages
restantes ont changé ; un changement limité au provider quitté ne déclenche pas ce recalcul.
Annuler la navigation supprime aussi la récupération différée.

Régressions : publication pendant recherche, pendant suivi, remplacement avec révision identique,
recalcul natif, annulation pendant attente, changement pendant action avec/sans notification,
provider déjà consommé, mauvais étage malgré publication et provenance des links découpés.
Les positions synthétiques pilotent le lifecycle, pas la physique réelle de Minecraft. Les edits
de transitions sans nouvelle publication de provider restent hors de cette preuve.
Validation : 61/61 tests GCC complets, 51/51 minimaux, trois tests MSVC ciblés ; suites Java
Linux/Windows et six tests d'intégration native Minecraft réussis. Clang-tidy vérifié sur neuf
unités modifiées, aucun diagnostic retenu par la configuration du dépôt (431 supprimés : 427 hors
code utilisateur, quatre par filtres). Valgrind : zéro erreur et zéro octet restant sur
`route-publication` (1 406 allocations/libérations) et `provider-link-motion` (4 024).
Le test de durée de vie vérifie qu'une route conservée ne retient pas le provider supprimé.
Logs de validation : `build/route-publication-*`. Aucun gain chronométré revendiqué par ce lot.

### Préparation asynchrone sans verrou de frame sur les requêtes

`ServicePlanning` définit trois phases privées communes aux requêtes synchrones et asynchrones :
capture sous verrou du propriétaire, recherche/fitting sur données de requête possédées, publication
sous verrou. La préparation ne garde aucun pointeur vers un agent vivant et ne consulte pas ses
réglages pendant le calcul. Elle utilise le planner synchronisé et les providers query-safe existants.
La publication revalide le handle générationnel, l'identité de requête et la provenance du corridor.

Les requêtes publiques async, les récupérations après publication et les étapes multi-waypoints
partagent `scheduleAgentRequest` et la file prioritaire bornée. Si la file est pleine, une récupération
reste en attente sans retomber sur une recherche synchrone. Les frames d'attente n'émettent aucun
mouvement. Une action engagée termine toujours son contrat avant cette récupération.

Une ancienne préparation peut terminer après une annulation ou une nouvelle destination, mais ne
peut plus installer de plan. Les tests suspendent réellement un appel provider et exigent que les
updates/status et le remplacement restent disponibles avant sa libération ; le watchdog est une
protection contre le deadlock, pas un benchmark de latence. Les suites de lifecycle existantes
attendent désormais les états asynchrones sans transformer l'attente en déplacement simulé.
Une file pleine et l'annulation d'un job encore en file sont également couvertes. Les changements
d'état terminaux du scheduler utilisent le mutex de sa condition d'attente : le test du prédicat
et l'endormissement ne peuvent plus manquer une publication concurrente de résultat.

Validation : 62/62 tests GCC complets, 52/52 minimaux et cinq tests ciblés MSVC ; Java Linux/Windows
et six intégrations natives Minecraft réussis. Les huit unités C++ modifiées passent Clang-tidy
avec les règles du dépôt (384 diagnostics supprimés hors code utilisateur). Valgrind ne signale
ni erreur ni octet restant dans `engine-async-publication` (764 allocations/libérations) et
`route-publication` (1 621). Logs : `build/async-publication-*`. Ce contrôle mémoire n'est pas un
détecteur de data races et ces tests synthétiques ne remplacent pas une session Minecraft réelle.
Les deux suites `engine-async-publication` et `route-publication` passent également chacune
100 exécutions consécutives (`async-publication-repeat.log`).

Limites : les jobs gardent leur scratch jusqu'à la fin du calcul ; les providers doivent coopérer
à l'annulation. Le budget global de ces temporaires et la latence des publications/rebuilds restent
ouverts. Cette séparation ne promet pas que toutes les opérations Engine soient non bloquantes.

### Génération cinématique : données Navigation, publication Engine

Le lot `kinematic-boundary` conserve les équations et l'ordre de génération, mais retire l'accès
au graphe du backend. `NavigationKinematicLinkBuilder` reçoit une séquence de snapshots de volumes
et retourne des `NavDomainTransition` sans ID assigné. Leur type et leur validateur appartiennent
à `planning/core`, pas au moteur de recherche. Les diagnostics sont partagés entre le lot de
candidats et le rapport de publication ; la limite de paires compte maintenant exactement les
paires examinées, sans incrément supplémentaire lors du refus de budget.

Le générateur haut niveau vit dans `engine/routing`. Il capture les snapshots, appelle le builder,
recontrôle les sources observées puis publie une transaction unique. Un scope externe conserve
le contrôle du commit final. Les paramètres et résultats géométriques restent inchangés ; les
neuf valeurs historiques de la baseline numérique ne sont pas présentées comme centralisées.
Les captures partagent l'état immuable de `Volume` ; elles ne copient pas les voxels. Les tableaux
de sources et candidats ajoutent O(V + L) métadonnées pour V sources et L links ; leur admission
dans le budget global reste ouverte. Aucun gain chronométré n'est revendiqué par cette migration.

Le test du builder ne lie pas Engine/Runtime. CMake interdit aux backends Providers/Ground les
includes du graphe `planning/multi_domain` ; seul le contrat de données reste consommable.
Les régressions couvrent données guidées et balistiques, déterminisme, budgets, entrées invalides
et rollback d'une publication contenue dans un scope abandonné.

Validation : 63/63 tests GCC complets, 53/53 minimaux, trois tests ciblés MSVC ; les fixtures
d'architecture acceptent les contrats et refusent le graphe dans Ground/Providers ainsi que
l'ancien chemin du générateur. Les six unités modifiées, tests compris, passent
Clang-tidy (285 diagnostics supprimés hors code utilisateur). Le SDK installé compile et exécute
un consommateur des headers étroits. Java Linux/Windows et six tests d'intégration native Minecraft
réussissent. Valgrind : zéro erreur et zéro octet restant pour `kinematic-link-builder`
(86 allocations/libérations) et `spatial-runtime` (66 419). Logs : `build/kinematic-boundary-*`.

Limite constatée : le contrôle balistique historique ne couvre pas l'espace entre les deux volumes.
Il ne constitue donc pas une certification globale de collision. Cette dette KIN-001 est distincte
de la séparation architecturale ; ce lot n'ajoute pas de fly links ni de logique côté Minecraft.

### Propriété physique World : volumes et requêtes spatiales

Le lot `world-boundary` déplace 44 fichiers des anciens packages `navigation/` vers `world/`
dans les arbres publics, privés et d'implémentation. Les neuf responsabilités concernées sont
`clearance`, `hierarchy`, `occupancy`, `persistence`, `query`, `raycasting`, `streaming`, `topology`
et `volume`. CMake les associait déjà au module World ; les chemins reflètent maintenant ce contrat.
Foundation reste une dépendance, Engine conserve orchestration/publication et Planning la recherche.
Les includes, manifests, baseline numérique et consommateurs sont migrés sans copies de compatibilité.
Les symboles et l'ABI C/Java ne changent pas. Aucun algorithme ni réglage numérique n'est modifié.

Le validateur rejette chaque ancien package ; les fixtures négatives couvrent les neuf chemins.
Un consommateur du SDK installé inclut directement le builder, le raycaster et la requête spatiale,
sans header parapluie Engine, et construit/interroge un volume vide.
Cette migration ne revendique aucun gain de performance ; KIN-001, SEM-001 et les admissions mémoire
temporaires restent suivies dans `debt.md`.

Validation : 63/63 tests natifs complets, 53/53 minimaux, build MSVC et bindings Java Linux/Windows
réussis ; six tests d'intégration native Minecraft et deux consommateurs du SDK installé réussis.
Les 20 unités World déplacées passent Clang-tidy (764 diagnostics hors code utilisateur et huit
suppressions NOLINT déjà présentes) ; le nouveau consommateur passe également après ajout de son
include Foundation explicite. Valgrind : zéro erreur et zéro octet restant dans `math-svo`
(10 137 allocations/libérations) et `snapshot-cow` (274). La comparaison mécanique des 123 fichiers
C++ existants confirme des changements limités aux chemins d'include et au formatage ; les
109 entrées de baseline numérique sont identiques après translation des chemins. Les fixtures
d'architecture refusent les neuf anciens packages. Logs : `build/world-boundary-*`.
Le build incrémental ne recompile aucune unité. GNU Make signale néanmoins un décalage
d'horodatage inférieur à une seconde sur ses dépendances générées via WSL `/mnt/c` ; les builds
et tests aboutissent, mais cet avertissement d'environnement n'est pas présenté comme corrigé.

### Validité des transitions indépendamment des providers

Le lot `transition-revision` reproduit trois commandes de marche encore émises après suppression,
désactivation ou déplacement du link sélectionné. Le contrôle précédent ne voyait que les révisions
des providers. Le graphe conserve désormais une révision interne par enregistrement et la reporte
dans chaque occurrence choisie, y compris en sens inverse. Les IDs restent triés dans le stockage :
le contrôle binaire est O(log T), sans map supplémentaire, copie de géométrie ou allocation au lookup.
Les politiques, endpoints et capacités continuent d'appartenir aux données de transition existantes.

Engine vérifie les départs restants du MotionPlan avant déplacement et les résultats préparés avant
publication. Il ne compare pas un compteur global : un changement hors route ne force pas de replan.
Une action engagée est terminée selon son contrat original ; le support d'atterrissage est vérifié
avant toute récupération. La révision et la donnée sont publiées/restaurées ensemble par transaction.

La provenance reste native, comme l'identité faible des providers : ce n'est pas un nouveau token
à entretenir côté Java/Minecraft. Les bindings transmettent les commandes/actions Engine et leur
validation reste centralisée. Les structs C sont converties champ par champ, non par copie du layout
C++ ; leur ABI ne change pas. Les clients C++ doivent être recompilés. Le stockage ajoute un entier
par enregistrement, orientation et départ ; l'admission générale des métadonnées reste ouverte.
Ce contrôle n'est ni une certification physique des jumps ni un verrou sur de futures mutations.

Validation : les trois régressions suppression/désactivation/déplacement échouent avant correctif
(`transition-revision-before-tests.log`). La suite finale couvre aussi le rollback, le sens inverse,
disable/enable sans résurrection de token, les publications hors route et pendant préparation,
ainsi que la suppression du link engagé ou d'un link futur pendant un saut. Les 63 tests complets
et 53 minimaux passent ; build MSVC, Java Linux/Windows, six intégrations natives Minecraft et deux
consommateurs du SDK passent. Les sept unités modifiées passent Clang-tidy (332 diagnostics hors
code utilisateur, aucune nouvelle suppression). `route-publication` passe 100 fois de suite ;
Valgrind rapporte zéro erreur et zéro octet restant, pour 3 403 allocations/libérations. Les tests
de sauts sont des tests de lifecycle, pas une validation de la physique Minecraft. Logs :
`build/transition-revision-*`. Aucun gain de latence ou plafond mémoire global n'est revendiqué.

## Admission du scratch multi-domaine — `query-scratch`

Le planner utilise les conteneurs standard avec `BudgetAllocator` pour ses nœuds, records, file de
priorité, read-set de providers, étapes et buffers de raffinement des portails. Cet allocateur typé
délègue à `BudgetMemoryResource`, compatible `std::pmr`, qui réserve chaque allocation avant de la
transmettre. Sans budget, il utilise directement `std::allocator`. Les reallocations comptent
l'ancien et le nouveau buffer tant qu'ils coexistent : pour les allocations suivies,
`Mledger = Mretained + somme(capacités scratch vivantes) <= maximumRetainedBytes`.
Pas de table d'allocations supplémentaire : chaque ressource possède une réservation agrégée,
à usage exclusif d'une requête ; plusieurs requêtes partagent le ledger atomique. La destruction
des buffers ou une exception rend leur charge. Le résultat public ne garde aucun pointeur PMR.

L'Engine transmet son budget existant au planner. Un refus produit `budgetExceeded`, pas une route
partiellement assemblée. La réclamation des caches optionnels est permise hors de leurs verrous,
avec une tentative bornée ; aucun verrou du ledger n'entoure un callback. Le planner autonome peut
recevoir ce même budget, ou rester sans admission explicite. Ni second moteur Java, ni nouveau layout C.

La couverture reste partielle : les `Path` imbriqués, l'assemblage/fitting, les allocations internes
aux providers, le graphe et ses checkpoints ne sont pas convertis ici. Les frais de l'allocateur ne
sont pas comptés. Il ne faut donc pas interpréter cette inégalité comme un plafond de RSS.
Le benchmark multi-domaine conserve son scénario et sa sortie par défaut ; `--budgeted` mesure le
même travail avec admission et vérifie le retour du ledger à zéro après les requêtes. La recherche
emprunte les entrées des providers au snapshot immutable conservé par `findPath`, sans recopier leur
ownership dans chaque contrôle d'orientation ; les appels de validité/domaine restent effectués.

Validation : la régression avant correctif invoque le provider alors que le budget est entièrement
occupé ; elle passe après admission du scratch. Les tests couvrent croissance/chevauchement,
alignement, overflow, panne de l'allocateur amont, réclamation optionnelle, huit jobs concurrents,
exceptions de providers et relance. Les cinq variantes de portails tournent avec et sans budget,
y compris timeout pendant raffinement. Les 64 tests complets et 54 minimaux passent, ainsi que
MSVC, Java Linux/Windows, les six intégrations natives Minecraft et les deux consommateurs SDK.
Clang-tidy passe sur les dix unités concernées ; le test mémoire passe 100 fois. Valgrind :
155 allocations/libérations, zéro octet restant et zéro erreur. Logs : `build/query-scratch-*`.

Mesure finale : baseline isolée `034d52a8`, GCC 13 Release `-O3 -DNDEBUG`, Ground/avoidance
désactivés, 15 triplets en ordre tournant épinglés au CPU 0, 50 requêtes par exécution sur
896 providers et 895 transitions. Médianes des moyennes par lot : baseline 180,028 µs,
nouveau planner sans budget 175,385 µs, avec budget 179,483 µs. Les 45 exécutions conservent
50 succès, 128 expansions moyennes et checksum 38250 ; le ledger budgété revient à zéro.
Logs : `build/query-scratch-accepted-{old,default,budgeted}.log`. Les écarts finaux (+2,6 %
de réduction de latence sans budget, +0,3 % avec budget) sont modestes et sensibles au bruit ;
ils ne prouvent pas un gain général. Une série antérieure avec l'allocateur typé donnait
184,430/167,946/173,970 µs. Le premier prototype à conteneurs PMR, plus lent, a été rejeté.
Ce microbenchmark ne mesure ni p95, ni capture/build de terrain, ni parité avec Mercuna.

## Couverture balistique et sens des actions — `ballistic-coverage`

Le générateur inter-volumes n'infère plus la collision depuis les seuls volumes terminaux.
`generateBallistic` exige un `TrajectoryConstraint` stable couvrant l'ensemble du trajet ; le
contrat existant est réutilisé, sans nouvelle interface ou copie du kernel dans Java. Les deux
endpoints sont également contrôlés dans les snapshots des providers. L'intégrateur fournit
les données de collision ; le solveur natif calcule les trajectoires et leur validation.

Pour `p(t) = p0 + v0*t + g*t²/2`, l'écart à la corde sur un intervalle de durée `dt` est
`g*(t-a)*(t-b)/2` : sa norme maximale vaut `||g||*dt²/8`. Le balayage gonfle donc le rayon de
l'agent par cette borne, l'erreur de conversion/pinning des endpoints et une garde d'arrondi.
Les calculs intermédiaires utilisent des doubles ; les dépassements de représentation sont
rejetés avant conversion en float. Le rayon transmis est arrondi vers le haut. Diminuer le
nombre d'échantillons peut devenir conservateur, mais ne doit pas autoriser un obstacle situé
entre la parabole et ses cordes. Coût : O(arcSamples) appels de collision par candidat temporel,
O(1) stockage temporaire hors oracle, avec les budgets de paires et links existants.

Un link bidirectionnel doit respecter l'enveloppe de lancement dans chaque sens. Le graphe
matérialise aussi le contrat inverse : `vRetour(0) = -vAller(T)`, directions échangées/négatives,
rail renversé, durée et accélération inchangées. Le registre original reste intact et les
consommateurs de routes, y compris C/Java, reçoivent le même contrat orienté. Il n'y a aucun
changement de layout C ; l'API d'auteur C++ exige désormais explicitement l'oracle.

Régressions : arrivée occupée à la frontière (échec démontré avant correction), directions et
rail inversés (deux échecs démontrés avant correction), espace non couvert, obstacle entre
échantillons pour 2/8/32/128 cordes, mutation du snapshot, vitesse valide seulement à l'aller,
calcul non fini et borne de boucle débordante. Les limites KIN-001 restent explicites : sphère
dans le modèle fourni, pas certification du support, du contrôleur Minecraft ou des rails,
ni garantie face à des changements de collision postérieurs à la publication.

Validation du lot : suites natives complètes 64/64 et minimales 54/54 ; bibliothèque MSVC et
bindings Java Linux/Windows ; six tests d'intégration native Minecraft sur observations simulées.
Les six unités touchées passent Clang-tidy sans nouveau NOLINT (285 diagnostics hors code
utilisateur et une suppression préexistante). Le test du générateur passe 100 fois de suite ;
Valgrind rapporte 261 allocations/libérations, zéro octet restant et zéro erreur. Les tests
de rollback vérifient désormais explicitement la réception des exceptions attendues et ne
peuvent plus écraser un échec antérieur dans leur booléen de résultat. Logs :
`build/ballistic-coverage-*`, `build/ballistic-reverse-before-test.log`. Aucun gain de latence
ni validation de la physique réelle Minecraft n'est revendiqué.

## Lifecycle des actions sous échec d'allocation — `action-lifecycle`

Le registre natif partagé par Engine, plugins et actions externes doit rendre sa capacité même
si une factory ou une allocation échoue. Le test reproduit le défaut précédent : après une
factory en exception ou une publication interrompue, une action suivante ne pouvait plus démarrer.
Le protocole est maintenant `réserver → préparer → begin callback → publier` ; avant publication,
tout échec libère la réservation. Si `begin` a réussi, `cancel` compense l'échec de publication,
hors du verrou du registre. La référence locale conserve l'exécution même si l'insertion dans
la table échoue. Les identifiants consommés ne sont pas recyclés. Un refus explicite de `begin`
reste un refus, sans callback `cancel` imposé au handler qui n'a pas commencé.

`NavigationActionContext` est une vue empruntée de la traversée immuable, détenue par l'exécution.
La vue ne vaut que pendant le callback ; un client qui veut conserver la traversée doit en faire
une copie possédée, pas seulement copier la vue. Le shared_ptr local et le garde d'exécution
empêchent la destruction pendant les callbacks ; rehash du registre et annulation concurrente
ne déplacent pas la traversée. Les callbacks ne sont pas invoqués sous le verrou du registre.

Avant correction, le scénario guidé de 4 096 points tente une allocation de 49 152 octets par
update, puis peut rester bloqué si cette copie échoue après activation du garde de callback.
Après correction, update et cancel côté registre ne copient plus de rail et n'allouent plus :
travail O(1), hors travail propre au handler. Le stockage persistant du rail reste O(G), et les
snapshots publics possédés continuent volontairement à copier leurs données. Ce lot ne prétend
pas admettre ces allocations persistantes dans le budget mémoire global ni accélérer tout le
pathfinding. Les contrôles d'allocation du test couvrent quatre points d'échec pour un callback,
trois pour une action externe, puis vérifient la relance et les destructions.

Le contrat de vue C++ nécessite une recompilation des clients. Le layout C/Java et le contexte
plat des plugins restent inchangés ; leur conversion ne transporte pas cette référence C++.
Pour Memcheck, `--soname-synonyms=somalloc=nouserintercepts` conserve l'allocateur d'injection
du test tout en contrôlant les allocations libc, conformément au
[manuel Valgrind](https://valgrind.org/docs/manual/manual-core.html). Sans cette option, Valgrind
remplace le shim, neutralise les échecs injectés et mélange les familles new/free du test.

Validation : 65 tests natifs complets et 55 minimaux, bibliothèque MSVC, Java Linux/Windows,
six intégrations natives Minecraft sur observations simulées et deux consommateurs SDK installés.
Le consommateur C++ exerce maintenant un vrai callback public avec sa traversée empruntée.
Clang-tidy passe sur le registre, le pont plugins et le test ; les remplacements new/delete du
test isolé portent la suppression locale justifiée de la règle no-malloc, pas le code produit.
Cent répétitions passent ; Memcheck avec injection active rapporte 116 allocations/libérations,
zéro octet restant et zéro erreur. Logs : `build/action-lifecycle-*`.
Les rapports Minecraft disponibles les plus récents datent du 4 septembre avec ABI 1.15 : ils ne
prouvent ni une régression actuelle ni la qualité du suivi avec la DLL ABI 1.26 reconstruite.

### Longueur restante à stockage constant — `follower-suffix`

Le curseur de `NavigationPathFollower` est monotone. Son tableau `distanceToEnd` dupliquait donc
une donnée calculable par récurrence : `S(i+1) = S(i) - distance(p[i], p[i+1])`. Le suiveur conserve
désormais la somme des arêtes non consommées, dans deux doubles, plutôt qu'un float par point.
Préparation O(N), mémoire auxiliaire O(1), lecture de la distance restante O(1) ; consommer K points
coûte O(K), soit O(N) pour une traversée complète. Le scan du look-ahead reste inchangé et n'est
pas couvert par cette borne amortie : il peut toujours revisiter des points à chaque frame.

Une soustraction naïve perd les petites distances après de grandes arêtes. L'addition et le retrait
utilisent la [sommation compensée de Neumaier](https://doi.org/10.1002/zamm.19740540106), en double,
sur les longueurs d'arête float existantes. L'erreur de cette mesure géométrique initiale n'est pas
annulée. Les opérations sensibles ne doivent pas être réassociées par fast-math. L'arrivée sur le
dernier point remet exactement le suffixe à zéro. Aucune constante de mouvement, sélection de
waypoint, limite d'accélération ou règle d'action n'est modifiée.

La régression compare le suffixe à une recomposition indépendante sur 10 000 points de longueurs
variées, avec sauts de curseur. Elle couvre aussi deux arêtes de `1e16` suivies d'un mètre, points
répétés, singleton, clear et refus transactionnel d'un remplacement dont la longueur déborde.
Avant correction, le tableau accumulait assez d'erreur float pour échouer à la comparaison et
acceptait une longueur infinie malgré des coordonnées finies. Les alias et curseurs indépendants,
le freinage et les commandes des sources partagées/possédées gardent leurs tests.

Le benchmark CMake `path-following` utilise une source immuable de 10 000 points, effectue 1 000
activations puis 10 000 observations. Le contrat versionné exige zéro allocation et zéro octet
alloué dans **les deux** phases, ainsi que le checksum indépendant des distances `49 995 000`.
Les temps sont publiés sans seuil universel : ce scénario n'est ni une frame Minecraft réelle,
ni une mesure du build de navmesh. L'instrumentation new/delete reste dans l'exécutable de mesure.
La préparation du Path et de ses points est hors de ces phases ; elle n'est pas devenue gratuite.

Mesure avant/après GCC Release, même fixture : une activation passait par une allocation de
40 000 octets, contre zéro désormais. L'objet suiveur passe de 368 à 360 octets dans ce build x64.
Quinze paires alternées sur CPU 0, chacune moyennant 1 000 activations, donnent des médianes de
103,338 µs avant et 84,493 µs après (−18,2 %). Plages observées : 101,128–111,543 µs et
82,503–88,372 µs. Ce gain concerne uniquement la préparation d'un suiveur sur ce fixture,
pas la requête, la construction du navmesh ni le temps de démarrage Minecraft.
Les structures C et les bindings Java restent inchangés ; les clients C++ doivent être recompilés.
Les captures, MotionPlans, sources possédées et snapshots ont toujours leurs propres coûts : ce
lot retire une charge variable, sans prétendre fermer le plafond mémoire global ni la qualité en jeu.

Validation : 65/65 tests natifs avec Ground/avoidance et 55/55 sans, DLL MSVC, Java Linux/Windows,
six intégrations natives Minecraft simulées, analyse Clang ciblée. Memcheck `path-following` :
16 allocations/libérations, aucun octet restant et aucune erreur. Le benchmark et son contrat
passent sur leurs cibles CMake GCC et MSVC ; le test numérique passe aussi sous MSVC, ainsi que
100 répétitions Linux et les deux clients du SDK installé. Le benchmark instrumenté sous Memcheck
avec `somalloc=nouserintercepts` garde ses compteurs nuls et rapporte quatre allocations/libérations
globales, aucune fuite ni erreur. Preuves : `build/follower-suffix-*`.

### Admission mémoire des exécutions d'action — `action-budget`

`NavigationService` transmet désormais à son registre d'actions le même ledger que celui du
planner et des MotionPlans. Avant ce lot, la régression préparait une route, occupait tout le
budget restant puis constatait que le départ de l'action était tout de même accepté.

`begin()` emprunte l'entrée jusqu'à sa copie : il ne reçoit plus une copie implicite par valeur
déjà allouée avant son contrôle. Après validation de l'identité/capacité, il réserve
`sizeof(ActiveExecution) + guidePoints.size() * sizeof(Vec3)` avec contrôle d'overflow, avant de
copier le rail ou d'appeler le handler. La capacité réelle du vecteur copié est réconciliée avant
publication ; un éventuel surdimensionnement du conteneur est refusé s'il dépasse l'admission.
Il ne s'agit pas d'une borne portable des octets transitoires propres à l'implémentation STL.
L'admission peut réclamer du cache optionnel hors du mutex du registre. Toute exception restitue
la capacité ; toute réserve est attachée à l'état propriétaire et libérée après ses buffers.

Terminer/annuler une action restitue la capacité du handler mais **pas** sa mémoire persistante :
le snapshot terminal demeure disponible jusqu'à `release()` ou destruction du registre. Deux
registres peuvent partager le même ledger ; aucun ne reçoit un budget indépendant implicitement.
Un refus d'admission devient `PathStatus::budgetExceeded` dans le service, sans action engagée ni
commande de mouvement. Les champs de statut existants de l'Engine/C/Java le transportent ; aucun
layout ABI, valeur de configuration parallèle ou calcul métier Java n'est ajouté.

La nouvelle signature C++ requiert une recompilation. Elle conserve l'entrée de l'appelant, y
compris un argument rvalue : les intégrateurs qui fournissaient un temporaire ne doivent plus
compter sur le transfert de son buffer. Le chemin Engine utilise déjà un départ immuable du plan ;
sa copie reste unique, mais intervient après admission au lieu d'avant. Le constructeur sans
ledger reste utilisable pour un registre autonome sans plafond explicite.

Les tests exercent les deux modes, callback et externe : budget saturé avec compteur d'allocations
armé (aucune tentative), aucune factory appelée au refus, relance après libération, charge terminale,
deux registres concurrençant le même budget et destruction du propriétaire. Le balayage des erreurs
d'allocation existant vérifie aussi le retour intégral de la charge, y compris après begin et avant
publication. La régression du service vérifie le statut mémoire puis un départ réussi après relance.
Le shim d'injection est non-inliné sous GCC pour conserver les frontières de remplacement new/delete
et éviter son faux diagnostic de familles d'allocation ; aucun avertissement produit n'est désactivé.

Limites explicites : coût des registrations/factories, nodes/buckets du registre, objets créés par
les handlers, copies de snapshots exportées et métadonnées des allocateurs non admis par ce lot.
Pas de gain de latence revendiqué, de plafond RSS, ni de preuve de navigation Minecraft réelle.
Les logs de validation et de reproduction sont regroupés sous `build/action-budget-*`.

Validation : 65/65 tests natifs complets et 55/55 minimaux, DLL Windows reconstruite, tests
`action-lifecycle` et `navigation-service` sous MSVC, bindings Java Linux/Windows, six intégrations
Minecraft simulées et deux consommateurs du SDK minimal installé. Clang-tidy est vert sur les
quatre unités contrôlées ; format et contrats documentaires passent. Le balayage GCC couvre cinq
allocations callback et quatre externes, contre quatre/trois sous MSVC ; chaque erreur restitue
sa charge. Cent répétitions Linux passent. Memcheck avec injection active : 223 allocations et
libérations, zéro octet restant et zéro erreur. Aucune preuve de mouvement Minecraft réel ni de
gain CPU n'est déduite de ces validations.

### Look-ahead contraint après échec du lissage — `fallback-steering`

Défaut reproduit : un corridor Ground en L et un budget de deux échantillons empêchent le fitting.
Le plan conserve son oracle, mais le controller ne le consultait que pour une courbe continue :
le fallback discret visait alors au travers de l'angle absent. La même régression expose une
position sur un autre étage acceptée et deux plans connus invalides (gabarit incompatible ou
corridor mal formé) installés comme s'ils étaient exécutables.

Décision : adopter un contrôle commun des cibles de suivi, sans supprimer le fallback utile.
Avant progression du curseur ou arrivée, un balayage dégénéré vérifie le corps observé. Le suivi
continu comme discret valide ensuite la corde vers le look-ahead avec le même oracle retenu.
Si elle est refusée, il divise par deux la distance le long du parcours, au plus selon
`maximumSteeringRefinements`. Une exhaustion produit une commande invalide, jamais une cible non
vérifiée. Les plans connus incompatibles/mal formés sont refusés sans remplacer le plan installé.
Leur chemin reste disponible pour le diagnostic, ce qui ne constitue pas une autorisation de marche.

Le helper privé partagé ne possède aucun état et n'alloue rien. Au plus R+2 appels à l'oracle par
update (support initial et R+1 candidats), sans répéter le contrôle d'une cible déjà acceptée.
La recherche discrète peut relire les segments à chaque essai : O((R+1)N) hors coût géométrique,
O(1) mémoire supplémentaire. Le suivi sans oracle garde sa sémantique historique non certifiée.
La marge Ground est l'inset supplémentaire, le gabarit physique étant déjà érodé ; un oracle
volumique reçoit au contraire son rayon complet. Aucun paramètre de réglage supplémentaire.

Contrats : `motion/following/navigation_path_follower.h`, `motion/control/movement_controller.h`
et helper privé `motion/following/steering_visibility.h`. La signature C++ du follower évolue
(les appels source à trois arguments restent valides via les valeurs par défaut) ; les consommateurs
C++ doivent recompiler. Aucun layout ou symbole C/Java n'est ajouté, et aucun calcul n'est dupliqué
dans Minecraft. Son Engine consomme le même controller pour activer les segments.

Régressions : `ground-trajectory` teste l'angle en L, la progression autour de l'angle, un budget
de correction nul, l'inset positif, le mauvais étage et une arrivée proche mais non supportée.
Le budget nul est testé sur le follower directement ; la politique Engine conserve sa borne
minimale de un. L'intégration réelle C/Java refusait déjà le corridor non certifiable dans ce lot,
mais son ancien test attendait encore l'activation : il vérifie maintenant le refus de navigation,
le diagnostic de prérequis et la conservation du chemin source.

Le rejeu Minecraft simulé a révélé une incohérence de frontière : `contains(p)` acceptait un
atterrissage situé sur une arête érodée, mais `permitsSegment(p,p,0)` le refusait. La sonde native
reproduit `valid=1 contains=1 stationary=0 inward=0` avant correction. Pour un inset nul, l'oracle
accepte désormais la surface fermée après vérification de couverture et de connectivité réelles.
Il ne soustrait aucun epsilon aux distances et conserve le rejet des tubes positifs trop proches,
des trous et des contacts ponctuels entre surfaces déconnectées. Le scénario Minecraft passe
sans changement de ses positions, après correction de l'oracle natif.

Le contrat `path-following` continue de vérifier l'absence d'allocation du suivi historique.
Ce lot certifie la position observée et la corde cible, pas le mouvement accéléré/jerké ultérieur,
les commandes Minecraft, ni la réussite du saut en jeu. Aucun gain temporel global n'est revendiqué.
Les logs de reproduction et validation sont regroupés sous `build/fallback-steering-*`.

Validation du lot : 65/65 tests natifs complets et 55/55 sans Ground/avoidance ; trois tests
de suivi sous MSVC et cent répétitions chacun sous Linux ; suites Java 25 Linux/Windows ; six
scénarios Minecraft natifs simulés sans échec ni skip ; deux consommateurs SDK installés.
Clang strict valide les quatre unités modifiées. Memcheck du cas Ground : 7 270 allocations et
libérations, zéro erreur et zéro octet retenu en sortie. Le benchmark historique garde zéro
allocation pour 1 000 activations partagées et 10 000 updates ; ses temps collectés pendant les
builds concurrents ne sont pas utilisés pour annoncer un gain. Le suivi contraint appelle encore
un oracle qui utilise son propre scratch O(T) : ce lot n'en supprime pas les allocations et ne
ferme pas l'admission mémoire transversale. La fluidité en jeu reste à vérifier sur un rapport frais.

### Admission partagée jusque dans la recherche Surface — `surface-scratch`

Défaut reproduit sur une grille de 8 192 triangles : un planner doté de seulement 32 Kio
acceptait une requête Surface parce que ses tableaux de recherche étaient alloués hors ledger.
Le budget couvrait les métadonnées multi-domaines, pas le travail du provider appelé.

Décision : propager le ledger de l'Engine par `QueryControl::memoryBudget`, contexte d'exécution
possédé partagé, exclu de `QueryPathPolicy` et des clés du cache. Le planner utilise son budget
configuré lorsqu'il existe ; sinon il conserve celui reçu. Il ne modifie pas les options du
caller. Les providers reçoivent cette même identité, sans registre global/thread-local et sans
recréer un quota indépendant. Le contexte C++ change de taille et exige recompilation ; aucune
structure ABI C/Java ne change : `maximumRetainedBytes` de l'Engine pilote déjà cette admission.

Surface utilise les `BudgetMemoryResource`/`BudgetAllocator` existants pour ses cinq conteneurs
temporaires : records A*, frontier, chaîne de parents, portails dépliés, coins du funnel.
Un refus survient avant l'allocation correspondante, y compris pendant le chevauchement ancien/
nouveau buffer d'une croissance. Une ressource appartient à un appel et survit à ses conteneurs ;
les appels concurrents/nestés ne partagent que le compteur atomique. Les éventuelles réclamations
de cache se font hors du verrou du provider. Succès, refus, interruption et exception libèrent
les réservations par destruction ; seul le refus d'admission devient `budgetExceeded`, pas une
allocation système défaillante déguisée en quota. Aucun chemin incomplet n'est publié.

La géométrie, les coûts, le dépliage et le funnel ne changent pas. Complexité de recherche et de
reconstruction inchangée ; admission atomique O(1) par allocation/libération, hors éventuelle
éviction de cache. Tests : pression disponible de 0 à 512 Kio, identité transmise, priorité du
ledger du planner, chemin strictement identique lorsque l'admission réussit, annulation avant
allocation et relance après libération. Le test Java parcourt Engine → C → Surface et vérifie
le diagnostic précis de refus dans le provider, distinct d'un échec de publication ultérieur.

Le benchmark Surface conserve 50 requêtes, 8 192 triangles et la même erreur de longueur maximale
autorisée ; il passe maintenant par un ledger de 4 Mio et exige zéro charge temporaire résiduelle.
Les temps restent de la télémétrie, pas une accélération revendiquée. Aucune valeur de configuration
par défaut ne change. La référence du schéma et les contrats C++/C/Java décrivent la couverture.

Limites : le résultat `Path` et ses snapshots, le build du graphe Surface, les autres providers,
les copies de contrôle, le fitting et les métadonnées d'allocateur ne sont pas admis par ces cinq
conteneurs. Les couches de rétention existantes restent responsables de leurs propres payloads.
Cela étend le budget commun sans le déclarer globalement complet. Surface reste point-agent :
le modèle du corps sur murs/plafonds et son oracle MotionPlan sont encore à définir/implémenter.
Preuves et mesures du lot : `build/surface-scratch-*`.

Validation : 65/65 tests natifs complets, 55/55 minimaux, deux régressions sous MSVC,
cent répétitions des tests Surface/admission sous Linux, suites Java 25 Linux/Windows et six
scénarios Minecraft simulés sans échec ni skip. Les deux consommateurs SDK installés passent,
ainsi que Clang strict sur sept unités et les contrôles de configuration/documentation/format.
Valgrind Surface : 72 392 allocations/libérations, zéro erreur et zéro octet retenu en sortie.

Le compteur historique `65350` était périmé : l'exécutable précédent du lot `fallback-steering`
retourne déjà `62150`, confirmé par GCC et MSVC après changement. La baseline impose désormais
ce compteur et les tailles de scène/nombre de requêtes au lieu de vérifier seulement leurs clés.
Mesure après changement, cinq exécutions GCC 13 Release fixées au CPU 0 : médiane build 13,8651 ms,
50 requêtes 20,5222 ms, soit 410,443 µs/requête ; les moyennes des runs vont de 404,777 à 413,795 µs.
Ces valeurs actualisent la télémétrie, sans comparaison de vitesse avec le binaire précédent Debug
et sans prétendre mesurer des millions de triangles, le suivi ou le budget global complet.

### Admission des recherches SVO — `volume-scratch`

La régression initiale reproduit huit contournements du ledger épuisé : A*, Theta*, Lazy Theta*
et A* cinématique, chacun avec et sans hiérarchie. La correction réutilise `BudgetAllocator`
pour les maps, sets et files de priorité, sans changer les fonctions de coût ni les règles de
relaxation. L'admission porte sur la capacité demandée avant allocation, y compris les buckets
et le chevauchement ancien/nouveau buffer. Une ressource par requête reste vivante pendant la
reconstruction et le repli éventuel hors corridor hiérarchique ; elle ne sort jamais dans un Path.
Les quatre algorithmes partagent le même point de traduction de `MemoryBudgetExceeded` en
`budgetExceeded`, sans confondre un échec système d'allocation avec un refus de quota.

Les tests comparent le résultat admis à la référence sans budget, point par point, avec mêmes
longueur et expansions ; ils vérifient pression graduée, libération et relance sans rebuild,
annulation après expansion et priorité des interruptions déjà demandées. Le contrat Engine/C/Java
utilise le réglage existant `maximumRetainedBytes`, sans nouvelle structure ABI ni algorithme Java.
Les preuves de validation de ce lot sont conservées sous `build/volume-scratch-*`.

Validation : 65/65 tests natifs complets et 55/55 minimaux, deux consommateurs SDK installés,
compilation de la DLL MSVC, suites Java 25 Linux/Windows et six scénarios Minecraft simulés
(zéro échec, zéro skip). Cent répétitions du test pathfinding passent ; Valgrind relève
147 530 allocations/libérations, zéro erreur et zéro octet retenu. Clang strict passe sur les
six unités modifiées, ainsi que format, contrats publics et cohérence de configuration générée.
Les benchmarks `kinematic-pathfinding` et `navigation-pipeline` conservent leurs 24 métriques
déterministes de référence. Leurs temps pris pendant les builds concurrents ne prouvent aucun
gain ni régression de vitesse ; ces benchmarks n'activent pas encore le ledger de cette régression.

Limites : projection/voisinage World, clearance, post-processing et Path retournés restent hors
de cette admission. Ni plafond RSS ni gain de vitesse ne sont revendiqués pour ce raccordement.
Le budget transversal reste ouvert dans `debt.md` ; supprimer ces calculs pour passer le test
ne serait pas une fermeture fonctionnelle.

### Voisinages bornés et projection déjà libre — `world-query-stack`

La collecte des voisins réutilise un buffer de 26 coordonnées fourni par l'appelant :
`(2r+1)^3-1 = 26` pour le voisinage immédiat `r=1`. L'ordre z/y/x, les connectivités 6/18/26,
leur normalisation historique et le test de traversabilité/rayon sont inchangés. Planning réutilise
ce buffer dans A*, Theta*, Lazy Theta* (y compris réparation du parent) et A* cinématique.
Il n'existe plus de variante native allouant un vecteur pour cette collecte. L'API C++ demande
désormais le stockage et retourne sa vue ; ses consommateurs doivent être recompilés/adaptés.
Cette primitive n'est pas exposée directement en C/Java, dont les layouts ne changent pas.

`closestFree` valide d'abord l'entrée et le budget de visites, puis retourne directement son
origine si elle est traversable. Une origine bloquée conserve la recherche BFS bornée et ses
règles de projection ; rien n'est supprimé de cette exploration. Les tests comparent 504 cas
de voisinage à une référence séparée, avant/après obstacle, avec sentinelles autour du buffer.

La mesure de référence du même benchmark, avant modification, donne pour 10 000 appels :
10 000 allocations/3 120 000 octets demandés pour les voisins, 40 000 allocations/6 960 000 octets
pour les projections déjà libres. Le compteur est partagé avec le benchmark de suivi, hors
production, et mesure les appels `operator new` scalaires, pas le RSS. Les nouvelles assertions
du benchmark exigent zéro allocation pour ces deux cas et préservent les checksums.
Logs, binaires avant/après et captures perf/flamegraphs : `build/world-query-*`.

Résultat : 50 000 allocations deviennent zéro sur les 20 000 appels locaux à rayon nul,
soit 10 080 000 octets de demandes cumulées évités, pas une baisse équivalente du pic RSS.
Quinze paires GCC 13 Release alternées sur CPU 0, après la fin des builds, donnent des médianes
de 0,59 → 0,40 µs pour les voisins et 0,10 → 0,05 µs pour l'origine libre ; médianes des réductions
appariées d'environ 33 % et 50 %. Ces micro-mesures incluent le compteur d'allocations actif :
son coût disparaît aussi avec les allocations supprimées. Elles ne prouvent donc pas ces mêmes
pourcentages de gain en production ni sur un pathfinding complet. Le cas bloqué reste comparable
(11,33 → 11,24 µs). Les flamegraphs cycles:u/DWARF capturent 833 et 1 381 échantillons ; ils
n'isolent pas les allocations très brèves des voisins. Leur disparition est prouvée par le compteur,
pas par une absence supposée dans les stacks échantillonnées. Les binaires conservés portent les
SHA-256 préfixés `fa5d9ec8dec2` (avant) et `8fe62cb051be` (après).

Validation : 65/65 tests natifs complets, 55/55 minimaux, 504 cas de voisinage, cent répétitions
des deux tests World/pathfinding, deux consommateurs du SDK installé, compilation MSVC et suites
Java 25 Linux/Windows. Les six scénarios Minecraft simulés passent sans échec ni skip, sans preuve
de jeu réel. Clang strict passe sur neuf unités, ainsi que les contrôles docs/configuration/format
et les contrats des benchmarks World/suivi. Valgrind World : 1 247 allocations/libérations,
zéro erreur et zéro octet retenu. Le compteur partagé est uniquement lié aux deux benchmarks.

Limites : un cache de clearance à rayon positif peut toujours allouer, et la projection bloquée
utilise encore des conteneurs dynamiques non admis. Cette optimisation ne ferme pas le budget
World complet et ne garantit pas un temps global de génération/pathfinding inférieur à 20 ms.

### Admission des projections World — `projection-scratch`

Défaut reproduit : deux extrémités identiques à l'intérieur d'un bloc occupé sont projetées
vers le même voxel libre avant la recherche. Le chemin trivial pouvait donc réussir avec un
ledger épuisé, alors que la BFS avait alloué sa file et son ensemble de cellules visitées.
La régression échoue sur l'ancienne implémentation avec le message
`blocked endpoint projection must not bypass a full budget via a trivial path`.

La file et l'ensemble utilisent désormais une ressource PMR empruntée à l'appelant. Planning
injecte sa ressource d'admission existante ; World ne dépend ni de Planning, ni d'un allocateur
privé, ni de l'Engine. Les index du suivi inter-volumes et ses projections de portail partagent
le même ledger. Le coût algorithmique et l'ordre BFS restent inchangés : O(V+E), avec E <= 6V
sur la grille cardinale, et O(V) de mémoire temporaire. Une origine libre conserve son retour
sans allocation ; une origine bloquée peut produire un refus de quota explicite, jamais un
faux `noPath`. Les allocations système défaillantes restent distinctes du dépassement de quota.

Les callbacks d'allocation/récupération s'exécutent hors verrou Volume. La projection retient
son State partagé, ce qui active le copy-on-write existant si un writer intervient. Elle voit
ainsi une génération cohérente sans allouer un nouveau wrapper Volume. Le planner capture la
révision avant de projeter ses extrémités et refuse leur mélange si le monde a changé. Le test
de réentrance modifie réellement le même volume dans un callback ; le test de récupération
vérifie le statut périmé, la libération des réservations et la relance sur la nouvelle génération.

Le contrat C++ ajoute un paramètre optionnel à `closestFree` et une ressource optionnelle aux
settings spatiaux : les consommateurs C++ doivent recompiler. Aucun layout C/Java ne change ;
l'Engine utilise son budget existant. La ressource ne s'échappe pas dans les résultats retournés.
Elle doit vivre pendant l'appel et accepter le modèle de concurrence de son utilisateur.

Limites : caches de clearance, sorties de batch/Path, sélection du graphe inter-volumes,
post-processing, copies de mutation concurrente et métadonnées des allocateurs ne sont pas
couverts. Le polling d'annulation à l'intérieur de la BFS n'est pas ajouté ici. Ce correctif
d'admission ne revendique pas de gain de vitesse ni de plafond RSS global.

Validation : 65/65 tests natifs complets et 55/55 minimaux ; les tests World/pathfinding passent
25 répétitions chacun. Deux consommateurs externes compilent et passent contre le SDK installé.
Java 25 passe sur Linux et Windows avec un refus explicite `volume projection scratch` remonté
de l'Engine. Les six scénarios Minecraft simulés passent sans échec ni skip (pas de validation
en jeu réel). Clang strict passe sur les cinq unités de production et les trois unités de test/
consommation, ainsi que les contrôles format, documentation et configuration. Valgrind World
observe 3 046 allocations/libérations, zéro erreur et zéro octet encore alloué en sortie.

Quinze paires Release alternées, sur CPU 0 hors compilation, comparent le binaire précédent
`8fe62cb051be` au nouveau `67a89d82914f` (préfixes SHA-256). Le cas bloqué passe en médiane de
11,21 à 12,77 µs (+1,56 µs, environ +14 %) : le port PMR et la rétention de génération ont un
coût mesurable sur cette micro-scène. Les voisins restent à 0,39 µs et le point déjà libre à
0,05 µs à la précision du benchmark ; leurs compteurs restent à zéro allocation. Les invariants
de connectivité sont inchangés (16 384 voxels accessibles, 15 360 retirés). Ce résultat justifie
de conserver la prochaine optimisation du chemin d'allocation comme chantier mesuré, et non
d'annoncer une accélération. Les requêtes Engine sous pression et les grands mondes ne sont pas
représentés par ces micro-temps ; aucune extrapolation globale n'est faite.

### Validation géométrique des rails guidés — `guided-collision`

L'audit d'atterrissage distingue trois responsabilités : le host observe la réalisation physique
de l'action, Motion/Engine vérifient le support de destination et la provenance du plan, et le
générateur de liens doit contrôler sa géométrie. Minecraft observe déjà le décollage puis le
contact au sol ; ajouter un autre automate de contact dans ses bindings ne ferme pas le troisième
maillon. Le helper guidé construisait seulement un descripteur : aucune donnée de collision ne
pouvait lui être fournie. Le test de référence montre qu'il émet un rail alors que l'oracle de la
scène rejette son segment intérieur. Il s'agit d'un contrat manquant, pas d'un rayon mal configuré.

`buildGuided` et `addGuided` demandent désormais un `TrajectoryConstraint` et acceptent un rayon
d'agent explicite. Le builder valide la polyline exacte, y compris ses extrémités, sans accès au
graphe. Si P est l'union de ses segments et B(r) la boule de rayon r, alors
`P + B(r) = union_i (segment_i + B(r))` : vérifier chaque balayage complet suffit pour cette
géométrie, sans échantillonner approximativement l'intérieur et sans inflation de courbure.
Le retour est vérifié séparément pour un rail bidirectionnel, car le contrat d'oracle n'impose
pas la symétrie. N sommets donnent N tests de couverture et N-1 balayages (2(N-1) bidirectionnels),
O(1) mémoire supplémentaire hors vector d'entrée transféré et travail interne de l'oracle.

La révision de collision est contrôlée autour de la validation. Engine capture l'identité et la
révision des deux providers, calcule hors verrou writer, puis recontrôle ces provenances et le
stamp de collision avant publication transactionnelle. Un provider qui annonce une révision zéro
doit respecter son contrat d'immuabilité ou être remplacé dans le registre. Les rejets ne publient
pas de lien partiel et n'effacent pas les enregistrements déjà présents. Une modification externe
faite pendant un callback n'est pas annulée : c'est le nouveau lien devenu périmé qui est refusé.

Migration : les consommateurs C++ doivent fournir l'oracle, recompiler et préciser le rayon
quand le corps n'est pas ponctuel. Aucun handler physique, registry d'actions, type de collision
parallèle ou copie du rail n'est ajouté. Les layouts C/Java ne changent pas : l'enregistrement
authored existant n'est pas requalifié en validation automatique. Le helper C++ n'est pas encore
exposé avec son oracle retenu en C/Java.

Limites : une spline ou un mouvement réel qui s'écarte du rail doit être validé séparément ; les
coins de la polyline ne prouvent pas le respect des accélérations. Corps non sphériques, support
physique d'atterrissage, validation en jeu et invalidation future de la collision restent ouverts.
Ce lot ne change ni les touches Minecraft, ni le lissage/corridor de sa navigation Ground.

Validation : régression rouge avant changement de contrat, puis 65/65 tests natifs complets et
55/55 minimaux. Le builder couvre cinq positions d'obstacle (extrémités/sommets/intérieurs),
l'espace inconnu, le rayon positif et invalide, l'asymétrie directionnelle, les révisions et des
rails de 2/3/64/1 024 points avec exactement 2(N-1) balayages bidirectionnels. La publication
couvre collision modifiée après validation, provider remplacé/révisé, préservation et relance.
Les deux scénarios natifs passent 25 répétitions chacun. Valgrind : zéro erreur et zéro octet
restant, pour le builder (284 allocations/libérations) et le runtime minimal (65 720).
Clang strict passe sur les deux unités de production, les deux scénarios et le consommateur SDK.
Deux consommateurs externes passent contre les headers/libs installés ; les suites Java 25
Linux/Windows et les six scénarios Minecraft simulés passent également, sans preuve de jeu réel.
Le format et les contrôles docs/configuration passent. Aucun gain de temps n'est revendiqué :
les balayages ajoutent un travail nécessaire, dont l'oracle conserve ses propres coûts et budgets.

### Raccordement des rails guidés à l'Engine — lot `guided-engine`

`NavigationEngine::connectGuidedRegions` accepte le descripteur complet, un
`TrajectoryConstraint` emprunté et le rayon sphérique. Le service utilise le même orchestrateur
transactionnel que les helpers, sans reconstruire les tangentes, vitesses, coûts ou données hôte.
`validateGuided` est le contrôle commun aux données authored et au builder. Il exige l'égalité
des endpoints du lien avec ceux du rail : certifier une autre polyline ne serait pas une preuve.

La preuve géométrique reste l'union des balayages des segments, avec un appel par orientation
requise, O(N) appels et O(1) mémoire auxiliaire hors descripteur et transaction. Le plan de
publication capture les identités/révisions avant l'oracle puis les recontrôle avant commit.
Les callbacks géométriques ne sont pas exécutés sous le verrou de préparation de l'Engine.
Cela ne certifie ni une spline substituée par l'hôte, ni les accélérations/contact physique,
ni l'occupation future. L'oracle n'est pas conservé. L'entrée authored non validée reste explicite.

Régressions : `kinematic-link-builder` contrôle les endpoints divergents ; `spatial-runtime`
contrôle la conservation des métadonnées ; `navigation-engine` contrôle la façade, le nombre
exact de balayages, l'obstacle et la suppression d'une région pendant le callback. L'exposition
C/Java de cet oracle reste ouverte : ne pas confondre la façade C++ avec la clôture des bindings.

Validation du lot : 65/65 tests natifs complets et 55/55 minimaux, deux consommateurs du SDK
installé (dont un appel réel à `connectGuidedRegions`), suites Java 25 Linux/Windows et six
scénarios Minecraft simulés. Les trois scénarios ciblés passent chacun 25 répétitions. Valgrind
sur `navigation-engine` : zéro erreur et zéro octet restant, 2 876 allocations/libérations.
Clang strict passe sur les quatre unités de production, les trois tests et le consommateur SDK ;
les contrôles docs/configuration passent. La DLL Windows a été reconstruite. Ces résultats ne
prouvent ni l'exécution en jeu réel ni un gain de performance ; aucun gain chiffré n'est revendiqué.

### Oracle guided C/Java — `guided-abi`

La façade validée est exposée par une seule fonction ABI 1.27. Le contrat `TrajectoryConstraint`
reste au kernel ; C transporte trois callbacks synchrones et Java les adapte via FFM. L'adaptateur
C copie le petit descripteur de fonctions et traduit les valeurs, sans approximation géométrique
ni nouvelle logique de publication. Le rail passe une seule fois dans le validateur existant.
La géométrie doit couvrir tous les segments ; un oracle permissif à tort ne fournit aucune preuve.

Les pointeurs de callback désignent des valeurs locales, empruntées uniquement pendant l'appel.
Le côté Java les copie immédiatement en valeurs Java et ferme son arena au retour. Toute exception
de callback entraîne un refus côté natif avant publication ; l'exception originale est réémise
une fois de retour en Java. La protection de handle commune interdit la fermeture de l'Engine
pendant cet emprunt, sans tenir un verrou Java pendant l'exécution de l'oracle. Elle ne prétend
pas rendre le SDK entier multithread-safe. Les anciennes entrées authored restent distinctes.

Le coût supplémentaire est le transport FFM, O(N) callbacks et allocations de valeurs Java selon
la longueur du rail ; aucun gain de performance n'est revendiqué. Pour les grands volumes, un
oracle natif restera préférable à un callback triangle par triangle. Le budget global, la
génération balistique étrangère et la recertification après mutation future restent ouverts.

Régressions : `c-api-guided-links` teste les trois erreurs de callback, le refus géométrique,
le booléen invalide, le stamp modifié, la structure courte, le callback absent, les endpoints
divergents et la relance sans ID intermédiaire publié. `JavaGuidedLinkTest` teste les mêmes
frontières de transport, les exceptions originales, `Error`, le stamp nul, le thread d'appel,
la fermeture réentrante et la réutilisation de l'Engine. Les tailles/offsets sont comparés aux
compilateurs natifs, et les anciennes tables ABI restent soumises aux tests de compatibilité.

Validation du lot : 66/66 tests natifs complets, 56/56 minimaux, deux consommateurs SDK installés,
suites Java 25 Linux/Windows avec appels FFM réels, six scénarios Minecraft simulés. L'ABI 1.27,
ses offsets et le nouvel export sont vérifiés ; les précédents contrats restent valides. Clang
strict, format, Javadoc stricte et contrôles docs/configuration passent. Le test C passe 25
répétitions ; Valgrind ne détecte aucune erreur ni mémoire restante (189 allocations/libérations).
La DLL MSVC et son outil de layout ont été reconstruits. Aucun essai Minecraft réel ni comparatif
de vitesse n'est inclus dans cette validation.

### Contact frais à l'atterrissage — `landing-contact`

Défaut reproduit dans le rejeu Minecraft : le host confirme un atterrissage, puis perd le contact
avant l'update natif suivant. Une position à seulement 0,01 unité au-dessus du sol reste compatible
avec la tolérance du corridor ; elle ne prouve pas un contact physique. La régression ajoutée
échouait sur la reprise du segment suivant. Le contrat corrigé conserve deux validations distinctes :
contact observé dans la simulation **et** appartenance géométrique au support de destination.

`MovementState.support` transporte une observation `unknown/unsupported/supported`. Une politique
`requireLandingSupport`, capturée au début de l'action, impose `supported` quand le kernel consomme
le succès. Elle est inactive par défaut pour ne pas assimiler tous les domaines au sol. Minecraft
l'active sur les links Ground et fournit `PlayerFrame.onGround`, sans réimplémenter l'admission.
Les modes callback et externe utilisent la même décision O(1), sans allocation ; le timeout reste
prioritaire. L'observation invalide n'est ni déduite d'une vitesse nulle ni réparée par projection.

ABI 1.28 et Java exposent observation, politique et exigence capturée. Un seul décodeur natif lit
`MovementState` pour le contrôleur autonome et l'Engine. Les anciens préfixes C restent acceptés,
avec contact inconnu et politique désactivée lorsqu'ils ne fournissent pas les nouveaux champs.
La table de fonctions reste inchangée. Tests : matrice de 24 cas callback/externe, exigence active
ou non, trois observations et échéance atteinte ou non ; préfixes C, valeur étrangère invalide,
transport Java et sept scénarios Minecraft simulés. Il s'agit d'une correction de fiabilité,
pas d'un gain de performance revendiqué. La certification des corps non sphériques, la stabilité
future du sol et l'exécution Minecraft réelle restent à démontrer dans KIN-001.

Validation du lot : 66/66 tests natifs complets, 56/56 sans Ground/avoidance, deux consommateurs
du SDK installé, suites Java 25 Linux/Windows avec layout ABI réel et sept scénarios Minecraft
simulés. Les deux tests d'actions passent dix répétitions chacun. Valgrind ne trouve ni erreur
ni allocation restante dans `action-lifecycle`, `c-api` (préfixe MovementState alloué sur exactement
68 octets) et `provider-link-motion`. Clang strict sur les neuf unités C++ modifiées et le test C,
format, Javadoc, documentation des 99 headers/14 stratégies et configuration passent. Le seul
changement de baseline numérique est le zéro d'initialisation du nouveau champ d'information ABI,
pas une valeur de réglage produit. La DLL Windows finale a été reconstruite et rejouée.

### Rails immuables partagés et admis — `link-sharing`

**Décision : adopter.** Le profil de republication montrait des copies de `Vec3` dans les
enregistrements, checkpoints et orientations avant même toute recherche. Hypothèse vérifiée :
un rail inchangé n'a pas à être recopié lorsqu'un provider est republié. Le registre transfère
son buffer dans un payload immuable unique ; les snapshots/checkpoints partagent son ownership.
Les orientations empruntent le même payload et ne portent qu'un sens. L'assembleur inverse
uniquement la copie du rail sélectionné, avec échange/négation des tangentes, sans modifier
l'enregistrement ni les autres lecteurs. Aucun point, sens ou métadonnée n'est supprimé.

Pour T links totalisant P points, une publication conserve O(T) métadonnées, sans O(P) copie de
rails. Une contrainte de résultat de K points coûte toujours O(K) : l'API publique restitue une
valeur indépendante. Le ledger admet `sizeof(payload) + capacity(guidePoints) × sizeof(Vec3)`
avant la nouvelle allocation de payload ; l'entrée déjà possédée est déplacée. Un lecteur ancien
conserve sa charge après remplacement/suppression du link ou destruction du planner. Sous le
verrou du registre, le refus est immédiat, sans callback d'éviction réentrant. Les coûts des
conteneurs, control blocks, buffers d'entrée et résultats restent distincts : pas de plafond RSS
revendiqué. La génération automatique conserve encore son export temporaire de transitions.

Scène reproductible `multi-domain-benchmark --link-publication` : 64 links bidirectionnels de
4 096 points, 30 transactions de remplacement du même provider, préparation hors mesure.
Le benchmark vérifie les 4 096 points dans les deux sens après publication. La sonde des
allocations C++ scalaires mesure **474 152 880 → 450 240 octets cumulés** et **10 500 → 1 080
allocations** sur les republications, soit −99,905 % d'octets. Ce n'est ni le pic mémoire, ni le
temps de construction Ground, ni une mesure de gameplay. Le contrat de régression refuse que
ces 30 republications allouent autant qu'une seule copie intégrale des rails ; il ne dépend pas
de la vitesse de la machine. Il est raccordé aux contrats CTest des benchmarks.

Trois passages Release alternant les binaires avant/après donnent 195,271–199,128 ms contre
0,112–0,161 ms pour les 30 publications, avec les mêmes compteurs à chaque passage. Le kernel
est compilé en Release et le pilote en `-O2` dans les deux binaires ; la baseline conserve le
kernel de `8b62e897`. En Debug, la même scène donne 638,91 → 1,484 ms. Ces petits échantillons
ne constituent pas une distribution de latence en production. Le gain d'allocations est la
métrique du commit ; le calcul des meshes et les performances Minecraft restent hors mesure.

Les captures `perf` CPU-clock/DWARF et flamegraphs sont sous `build/link-sharing-before.*` et
`build/link-sharing-after.*`. Le profil avant contient 517 échantillons ; le travail après étant
beaucoup plus court, ses 36 échantillons ne permettent pas une attribution fine des coûts
restants. Les compteurs d'allocations et l'absence de duplication des buffers sont les preuves
principales, pas la comparaison de la largeur de ces deux flamegraphs.

Régressions : saturation de l'admission avant insertion/mise à jour, ancien graphe inchangé,
capacité réservée supérieure à la taille, partage physique des deux sens, checkpoint sans
double charge, rollback, coexistence ancien/nouveau payload et dernier lecteur survivant au
registre. C et Java vérifient le statut mémoire sur le même chemin Engine, sans nouveau champ
ABI ni politique dupliquée. Le timeout des portails est contrôlé séparément de la restitution
du scratch, puis la suppression du portail vérifie la restitution de sa charge persistante.

Validation : 66/66 tests natifs complets et 56/56 sans Ground/avoidance ; contrat CTest de
republication exécuté ; trois tests de graphes/portails/links répétés vingt fois ; deux
consommateurs du SDK installé. Java 25 Linux et Windows passent avec la bibliothèque réelle ;
les sept scénarios Minecraft simulés passent sur la DLL Windows reconstruite. Valgrind ne
signale aucune erreur ni allocation restante dans `multi-domain` (740 allocations/libérations),
`continuous-portals` (687) et `c-api-guided-links` (233). Le linter strict des neuf unités C++
et du test C, la documentation structurée, Javadoc et les contrôles de configuration passent.
Logs et mesures : `build/link-sharing-*`. Ni exécution en jeu ni plafond mémoire global validés
par ce lot ; les exclusions restent consignées dans PUB-001.

### Mutations isolées avec rollback commun — `graph-mutation`

**Décision : adopter, correction préalable à l'admission des métadonnées.** Une allocation ratée
hors `GraphTransaction` laissait parfois le registre modifié derrière l'ancien snapshot. La
génération automatique pouvait même publier le nouveau provider avant l'échec de ses connexions.
Les appels mutateurs isolés du planner utilisent désormais le scope existant ; ceux d'un batch
explicite le rejoignent sans checkpoint additionnel. La préparation du rapport retourné précède
le commit. Un remplacement de domaine incompatible est refusé avant toute suppression des links
générés. Les deux branches de génération immédiate dupliquées sont retirées : la réconciliation
est effectuée au commit dans les deux modes.

Invariant : après exception d'un appel isolé, graphes publiés, registre, providers et propriété
des links générés restent à l'état précédent ; les identifiants consommés ne sont pas réutilisés.
Dans un batch explicite, son propriétaire doit laisser le scope s'abandonner après exception.
Coût : O(providers + transitions) de métadonnées de checkpoint pour un appel isolé, payloads
partagés ; aucun checkpoint supplémentaire pour ses appels internes ou ceux d'un batch existant.
Ce n'est pas un gain CPU et ces métadonnées restent à admettre dans le ledger global.

`multi-domain-publication` injecte successivement un échec sur chaque allocation des dix mutations,
avec et sans génération automatique (20 variantes), contrôle séparément le snapshot et le registre
dans une transaction suivante, puis rejoue l'opération. Le remplacement de domaine invalide est
testé seul et dans un batch. Les régressions échouent contre le SDK préservé de `c5ed616e`.
Le balayage exige une injection effective : Valgrind doit utiliser
`--soname-synonyms=somalloc=nouserintercepts` pour ne pas remplacer le hook de l'exécutable.
Sans cette option, un passage « vert » sans panne injectée n'est pas une preuve du rollback.
Les sources du test restent indépendantes de Ground et aucun point d'injection n'est ajouté au kernel.

Le benchmark ajoute `--standalone-publication` à la même scène de 64 rails × 4 096 points et
30 remplacements. Comparaison des kernels Debug `c5ed616e`/corrigé avec le même pilote `-O2` :
mode isolé 930 → 1 080 allocations et 398 160 → 450 240 octets cumulés, soit 1 736 octets
additionnels par remplacement pour son checkpoint. Un passage donne 1,091 → 1,210 ms ; ce
petit échantillon n'est pas un percentile de production. En batch explicite : 1 080 allocations
et 450 240 octets avant/après, donc le partage des rails reste intact. Aucun gain de vitesse
n'est revendiqué pour ce correctif ; regrouper les mutations reste le contrat efficace.

Validation : suites natives 67/67 complètes et 57/57 minimales ; injections GCC et MSVC ;
Java 25 Linux/Windows et sept scénarios Minecraft simulés sur la DLL reconstruite. Documentation
structurée, format et linter strict des unités modifiées passent. Traces de reproduction,
injection, mesures et validation : `build/graph-mutation-*`. Ce lot ne ferme pas l'admission des
métadonnées du graphe dans le ledger, ni l'atomicité de toutes les mutations Engine/World.
Les deux consommateurs du SDK installé passent également. Le contrôle Valgrind final, avec
injection active, compte 42 183 allocations/libérations, aucune erreur et aucun octet restant.

### Réparation des points de fitting au bord Ground — `ground-turn`, 8 septembre 2026

**Décision : adopter, correctif géométrique sans gain CPU revendiqué.** Le fixture
Minecraft `previewPreservesATurnAndTheExplicitDiscreteFallback` est extrait dans
`native/tests/ground_trajectory_tests.cpp::previewGroundTurn`. Géométrie de quatre
triangles, links désactivés, rayon 0,2, hauteur 1,8, raster 0,25 × 0,1, départ
`(-3, 0, 0)` et arrivée `(0, 7, 0)` : le test natif reproduit le refus initial.

L'oracle est cohérent : le chemin sélectionné contient le sommet du bord intérieur
`(-1.5, 2.25, 0.1)`. Ses segments de rayon nul sont supportés ; leur enveloppe
cubique, même réduite d'environ 0,0108 à 0,0000026, touche encore la frontière.
Les douze réductions de tangentes gardent ce point fixe. Le corridor, le support
et les prédicats de collision ne sont donc pas assouplis pour contourner le refus.

Le fitter commun garde le Path source complet et prépare séparément ses points
internes. Lors d'un échec, il essaie deux positions sur la bissectrice de jambes
incidentes de même longueur : d'abord vers l'extérieur du virage concave, puis
vers l'intérieur pour un bord convexe. Le déplacement est borné par la plus
courte jambe source. Chaque point dispose d'une seule paire de candidats non nuls,
dans les itérations de réparation existantes ; les extrémités restent exactes.
Les voisins déjà réparés permettent de dégager les points densifiés d'un bord droit.
Un déplacement nul ne consomme pas cette tentative. Les deux segments incidents
sont contrôlés avant de retenir le candidat ; toute la courbe est ensuite refittée
et recertifiée, avec une tangente commune à chaque raccord. La réduction des
tangentes reprend lorsqu'aucun point ne bouge. Aucun résultat partiel n'est publié.

Coût : scratch O(points source + échantillons), au plus quatre vérifications de
segments supplémentaires par point intérieur pour la paire de candidats. Le
plafond d'itérations borne la propagation sur les longs bords ; ce correctif n'est
pas un solveur complet de toutes les courbes géométriquement réalisables. Le
budget d'échantillons, l'inset corporel, les trous, les étages et les changements
de stamp gardent leurs refus explicites. Aucun changement ABI ou réglage produit.
Le contrat normatif est dans `navigation_trajectory.h`.

Validation géométrique : 16 L rasterisés (demi-largeur 2 ou 0,75 ; translation
nulle ou `(64, -32, 4)` ; miroir ou non ; parcours dans les deux sens), plus le
bord convexe synthétique. Chaque courbe contrôle 2 001 échantillons : support,
cordes, endpoints exacts, absence de retour en arrière et tangentes régulières.
Sur les L, courbure maximale mesurée entre 3,672 et 20,584 et produit scalaire
minimal entre tangentes successives supérieur à 0,99863. Ce sont des mesures
spatiales, pas des bornes de jerk ou une preuve de confort physique. La courbe
convexe se simplifie en droite. L'inset impossible conserve `fittingFailed`, et
les 16 budgets de deux échantillons conservent `sampleBudgetExceeded` avec la route
et le snapshot source intacts. Le test Java n'accepte plus un échec de fitting
imprévu dans la branche au budget normal.

Reproduction et résultats locaux : `build/ground-turn-before.log`,
`build/ground-turn-probe.log`, `build/ground-turn-variants.log`. Le fixture et ses
assertions sont versionnés ; les logs ne sont pas nécessaires pour le rejouer.
La suite native complète GCC 13/WSL passe 74/74 tests, et la configuration minimale
Release sans Ground/avoidance passe 64/64 tests. Java 25 passe sa suite ABI réelle ;
le module Minecraft passe 17 tests natifs et 13 tests ordinaires, zéro échec/ignoré.
Le test renforcé exerce bien la branche certifiée et la branche au budget épuisé.
Le format complet passe sur 496 fichiers avec clang-format 22 ; clang-tidy 22 ne
signale aucun défaut first-party dans le fitter, l'oracle Ground, le raffinement
des portails et la régression. Les 99 headers/14 contrats documentés sont vérifiés.
Preuves : `build/ground-turn-final-tests.log`, `build/ground-turn-minimal-final-tests.log`,
`build/ground-turn-bindings-final.log`, `build/ground-turn-java-tests.log`,
`build/ground-turn-tidy22.log`, `build/ground-turn-format-full.log`.

Les régressions `ground-trajectory` et `trajectory-shape` passent aussi comme
exécutables Windows ARM64, liés aux kernels sans Engine, avec LLVM-MinGW 20260826
(Clang 23). La compilation de la DLL Engine reste bloquée par l'absence de
`atomic<shared_ptr>` dans sa libc++ : ni ABI Java Windows ni suite Windows complète
annoncée pour ce lot. Logs : `build/ground-turn-windows-ground.log`,
`build/ground-turn-windows-shape.log`, `build/ground-turn-windows-current.log`.

Cette validation a révélé six promotions float → double implicites, un include
`cstddef` manquant dans le backend avoidance et un contrat printf absent du logger
Ground. Les promotions sont rendues explicites ; l'attribut de format vérifie les
appels et a permis de corriger `%d` appliqué à un compteur de taille pointeur.
Le compteur est désormais transporté en `long long` avec `%lld`, sans troncature.
Deux ordres d'includes de tests ont également été normalisés. Aucun warning n'est
désactivé pour ces corrections. L'audit global du linter, la validation Minecraft
réelle et le confort global restent ouverts.

### Reprise Ground partagée et métriques de replay — `replay-refinement`, 8 septembre 2026

Constat : le client synchronisait une fois les raffinements en attente après un
échec de requête ; le runner abandonnait dès cet échec. Son chronomètre de requête
incluait en outre copies de route/plan, debug et diagnostic monolithique. Le fichier
historique à 211 points n'est pas disponible sur cette machine ; aucune conclusion
sur son corridor natif n'est possible.

Décision **adopter** : `GroundNavigationQuery` possède ce cycle unique côté
adaptateur : essai initial, synchronisation seulement après échec avec raffinement
en attente, dernier essai. La publication finale et son exception sont conservées.
Une annulation, une interruption ou une erreur de liaison ne déclenche aucune
reprise supplémentaire. Les callbacks conservent l'ownership des agents : toute
tentative échouée ferme ses ressources avant la synchronisation. Cette politique
ne fait ni recherche ni fitting Java ; le natif conserve le raffinement et le plan.

Le runner conserve `build_ms` pour les préparations, raffinement compris, et
`query_ms` pour les seuls appels streaming `agent.navigate`, succès ou échec.
`snapshot_ms` mesure les copies route/MotionPlan, `diagnostic_ms` le debug et la
comparaison monolithique. `query_attempts` rend visible la reprise. La création et
la fermeture d'agent ne sont pas incluses dans ces temps de phase. Le diagnostic
utilise maintenant la même politique d'atterrissage et le même contrôleur que le
client ; il ne remplace jamais un résultat streaming échoué. Un échec de capture
debug n'écrase plus l'exception de la requête.

Scène : deux salles reliées par six mètres de sol étroit, six triangles. La baseline
échauffée avec l'ancien runner échoue en coarse tandis que le monolithique trouve
102 points. Le nouveau runner réussit ; la télémétrie confirme deux appels sur les
reprises échauffées. Le raffinement étant asynchrone, sa publication peut devancer
le premier appel et permettre un succès immédiat. Les régressions ne dépendent donc
pas de la vitesse du scheduler pour imposer cet ordonnancement : la limite de reprise
et les exceptions sont également testées avec des métadonnées contrôlées.

Validation : 14 tests replay sur la vraie ABI Linux couvrent quatre largeurs de
0,8 à 1,1 bloc, succès et échec, cache, annulations, limite stricte et chronomètres
avec horloge contrôlée. Avec links désactivés, un passage de largeur 1 déplacé de
2 blocs conserve la même longueur en streaming raffiné et en monolithique (tolérance
0,01), aucune action et des cordes échantillonnées contenues dans le sol. Cette
scène d'une tuile ne certifie ni un corps continu, ni les coutures, ni les actions.
Preuves : `build/replay-refinement-probe.log`, `build/replay-refinement-before.log`,
`build/replay-refinement-after.log`, `build/replay-refinement-parity-tests.log`.
La validation finale compte 66 tests : 14 replay ABI, 17 navigation ABI, 13 navigation
et 22 testkit, zéro échec/ignoré ; compilation stricte Java 25, Spotless et architecture
verts (`build/replay-refinement-final-tests.log`).
Aucun gain CPU ni validation physique en jeu n'est revendiqué ; les temps avant/après
ne sont pas comparables, puisque le diagnostic est désormais séparé.

## Corpus de référence

Ce corpus privilégie les documentations des produits et les publications originales. Une technique
n'entre pas dans BeyondTheStars parce qu'elle est connue : elle entre si elle gagne sur nos scènes,
respecte nos invariants et reste portable.

### Middlewares et moteurs

- Mercuna : [Ground Navigation Features](https://mercuna.com/ground-navigation/features/),
  [Ground UE User Guide](https://mercuna.com/documentation/ground-nav-ue4-user-guide/),
  [3D UE User Guide](https://mercuna.com/documentation/unreal-user-guide/),
  [Any Surface UE User Guide](https://mercuna.com/documentation/any-surface-navigation-ue-user-guide/),
  [3D Navigation Features](https://mercuna.com/3d-navigation/features/).
- Recast/Detour : [architecture, corridor et string-pulling](https://recastnav.com/md_Docs_2__1__Introduction.html),
  [navmeshes tuilés](https://recastnav.com/),
  [comparaison watershed/monotone/layers dans le code officiel](https://github.com/recastnavigation/recastnavigation/blob/main/RecastDemo/Source/Sample_SoloMesh.cpp).
- Unity : [mise à jour asynchrone, hash des sources et rebuild incrémental](https://docs.unity3d.com/6000.0/Documentation/ScriptReference/AI.NavMeshBuilder.UpdateNavMeshDataAsync.html).
- Unreal Engine : [Navigation System](https://dev.epicgames.com/documentation/en-us/unreal-engine/navigation-system-in-unreal-engine).

### Recherche de chemin et réparation

- Hart, Nilsson, Raphael : [A Formal Basis for the Heuristic Determination of Minimum Cost Paths](https://ai.stanford.edu/~nilsson/OnlinePubs-Nils/PublishedPapers/astar.pdf).
- Nash, Daniel, Koenig, Felner : [Theta*: Any-Angle Path Planning on Grids](https://ocs.aaai.org/Library/AAAI/2007/aaai07-187.php).
- Nash, Koenig, Tovey : [Lazy Theta* en 3D](https://ojs.aaai.org/index.php/SOCS/article/view/18152).
- Botea, Müller, Schaeffer : [Near Optimal Hierarchical Path-Finding](https://webdocs.cs.ualberta.ca/~mmueller/ps/2004/hpastar.pdf).
- Koenig, Likhachev : [D* Lite](https://aaai.org/papers/00476-aaai02-072-d-lite/).
- Cui, Harabor, Grastien : [Polyanya, chemin euclidien optimal sur navmesh](https://www.ijcai.org/proceedings/2017/70).

### Volumes, index spatiaux et millions de triangles

- Laine, Karras : [Efficient Sparse Voxel Octrees](https://research.nvidia.com/publication/2010-02_efficient-sparse-voxel-octrees)
  et [rapport technique étendu](https://research.nvidia.com/sites/default/files/pubs/2010-02_Efficient-Sparse-Voxel/laine2010tr1_paper.pdf).
- Karras : [construction parallèle de BVH, octrees et k-d trees](https://research.nvidia.com/publication/2012-06_maximizing-parallelism-construction-bvhs-octrees-and-k-d-trees).
- OpenVDB : [structure sparse hiérarchique](https://www.openvdb.org/about/) et
  [topologie, tiles, voxels et accessors](https://www.openvdb.org/documentation/doxygen/overview.html).
- Intel Embree : [kernels géométriques CPU](https://www.embree.org/), utilisés uniquement comme
  candidat/référence de benchmark avant toute dépendance.
- NVIDIA OptiX : [build, update et compaction des structures d'accélération](https://raytracing-docs.nvidia.com/optix9/api/group__optix__host__api__acceleration__structures.html),
  candidat GPU volontairement différé.

### Géométrie, mouvement et avoidance

- Shewchuk : [prédicats géométriques adaptatifs robustes](https://people.eecs.berkeley.edu/~jrs/papers/robust-predicates.pdf).
- Flash, Hogan : [minimum jerk](https://pubmed.ncbi.nlm.nih.gov/4020415/).
- van den Berg et al. : [Optimal Reciprocal Collision Avoidance](https://gamma-web.iacs.umd.edu/ORCA/).

## Règle de mise à jour de ce document

Chaque changement de stratégie doit renseigner : source ou hypothèse, invariant protégé, scène de
benchmark, baseline, mesure après changement et décision `adopter/rejeter`. Les chiffres Mercuna non
publiés ne peuvent jamais servir de baseline ; seules nos mesures reproductibles le peuvent.

## Documentation code-first et extinction de la dette

`strat.md` définit les décisions transversales et leur ordre. Dès qu'une stratégie est implémentée,
son contrat normatif vit au plus près du code qui la possède, dans le header public C++ ou le contrat
interne de module lorsqu'elle n'est pas exposée. La documentation Doxygen de chaque stratégie doit
indiquer obligatoirement :

1. entrées, sortie et propriétaire du lifecycle ;
2. invariants de correction et de qualité naturelle ;
3. complexité temps/mémoire attendue et budgets configurables ;
4. comportement en annulation, budget dépassé, rebuild et fallback ;
5. tests/oracles et benchmark qui autorisent son remplacement.

La règle de cohérence est `stratégie -> contrat de code -> test -> mesure`. Une capacité sans l'un
de ces quatre maillons reste `expérimentale` et ne peut pas être annoncée comme terminée. Les docs API
sont générées depuis ces contrats. Les anciennes matrices manuelles Mercuna, audits actifs et listes
de fonctionnalités sont remplacées par ce document ; les audits datés restent des archives historiques
et portent explicitement leur statut non normatif.

La dette est considérée éteinte uniquement lorsque les conditions suivantes sont simultanément vraies :

- aucun `TODO`, `FIXME`, `HACK` ou fallback silencieux dans le code de production ;
- zéro warning sur **tous** les kernels propriétaires, Ground inclus, sans lane advisory ;
- zéro paramètre produit caché hors schéma/configuration ;
- zéro responsabilité algorithmique dupliquée entre kernel, ABI, Java et les hôtes ;
- aucun chemin chaud monolithique lorsqu'une révision locale suffit ;
- aucune allocation non bornée par une politique de ressource ;
- aucune documentation active contredisant le code ou `strat.md` ;
- chaque public API possède ownership, thread-safety, erreurs et version ABI documentés ;
- format, lint, sanitizers, replays, tests multi-domain, ABI et Java sont verts ;
- les benchmarks vérifient leur résultat et possèdent des seuils de régression temps **et** mémoire.

Supprimer un commentaire, un test ou un rapport ne rembourse jamais une dette. La dette disparaît
quand la cause est remplacée, tous les consommateurs migrés et l'ancien chemin retiré. Chaque lot de
migration reste petit, compilable et réversible par Git ; une réécriture globale non mesurable est
interdite.


### Portails Ground sur terrain détaillé — `ground-detail-portals`, 8 septembre 2026

**Défaut établi.** Un polygone Ground simplifié peut couvrir un terrain non planaire.
Interpoler ses seuls sommets au passage de la couture ne donne pas la hauteur du
detail mesh utilisé par les requêtes. Le contrôle de projection rejetait alors des
connexions : 310 candidats sur 395 rejetés pour hauteur sur la publication fine
Recast `undulating`, sans rejet XY dans ce probe. Ce constat concerne ce corpus,
pas le fichier `.btscase` historique absent.

**Correction propriétaire.** `navigation/ground/topology` capture les polygones
marchables via l'extracteur de corridor existant, sans cellules off-mesh ni données
de rendu. Le snapshot immuable fournit les triangles détaillés ; leurs intersections
avec le plan de couture produisent les intervalles de hauteur. Les intervalles
exactement colinéaires qui se touchent dans une même cellule sont coalescés avant
appariement : une tessellation plane conserve ainsi l'ouverture de son polygone.
Les cellules distinctes, trous positifs et ruptures de hauteur restent séparés.
La projection XY/Z et les limites de montée gardent leurs tolérances précédentes.
Engine conserve la publication transactionnelle et le choix du corridor ; aucun
fallback de build monolithique n'est ajouté.

**Coût et compromis.** La capture recopie O(V+D+C) données des tuiles candidates ;
l'extraction/coalescence est O(D log D) par couture, l'appariement O(A*B) au pire.
Le mesh construit borne les entrées, mais cette copie n'est pas une nouvelle garantie
d'admission de toute la mémoire du processus. Un échec d'allocation interrompt la
publication. La séparation naïve de chaque facette régressait sur le test existant
qui exige un trajet décalé continu à travers les coutures ; la coalescence corrige
cette régression et son surcoût de recherche sur le benchmark plan. Les mesures
avant/après finales sont conservées dans le rapport ; aucun objectif de latence
Release ni gain général n'est déduit d'une exécution Debug locale.

**Preuve externe.** Le dépôt contient les trois OBJ intacts de Recast Navigation
v1.6.0, leur licence, provenance et SHA-256 contrôlés à la configuration CMake.
`ground-corpus` compare 64 paires dans les deux sens, après raffinement puis retrait
local de triangles, avec/sans links : 1 536 comparaisons au total. Il conserve les
mêmes points et le même profil pour streaming/monolithique. Le donjon est la
régression CTest ; les autres scènes restent des audits explicites dont les échecs
sont publiés. Le test vérifie la conservation des succès monolithiques, les statuts,
la structure des résultats et le rebuild local ; il mesure également les routes
supplémentaires, nombres d'actions et ratios de longueur.

**Limites restantes.** L'audit révèle un refus d'extraction verticale sur `undulating`,
des routes supplémentaires et des différences d'actions. Des probes locaux confirment
aussi des coutures traversées par une action que la découverte d'ouvertures marchables
ne raccorde pas. La validité corporelle des routes supplémentaires, l'identité et
l'exécution physique des actions, ainsi que le cas historique restent ouverts dans
STREAM-001. Les contrôles structurels ne suffisent pas à les fermer.

Protocole, résultats chiffrés, suites complètes, Valgrind et benchmark existant :
[test/fixtures/recast-v1.6.0/VALIDATION.md](test/fixtures/recast-v1.6.0/VALIDATION.md).


### Origine Ground projetée sur le terrain détaillé — `ground-origin-projection`

Le refus vertical restant sur le corpus externe `undulating` était créé avant le
premier pas. La projection initiale du provider trouvait la bonne hauteur détaillée
(3,60645247 m), puis `findStraightPath` utilisait son contrat de bord simplifié et
remplaçait cette hauteur par 2,1250968 m. Le premier échantillon à 3,54595947 m était
refusé par la limite de 1,3 m, sans marche réelle correspondante.

Le provider restaure l'origine sur le même polygone détaillé après le funnel et
avant l'estimation ou la matérialisation. La primitive du kernel conserve son
contrat documenté de hauteur simplifiée ; aucun consommateur externe de cette
primitive n'est modifié. Le coût supplémentaire est une projection sur le premier
polygone, O(nombre de triangles détaillés de cette cellule), avec un tableau de
pile de trois floats et aucune nouvelle allocation. Un échec de projection reste
un refus explicite. Le contrôle des différences verticales et les enveloppes des
actions restent inchangés ; les endpoints ordonnés des links restent exacts.

Les CTest externes `ground-corpus.undulating-walk` et `ground-corpus.undulating-links`
reprennent les 14 premières paires du seed 42, dont la paire 13 fautive, dans les
deux sens et après édition locale. L'audit complet conserve 64 paires par scène et
par mode. En complément de la structure et de la joignabilité, le test interpole
indépendamment les triangles des snapshots pour vérifier le support des origines
à 1 mm près, avec une marge numérique de 1e-5 sur les coordonnées barycentriques.
Ces tolérances de test ne changent aucun prédicat de production. Ce contrôle du
premier point ne certifie pas les cordes, le gabarit, les sauts ou l'exécution en jeu.

Le [rapport du lot](test/fixtures/recast-v1.6.0/ORIGIN_VALIDATION.md) conserve le
rejeu rouge avec l'ancien provider, les résultats complets et leurs limites.
Les autres dettes de coutures avec actions et de parité restent dans STREAM-001.

### Admission des observations d'obstacles — 8 septembre 2026

Les nœuds et buckets de la map d'observations utilisent la ressource du registre
Engine et son ledger existant. L'insertion refuse avant de publier la nouvelle
observation ; une mise à jour existante n'exige pas un nouveau nœud. Le retrait
libère le nœud mais conserve la charge des buckets réutilisables jusqu'à leur
libération réelle. La ressource survit à la map et les accès restent sérialisés
par `operationMutex`. Le lot `obstacle-owners` étend cette admission aux tableaux
de propriétaires, objets `NavigationDynamicOcclusion` et entrées temporaires de
remplacement, avec le même allocateur pour le tableau publié et sa préparation.
Le budget couvre leur coexistence avant le swap transactionnel. Le constructeur
privé du record exige la ressource : l'insertion ne peut pas oublier de la transmettre.

Le lot `obstacle-owners` laissait les voxels et nœuds de retrait différé hors
admission, car ils peuvent survivre à l'Engine. Le lot `occlusion-voxels` ci-dessous
traite cette durée de vie indépendamment du registre. Le test de destruction sous allocation refusée vérifie que le volume externe
peut encore traiter le retrait et que le snapshot antérieur reste immuable. Ni le
scratch profond Volume ni la RSS ne sont couverts par cette extension.

### Admission des voxels après destruction de l'Engine — 8 septembre 2026

`occlusion-voxels` réutilise `SharedBudgetAllocator` pour les nœuds/buckets des
ensembles de voxels et pour l'allocation commune du nœud de retrait et de son
control block. Le conteneur et l'allocateur de l'allocation partagée ne retiennent
que l'état atomique du ledger. Ils ne retiennent ni Engine ni ressource de registre,
et le nœud de retrait ne retient pas le Volume : aucun cycle n'est créé.

Toutes les préparations reprennent l'allocateur de l'ensemble publié, y compris
l'ensemble vide de clear/retrait. Le swap final reste sans allocation et le cycle
clear/update ne peut pas remplacer silencieusement le budget par l'allocateur par
défaut. Les copies publiques conservent leur propre charge jusqu'à leur libération,
y compris au-delà de la durée de vie de l'objet ledger. La liste de retraits garde
un propriétaire logique unique malgré l'allocation partagée et sa destruction
itérative reste nécessaire pour les longues chaînes.

L'alias public `OcclusionVoxelSet` remplace le type concret du getter C++ ; un
consommateur du SDK installé vérifie cette exposition sans racine private/internal.
L'ABI C/Java reste inchangée. Le scratch de publication et de réparation des
volumes doit encore être admis séparément ; ne pas assimiler ce contrat à la RSS.

### Reprise de maintenance Ground — 8 septembre 2026

Une reconstruction n'est achevée que si chaque `synchronize` retourne un succès.
Conserver les bornes sales sur refus, comme sur exception, et continuer les autres
régions en cas de refus retourné. Les régions publiées avec succès sont réutilisées
par le hash/révision du stream lors d'une reprise avec la même géométrie.

L'invalidation et l'observation hôte sont les déclencheurs de reprise ; le worker
ne doit jamais s'auto-alimenter sous budget insuffisant. Distinguer nouvelles
bornes sales et simple demande de reprise : une notification ailleurs peut
reprendre l'ancien travail sans élargir ses bornes. `operationMutex` protège la
fusion et le drapeau de tâche en file ; il est relâché avant de passer de
l'invalidation publique à l'ordonnancement. Une fois la tâche réussie, les mêmes
observations/invalidation ne programment plus de reconstruction.

### Synchronisation Ground avec obstacles — 8 septembre 2026

Le snapshot hôte et les boîtes d'obstacles sont deux sources distinctes. Une
synchronisation publique doit assembler les deux avant la publication du stream,
exactement comme la maintenance différée. Ne pas publier d'abord le terrain nu
puis programmer une correction : une requête pourrait traverser l'obstacle entre
ces deux publications, et aucune reprise ne serait due si la maintenance était
déjà au repos.

`TemporaryObstaclePublication::synchronizeGround` porte cet assemblage sous
`operationMutex`. Son fournisseur emprunté visite le snapshot puis les douze
triangles de chaque boîte intégrée intersectant les bornes ; la partition du
stream applique sa limite au total. Sans obstacle concerné, le chemin contigu
existant est conservé. Le fournisseur ne matérialise pas de copie supplémentaire
de tout le terrain ; sa durée de vie se termine après la capture synchrone.

La source, les paramètres et les bornes Engine ne changent qu'après réussite.
Les boîtes ne sont jamais enregistrées dans le snapshot hôte : déplacement et
retrait réassemblent depuis la dernière source acceptée, sans obstacles fantômes.
Un refus garde la génération précédente et ses paramètres. Le hash du stream
réutilise la génération si source et obstacles sont inchangés. Cette règle couvre
les synchronisations des régions existantes ; l'admission de nouvelles régions
avec des obstacles déjà présents est traité dans le lot suivant.

### Chargement Ground/LOD avec obstacles existants — 8 septembre 2026

Après la capture de la source hôte, prendre `operationMutex` avant la préparation
du premier stream et le conserver jusqu'à la publication du lot. La capture hôte
reste hors verrou : son fournisseur est du code externe. Chaque niveau utilise
ensuite `TemporaryObstaclePublication::synchronizeGround` sur le même état des
observations. Sa première génération inclut les obstacles, sans tâche corrective
différée ni instant intermédiaire où le terrain nu serait interrogeable.

La publication commune accepte le transfert de ce verrou déjà détenu. Les autres
appelants conservent le chemin habituel : préparation des wrappers puis acquisition
du verrou. Un seul corps de transaction prépare les handles et le graphe ; ne pas
dupliquer le rollback ni tenter de reprendre un mutex non récursif déjà détenu.

Le snapshot source reste partagé entre LOD et exempt de boîtes générées. La limite
commune borne sa capture ; chaque stream borne ensuite source + obstacles avec sa
propre limite. Si un niveau refuse, aucun handle du lot n'est publié et les niveaux
déjà préparés rendent leurs admissions. Les diagnostics gardent la phase `build`,
le niveau refusé et les mises à jour du préfixe tenté. Le retrait ultérieur reconstruit
depuis la source hôte et rouvre le passage sans boîte fantôme. Le verrou est détenu
pendant la construction synchrone ; ce lot ne promet pas une baisse de latence ni
une admission des obstacles pour les builders Ground monolithiques.

### Marge des obstacles aux frontières — 9 septembre 2026

La région concernée est déterminée par la boîte effectivement générée, donc après
application de `geometryPadding`. Utiliser ces mêmes bornes pour le chemin rapide
sans obstacle et pour le fournisseur composé ; autrement un obstacle extérieur
peut être ignoré alors que sa marge ferme un passage intérieur.

Pour une observation modifiée, fusionner d'abord les anciennes et nouvelles bornes
brutes, puis appliquer la marge une seule fois avant invalidation et ordonnancement.
Le retrait utilise lui aussi les anciennes bornes élargies. Le record garde toujours
les bornes brutes : les rasterisations futures ne doivent pas cumuler les marges.
Avec une marge constante, élargir cette union équivaut à l'union des deux boîtes
générées. Les tâches en attente fusionnent ces bornes déjà élargies sans les élargir
à nouveau ; les autres notifications de monde conservent leurs propres bornes.

La preuve Ground couvre huit cas : axe X/Y × signe positif/négatif × obstacle
avant/après chargement. Le corps brut est hors région ; sa marge coupe une voie
de quatre mètres. Les routes sont vérifiées dans les deux sens après intégration,
synchronisation, déplacement extérieur, retour et retrait. Cette matrice ne vaut
pas certification physique générale ni preuve de tous les voisinages LOD/3D.

### Preuves visuelles des mutations Engine — 9 septembre 2026

Un test natif dédié exerce six états pour un mur et pour une marge extérieure :
terrain initial, insertion, source resynchronisée, refus de capture, déplacement
hors région et retrait. Chaque état vérifie les recherches aller/retour avant
d'être conservé comme preuve. L'export optionnel capture le navmesh publié et
le corridor du résultat aller courant ; un échec exporte une route vide, jamais
l'ancienne route de l'agent. Les images doivent conserver les états bloqués.

Les JSON gzip permettent de rerendre sans changer les chronomètres. Le renderer
montre une grille métrique distincte du maillage, les boîtes brutes et élargies,
les cellules de corridor et le trajet natif. Les métriques viennent du même état ;
l'attente de maintenance est incluse dans le temps d'opération, l'export en est
exclu. La caméra 3D utilise des bornes communes calculées depuis les données et
un facteur vertical fixe ×4. Relire les images pour détecter les chevauchements
de graduations, légendes et mesures avant de les livrer.

### Génération automatique des preuves — 9 septembre 2026

L'option native `BEYONDTHESTARS_NATIVE_VISUAL_EVIDENCE` ajoute une chaîne CTest
et une cible de compilation qui exécutent les assertions natives, exportent les
états puis lancent le renderer. Les consommateurs du paquet minimal ne doivent
pas dépendre de matplotlib. La CI complète active cette option et conserve les
artefacts du lot terminé ; un échec ne doit jamais réutiliser les anciennes
images. Conserver la configuration et l'hôte avec les captures pour ne pas
attribuer des temps Linux x86_64 à WSL ARM64. L'automatisation valide les données
et la génération ; la qualité visuelle reste relue, sans comparaison de pixels
ni revendication de certification physique.

### Arrivée ordonnée sur une courbe — 9 septembre 2026

Le contrôleur de courbe exige simultanément une distance restante sur l'arc et
une distance à l'endpoint inférieures à la tolérance d'arrivée existante. La
proximité spatiale seule était ambiguë sur une boucle : elle validait toute la
feuille et pouvait libérer l'action suivante dès le départ. Le contrôle de support
reste exécuté avant la projection et l'arrivée ; aucun seuil supplémentaire ni
scan global n'est ajouté. La vérification supplémentaire est O(1), sans allocation.

Les 32 variantes couvrent boucle fermée/arrivée voisine, miroir, sens inverse,
translation en XYZ, installation par MotionPlan ou trajectoire directe. Elles
vérifient attente, progression monotone, arrivée finale et remise à zéro après
remplacement. Le service vérifie séparément qu'un lien Ground attend la fin de
sa boucle préfixe. Ces observations échantillonnées testent le suivi natif ; elles
ne simulent pas le déplacement physique du joueur. La projection aux croisements
internes reste à auditer. La planche `motion-loop.png` rejoint la chaîne visuelle
automatique existante, avec mesures natives et environnement conservé.

### Maintenance de cible ancrée sur le résultat accepté — 9 septembre 2026

Le cache du tracker représente la cible effectivement reconstruite, et non la
dernière observation. Il ne change qu'après succès du fitter. Un refus reste
donc une demande de replanification lors des observations suivantes, et les
petits déplacements s'accumulent depuis le dernier endpoint accepté jusqu'au
seuil configuré. Une modification externe de l'endpoint invalide cet état avant
de décider que la cible est courante. La projection et le contrôle de révision
gardent leurs politiques existantes ; le changement n'ajoute pas de conteneur.

Le benchmark `trajectory-retarget` vérifie chaque statut, l'endpoint conservé
et la révision sur 10 000 observations. Il complète les anciens benchmarks,
sans remplacer leurs compteurs ni leurs seuils. Les comparaisons historiques
utilisent les exécutables avant/après, en ordre alterné sur la même configuration.
Le coût d'un recalcul désormais effectué correctement ne doit pas être présenté
comme une régression par rapport à un appel ancien qui déclarait faussement la
cible courante. Les temps anciens ne sont comparables qu'à travail valide égal.

### Graphe de code local, complément de navigation — 9 septembre 2026

`tools/codebase-memory-mcp` contient une installation reproductible épinglée et un
clone Git local modifiable. L'index est un artefact d'outillage, indépendant du
runtime, des builds et des interfaces publiques BeyondTheStars. Les requêtes de
symboles, de couverture et de relations ont été exercées via MCP sur le dépôt
réel. Les relations heuristiques restent à confirmer dans les sources ; les
exemples manquants/erronés sont suivis dans TOOL-001. Aucun client global n'est
configuré automatiquement par notre installation.

### Curseur borné après raccourcissement — 10 septembre 2026

Avant toute projection locale, borner le curseur à `[0, longueur actuelle]` rend
l'intervalle ordonné après retarget et évite la conversion d'un nombre négatif de
pas en `size_t`. Le curseur reste monotone sur une même courbe ; sa borne peut
diminuer quand la nouvelle courbe est plus courte.

La distance utilisée pour le freinage est `max(longueur - curseur, distance à
l'endpoint)`. La distance euclidienne est un plancher, pas une nouvelle mesure
exacte du trajet : elle évite l'arrêt quand l'arc est épuisé mais que l'observation
de l'agent reste éloignée. L'arrivée exige toujours progression d'arc et proximité
dans la tolérance existante, avec support et visibilité vérifiés avant commande.
Le coût ajouté est constant et sans allocation ; une seule distance à l'endpoint
est partagée entre arrivée et freinage. Aucune accélération CPU n'est revendiquée.
Ce bornage ne remplace pas une future correspondance géométrique entre courbes.

### Buffers Ground et états fermés — 10 septembre 2026

Les kernels Ground écrivent leurs buffers de sortie avant d'en publier le nombre
d'éléments. Le provider conserve les capacités configurées, mais alloue ces
tableaux sans initialiser leurs queues inutilisées. Toute lecture reste bornée
au préfixe écrit ; en particulier, la recherche d'une connexion off-mesh s'arrête
à `corridorCount`, et non à la capacité allouée. Les erreurs et budgets sont
contrôlés avant extraction. Le scratch reste local à l'appel : aucune nouvelle
mémoire partagée, admission globale ou réutilisation inter-requêtes n'est ajoutée.

Dans la recherche multi-domaines, un état fermé ne peut plus être relaxé par
l'algorithme existant. Pour une demande de route complète, vérifier cet état
avant l'estimation locale économise une requête dont le résultat serait écarté.
Le contrôle d'annulation/deadline reste avant ce raccourci. Lorsque les résultats
partiels sont autorisés, garder l'estimation : son frontier peut servir de résultat
final même si l'état de destination du graphe est fermé. La matérialisation,
les contrôles de révision et les capacités de recherche gardent leurs contrats.

Les 29 variantes natives avant/après conservent les mêmes routes et corridors.
Les mesures exploratoires justifient une campagne de performance, mais ne ferment
pas le plafond de PERF-001 : WSL a bloqué la série alternée et les contrats Release.
Le [rapport](test/benchmarks/reports/streaming-query/README.md) conserve les preuves
obtenues, les deux échecs de contrats en Debug et les validations manquantes.

### Publication des requêtes Engine sur les STL supportées — 10 septembre 2026

Le pointeur de requête asynchrone d'un agent est une publication d'ownership :
sa lecture doit retenir la requête pendant les contrôles de statut, et son
remplacement ne doit pas libérer un état encore utilisé par un worker.
`AtomicSharedPtr` centralise déjà ce contrat. Engine l'utilise désormais aussi,
avec lecture acquire et écriture release. Sur les bibliothèques qui fournissent
la spécialisation C++20, il emploie `atomic<shared_ptr<T>>` ; sinon, les fonctions
atomiques standard du shared_ptr assurent la même publication. Aucun verrou
supplémentaire propre à Engine ni changement de l'identité des requêtes n'est ajouté.

Les tests de budget doivent admettre leur petite fixture sur chaque STL avant
de vérifier un refus : libc++ consomme 4 100 octets pour la petite deque de
destinations. Un budget de test de 8 192 octets laisse la construction réussir
tout en refusant les 12 288 octets du lot surdimensionné. Les vérifications de
rollback, swap sans allocation et retour des charges gardent leur portée.
Les budgets de production restent inchangés.

La campagne Windows Release valide 80 tests natifs, 21 contrats et 31 intégrations
Minecraft, avec les quatre rendus automatiques. Elle complète les preuves Linux
antérieures ; elle ne remplace ni la reprise WSL du code courant ni la mesure
alternée de PERF-001. [Rapport](test/benchmarks/reports/windows-engine/README.md).

### Conversions intentionnelles et encodages bornés — 10 septembre 2026

Une alerte sur un constructeur doit conduire à choisir son contrat, pas à
interdire mécaniquement toutes les conversions. Les allocateurs conservent
leur adaptation implicite de ressource et de type ; les deux adaptateurs publics
de configuration conservent leurs valeurs par défaut. `explicit(false)` exprime
ces choix et les assertions de convertibilité préviennent une rupture de source.
Le snapshot privé `MultiDomainGraph`, qui alloue et retient des providers, exige
au contraire une construction explicite.

Les encodages de masques font leurs décalages en arithmétique non signée, après
validation des indices. Leur représentation reste identique : tester tout le
domaine fini des octets et des paires région/volume vérifie les bornes, les
collisions et l'effacement sélectif. Les corpus externes et les contrats de
performance existants restent les contrôles du comportement des pipelines.
Le lint porte sur tous les fichiers first-party du build configuré, avec un
inventaire des diagnostics restants plutôt qu'une conclusion fondée seulement
sur les sources modifiées. [Rapport](test/benchmarks/reports/clang-tidy-23/README.md).

### Dépendances directes des consommateurs — 10 septembre 2026

Chaque source inclut le header propriétaire des types qu'elle utilise, sans
dépendre d'une chaîne transitive accidentelle. Les consommateurs de
`MemoryBudgetExceeded` nomment ainsi `retained_memory_budget.h` ; les tests Motion
et Ground nomment les contrats de géométrie, domaine, chemin et plan utilisés.
Les includes devenus inutiles sont retirés. Aucun déplacement de responsabilité,
nouvel algorithme ou changement de politique d'un monde n'est introduit.

Le noyau reste consommateur de géométrie et de capacités d'agents indépendantes
du jeu. Une reproduction issue de Minecraft doit conduire à une correction
générique ; les identités de blocs, règles vanilla et entrées restent dans
l'adaptateur. Cette frontière ne remplace pas la validation physique des actions.

Le balayage complet supprime les 28 alertes d'includes, avec 222 fichiers propres
sur 265. Les suites natives et les contrats historiques passent sans modifier
leurs seuils ; [preuves du lot](test/benchmarks/reports/clang-tidy-23/includes.md).

### Flags et frontières binaires — 10 septembre 2026

Les constantes publiques de flags gardent leur représentation et leur valeur.
Les décalages et combinaisons utilisent explicitement l'arithmétique non signée,
en convertissant les opérandes enum lorsque C les représente par des entiers
signés. Les prototypes C restent stricts et les symboles chargés dynamiquement
gardent leur linkage externe ; seuls les helpers réellement privés deviennent
locaux à leur fichier. Une suppression ciblée du lint doit citer ce contrat et
être vérifiée par le consommateur existant.

Le lot compare les constantes en C17/C++20 et les noms/ordinaux des cinq DLL
avant/après, puis rejoue signatures, layouts, plugins et suites d'intégration.
Les 44 diagnostics traités ne changent ni les seuils historiques ni la portée
des assertions C ; [rapport et inventaire](test/benchmarks/reports/clang-tidy-23/api.md).

### Duplication mesurée et consolidations propriétaires — 10 septembre 2026

Croiser les blocs lexicaux jscpd/CPD avec les corps de fonctions Tree-sitter,
puis lire les contrats et consommateurs. Conserver les cas courts, les surcharges,
les tables et les erreurs de parse dans l'inventaire : un seuil vert ne prouve pas
l'absence de logique répétée. Les candidats normalisés perdent volontairement des
différences de noms et de constantes ; leur classification reste manuelle.

L'union et le padding de boîtes appartiennent à `Aabb`, l'appartenance d'un indice
à la géométrie de grille, et les deux passes SAT au même prédicat Ground local.
Ces consolidations gardent les opérations, tolérances, ordres de comparaison et
interfaces hôtes. Les corpus externes et 21 contrats historiques inchangés passent,
avec 120 000 comparaisons SAT identiques à l'ancienne implémentation. Aucun gain
de temps n'est revendiqué. Les patterns Ground et validations caméra encore
répétés restent dans DUP-001 ; l'audit global demeure ouvert.

Les assertions C partagent également un helper limité aux tests. Évaluer la
condition en argument garantit son exécution avant l'accumulation, même si un
échec a déjà eu lieu. La suite ABI vérifie les séquences de résultats et rejette
les mutations qui court-circuitent, répètent ou effacent un résultat. Cela ferme
95 alertes supplémentaires sans suppression de lint.
[Périmètre, preuves, outils et limites](test/benchmarks/reports/duplication/README.md).

### Régions Ground — 10 septembre 2026

Les partitions monotone et layers produisent les mêmes IDs intermédiaires par
parcours de lignes. Partager ce parcours, sa mémoire temporaire et sa publication
finale ; conserver la sélection du filtre de régions ou de couches dans le
propriétaire Ground. Watershed réutilise le même peintre de rectangles. L'ordre
des coins, des voisins et des réattributions reste déterministe et inchangé.

Comparer chaque ID de span sur les données externes avant/après, avec bordures
nulles et positives et deux réglages de filtrage. Réutiliser l'importeur OBJ des
tests de corridors pour éviter de créer une seconde politique de chargement.
Les refus des premières allocations ne doivent publier ni région ni métadonnée.
Le lot passe 54 cas externes, 83 tests natifs et les 21 contrats historiques ;
aucun gain CPU n'est inféré d'une mesure isolée.
[Protocole et résultats](test/benchmarks/reports/ground-regions/README.md).

### Contrats de paramètres caméra — 10 septembre 2026

La validation finie strictement positive appartient au contrat caméra partagé
par les intentions et les profils de suivi. Une méthode en double accepte aussi
les champs float par conversion exacte, sans modifier leur stockage, leurs
constructeurs, leurs messages ni l'ordre de validation. L'amortissement garde
son domaine local non négatif, qui accepte les deux zéros signés.

Vérifier les constructeurs publics avant et après extraction : valeurs
subnormales, bornes finies, infinis, NaN et ordre des erreurs. Rejouer les
stratégies existantes, les consommateurs Java, les intégrations natives et les
contrats historiques. Le noyau C++ reste inchangé ; ce partage ne crée pas
un utilitaire global pour les règles d'autres domaines. Les surcharges typées
et les vecteurs de repères distincts restent à examiner selon leurs contrats.
[Résultats et limites](test/benchmarks/reports/camera-validation/README.md).

### Ordre des files de recherche — 10 septembre 2026

Le comparateur des recherches classique, cinématique et hiérarchique appartient
au module planning/search. Les trois files minimisent le coût total estimé et,
à égalité, favorisent le coût déjà parcouru le plus élevé. Un comparateur typé
partagé conserve cette règle ; les nœuds, états cinématiques, coordonnées et
allocateurs restent propres à chaque recherche. Des priorités égales ne sont
pas départagées par un nouvel ordre de coordonnées ou de cap.

Vérifier l'extraction des files sur toutes les permutations d'un jeu de priorités
contenant égalités, valeurs adjacentes et extrêmes, avant et après consolidation.
Rejouer les recherches complètes et comparer aussi les résultats non temporels
des benchmarks historiques : réussir leurs seuils ne suffit pas à établir
l'identité des résultats. Aucun gain CPU ne se déduit d'un passage isolé.
[Contrats et résultats](test/benchmarks/reports/search-order/README.md).

### Primitives vectorielles Ground — 10 septembre 2026

Partager la géométrie brute dans un header interne au propriétaire Ground,
indépendant des types de monde et des politiques de jeu. Builder et query
gardent leurs wrappers et signatures ; les produits, sommes, copies, distances
carrées et bornes composante par composante utilisent une seule implémentation.
Conserver l'ordre des expressions et écritures, sans changer la politique de
racine carrée ni introduire de temporaires qui élargiraient les garanties
d'aliasing du produit vectoriel. Min/max gardent leur sélection du second
opérande à égalité et pour les comparaisons non ordonnées.

Comparer les bits avant/après sur trois échelles et les valeurs limites, avec
les destinations séparées ou identiques aux opérandes pour les opérations qui
le permettent. Conserver aussi les IDs des partitions sur les vrais maillages
et les métriques non temporelles des benchmarks historiques. Le test consomme
les deux headers directement avec les avertissements stricts : expliciter les
conversions nécessaires, sans masquer les diagnostics des kernels.
[Preuves et périmètre](test/benchmarks/reports/ground-vectors/README.md).

### Surcharges typées et accès privés — 10 septembre 2026

Les bornes quantifiées et flottantes gardent leurs types et leur prédicat
historique : le contact compte comme chevauchement, et une comparaison non
ordonnée ne devient pas une nouvelle cause de rejet. Les cinq interfaces endian
conservent leurs signatures ; leur helper échange des octets sur les largeurs
existantes de deux ou quatre octets, sans conversion numérique des flottants.

Intégrer la validation et le calcul du hash au collecteur de tuiles déjà partagé.
Préserver la capacité de sortie, l'ordre de la liste et le filtrage des collisions
pour les accès publics const et privés mutables. Une surcharge const privée
sans appel réel doit être supprimée, plutôt que conservée derrière une nouvelle
abstraction ; le lookup de contexte est exercé après compaction des agents.

Un compteur nul de corps exacts C++ longs ne clôt pas DUP-001 : les blocs
partiels, wrappers courts, tables et résultats normalisés restent à examiner.
Conserver les seuils et publier les limites de couverture avec les résultats.
[Contrats et preuves](test/benchmarks/reports/typed-helpers/README.md).

### Validité des valeurs Java — 10 septembre 2026

Partager le prédicat de finitude des vecteurs dans le module contracts, sans
fusionner `WorldVector` et `NavigationVector`. La validité des composantes est
indépendante du repère ; les permutations d'axes et le changement de winding
restent la responsabilité de l'adaptateur de coordonnées. Le contrôle ne doit
ni allouer un vecteur intermédiaire ni normaliser les valeurs ou les zéros signés.

Les bornes int de configuration peuvent utiliser directement le contrôle long
existant : la promotion est exacte et les messages décimaux restent identiques.
Supprimer la surcharge privée remplacée ; conserver le contrôle float distinct.
Vérifier les limites et leur voisinage, les extrêmes des types, les valeurs
stockées et l'ordre d'échec par les constructeurs publics, avant et après.
[Contrats et preuves](test/benchmarks/reports/java-value-contracts/README.md).


### Clôture de DUP-001 — 10 septembre 2026

Le critère de clôture est la correction des répétitions algorithmiques confirmées,
la décision explicite sur les candidats conservés et la couverture des échecs du
premier parser. Il ne consiste pas à supprimer les façades, constantes et oracles
jusqu’à obtenir artificiellement un score nul.

Les opérations de recherche, registre, géométrie, construction Ground et lecture
native ont rejoint leurs propriétaires ; les conventions de signe, précision,
annulation, RNG et ordre de parcours sont préservées. La boucle Morton 3D partage
maintenant un parcours borné aux bits existants. Une calibration ancienne du test
SDK a été corrigée avec le même mesureur d’allocations que le contrat C++.

Le registre conserve 965 décisions sur 925 fichiers et 4 947 corps. Libclang couvre
les 88 fichiers signalés par Tree-sitter, dont les erreurs brutes restent visibles.
Le runner et la CI rejettent un candidat ajouté/modifié, une décision obsolète,
un fichier omis ou un rapport périmé. Toute nouvelle décision demande une revue
explicite des occurrences ; aucun script du dépôt ne l’accorde automatiquement.

Les 85 tests natifs, 21 benchmarks et 168 métriques hors temps, le SDK, les 78 tests
Java common et les 31 intégrations passent. Les captures externes Recast, les
vecteurs et les tirages RNG sont identiques avant/après ; quatre images ont été
régénérées. Les 94 diagnostics LINT-002 sont inchangés et restent un point distinct.
[Clôture, méthode et limites](test/benchmarks/reports/duplication-closure/README.md).


### Masques Ground et hiérarchie — 11 septembre 2026

Convertir les octets, champs de bits et coordonnées vers le type non signé avant
les opérations bit à bit. Une conversion du résultat ne corrige pas les promotions
intermédiaires. Conserver les types stockés et les valeurs de format ; préférer
l'arithmétique ordinaire pour les indices qui ne représentent pas un champ de bits.

Partager le calcul des indices locaux entre reconstruction et mise à jour de la
hiérarchie, puis comparer les deux chemins à un oracle indépendant de voxels.
Rejouer aussi les corpus Recast et les 21 benchmarks historiques : les conversions
ne doivent déplacer ni les partitions, ni les routes, ni les valeurs sérialisées.
Les 61 alertes de ce lot sont closes ; les 33 diagnostics LINT-002 restants sont
inventoriés séparément. [Preuves](test/benchmarks/reports/packed-masks/README.md).


### Clôture PERF-001 — 11 septembre 2026

Les mesures de performance utilisent le preset Release dédié et attendent la fin
des compilations. Chauffer chaque exécutable, alterner l'ordre avant/après et
conserver toutes les paires avec les compteurs de validité. Comparer les routes
exactes avant de conclure sur le temps ; conserver les résultats Memcheck dans
leur mode d'exécution propre.

La campagne WSL ARM64/GCC 13 valide le code déjà intégré : huit mesures sur huit
sous 320 ms pour 32 requêtes, médiane 282,0985 ms contre 353,536 ms (−20,2 %),
21 contrats Release et 29 variantes identiques. Aucun seuil n'est assoupli.
PERF-001 est clos ; les objectifs de pipeline complet et de percentiles restent
distincts. [Série, image et rejeu](test/benchmarks/reports/perf-001/README.md).

### Garde-fou des changements de performance — 11 septembre 2026

Pour une modification native, reconstruire le commit de référence et le candidat
avec le même compilateur Release. Conserver les anciens tests CTest, vérifier leur
exécution effective dans JUnit, puis rejouer les contrats de benchmark historiques
et les tests visuels/Recast. Les nouveaux scénarios s'ajoutent à cette couverture.

Comparer les compteurs fonctionnels et les ressources avant les temps. Mesurer
huit paires alternées après chauffe, sans compilation concurrente : la médiane de
chaque exécutable ne doit pas dépasser la référence de plus de 10 % ou 5 ms de
bruit de démarrage. Les 32 requêtes streaming gardent leur plafond de 320 ms et
leur contrôle relatif de 10 %, après comparaison exacte des 29 variantes de routes.

Le contrôle échoue si des métriques sont invalides, si une baseline historique ou
sa charge change, ou si un ancien test est retiré/ignoré. Une évolution légitime de
contrat demande une revue et une référence adaptée ; aucun seuil ne doit être
assoupli simplement pour faire passer le code. Les fins de ligne Git sont
normalisées pour comparer les sources Windows/Linux, les valeurs restent intactes.

La CI conserve les rapports d'échec et vérifie le garde-fou lui-même avec des
résultats corrompus et deux copies compilées du benchmark réel, l'une incorrecte,
l'autre ralentie. Ce contrôle couvre les scénarios retenus ; il ne remplace pas les
sanitizers, les autres plateformes ni les objectifs de percentiles encore ouverts.
[Commande, seuils et portée](tools/test/NATIVE_REGRESSION.md).

Validation locale : 86/86 tests par version, 21/21 contrats, 20 benchmarks comparés
et 29 variantes identiques. Les défauts compilés et le vrai ancien binaire PERF-001
sont rejetés. [Rapport de clôture REG-001](test/benchmarks/reports/native-regression/README.md).

### Assemblage modulaire des régressions — 11 septembre 2026

Séparer le moteur de campagne, l'adaptateur CMake/CTest, les comparaisons communes
et les contrôles spécialisés. Le moteur n'importe aucun adaptateur Ground ou
avoidance ; les profils JSON déclarent leurs commandes et leurs preuves attendues.
La configuration effective et son empreinte accompagnent chaque rapport.

Le profil `native-all` assemble les 21 entrées natives, les 29 variantes streaming
et les 20 scénarios des deux catalogues avoidance. Le profil `native-core` réutilise
le même moteur avec les modules Ground/avoidance désactivés. Les profils héritent
des seuils communs ; les variantes avec arguments sont déclarées dans l'inventaire.

Les ratios de progression du laboratoire sont des résultats fonctionnels, comparés
exactement, et non de la télémétrie de vitesse. Les catalogues existants conservent
leurs contrôles natifs de déterminisme, de collision, de progression et de limites
spatiales. Leurs scénarios sont comparés avant/après après chauffe.

Une extension doit produire un nouveau JSON avec une approbation booléenne explicite.
Les politiques mal formées, clés dupliquées, cycles d'héritage, seuils invalides et
preuves périmées échouent. [Profils, extension et rejeu](tools/test/NATIVE_REGRESSION.md).

Assemblage validé : 86 tests par version et 21 benchmarks pour `native-all`,
65 tests et 17 benchmarks pour `native-core`, 20 scénarios de catalogues en huit
paires et 29 variantes streaming identiques. Les 21 tests du framework passent
sous Windows/WSL et les défauts compilés restent rejetés.
[Rapport](test/benchmarks/reports/modular-regression/README.md).

### Portabilité des index Morton — 11 septembre 2026

Vérifier les promotions entières des kernels avec les largeurs réelles des types
de chaque plateforme. Une alerte lint peut cacher un résultat faux sans diagnostic
UBSan : le décodeur LUT 2D étendait le signe d'un intermédiaire de 32 bits lorsque
la coordonnée rapide Linux faisait 64 bits. Convertir avant le décalage corrige
la valeur, sans changer les tables ni les codes spatiaux.

Le contrat `morton-lut` confronte les encodeurs et décodeurs à un oracle arithmétique
indépendant sur 2 525 824 cas ; les façades de 32 bits conservent ce domaine même
si leur type rapide est plus large. Garder le test historique des décodeurs 3D,
les corpus externes et les benchmarks dans la campagne avant/après.
[Reproduction, mesures et limites](test/benchmarks/reports/morton-lut/README.md).

### Contrôles du chronométrage — 11 septembre 2026

Encadrer chaque exécution mesurée du candidat par deux exécutions de la référence,
en alternant l'ordre des deux rôles de référence. Garder huit paires, une chauffe
et les seuils existants de 10 % / 5 ms. Comparer les médianes des deux rôles de
référence dans les deux sens : si ce contrôle dépasse la tolérance, déclarer la
mesure `inconclusive` et bloquer la campagne. Le contrôle ne relève jamais le
plafond du candidat ; un résultat fonctionnel erroné reste un échec.

Partager l'ordonnancement et les comparaisons avec une commande de calibration
sur le même exécutable. Elle parcourt l'inventaire natif complet avec un nombre
de mesures fixé avant exécution, conserve tous les refus et ne relance rien.
Conserver l'environnement, les mesures brutes et leur dispersion dans le rapport.
Ce diagnostic porte sur les durées de processus ; les contrôles spécialisés des
requêtes streaming et des catalogues gardent leurs mesures et plafonds propres.

Le 14 septembre, appliquer aussi ce contrôle aux temps internes de chaque
scénario des catalogues d'évitement. Partager l'ordre des rôles et l'évaluation
des médianes avec le moteur général ; ne pas copier une seconde politique de
bruit dans l'adaptateur. Conserver les chauffes et les résultats des trois rôles,
vérifier également l'identité fonctionnelle du contrôle, puis collecter tous les
refus de temps sur l'inventaire fixé. Les erreurs fonctionnelles restent fatales.
Les empreintes identiques sont un diagnostic, jamais une exemption de seuil.
[Protocole et preuves](test/benchmarks/reports/catalog-controls-20260914/README.md).

Pour isoler une phase, le calibrateur peut sélectionner un timer émis en
millisecondes et vérifier chaque observation contre un plafond explicite,
chauffe comprise. Les médianes stables du processus ne doivent pas masquer un
pic interne. La collecte facultative de compteurs Linux reste une observation
du processus complet, sans effet sur le verdict.

Ne pas assimiler temps CPU et temps écoulé sans vérifier leurs horloges. Le
diagnostic du 14 septembre observe environ 9 % d'écart entre temps écoulé WSL et
Windows, également avec OpenSSL et une attente sans calcul ; la sonde de requête
annonce davantage de CPU de thread que de temps écoulé. Conserver les horloges,
les marqueurs et leurs limites ; aucun recalage empirique des temps ou des
baselines n'est autorisé par cette observation. La cause des pics n'en découle
pas. [Expériences indépendantes](test/benchmarks/reports/stream-diagnostic-20260914/README.md).

Des médianes cohérentes ne prouvent pas l'absence de bruit. REG-002 reste ouverte
pour caractériser les machines de référence ; aucun seuil n'est recalibré
automatiquement à partir d'une série favorable.
[Fonctionnement et commande](tools/test/NATIVE_REGRESSION.md#reference-controls-and-machine-calibration).
[Validation locale et preuves](test/benchmarks/reports/timing-controls/README.md).

### Sélection des projections Ground — STREAM-001, 11 septembre 2026

Une position demandée peut appartenir aux halos de plusieurs providers dont les
surfaces diffèrent. Sélectionner les projections avant la recherche évite qu'un
trajet moins coûteux gagne en déplaçant son arrivée sur un autre étage.
Le planner expose cette politique en option ; Ground streaming l'active, les
autres utilisateurs conservent leur politique actuelle.

Comparer les intervalles d'incertitude des deux rasterisations, indépendamment de
la connectivité et de l'ordre d'enregistrement. Ground borne chaque incertitude
par la diagonale d'une cellule et le quart de la hauteur corporelle de construction.
Les lectures des projections participent au suivi de révisions de la requête.
Pour une estimation ponctuelle, la projection détaillée suffit : aucun corridor
ni buffer de funnel n'est nécessaire. Les limites des portails/actions restent
inchangées ; ce choix ne certifie pas physiquement les routes.

La preuve fonctionnelle couvre le témoin Recast et un terrain à deux étages,
plus le corpus complet. Le [rapport](test/fixtures/recast-v1.6.0/endpoint-projection-20260911/README.md)
conserve aussi les approches rejetées, les sept variantes historiques modifiées
et les dépassements de temps. La validation globale reste ouverte : ne pas
réinitialiser silencieusement une baseline pour absorber le changement de contrat.

Le 14 septembre, des assertions natives reprennent la configuration du benchmark
pour établir ce contrat : projections de bord proches, statuts de budget pour les
destinations couvertes, refus précoce des destinations non couvertes et frontières
partielles explicites. Elles rejettent la référence antérieure et acceptent le
correctif `6051ec89`. Ce correctif devient donc la référence comportementale des
comparaisons suivantes ; l'ancienne référence reste conservée pour la preuve rouge.
Le comparateur d'égalité n'acquiert aucune exception et les plafonds restent fixes.

Une configuration propre expose aussi la limite de taille dépassée du provider.
Déplacer l'algorithme de requête et ses helpers privés dans une unité dédiée,
textuellement identique, maintient la limite de 600 lignes. La façade conserve
construction/destruction et points d'entrée publics ; le module et l'ABI restent
inchangés. [Preuves](test/fixtures/recast-v1.6.0/projection-contract-20260914/README.md).

Une estimation Ground sans lien de traversée conserve seulement son coût et son
endpoint : accumuler les distances dans l'ordre du funnel, avec la même règle de
déduplication, évite de construire un tableau temporaire de `PathPoint`. Une
projection ponctuelle garde un coût nul. Les buffers de recherche restent requis ;
les estimations contenant des actions conservent l'extraction détaillée et ses
contrôles avant de produire leur résumé. Le chemin matérialisé reste inchangé.
L'ancien test de projection ponctuelle a détecté l'initialisation implicite à
l'infini lors de cette transformation ; son échec est conservé et son assertion
reste inchangée dans les [preuves du lot](test/benchmarks/reports/ground-estimates-20260914/README.md).


### Audit du support discret — STREAM-001, 14 septembre 2026

Partager l’interpolation indépendante de l’origine avec les contrôles des arrivées
et points intermédiaires, en conservant ses tolérances. Le test corpus expose
`--audit-support` : captures des extras dans les deux sens, première divergence de
support par phase, positions demandées/réelles et compteurs explicites. Le mode
strict retourne un échec sur un point non couvert par les triangles de sa plage ;
le mode historique conserve ses obligations précédentes. Une mutation de couverture
limitée à l’origine doit être refusée par la nouvelle régression.

Ne pas confondre support d’un échantillon, attribution d’une plage et support de la
corde ou du corps. Les 1 330 rejets d’undulating imposent d’examiner les connecteurs
hors plages adjacentes et la précision près des arêtes à grandes coordonnées.
Le lot ne change pas le planner et ne transforme pas les six extras en équivalence
prouvée ; les preuves rouges et les limites temporelles restent conservées.
[Rapport et images](test/fixtures/recast-v1.6.0/support-audit-20260914/README.md).


### Identité des jonctions — 14 septembre 2026

Deux positions proches ne sont pas une identité topologique. `PathComposer`
partage un index uniquement pour une position exactement égale dans le même
volume ; il ne déplace plus une arrivée d’action retenue et ne supprime plus un
connecteur distinct. L’ajout de points ne crée pas de support de corridor :
l’audit strict conserve les refus supplémentaires. Régression rouge/verte,
campagne globale et [preuves](test/benchmarks/reports/junction-endpoints-20260914/README.md).

### Suivi du mur utilisateur — EDIT-001 / KIN-001, 14 septembre 2026

Le gabarit est déjà transmis au bake, aux requêtes, au plan et aux audits Jolt.
Le rapport réel `support_exit` révèle une autre frontière : la corde vers une
cible visible ne certifie pas le déplacement après accélération et jerk.
Conserver les coins nécessaires au support, freiner le fallback discret vers
sa cible et valider le pas final avec l'oracle retenu. Une correction numérique
bornée peut choisir un endpoint représentable sur la corde, mais doit prouver
progression et respect des limites originales ; sinon refuser la commande.
Ni epsilon de support élargi ni rayon du corps diminué.
La borne R+2 historique de `fallback-steering` est étendue par les vérifications
des coins (au plus R+1 points suivants par coin examiné) et du pas final
(un test puis au plus 216 candidats). Mémoire auxiliaire constante, aucun
nouveau stockage alloué pendant `update`. La campagne `native-all` du 15 septembre
passe ses 21 comparatifs, 29 variantes streaming et 20 cas de catalogues ;
aucun gain CPU ni profil exhaustif du pire cas à 216 candidats n'est revendiqué.

Le suivi ordinaire de l'éditeur fournit l'accélération réellement observée et intègre aux pieds avant
de resynchroniser le centre ORCA. Il contrôle encore le déplacement après
évitement et les balayages corporels Jolt. Le suivi des courbes conserve sa
politique de vitesse ; le correctif de freinage concerne le fallback discret.
Un point de visée qui change d'indice ne réinitialise pas le suivi du corps.
Une approche plus courte que le checkpoint peut adapter celui-ci ; une lente
dérive après blocage ne constitue pas une récupération franche.

Le cas utilisateur est conservé comme contrat natif seul et éditeur, avec
édition et deux sens. [Diagnostic, rapports et limites](test/benchmarks/reports/editor-wall-20260914/README.md).
Ne pas extrapoler à la physique de contact, à toutes les mutations ni au
confort universel : KIN-001 et EDIT-001 demeurent partiels.

## Éditeur PC — EDIT-001

### Fluidité et gabarits — 15 septembre 2026

Le contrôleur applique une seule fois les limites de dynamique au suivi contraint.
Une cible mobile de courbe n'est pas un point d'arrêt ; la courbure du dernier
knot ne plafonne pas indéfiniment le retour vers l'arrivée. Les programmes sans
pause conservent leur vitesse entre étapes. Les réparations de courbe visitent
les subdivisions dans les deux sens ; les déplacements dus aux seuls arrondis
ne consomment pas leur unique tentative. L'oracle géométrique reste inchangé.

L'hôte ajoute une contrainte corporelle retenue : corridor Ground et sweeps Jolt
du terrain source doivent tous deux accepter le mouvement. La hauteur de marche
autorisée borne la correction des points, sans autoriser un lien interdit. Le
plan conserve le corps et le terrain immuable ; le rapport garde la route source.
Les contacts rasants utilisent une convergence Jolt plus précise, avec la même
tolérance de pénétration de 1 mm. Ce modèle reste cinématique.

Le runner de l'éditeur exécute les cartes de test. Une politique JSON indépendante
compare leurs durées et leur fluidité ; les traces négatives restent archivées.
Les assertions de variantes complètent les contrats Recast et les benchmarks,
sans les remplacer ni changer leurs seuils.

### Exécution reproductible — 15 septembre 2026

Le produit graphique et `editor-report` lient le même `bts_editor_model`.
`RunExecution` possède le budget et l'arrêt du rejeu ; la cadence de rendu peut
découper le travail sans modifier le pas fixe. Le preset `editor-headless` omet
entièrement les bibliothèques et tests graphiques. La campagne Python orchestre
les processus et conserve les preuves ; elle ne simule aucun mouvement.

Les scènes éditables du catalogue sont les entrées de test. Leur sérialisation
utilise les valeurs float32 réellement consommées par le moteur : les différences
insignifiantes entre les libm des hôtes ne modifient plus les hashes. Les rapports
observés ne sont jamais arrondis pour rendre une comparaison verte. La parité
GUI/headless vérifie tous les champs hors temps de calcul, y compris les échecs.

`SceneJob` prépare un document isolé et son runner ; la publication vérifie la
révision sur le thread GUI. Une erreur de lecture garde l'ancien document. Un
terrain valide dont le build natif est refusé garde son diagnostic et reste
modifiable. Les phases d'import, détail Ground, maillages agents, debug, collision
et planification sont mesurées ; le partage des futurs caches doit préserver
les droits individuels et les révisions. [Résultats et limites](test/benchmarks/reports/port-navigation-20260915/README.md).

Les tests de démarrage réels sont rejouables avec `tools/editor/tests/launcher_smoke.py` ; ils vérifient les captures et les codes de sortie Windows/Bash. [Hôtes vérifiés](test/benchmarks/reports/editor-launcher-hosts-20260915/README.md).

Le lanceur Windows réutilise les outils locaux et un build éditeur appartenant
à ce checkout. Les références détachées de validation ne sont ni des builds
à sélectionner automatiquement ni des branches de développement. Un dossier
explicitement choisi garde son générateur et ses compilateurs.
[Reproduction et lancements](test/benchmarks/reports/editor-launcher-20260915/README.md).

L'éditeur reste un consommateur du moteur : `Document` possède la scène, `Runner`
les providers/plans/contrôleurs/ORCA, l'interface et le rendu ne recalculent pas la
navigation. C++20 évite une seconde API de bindings ; ImGui docking et Sokol isolent
Direct3D/OpenGL/Metal avec des sources tierces épinglées et vérifiées. Deux vues
partagent la scène et conservent des caméras et cibles GPU indépendantes.
Elles occupent désormais deux onglets. Les objets restent paramétriques ; une seule
transformation affine sert au bake, au picking et aux poignées ImGuizmo épinglées.
La surface et les objets sont assemblés à la frontière du provider, sans introduire
de type de bloc propre à un jeu dans le moteur. Les régions exposent les IDs Recast
retenus lors du bake (deux octets par polygone, comptabilisés dans le budget natif).
OBJ et géométrie procédurale
sont mutualisés avec les anciens tests. Images de test prises dans le framebuffer.
L'éditeur existant est le point d'entrée visuel. Rerun est retiré à la demande de
l'utilisateur ; le laboratoire conserve directement ses preuves JSON/NDJSON,
selon [l'audit](tools/editor/TOOL_AUDIT.md). Conserver les contrôles de régression
automatisés et les renderers scientifiques qui remplissent un autre rôle.

### Clipping des arêtes partagées — STREAM-001

Les deux faces doivent calculer l'intersection avec une arête depuis la même
origine, puis rétablir leur orientation. Conserver des intervalles stricts plutôt
que masquer l'écart d'arrondi par un epsilon. Le cas capturé par une boucle du
runner devient un contrat natif indépendant de l'éditeur.
[Rouge/vert et métriques](test/benchmarks/reports/ground-shared-edge-20260914/README.md).

### Corps, programmes et édition contextuelle — EDIT-001

Les objectifs d'un programme restent des données ; chaque étape appelle le moteur
depuis la position observée, sans téléportation. Les corps capsule/boîte utilisent
les formes natives ORCA, avec une enveloppe de navigation conservatrice adaptée.
La popup d'agent possède propriétés et points ; celle d'objet possède sa transformation.
`scene_input` traduit la souris, `scene_edit` conserve l'ancrage d'un glissement et
le checkpoint unique des objets. La sculpture réutilise l'historique de géométrie
avec un checkpoint par geste. Les paramètres procéduraux sont sauvegardés.
Parcours demandé, route calculée et trace exécutée ont des couleurs distinctes.
Les anciens inspecteurs fixes et chemins d'interaction remplacés sont retirés ;
les [preuves](test/benchmarks/reports/editor-agents-20260914/README.md) conservent
les tests historiques et neuf vues natives par plateforme. Physique, timeline,
streaming/hiérarchie et validation macOS restent les prochaines intégrations.

L'onglet Navigation observe l'exécution ; la modification et le picking d'agents
dans l'éditeur utilisent toujours leur départ documenté. Le point d'entrée de souris
fait respecter cette frontière avant toute mutation. `application_state` partage
ces règles avec un exécutable de contrats alimenté par les vrais événements ImGui.
Le démarrage vide est explicite ; les documents d'exemple des tests restent disponibles.
`file_dialog` isole la dépendance portable-file-dialogs épinglée : requête asynchrone,
poll non bloquant, annulation sans mutation, conversion UTF-8 à la frontière OS.

### Surfaces de debug et lisibilité — EDIT-001

Le renderer utilise la triangulation détaillée native, jamais un éventail des seuls
contours Recast. `debugSurface()` est une capture explicite réutilisant l'extraction
canonique des corridors ; les appels historiques à `debugSnapshot()` restent inchangés.
`region_mesh` associe les IDs aux triangles par référence de polygone, indépendamment
de l'ordre des cellules. Le runner garde cette géométrie jusqu'à la prochaine
reconstruction ; les étapes, reset et mises à jour de trace ne la recopient pas.
Les trois préréglages visuels isolent trajet, régions et maillage. Le corridor
translucide reprend les surfaces de la route retenue ; ses arêtes détaillées sont
optionnelles. Les étiquettes de départ/cible réutilisent les matrices du viewport,
sans changer l'échelle des axes. Les autres agents restent visibles même lorsque
le filtre limite les routes au seul agent sélectionné.

### Rapports, chronologie et droits — EDIT-001

Navigation Studio est l'atelier de reproduction des problèmes du moteur : source
importée/éditée, politiques d'agents, observations et preuves doivent rester liés.
`BodyAudit` utilise les balayages/chevauchements Jolt sur le terrain source, sans
réutiliser le navmesh comme oracle de collision. Les acteurs sont testés en mouvement
relatif, y compris entre deux poses libres. La tolérance de contact de 1 mm est
indépendante des cellules Recast. Cette vérification ne simule ni gravité ni réponse
aux contacts : les rapports n'annoncent jamais une réussite physique globale.
Le premier échec reste retenu même pendant une poursuite de debug.

L'audit des poses initiales est aussi une barrière d'admission du runner : un
chevauchement corporel, un état non fini ou une erreur d'audit interdit tout
premier pas, indépendamment de la pause d'interface. Les poses projetées et les
immobiles sont contrôlés ensemble avant publication d'un mouvement ; un reset
refait ce contrôle. Conserver les poses et rapports invalides pour diagnostic,
sans inventer une téléportation de dégagement. [Validation](test/benchmarks/reports/editor-start-20260914/README.md).

`RunReport` sépare résultats de navigation et contrôles corporels, avec mesures,
code de cause, pas et position. `documentJson`/`writeJson` mutualisent scène et
rapport atomique ; le rapport contient la scène pour sa réimportation. `RunTimeline`
retient les poses/vitesses et partage une route immuable par étape ; une borne
de 18 001 images/64 Mio de données comptabilisées limite la conservation. Les
archives temporelles servent uniquement à l'observation : le contrôleur vivant ne
reprend pas depuis un ancien index. Le retour au direct est explicite.

`AgentCapabilities` applique les limites de pente/marche à des bakes partagés par
configuration et les permissions saut/chute aux discontinuités retenues. La
reprojection d'une cible sur un étage différent ne doit pas contourner une capacité
interdite. Ce filtre final est conservateur et ne garantit pas la recherche de toutes
les alternatives permises. Le C++ natif et ses identités d'actions restent génériques.

### Exécution des franchissements dans l'éditeur — EDIT-001

`ActionSession` réutilise `NavigationService` pour la recherche multi-domaines,
les segments de MotionPlan, les départs et les acquittements. `ActionTrajectory`
possède seulement le mouvement de l'hôte : arc sous gravité constante ou rail
guidé associé à un objet. Le contrôle Jolt utilise le corps réel avant admission
et balaie chaque frame exécutée. ORCA ne déforme pas ces trajectoires ; une
collision avec un acteur mobile refuse la frame entière avant publication.
Les forces de contact, l'adhérence et les prises physiques ne sont pas simulées.
Les vitesses/accélérations mesurées restent distinctes des garanties dynamiques.

Entrée/sortie des passages sont exprimées dans le repère local de l'objet et
suivent ses transformations et son historique d'édition. Les droits et vitesses
sont individuels. Le réglage de hauteur de saut borne l'apex au-dessus du décollage.
Le contrôle d'interface est partagé avec le test ImGui réel ; la popup n'affiche
que commandes, propriétés et unités. Les détails de validité restent dans les
rapports et la documentation. Les rails/arcs immuables partagent le budget de
la chronologie. [Preuves](test/benchmarks/reports/editor-actions-20260914/README.md).

## Configuration fluide — ARCH-002

Le point d'entrée possède l'opération : `engine.agent(configure)` ou
`engine.connect(from, to, configure)` ; la configuration locale n'exige aucun
appel terminal. Même principe pour Ground, Surface et Volume. Les setters ne
répliquent pas les règles de validation des settings/records et ne construisent
aucun algorithme de navigation. Les politiques complètes restent réutilisables.
Une connexion guidée peut fournir un snapshot collision au contrôle natif existant ;
la gravité et les enveloppes ne remplacent pas l'exécuteur physique du jeu.

Le lot ARCH-002 est validé : 85 contrats natifs par hôte Windows/Linux, 108 comparaisons Recast par hôte, SDK minimal et suite Java/ABI. Les setups réutilisent les politiques et les opérations existantes ; snapshots collision et exécution hôte gardent leurs contrats. [Preuves et revue de duplication](test/benchmarks/reports/setup-api-20260915/README.md).

### Autorisation de vol et choix de déplacement — EDIT-001

`NavigationAgentProfile.domains` reste la source unique des permissions. Le
builder `flight()` ajoute Volume sans toucher aux autres domaines ; `domains(...)`
remplace les permissions. Les listes C/Java conservent les mêmes identifiants,
sans nouveau booléen ABI. La présence d'un provider ne confère pas son droit à
un agent. Les hôtes gardent la politique de disponibilité du monde et des liens.

L'éditeur conserve séparément `navigationDomain` pour le programme de chaque
acteur. Les builds Ground excluent les gabarits volants ; les domaines nécessaires
sont construits ensemble. ORCA partage les voisins, puis chaque acteur valide son
pas contre son support et le terrain source. La contrainte globale de voxels ne
s'applique pas aux marcheurs d'une scène mixte. Les transitions automatiques entre
ces programmes restent à intégrer, sans les confondre avec l'autorisation de vol.

Les commandes d'exécution appartiennent à Chronologie, avec Timeline/Bilan/Mesures.
Les calques ne contiennent que la visibilité ; les erreurs d'import restent près
du projet. Les captures et les clics ImGui réels vérifient cette organisation.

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
