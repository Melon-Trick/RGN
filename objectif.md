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
le transport des programmes conditionnels et les autres sous-chaînes restent à réaliser.

Cartographie de composition à poursuivre (les services réels et limites
restent ceux des documents propriétaires, pas une nouvelle architecture) :

| Chaînage | Propriétaire C++ | Java actuel | Écart |
| --- | --- | --- | --- |
| Catalogue/sélection | MovementCatalogueBuilder, NavigationConfigurationBuilder | NavigationProfile.Builder.movements | Capture native disponible ; vocabulaire de famille à composer |
| Routing/réparation | NavigationProfile et registres/NavigationBuilder | ProfileRouting et sessions | Sous-chaîne native et façade ciblée C/Java qualifiées ; composition générale restante |
| Smoothing | SmoothingSettings.chain et SmoothingRegistry | Parameters/ProfileSmoothing et Settings | Sous-chaîne native then et façade ciblée C/Java qualifiées |
| Steering/gardes | NavigationProfileBuilder::Steering, SteeringRecipeBuilder, SteeringGuardBuilder et sélecteur | ProfileSteering, SteeringRecipe, SteeringGuard, SteeringPhase | Trois blocs natifs/C/Java et programme imposé par profil natif qualifiés ; programme C/Java restant |
| Réalisation/évitement | MovementExecution/PathFollowing/AvoidancePhase | ouvertures/continuations/reçus | Préférence distincte de faisabilité |
| Monde/but/reprise | builders/sessions/régions | quatre chaînes rgn/dsl et services régionaux | Chaîne générale encore absente |

### Action courante — P35c : exposer le programme natif en C/Java

