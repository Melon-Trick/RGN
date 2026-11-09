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
   réellement les besoins. Aucune décision de détail n'est encore prise.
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
  [providers et profil Ground](docs/build.md#java-provider-ownership) :
  contrats sans FFM, mêmes owners, arènes/grants/reçus/autorité conservés.
  Le pin du profil spécialisé couvre aussi l'encodage Java ; vingt tâches
  distinctes/OS et adaptateurs Minecraft hors serveur qualifiés sur le dernier
  lot. Aucune qualification Studio/Paper nouvelle.
- [Audit de couverture](docs/build.md#binding-contract-coverage) et backlog
  global : les services accessibles en direct ne prouvent pas le DSL entier.

La possession durable des recettes par le profil, les choix conditionnels et
les autres sous-chaînes restent à réaliser après cette remise en ordre.
Le choix de recette peut encore être fourni à l'appel ; ne pas le présenter
comme une sélection persistante complètement configurée par profil.

Cartographie de composition à poursuivre (les services réels et limites
restent ceux des documents propriétaires, pas une nouvelle architecture) :

| Chaînage | Propriétaire C++ | Java actuel | Écart |
| --- | --- | --- | --- |
| Catalogue/sélection | MovementCatalogueBuilder, NavigationConfigurationBuilder | NavigationProfile.Builder.movements | Terminal possédé, préparation empruntée |
| Routing/réparation | registres et NavigationBuilder | routing/repair et sessions | Pas de sous-chaîne native possédée commune |
| Smoothing | SmoothingSettings.chain et SmoothingRegistry | PlanSmoothing.Settings | Assemblage fluide de famille absent |
| Steering/gardes | SteeringRecipeBuilder, SteeringGuardBuilder, Composition et sélecteur | SteeringRecipe, SteeringGuard, SteeringPhase | Recette possédée C/Java qualifiée ; raccord durable des gardes/profils/phases restant |
| Réalisation/évitement | MovementExecution/PathFollowing/AvoidancePhase | ouvertures/continuations/reçus | Préférence distincte de faisabilité |
| Monde/but/reprise | builders/sessions/régions | quatre chaînes rgn/dsl et services régionaux | Chaîne générale encore absente |

### Action courante — P29 : familles régionales et champ de destination

Contexte : les huit derniers fichiers Java directement sous rgn concernent
DestinationField et les familles RegionalGeometry/Refinement/Route/World,
avec trois codecs. Providers, profils, plans/exécution et sessions ont leurs
contrats/factories internes : réutiliser ces propriétaires et éviter une
nouvelle façade/autorité par raccord. Le profil Ground spécialisé est encore
utilisé ; sa suppression exige une preuve de remplacement, pas ce rangement.

Avant code :

1. Cartographier données, propriétaires, emprunts/fermetures, queries hôtes,
   volumes/meshes/frames et codecs, ainsi que leurs usages dans builders,
   régions, réparation et exécution. Identifier les références partagées
   nécessaires à la très longue navigation et les données purement inspectées.
2. Définir contrats publics de famille, owners et conversions internes sans
   exposer Arena/MemorySegment, dupliquer les données par domaine, wrapper
   par méthode ou ajouter map/protocole d'ownership. Vérifier thread, unités,
   statuts, couverture, IDs/révisions, capacités et zéro versus absence.
3. Examiner les réentrances pendant encodage Java, callbacks et fermetures
   croisées : la garde native ne couvre pas la lecture des collections avant C.
   Ne pas généraliser un pin/allocation sans besoin ; garder un seul owner.
4. Consigner chaque décision retenue avant implémentation avec contexte,
   rationale, alternatives/limites et trois sources indépendantes pertinentes
   revérifiées. Les choix restent délégués ; demander uniquement l'intention
   produit absente ou un changement réel de périmètre.

Décision P29 retenue avant code (9 novembre 2026) :

- navigation/regional possède RegionalGeometry et RegionalRefinement (données,
  contrats Provider et résultat fermant son plan), ainsi que les interfaces
  RegionalRoute et RegionalWorld. navigation/field possède DestinationField
  et ses huit records publics. Les factories existantes sélectionnent le
  même objet natif concret, sans second owner ou wrapper par appel.
- Les trois owners actuels deviennent NativeRegionalRoute/NativeRegionalWorld
  sous internal/runtime/regional et NativeDestinationField sous
  internal/runtime/field. Les trois codecs vont dans internal/transport/regional.
  Seuls leurs points d'entrée nécessaires deviennent publics dans internal.
  Arènes, callbacks, partage/références, copies, grants, statuts et cleanup
  restent ceux des owners actuels ; aucun changement C++/ABI.
- Un monde fourni au backend natif doit être un NativeRegionalWorld :
  conversion interne typée, null refusé comme avant, implémentation étrangère
  refusée avant pointeur/callback. Les interfaces restent substituables pour
  les consommateurs Java, sans promettre une interopérabilité de handles.
  Pas de map, emprunt alloué ou protocole de durée de vie supplémentaire.
- Audit de réentrance : le champ possède déjà une garde partagée par ses
  aliases. La route protège ses opérations et les collections régionales
  sont lues dans les upcalls protégés par C. L'ouverture du monde ne lit pas
  de collection hôte. Ne pas ajouter un pin sans défaut démontré. Garder les
  refus de fermeture du monde retenu par un plan et l'unique autorité.
- Tous les consommateurs Java réels sont des tests de binding ; aucun
  adaptateur Minecraft/Studio ne consomme ces huit types aujourd'hui.
  Migrer imports et contrôles API/JAR ensemble ; supprimer les anciennes
  classes sans alias. Recompilation des utilisateurs requise.

Alternatives : garder des façades concrètes à la racine, ajouter un owner
par façade, copier les données Ground/Volume dans une API régionale parallèle,
exposer des segments ou supprimer les services encore utilisés. Les contrats
et mêmes objets internes évitent ces doublons. internal reste une convention
classpath, pas une isolation JPMS. Le rangement ne qualifie ni une navigation
illimitée ni le DSL global ; aucun gain CPU/mémoire annoncé.

Sources primaires indépendantes revérifiées :
[JLS 25, interfaces](https://docs.oracle.com/javase/specs/jls/se25/html/jls-9.html)
(contrat sans état d'instance),
[Core Guidelines R.1/I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii)
(propriétaire explicite et interface typée),
[SWIG, Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management)
(références natives et durée de vie des objets liés, sans adopter JNI/finalizer).
[Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
complète l'analyse des scopes/threads ; même organisme que la JLS, pas une
quatrième source indépendante. Ces références motivent la séparation,
pas les noms des dossiers ou une nouvelle garantie physique.

Invariants : mêmes calculs natifs, budgets/copies/mémoire bornés, pas de retry
ou grant implicite, authority/reçus et durées de vie conservés. Retirer les
anciens chemins/registrations avec tous leurs consommateurs ; les inputs
Studio/profilage et le steering utilisateur restent préservés. Aucune promesse
de gain CPU/RSS sans mesure comparable ; commenter les optimisations au site.

Qualification à déclarer dans tools/test/DEVELOPMENT.md avant tests : trois
à cinq catégories significatives, contrats/API, quotas/refus/erreurs,
ownership/thread/callbacks, composition/réparation et réalisations physiques
des consommateurs réellement modifiés. Comparer corps/factories/cleanup/
codes déplacés ; anciens JAR absents, API sans FFM, pas de hooks de test en
production. Réutiliser arbres/probes/paquets ; aucun rebuild/campagne globale
par défaut, Minecraft hors serveur seulement si consommateur modifié.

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
