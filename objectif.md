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

Le rangement des familles Java est réalisé ; la priorité utilisateur est
maintenant le grand chaînage défini d'abord dans le C++, puis reflété en Java.
Le périmètre de T172 reste la composition fluide native complète et sa parité
Java ; ni le rangement ni les seuls profils résolus ne le réduisent. L'objectif global reste gouverné par le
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
| Catalogue/sélection | MovementCatalogueBuilder, NavigationConfigurationBuilder | NavigationProfile.Builder.movements | Capture native disponible ; vocabulaire de famille à composer |
| Routing/réparation | NavigationProfile et registres/NavigationBuilder | routing/repair et sessions | Sous-chaîne native bornée qualifiée ; façade C/Java à raccorder |
| Smoothing | SmoothingSettings.chain et SmoothingRegistry | PlanSmoothing.Settings | Sous-chaîne native then qualifiée ; façade C/Java à raccorder |
| Steering/gardes | SteeringRecipeBuilder, SteeringGuardBuilder, Composition et sélecteur | SteeringRecipe, SteeringGuard, SteeringPhase | Choix fixe C++/C/Java qualifié ; chaînage possédé global et gardes durables restant |
| Réalisation/évitement | MovementExecution/PathFollowing/AvoidancePhase | ouvertures/continuations/reçus | Préférence distincte de faisabilité |
| Monde/but/reprise | builders/sessions/régions | quatre chaînes rgn/dsl et services régionaux | Chaîne générale encore absente |

### Action courante — P33 : façade Java des sous-chaînes natives