Contexte U06/U19/U25 : le [programme possédé](docs/kernel.md#owned-steering-program)
et son [choix typé imposé par le profil natif](docs/kernel.md#profile-steering-program)
sont qualifiés dans leurs périmètres. Les décisions/alternatives/sources sont dans
[architecture](docs/architecture.md#profile-steering-program) et les preuves/coûts
[build](docs/build.md#profile-steering-program). La configuration native possède
steeringChoice (recette ou programme), sa permission et son origine ; les mêmes
méthodes de préférence/ouverture/continuation sélectionnent la branche. Le wire
ABI 5 et Java ne représentent encore que la recette fixe. Le backlog reste 17/22.

Écart réel : Java possède déjà des expressions de gardes, des owners de recettes et des conditions
ad hoc, mais ne peut pas construire/partager le programme immuable natif ni le
choisir dans son profil et lui fournir une observation fraîche par branche.
Ne pas déplacer le sélecteur dans Java, ni masquer l'absence du contrat par une
chaîne d'appels indépendants ou un fallback vers une composition libre.

Prochaine réalisation :
1. Auditer owners C/Java des gardes/recettes, clone/fermeture/threads, convertisseurs
   de sections/profils et entrées de steering/phase/continuation. Tracer chaque
   morceau au contrat natif, aux quotas et aux paramètres physiques existants.
2. Instruire les types/handles et fonctions additifs nécessaires, avec alternatives,
   limites et trois sources primaires indépendantes avant code. Conserver les
   layouts ABI 5 existants ou versionner explicitement un vrai changement ; ne
   détourner ni champs réservés ni clés d'algorithme. Réutiliser convertisseurs,
   pins, captures et propriétaire physique ; pas d'export par preset ou framework.
3. Résoudre explicitement la conversion des observations inactives : le natif ne
   lit/valide que la branche choisie. Décoder entièrement toutes les branches
   imposerait des données inutilisées ; sélectionner dans le transport puis
   resélectionner dans le kernel doublerait travail/protocole. Comparer les
   mécanismes d'acquisition typés dans le contrat C++ commun avant sa façade,
   sans rendre un index fourni par l'appelant capable de contourner le profil.
4. Définir ownership du programme/acquisitions immédiates, sources fermables,
   sharing borné et ressources upstream, réentrance, erreurs/branche/statistiques,
   permissions/origines et révisions. Toute observation reste fraîche et bornée ;
   aucun grant renouvelé, retry physique ou autorité d'exécution parallèle.
5. Exposer le même contrôle dans Java par les familles/chaînes existantes,
   package-qualified types dans les imports uniquement. Gardes/calculs/choix
   restent natifs. Garder les capacités non implémentées explicitement refusées.
6. Déclarer cinq catégories ciblées : valeurs/ordre/couches ; conditions et données
   manquantes/inactives ; propriété/fermetures/temporaires ; quotas/refus/réentrance/
   threads ; effets et continuation Ground/Volume. Vérifier C++ si le contrat
   d'acquisition change, puis C/FFM et Java direct/paquet Windows/Linux ; reconstruire
   seulement les consommateurs réellement affectés, sans nouveau SDK/campagne.

Première action : lire les entrées C de gardes/recettes et decodePhaseComposition,
puis comparer leur acquisition des données avec SteeringProgram::bind et le
chemin canonique du profil. Documenter le plus petit raccord qui conserve une
seule décision native et les règles des branches inactives avant de coder.

Le périmètre T172 reste corps/mouvements/domaines, recherche/réparation,
smoothing, steering/gardes, évitement/reprise, limites et agent/monde/but. Après
chaque unité, archiver contexte/décisions/preuves dans docs/, mettre à jour les
seules preuves acquises, commit/push segmentés puis remplacer ce bloc. Aucune
case globale ne se ferme sur ce lot. Préserver steering utilisateur, intégrations,
licences et FlameGraph ; réutiliser arbres/caches/paquets. L'objectif reste actif.

### Critères de fin et suite de T172

#### Décision P35c1 — acquisition native de la branche choisie

Audit source du 10 novembre : SteeringGuard Java est un arbre immuable de données,
pas un handle de SteeringGuards natif. Le C reçoit des tableaux empruntés et
decodePhaseComposition sélectionne puis décode une seule composition. Ce chemin
ad hoc ne peut pas imposer le programme détenu par le profil sans refaire sa
sélection. SteeringProgram::bind doit donc accepter une acquisition typée avant
le contrat C/Java ; aucun programme distant n'est annoncé par ce prérequis.

Décision : ajouter SteeringObservationSource, contrat C++ de rôle, et
SteeringProgramQuery (nombre de choix + référence au source). Cette dernière
devient une troisième entrée fraîche de SteeringRequest, sans toucher au choix
immutable du profil ni aux layouts C. Après validation/cardinalité et sélection
canoniques, le kernel appelle acquire(index, recette choisie, grant) exactement
une fois. Le source acquiert les données et utilise SteeringRecipe::bind ; il
retourne un snapshot possédé, pas une vue pointant sur son stack. Le programme
vérifie l'identité du payload de recette du binding choisi en O(1), avant toute
préférence/admission. Un binding étranger, déplacé ou de forme/statut incohérent
est refusé, même si ses clés ressemblent à celles du profil. Aucun index externe
ne choisit une branche, aucun fallback après refus, aucune resélection cachée.

Le programme retient localement son payload pendant l'appel : les owners sources
peuvent être retirés pendant l'acquisition sans invalider les clés/conditions.
Le source et ses upstreams restent sous la responsabilité de l'appelant, vivants
pendant l'appel. Appels sérialisés par source/grant, ou sources/grants distincts
avec synchronisation upstream adaptée. Pas de busy flag global sur le programme
immutable ; les propriétaires de navigation/exécution conservent leurs gardes
de réentrance et leur autorité. Un source ne réentre pas son propre acquire ;
la frontière ne rend pas un callback arbitraire intrinsèquement borné.

Une unité de travail réserve le dispatch avant callback ; conversion/liaison
consomment le même grant. Le rapport de travail du source n'est pas une preuve :
le kernel rapporte la différence réelle et contrôle l'exhaustion latched, même
si ignorée. bad_alloc devient allocationFailure, autres exceptions callbackFailure,
sous priorité de l'épuisement réel. Ordre/forme/identity contrôlés avant succès.
Tous refus après choix gardent l'index ; aucune donnée d'une branche inactive
n'est demandée. Fraîcheur, physique et capacités restent vérifiées ensuite par
les mêmes services ; un binding ne renouvelle jamais ses observations.

Pour N nœuds et K caractères de clés lus, travail propre O(N + K), mémoire
temporaire O(1), sans allocation du dispatch et sans table de C snapshots. Coût
du source/conversion et refcounts exclus de cette complexité, mais son travail
doit être débité et sa mémoire bornée par son propre propriétaire. L'entrée par
table reste disponible avec le même sélecteur/chemin, sans callback supplémentaire.

Alternatives : décoder C branches gaspillerait travail/mémoire et imposerait les
observations inactives ; sélectionner au transport puis au kernel doublerait le
travail ; un index/certificat externe ajouterait un protocole de confiance ; une
fonction retournant une composition empruntée pourrait retourner des pointeurs
vers ses temporaires ; un framework/AST supplémentaire est inutile. Le source
typé est une acquisition de données, pas une stratégie de décision hôte.

Sources primaires indépendantes revérifiées avant code le 10 novembre :
- [WG21 N4861, fonctions virtuelles](https://timsong-cpp.github.io/cppwp/n4861/class.virtual) :
  substitution d'un rôle ; les durées de vie et budgets restent notre contrat.
- [Stroustrup/Sutter, I.4 et F.53](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  interfaces typées et absence d'emprunts échappant à leur durée de vie.
- [Abrahams, exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  invariants/callbacks et refus atomiques, sans rembourser des crédits.
- [Oracle 25, Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  downcalls/upcalls et ABI ; motive l'acquisition native unique sans prouver notre
  futur transport. Celui-ci devra préserver scopes/pins et refus des exceptions.

Qualification P35c1 avant transport : cinq catégories ciblées acquisition/order,
validité/capacités, ownership/temporaires, quotas/erreurs/réentrance, physique
Ground/Volume/continuation via le même profil. Rebuild des consommateurs C++ du
type d'entrée natif, ABI C inchangée, régressions natives et C/Java directement
concernées ; aucun programme Java ou campagne Studio/Paper déduit de ce lot.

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
