# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T172 — Composition fluide native et parité des profils Java

### Contexte et exigences

U19/U25 demandent de grands chaînages définis d'abord en C++, puis exposés par
de vrais bindings : corps hôte, mouvements sélectionnés, routing/réparation,
smoothing ordonné, steering multi-axes, évitement, reprise, limites et ouverture
d'un agent vers un but. U04/U07 imposent configurations communes/par profil et
ressources publiques ; U20 conserve les mouvements chez l'hôte. Les opérateurs
et conditions doivent composer les services réels, sans seconde IA générale.

L'[audit de couverture](docs/build.md#binding-contract-coverage) constate des
services natifs accessibles via Java direct, mais seulement quatre classes de
chaînes sous rgn/dsl et pas de composition robotique générale. Le raccord
[des profils et sections](docs/build.md#java-request-configuration) possède
déjà résolution, permissions, provenance et états séparés. La
[spline naturelle et son transport](docs/build.md#natural-cubic-binding)
montrent qu'une sélection native atteint le plan après fermeture des profils ;
cette propriété doit se généraliser dans la composition fluide.

Constat de départ lu dans le dépôt : NavigationConfigurationBuilder reçoit
common/profile/request et catalogue/choix ; NavigationBuilder et PathFollowingBuilder
possèdent les opérations physiques. Java NavigationProfile.Builder rassemble
plusieurs réglages, GroundProfile conserve une façade de domaine, et
GroundNavigation/VolumeNavigation/MixedNavigation ouvrent les propriétaires.
Ce constat ne prouve pas la parité de chaque choix, garde ou durée de vie.

### Résultat visé

Une composition fluide typée, définie par les contrats C++ et consommable en Java,
qui assemble les familles déjà disponibles sans recopier leurs calculs, validations
ou protocoles. Le chaînage doit rester lisible et les modes concrets dans leurs
familles/algorithms/. Ne pas créer un header/classe par preset ni un deuxième
moteur de profils. Les services non implémentés ne deviennent pas des options
factices ; toute limite du DSL reste explicite dans l'audit/backlog global.

### Décisions à instruire avant implémentation

1. Cartographier précisément chaque portion du chaînage utilisateur vers son
   contrat natif, son propriétaire, son entrée de binding et ses limites actuelles.
   Distinguer configuration pure, résolution immuable et opérations d'exécution.
2. Définir une composition typée qui détient ses entrées jusqu'à résolution :
   unités, absence versus zéro, ordre, conditions/gardes déjà disponibles,
   erreurs, capacité, révisions et quotas. Ne pas conserver un span/temporaire
   emprunté dans une chaîne qui survit à son expression.
3. Comparer builders de valeurs/résolution existante, arbre d'expressions borné
   et chaînes de callbacks. Documenter granularité, allocations/complexités et
   substituabilité ; préférer le mécanisme standard le plus simple qui exprime
   réellement les besoins. Le mécanisme d'assemblage global reste à décider.
4. Préserver l'unique autorité observée et les garanties physiques lors du
   raccord des expressions. Une syntaxe composable n'autorise ni validation
   élidée, ni ouverture implicite, ni renouvellement d'un grant épuisé.
5. Définir le mapping C/Java à partir du C++ : réglages, conditions, contrôles,
   diagnostics et inspections. Réutiliser les convertisseurs/propriétaires.
   Retirer les chemins remplacés avec leurs consommateurs après audit builds,
   tests, CI et documentation. Les intégrations restent dans platform-test/.

### Sources de départ revérifiées, alternatives et limites

- [C++ Core Guidelines, I.4 et règles de ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  interfaces typées et ownership explicite ; ne définit pas notre DSL ni ses
  quotas. Confronter ces règles aux durées de vie des propriétaires existants.
- [Projet de standard C++, range adaptor objects](https://eel.is/c++draft/range.adaptor.object) :
  composition et détention des arguments liés, avec conditions de validité.
  Référence pour comparer les modèles de composition, pas autorisation d'importer
  une interface de ranges récente dans notre socle C++20 ou de traiter une
  autorité de mouvement comme une vue paresseuse.
- [Oracle Java 25, Stream](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/util/stream/Stream.html) :
  séparation opérations intermédiaires/terminales, non-interférence, durée de vie
  et limites des effets de bord. Les élisions autorisées pour une agrégation
  ne conviennent pas aux vérifications physiques obligatoires de RGN ; Java
  doit continuer à invoquer les calculs natifs, pas porter un pipeline concurrent.

Ces sources soutiennent la comparaison des mécanismes, pas un nouveau contrat
déjà approuvé. Compléter par les sources primaires des familles concernées pour
chaque décision de contrôle/algorithme et documenter au moins trois apports
indépendants pertinents avant la modification d'un contrat.

### Qualification attendue

Définir la portée ciblée dans tools/test/DEVELOPMENT.md avant les nouveaux tests,
en réutilisant les arbres Windows/Linux et les paquets existants :

1. Composition/type et valeurs : une passe/un mode, plusieurs passes/axes,
   ordre et réglages communs/profils, absence/zéro et contraintes incompatibles.
2. Conditions et substituabilité : garde vraie/fausse/indisponible, capacités et
   erreurs explicites, aucune préférence supposée prouver une faisabilité.
3. Propriété : temporaires et fermeture des builders/profils, snapshots partagés,
   état par agent isolé, copies/inspections et révisions cohérentes.
4. Ressources : plafonds travail/mémoire/configuration, refus atomique et absence
   de retry implicite ; commentaire de complexité et mesures si optimisation.
5. Réalisation et binding : même composition C++/Java dans des parcours Ground
   et Volume, effets physiques observés, direct et paquet isolé, régressions
   des seuls consommateurs modifiés. Ne pas en déduire une qualification Studio
   ou du DSL entier au-delà des contrats effectivement couverts.

Format épinglé, nommage, licences/provenance et préservation du document steering
utilisateur obligatoires. Archiver le résultat dans docs/, actualiser l'audit
et remaining.md, commit/push par unités cohérentes, puis remplacer cette tâche.

### Contexte de reprise vérifié

La priorité utilisateur reste de terminer le rangement Java, jugé fourre-tout,
avant d'ajouter de nouvelles fonctionnalités. Le périmètre de T172 reste la
composition fluide native complète et sa parité Java ; cette priorité ne le
réduit pas au rangement des packages. L'objectif global reste gouverné par le
cahier des charges et les cinq obligations ouvertes de remaining.md (17/22).

Les décisions et qualifications terminées sont dans leurs documents propriétaires :

- [Gardes et expressions natives](docs/kernel.md#fluent-steering-guards) et
  [recettes possédées](docs/kernel.md#owned-steering-recipes) : contrats C++.
- [Transport des recettes](docs/build.md#owned-steering-recipe-binding) et
  [réalisation physique](docs/build.md#steering-recipe-execution-binding) :
  création/fermeture, composition multi-axes, préparation et continuation
  standalone/profil, avec effets observés et refus dans les modèles qualifiés.
- [Organisation Java, décisions/alternatives/sources](docs/architecture.md#java-family-packages) :
  contrats par famille, données communes, codecs internes et mêmes owners.
- [Sessions et propriétaires](docs/build.md#java-session-ownership), puis
  [providers et profil Ground](docs/build.md#java-provider-ownership) : contrats
  sans FFM, mêmes owners, arènes/grants/reçus/autorité conservés.
- [Régions et champ de destination](docs/build.md#java-regional-field-ownership) :
  dernières familles racine rangées ; six tâches ciblées/OS, directes/paquet,
  calculs et durées de vie conservés, refus des mondes étrangers explicite.
  Aucun C++/ABI modifié, aucune nouvelle qualification Studio/Paper.
- [Choix de steering des profils](docs/build.md#profile-steering-recipe-binding) :
  section native exposée en C/Java, résolution atomique, pin avant encodage,
  conditions et effets/continuations après fermeture, ABI 5 vérifiée.
- [Audit de couverture](docs/build.md#binding-contract-coverage) et backlog
  global : les services accessibles en direct ne prouvent pas le DSL entier.

Le choix fixe des recettes par profil est maintenant qualifié en C++ et
C/Java. Le grand chaînage possédé, la composition complète des couches,
les gardes durables et les autres sous-chaînes restent à réaliser.

Cartographie de composition à poursuivre (les services réels et limites
restent ceux des documents propriétaires, pas une nouvelle architecture) :

| Chaînage | Propriétaire C++ | Java actuel | Écart |
| --- | --- | --- | --- |
| Catalogue/sélection | MovementCatalogueBuilder, NavigationConfigurationBuilder | NavigationProfile.Builder.movements | Terminal possédé, préparation empruntée |
| Routing/réparation | registres et NavigationBuilder | routing/repair et sessions | Pas de sous-chaîne native possédée commune |
| Smoothing | SmoothingSettings.chain et SmoothingRegistry | PlanSmoothing.Settings | Assemblage fluide de famille absent |
| Steering/gardes | SteeringRecipeBuilder, SteeringGuardBuilder, Composition et sélecteur | SteeringRecipe, SteeringGuard, SteeringPhase | Choix fixe C++/C/Java qualifié ; chaînage possédé global et gardes durables restant |
| Réalisation/évitement | MovementExecution/PathFollowing/AvoidancePhase | ouvertures/continuations/reçus | Préférence distincte de faisabilité |
| Monde/but/reprise | builders/sessions/régions | quatre chaînes rgn/dsl et services régionaux | Chaîne générale encore absente |

### Action courante — P31b : résolution des demandes dans le propriétaire natif

Contexte : le [profil natif possédé](docs/kernel.md#native-profile-composition)
et le [raccord initial C/Java](docs/build.md#native-profile-composition) sont
qualifiés. Le DSL prend sa définition dans le kernel ; Java reflète ce contrat.
La [cartographie des entrées et propriétaires](docs/architecture.md#native-profile-composition)
montre les écarts qui restent au grand chaînage utilisateur. Ne pas confondre
ces snapshots déjà résolus avec la capture de sous-chaînes non résolues.

La priorité suivante est la résolution couplée des demandes. L'audit de
transport/navigation_request.cpp constate qu'il assemble encore les deux
résolutions, la sélection de réparation et le partage du plafond de mémoire
entre les deux résultats. Ce choix doit venir du kernel également, avant
d'ajouter une nouvelle API fluent Java. Les gardes/conditions durables et la
capture des sous-chaînes restent dans le résultat final de T172.

Travail à réaliser, dans l'ordre des dépendances :

1. Lire le contrat et les consommateurs de la résolution de demande actuelle :
   changements de mouvements, sections, autorisations externes distinctes,
   deux révisions, frame hôte, diagnostics et table de provenance. Les deux
   snapshots doivent dériver de la même base originale ; une demande ne
   devient jamais la base d'une autre demande.
2. Étendre le propriétaire/compositeur natif existant plutôt qu'ajouter un
   résolveur ou un owner concurrent. Définir la frontière synchrone des vues
   empruntées, l'entrée de profil possédée et la publication atomique du
   résultat. Conserver les erreurs des composants, les permissions et le
   grant cumulatif. Décider comment le transport conserve ce propriétaire
   natif sans recopier sa logique ni multiplier les copies de configuration.
3. Vérifier les plafonds combinés : les payloads du premier résultat restent
   vivants lors de la seconde résolution. Garder les upstreams survivants ;
   pas de ressource scratch capturée, sous-débordement, budget renouvelé
   implicitement, double comptage du stockage partagé ou succès partiel.
   Documenter avant code alternatives, coût, limites et au moins trois
   sources primaires indépendantes pertinentes, selon le protocole délégué.
4. Implémenter en C++ puis raccorder C/Java au même chemin. Retirer le
   mécanisme remplacé de navigation_request.cpp avec les conversions/
   registres devenus inutiles, sans retirer les opérations encore utilisées.
   Préserver les diagnostics/API existants ou documenter tout changement
   nécessaire ; pas de nouvelle façade Java pour contourner le noyau.
5. Déclarer trois à cinq catégories ciblées avant tests : résolution/couches,
   versions/permissions, propriété des deux résultats, caps combinés/refus/
   réentrance et effets physiques des consommateurs directs concernés.
   Réutiliser les arbres/paquets Windows/Linux, pas de campagne générale.

Ensuite, rejoindre le même propriétaire pour la capture durable des couches
common/profile/request et des autres sous-chaînes : corps hôte, catalogue/
sélection, routing/réparation, smoothing ordonné, steering multi-axes/gardes,
évitement, reprise, limites et agent/monde/but. Les mouvements restent décrits
par l'hôte ; aucun walk/jump/dash dans le kernel. Distinguer les définitions
de profil des identités/observations du corps actif. Les variantes et durées
dans des spans ne deviennent pas possédées par une simple copie de record.

La capture non résolue doit enfin traiter explicitement les allocations
string/vector standard actuellement hors des compteurs PMR des tables :
ne pas promettre un plafond exact du profil entier avec ces seuls compteurs.
Ne pas remplacer la grande chaîne par une API qui exige partout des snapshots
pré-résolus ; le résultat P31a est un socle de composition, pas sa conclusion.

#### Décision P31b instruite avant code

Audit : resolveProfileRequest convertit les sections, résout la demande
statique depuis parent.configuration, puis dérive la demande incrémentale
depuis cette MÊME base originale. Il remplace seulement stratégie/ressources
de réparation et réduit les plafonds du second par la résidence nouvelle du
premier. Les rapports recalculent actuellement ces totaux côté transport.
RgnNavigationProfile sépare encore configuration et unique_ptr de réparation,
bien que le kernel fournisse maintenant un seul résultat NavigationProfile.

Choix :
- Ajouter une opération synchrone request au NavigationProfile natif. Son
  entrée typée référence les NavigationOverrides et les éventuels mouvements
  seulement pendant l'appel. Elle porte la révision statique et, si le profil
  a une réparation, une NavigationRepairRequest : révision et éventuelle
  NavigationRepairOverride (clé et ressources ensemble). Absence d'override
  hérite de la sélection de réparation du profil ; une valeur zéro reste zéro.
  configuration.incremental n'est pas un deuxième canal ambigu de sélection :
  le nouveau contrat emploie le rôle repair pour cette section.
- Une entrée de demande n'est jamais une nouvelle base de profil. Révisions
  valides, fraîches vis-à-vis des deux snapshots, distinctes entre elles ;
  requête de réparation requise exactement quand le profil en possède une.
  Les permissions du résolveur restent effectives, sans élargissement.
- Résoudre deux fois depuis la même configuration statique originale, sous le
  même grant, puis publier un seul résultat NavigationProfileBuild. Échec du
  deuxième : destruction des temporaires, cause imbriquée préservée, aucune
  publication partielle. Pas de requête imbriquée via une base déjà dérivée.
- Pour chaque famille de tables, avec B le plafond fourni : résidence r1 et
  pic p1 du premier ; plafond restant B-r1 du second. Vérifier r1 <= B avant
  soustraction. Total r1+r2 ; pic max(p1, r1+p2), avec additions bornées par B.
  Les blocs hérités partagés ne constituent pas une nouvelle allocation.
  Ajouter au résultat les quatre totaux de tables publiées, calculés au kernel ;
  zéro sur échec signifie absence de tables publiées, pas absence de coût.
  Ressource de quota survivante par résolution, upstream durable ; pas de
  QuotaResource scratch capturée par un résultat retourné.
- RgnNavigationProfile conservera directement const NavigationProfile au lieu
  de deux champs et d'une allocation unique_ptr de réparation. Métadonnées
  thread/frame/autorisations externes restent dans le transport. Celui-ci
  conserve la validation des bits wire et conversions hôte ; il délègue
  fraîcheur, héritage, ordre, plafonds combinés et totaux au propriétaire natif.
  Aucune nouvelle ABI publique ni copie supplémentaire d'un profil parent.
  Mesure du layout MinGW x64 dans une sonde temporaire nettoyée :
  sizeof(NavigationConfiguration)=1456, sizeof(NavigationProfile)=2920 avec
  optional inline, handle partagé=16 octets. Pour ne pas doubler la réserve
  inline de chaque profil statique, le snapshot de réparation sera détenu
  par shared_ptr<const NavigationConfiguration>, alloué seulement si présent.
  Sa copie partage une valeur immuable ; les tables restent partagées comme
  auparavant. Alternative unique_ptr : ne permet pas la copie du résultat
  sans recopie profonde des settings. Limite : contrôle partagé/allocation
  standard hors compteurs PMR, pas de gain RSS total déduit de sizeof ;
  les profils avec réparation paient ce contrôle supplémentaire. La prochaine
  capture sous quotas doit traiter ces allocations standard également.
  Un validRequestRevisions natif partagé permet aussi au transport son
  précontrôle avant conversion, sans recopier les comparaisons de révision ;
  request revérifie le même contrat avant toute résolution.
- request est une opération constante sans état de query/autorité partagé :
  vues et profil restent inchangés pendant l'appel, PMR/grant fournis par appel.
  Le CallGuard du transport continue à refuser sa réentrance ; aucune extension
  native n'est autorisée à muter les entrées depuis un callback. Les requêtes
  distinctes gardent des états isolés, sous upstream/global quotas appropriés,
  sans ajouter un verrou mutable commun au profil.
- Limites : ce terminal synchrone n'est pas encore la capture durable des
  sous-chaînes non résolues. Les allocations standard de settings sont toujours
  distinctes des compteurs PMR ; corps actif, mondes et autorité ne sont pas
  détenus par le profil. Pas de gain CPU/RSS revendiqué.

Alternatives : garder deux résolutions dans le binding laisserait la sémantique
C++ incomplète. Faire de la demande statique la base de réparation contournerait
le contrat de provenance et empilerait les couches. Un unique quota scratch
local commun ne doit pas survivre par des pointeurs de tables. Un moteur de
transaction générique ou un event bus n'est pas requis pour deux résultats
locaux et un déplacement final.

Sources primaires indépendantes revérifiées :
- [David Abrahams, Exception-Safety in Generic Components](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  résultat transactionnel et garanties conditionnées aux contrats des composants.
  Appui au tout-ou-rien des résultats, sans rembourser les crédits déjà consommés ;
  aucune dépendance Boost n'est introduite.
- [ROS 2, Parameter API design](https://design.ros2.org/articles/ros_parameters.html) :
  propriétaire de configuration et validation de groupes atomiques. Document de
  conception, pas une preuve de cette implémentation ni de nos bornes mémoire.
- [WG21, memory_resource](https://eel.is/c++draft/mem.res) :
  allocation/désallocation via la bonne ressource et durée de vie des upstreams ;
  la formule de pic est notre déduction pour deux résolutions séquentielles,
  à prouver par des compteurs/fautes ciblés, pas un théorème fourni par ce texte.
- [WG21 shared_ptr](https://eel.is/c++draft/util.smartptr.shared) et
  [C++ Core Guidelines R.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r20-use-unique_ptr-or-shared_ptr-to-represent-ownership) :
  propriété partagée explicite et durée de vie du snapshot, avec la garantie
  transactionnelle décrite par Abrahams ci-dessus. Ces sources ne promettent
  ni une taille ABI particulière ni un allocateur rendu thread-safe.
- [LLVM Programmer's Manual, Error handling](https://llvm.org/docs/ProgrammersManual.html#error-handling) :
  erreurs typées inspectables, propagation explicite et ownership des résultats.
  RGN conserve ses ConfigurationStatus/movementIssue, sans importer LLVM.

Qualification : cinq catégories nouvelles dans la cible native de profil,
request-resolution, request-permissions, request-lifetime, request-resources,
request-consumers (cette dernière portée par les contrats C/Java physiques).
Régressions natives P31a et politiques incrementales directement concernées ;
transport : sections, demandes profils/mouvements et consommateurs Ground/
Volume/mixte/steering/incrémentaux dont les accès au même owner changent.
Détailler les cibles dans tools/test/DEVELOPMENT.md avant leurs exécutions.

Première action : cartographier les branches de navigation_request.cpp vers
les contrats natifs et leurs plafonds simultanés, puis consigner et réaliser
la même opération sous le propriétaire natif. Pas de validation d'architecture
étape par étape. Une autorité observée et un grant restent uniques ; la
réparation de planning ne remplace pas une autorité engagée. GroundProfile
spécialisé ne disparaît qu'après preuve de son remplacement.

### Critères de fin et suite de T172

Le rangement seul ne termine pas T172. Il faut aussi les chaînages typés natifs
et Java sur les services réellement disponibles, les recettes/gardes détenues
par les propriétaires appropriés, les conditions et sous-chaînes de contrôle,
configuration commune/profil/requête cohérente, puis qualification ciblée de
leur réalisation Ground/Volume et de leurs limites. Les valeurs possédées
doivent survivre aux temporaires et les grants/autorités rester inchangés.

Après chaque unité : documenter contexte, décisions, sources et preuves dans
docs/ ; actualiser audit/backlog seulement avec les preuves correspondantes ;
commits/push classiques segmentés. Remplacer le bloc d'action courante par
la suivante, sans réintroduire le journal détaillé des unités closes.
L'objectif Codex reste actif jusqu'à la réalisation complète du périmètre
global ; aucune case globale ne se ferme par un simple déplacement de fichiers.