Contexte : le [transport de composition C](docs/architecture.md#native-profile-composition-transport)
expose maintenant le constructeur C++ et ses sélections routing/réparation/smoothing,
avec capture/setup bornés, leurs compteurs et les issues mouvement. Ses [preuves ciblées](docs/build.md#native-profile-composition-transport)
couvrent C/FFM et la compatibilité des consommateurs Java existants. Une génération
FFM et un downcall ne constituent PAS la façade fluide Java complète demandée.

Le périmètre de T172 reste corps/mouvements/domaines, routing/réparation, smoothing,
steering/gardes, évitement/reprise, quotas et agent/monde/but ; le C++ demeure la
source de chaque contrat. Les limites des registries/contrôles avancés du binding
restent à suivre, sans les remplacer par une implémentation Java des calculs.

Prochaine réalisation :
1. Lire NavigationProfile.Builder, NativeNavigationProfile, les codecs des familles
   et les propriétaires de recettes. Définir les sous-chaînes Java par famille à
   partir de Routing/Smoothing natifs et de rgnNavigationProfileCompose.
   Garder commun/profil/requête, les trois révisions et absence/zéro explicites ; pas de commun inventé
   depuis un choix de profil pour satisfaire les champs obligatoires.
2. Instruire ownership et acquisition : données Java immuables, clés/passes copiées
   sous limites explicites, fermeture des recettes/arènes, snapshots partagés et
   thread/réentrance. Les setters actuels demandent une recette ouverte jusqu'au
   terminal ; ne pas prétendre une capture durable équivalente au C++ sans la
   réaliser. Comparer partage natif/DTO possédé/pin borné avant de choisir.
3. Exposer tous les quotas/diagnostics du nouveau transport par des types publics.
   Garder wire/VM, capture/setup PMR, tables et publication standard distincts.
   Réutiliser les codecs/owners ; aucune configuration ou validation de navigation
   parallèle. Les algorithmes restent dans leurs familles natives.
4. Auditer les appels existants, DSL de domaines, bancs et paquets avant migration
   et retrait des chemins remplacés. Les anciennes entrées encore utilisées ne
   sont pas du dead code ; ne pas supprimer une possibilité sans ses consommateurs.
5. Documenter avant code la décision, ses alternatives/limites et trois sources
   primaires indépendantes pertinentes. Puis déclarer trois à cinq catégories de
   tests ciblés, natif et Java direct/paquet : valeurs/ordre/couches, propriété,
   permissions/versions, ressources/refus atomiques et effets Ground/Volume.

Première action : cartographier le vocabulaire fluent Java et la détention réelle
des recettes/entrées vers les contrats C++ et le nouveau descriptor C. Continuer
sans revue d'architecture répétée dans le produit autorisé. Préserver les documents
utilisateur et intégrations, réutiliser arbres/caches, documenter dans les owners,
commit/push segmentés. L'objectif global reste actif et remaining reste 17/22
tant que ses obligations ouvertes ne sont pas prouvées.

### P33 — décision de façade instruite avant code

Réutiliser le builder et le propriétaire de profil existants. Une nouvelle
fabrique profile(ProfileComposition.Settings) fournit révisions, SetupLimits,
CaptureLimits, StagingLimits et plafond wire AVANT acquisition. Les setters
existants restent le commun ; routing()/smoothing(parameters) sont des proxies
de profil, end() revient au même parent. Les contrats de famille résident dans
navigation/search et motion/smoothing ; les implémentations sous internal/runtime,
les codecs sous internal/transport. Pas de calcul de navigation en Java.

Extraire le builder imbriqué de NativeNavigationProfile dans sa propre classe
interne, sans nouveau moteur ou protocole de résolution. Le mode historique
conserve ses consommateurs et sa résolution réutilisable. Le mode composé est
confiné, AutoCloseable, scellé au premier terminal ou à une faute de setup ;
resolve(catalogueRevision) reprend les révisions/grants fournis initialement.
L'ancien terminal ne peut pas substituer d'autres révisions/grants dans ce mode.
Une faute/requête réentrante ferme la composition ; close libère son acquisition.

Acquérir une recette par copie partagée native indépendante lors de configuration,
avant de publier le nouvel état et retirer la précédente. Ajouter l'export C
minimal rgnSteeringRecipeShare, qui copie le SteeringRecipe C++ immuable : O(1)
hors allocateur/refcount, un handle fixe, aucune nouvelle clé/table/autorité.
Pas de pin conservé sur l'objet utilisateur ; celui-ci peut être fermé après le
setter. Le builder détient au plus un handle capturé, libéré après résolution,
faute ou close. Le payload est existant et partagé ; contrôle standard/VM exclu
des quotas spécialisés, comme pour les autres handles. Pas de GC comme contrat
de fermeture. Une recette étrangère ou déjà fermée ne devient pas une capacité.

Écarter la reconstruction à partir de axes() : cette inspection survit à close,
mais n'est pas une acquisition native et dupliquerait le payload/validation.
Écarter le pin persistant qui empêcherait close sur l'objet utilisateur. Écarter
un handle C mutable de builder : les données Java détenues et l'appel terminal
synchrone suffisent. Les profils publiés restent des propriétaires indépendants.

Les chaînes acceptent clés String extensibles ET enums intégrés déjà publics.
Un export C de lecture rgnNavigationBuiltinKey renvoie les clés des catalogues
C++ pour les familles statique/incrémentale/smoothing ; ne pas recopier leurs
identifiants en constantes Java. Les enums sont stockés jusqu'au terminal,
sans requérir un chargement natif pendant un setup purement en données. Les
String sont immuables, les listes sont capturées sous plafonds avant croissance ;
les clés littérales comptent en UTF-8 avec le même validateur wire. Les passes
gardent ordre/doublons. Les plafonds VM logiques et les plafonds PMR natifs restent
distincts : les enums n'ajoutent pas de caractères JVM et toutes les clés natives
restent comptées/validées au terminal C++.

Employer un SegmentAllocator borné commun pour TOUS les buffers wire du mode
composé ; les sous-codecs conservent aussi leurs propres plafonds. Généraliser
les paramètres Arena en SegmentAllocator uniquement pour l'encodage sans callback.
Le lifetime des callbacks continue à utiliser Arena. Les grants natifs couvrent
la création C ; coûts de capture/encodage JVM explicitement séparés. Aucune
publication de profil ou commande pendant les appels fluent. Exposer rapports
de capture/setup/tables et cause mouvement, succès ou refus natif, sans annoncer
une mesure RSS globale. Étendre PlanningException sans perdre ses rapports existants.

Trois travaux primaires indépendants revérifiés :

- [WG21 shared_ptr](https://eel.is/c++draft/util.smartptr.shared) : copies et
  dernier propriétaire ; motive le partage natif plutôt que la reconstruction.
  Ne rend pas les modèles, ressources et callbacks arbitrairement thread-safe.
- [Oracle Java 25 Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
  portées et confinement des segments. L'arène wire est locale au terminal,
  pas le propriétaire d'un snapshot publié ; la fermeture des handles reste explicite.
- [David Abrahams, Exception-Safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  acquisition avant publication et invariants sous faute. Les crédits ne sont
  pas remboursés, une composition fermée n'est pas réessayée implicitement.

Ces sources cadrent durée de vie et publication, pas une syntaxe DSL imposée.
Qualifier cinq catégories : ordre/couches et données, acquisition/fermetures/
threads, permissions/versions, quotas/refus/erreurs/réentrance, réalisation
Ground/Volume et demandes sous le même propriétaire. Portée avant tests dans
tools/test/DEVELOPMENT.md ; ABI additive sans nouveau layout, génération FFM
et régressions directes seulement. T172 et ses autres chaînes restent ouvertes.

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
