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

### Action courante — P31 : grand chaînage possédé, défini en C++ d'abord

Contexte : les familles Java sont rangées. La recette fixe est possédée par
les configurations C++, exposée en C/Java et réalisée physiquement dans les
[contrats ciblés P30](docs/build.md#profile-steering-recipe-binding).
L'utilisateur réaffirme que le DSL doit être de base en C++ ; Java expose
ce contrat et ne le définit pas séparément. Les phases conditionnelles
consomment déjà les services natifs ; leurs gardes ne sont pas encore une
configuration durable du profil.

Le déficit principal reste l'assemblage utilisateur : les builders C++ actuels
reçoivent plusieurs entrées empruntées jusqu'au terminal, et le profil Java
historique fournit une couche typée sur son setup commun partiel puis une
demande. Ni cette façade ni la recette seule ne réalisent le grand profil
possédé de l'exemple utilisateur. Ne pas prendre ces limites pour le périmètre
final : corps, catalogue/mouvements, routing/réparation, smoothing ordonné,
steering multi-axes/conditions, évitement, reprise, limites et agent/monde/but.

Avant la prochaine implémentation :

1. Cartographier toutes les portions de l'exemple vers les contrats/propriétaires
   C++ actuels, avec les entrées possédées/empruntées et les lacunes. Distinguer
   définition partageable d'un profil, observations et unique autorité par agent.
   Identifier aussi l'écart common/profile/request de la façade historique.
2. Définir en C++ le premier chaînage possédé qui compose réellement les
   propriétaires existants, sans nouveau moteur de profils ni wrapper par preset.
   Prévoir temporaires, copies/déplacements, capacités/types/unités, erreurs,
   quotas de construction/résolution, durées de vie PMR, révisions et arrêt.
   Ne pas promettre la possession d'un span ou d'un handle par une syntaxe fluide.
3. Comparer builders possédant leurs valeurs/résolution actuelle, expressions
   bornées et callbacks. Consigner avant code les choix, alternatives, limites
   et au moins trois sources primaires indépendantes revérifiées. Réutiliser
   les mécanismes standard et noyaux calculatoires. Pas de réglage caché.
4. Réaliser puis qualifier ce contrat en C++ avant son exposition Java. Garder
   common/profile/request explicites et cohérents ; supprimer les chemins
   remplacés seulement après preuve de remplacement, avec consommateurs.
   Le C et Java doivent ensuite refléter ce contrat, sans recomposer sa logique.
5. Déclarer trois à cinq catégories ciblées : expressions/type/substitutions,
   propriété des temporaires et partage, couches/permissions, quotas/refus,
   effets physiques Ground/Volume/continuation des seules parties modifiées.
   Réutiliser les arbres et mesures ; profilage seulement si calcul/hot path
   changé, sans claim CPU/RSS sans preuve comparable.

#### Cartographie vérifiée le 9 novembre et première tranche native

| Portion demandée | Contrat C++ actuel / propriétaire | Entrées et lacune constatée |
| --- | --- | --- |
| Corps et géométrie hôte | MovementBody, MovementWorld, MovementObservation | Le corps est une identité hôte, pas une hitbox copiée dans un profil. NavigationBuilder retient soit une référence, soit un shared_ptr de monde. Les observations appartiennent à la demande. |
| Catalogue / sélection | MovementCatalogue, NavigationConfigurationBuilder::movements | Le catalogue publié partage ses entrées immuables. Avant resolve, clés, overrides et durées sont empruntés ; MovementGeneration contient un span. Le DSL durable devra les capturer, pas seulement copier ce record. |
| Common / profile / request | NavigationSettings, NavigationOverrides, NavigationConfiguration | Le résolveur possède les valeurs publiées, les tables following/mouvements et la recette. Les entrées common/profile/request/base sont des pointeurs jusqu'au terminal. Une copie de following conserve des vues : il faut son owner. |
| Recherche / réparation | SearchRegistry, IncrementalSearchRegistry, NavigationSession | NavigationBuilder::search sélectionne une famille et efface l'autre. Les deux familles lisent values().strategy. La paire A* + D* Lite est assemblée uniquement dans transport/navigation_profile.cpp par deux snapshots résolus : cette composition doit devenir native. |
| Domaines / but | GroundMesh, Volume, MovementSource, AgentPlanRequest | Ground et Volume ont des surcharges partagées ; variantes Volume et choix restent empruntés avant construction. source() avancé est exclusif d'une sélection catalogue. Le source mixte utilise les services communs, pas ground().volume() qui se remplacent. |
| Smoothing ordonné | SmoothingSettings / SmoothingRegistry / smooth | Les clés de passes sont possédées par des strings/vector. Les permissions portent la révision exacte de la proposition et sont fournies au moment d'opérer ; elles ne sont pas une permission générale persistante du profil. |
| Steering / conditions | SteeringRecipe, SteeringGuards, SteeringSelection | Recette et gardes partagent leurs programmes sous quotas. Les choix conditionnels/observations restent des vues d'appel ; la configuration durable ne possède actuellement que la recette fixe. |
| Following / avoidance | NavigationFollowingSettings, PathFollowingBuilder, AvoidancePhaseSettings | Les poids et clés orientées sont des vues jusqu'à resolve, puis une table possédée. Les voisins/frame/certificats sont des observations d'appel, pas de la configuration à figer dans le profil. |
| Reprise / longue distance | MovementExecution, NavigationSession, guideRecovery, regional route | Rejointure et arrêt observé ont des services réels ; il n'existe pas encore de builder unique recovery(). Une nouvelle recherche ne remplace jamais une autorité engagée ni son grant. |
| Agent / session | NavigationBuilder::open/buildSession | Le plan/session copie la configuration et retient les sources construites. Le builder emprunte encore la configuration et les registres. Les durées de vie PMR/hôte restent explicites au-delà du terminal. |

La façade Java NavigationProfile.Builder crée actuellement un setup commun
partiel, une couche typée de profil puis les demandes. Ses champs repair
sont traduits dans le transport en deuxième résolution ; la présence du code
C++ dans ce transport ne fait pas de cette composition une API du kernel.
Ce constat est la priorité concrète, avant de reproduire ce mécanisme dans
une nouvelle façade fluent Java.

**Décision P31a, avant code.** Introduire une composition native de profil,
NavigationProfileBuilder et son résultat NavigationProfile, à la racine de
navigation/. Elle capture PAR VALEUR une NavigationConfiguration déjà résolue
et une option typée NavigationRepairSettings (clé possédée, ressources,
révision). Son build délègue la dérivation au résolveur existant. Le résultat
possède la configuration statique et, si demandée, celle de réparation ;
les tables immuables restent partagées. Le transport C déplacera ces valeurs
dans ses owners existants, sans conserver sa deuxième implémentation
d'assemblage. Ce n'est pas un moteur de résolution supplémentaire.

Le constructeur de profil ne remplace pas encore la capture des couches
non résolues ni le grand chaînage complet. Ce point reste explicitement
ouvert : les entrées par valeur sont déjà des snapshots résolus, sans spans
dont le propriétaire manque. La future syntaxe de sections devra rejoindre
ce même propriétaire ; aucun alias walk/jump/dash, aucun preset factice.

Contrat de cette tranche :
- Pas de monde, observation, registre, corps actif, budget ou PMR retenu dans
  le builder ; ils restent aux propriétaires d'opération. Les snapshots
  partagés exigent toujours que leur PMR survive à toutes leurs copies.
- Le builder est un setup sérialisé non copiable/non déplaçable, comme les
  builders de recettes existants ; le résultat possède des valeurs copiables
  et déplaçables. build reçoit le grant cumulatif et les quotas explicites ; aucune mémoire
  ou autorité physique n'est créée par une simple chaîne de setters.
- La construction refuse une base issue d'une demande, même sans réparation.
  La réparation ne peut changer que stratégie/ressources incrémentales sous
  la politique de la base ; aucune permission n'est élargie. Le transport
  conserve séparément ses autorisations de demande externes, comme auparavant.
- Publication atomique des deux snapshots. Échec du deuxième ne publie pas
  le premier ; pas de nouvelle tentative, grant ou fallback automatique.
  Réentrance via un allocateur/callback : refus explicite et pas de mutation
  du builder en cours de construction.
- Coûts : capture d'un snapshot O(S) en clés/entrées standard possédées,
  O(1) handles de tables ; dérivation O(M + F + S) comme le résolveur, pour
  M mouvements et F clés/poids de following. Aucun gain CPU/RSS annoncé.
  Les allocations standard des records/navigation restent hors des compteurs
  PMR de tables existants ; ne pas les présenter comme zéro mémoire ni comme
  un plafond exact du profil entier. La capture non résolue sous quotas
  devra traiter explicitement cette limite dans la suite du grand DSL.
- Les getters/vues du résultat empruntent une valeur possédée identifiée ;
  ne pas conserver une vue obtenue d'un temporaire. Le résultat du builder
  est un record de valeurs transférables, pas un handle d'autorité.
- Le routage statique et le routage incrémental ont chacun leur snapshot ;
  pas de mutation de strategy sur la configuration utilisée par une demande
  déjà ouverte. L'algorithme concret n'est ni recopié ni choisi par Java.

**Alternatives et sources indépendantes revérifiées.** Un builder possédant
les valeurs garde le résolveur et les erreurs actuels, plutôt qu'un arbre
d'expressions générique ou une chaîne de callbacks hôte. Un arbre borné reste
approprié aux gardes déjà disponibles ; il ne doit pas retarder la capture
des données ou constituer une seconde machine d'exécution. Garder la
composition de réparation dans le binding laisserait le contrat C++ incomplet.

- [C++ Core Guidelines, R.1, R.3, F.18](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines) :
  distinguer valeur/owner/référence et transférer les ressources explicitement.
  Appui au capture/partage, pas spécification de nos quotas.
- [Eigen, Common pitfalls, temporaires et auto](https://libeigen.gitlab.io/eigen/docs-nightly/TopicPitfalls.html) :
  les expressions différées peuvent conserver des références invalidées ;
  argument contre un DSL paresseux empruntant les sous-expressions. Aucun
  algorithme Eigen ou dépendance n'est ajouté.
- [ROS 2, Parameter API design](https://design.ros2.org/articles/ros_parameters.html) :
  responsabilité des paramètres et validation de groupes atomiques ;
  appui à l'owner natif et au résultat tout-ou-rien. C'est un document de
  conception, pas une preuve que notre code est réalisé.
- [Projet de standard C++, memory_resource](https://eel.is/c++draft/mem.res) :
  allocation/désallocation par la bonne ressource ; une copie de shared_ptr
  ne prolonge pas la durée de vie de l'upstream. Ce texte ne fournit pas
  automatiquement le budget mémoire de nos records standard.
- [Boost.Parameter, catégories d'arguments](https://www.boost.org/doc/libs/latest/libs/parameter/doc/html/index.html) :
  distinguer entrée, sortie, transfert et forwarding avant la commodité de
  nommage. Les arguments nommés seuls ne garantissent pas la possession ;
  pas d'ajout de Boost ou de templates d'expression dans RGN.

Qualification ciblée à déclarer avant tests : composition native/stratégies,
temporaires-partage-copies, politiques-révisions, quotas-réentrance-publication
atomique, et régressions directes C/Java Ground/Volume/repair dont le transport
consommera cette composition. Pas de campagne Studio/Paper ou de nouvel ABI.

Première action : implémenter ce propriétaire natif et retirer l'assemblage
de réparation du transport en le raccordant au même builder. Pas de feature Java
isolée pour contourner une lacune native. Les services disponibles restent
ceux des documents propriétaires ; pas de nouvelles options factices,
renouvellement de grant, autorité concurrente ou arrêt de sûreté affaibli.
Ne supprimer GroundProfile spécialisé qu'après preuve de parité de remplacement.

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
