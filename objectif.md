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
- [Dernière unité : sessions](docs/build.md#java-session-ownership) :
  trois contrats sans FFM, onze valeurs communes, mêmes trois objets internes,
  arènes/grants/reçus et autorité conservés ; dix-huit tâches ciblées par OS et
  adaptateurs Minecraft hors serveur. Aucune qualification Studio/Paper nouvelle.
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

### Action courante — P28 : providers et flux d'ouverture

Contexte : treize fichiers Java restent directement sous rgn. GroundPlanner,
VolumePlanner, MixedPlanner, GroundProfileHandle et MixedProfileWire forment
le prochain ensemble cohérent ; les régions et DestinationField viennent
ensuite. Les sessions ont maintenant leurs contrats et factories internes ;
leurs anciens accès package-private n'imposent plus de contrat public raw.

### Décisions P28 retenues avant code

Le relevé constate que les trois planners sont des façades stateless. Le profil
Ground spécialisé est encore utilisé par GroundProfile/GroundNavigation et leurs
fixtures ; le profil commun ne le remplace pas sans différence de configuration/
quotas. Le conserver pendant ce rangement, sans créer de service fictif ou
retirer une capacité sur son nom.

1. GroundPlanner, VolumePlanner et MixedPlanner deviennent des contrats
   d'ouverture sous navigation/ground, volume et mixed. load(Path) utilise
   NativeLibrary et une seule implémentation Native*Planner sous
   internal/runtime/planning, sans objet façade supplémentaire par appel.
   Les signatures d'instance et SessionInput Volume sont conservées.
   Les terminaux typed openResolvedProfile/Session P23 ne servent que le
   propriétaire de profil commun et ses tests : ils restent dans les
   implémentations internes ; pas de wrapper statique dans les contrats.
2. GroundProfileHandle devient un contrat avec NamedMove/SetupLimits et ses
   méthodes existantes sous navigation/ground. NativeGroundProfileHandle sous
   internal/runtime/profile conserve l'unique handle/état/résolveur, le compteur
   setup consultable après close et les copies natives du plan. Aucun nouvel
   owner, accès raw public supporté ou map.
3. Le profil Ground manque de pin pendant l'encodage Java avant l'appel C.
   Une liste peut fermer le handle puis interrompre l'encodage ; la garde
   native ne couvre pas cette portion. Écrire un reproducer sûr qui lève avant
   tout appel C après tentative de close, sans utiliser un pointeur libéré.
   Puis protéger tout open, depuis avant la lecture des listes jusqu'au retour
   natif : flag par owner, close/open réentrants refusés REENTRANT/work zéro,
   restitution en finally sur résultat/erreur/exception ; thread vérifié d'abord.
   Aucun reset/grant neuf, pas de GroundProfileAccess ou objet par opération.
4. MixedWire sous internal/transport/mixed reprend host/frame/port/input du
   planner ; partager l'encodage Volume commun aux requêtes directes et profils
   par une routine de champs, sans nouveau DTO/interface public. MixedProfileWire
   devient un codec pur dans cette même famille. Ses deux ouvertures réelles
   sont intégrées aux deux terminaux existants de NativeMixedPlanner, sous le
   même ProfileAccess.Borrow, en réutilisant les factories NativeSession.
   Ne pas laisser de logique d'ouverture de ressource dans Wire.

Conserver unités/frames, validations, champs/ordre, absence/zéro, capacités,
statuts, fautes de callbacks, C/ABI 4, coûts et quotas. Les arènes et l'unique
autorité observée ne changent pas. Copies natives retenues après fermeture des
profils. Internal reste conventionnel en classpath, sans JPMS ; recompilation
requise, anciens types/registrations supprimés sans alias. Pas de gain CPU/RSS
annoncé : mêmes calculs/parcours/buffers, un booléen retenu par profil spécialisé
et O(1) gestion de pin hors opérations bornées existantes, sans allocation par
ouverture. Les algorithmes restent natifs, aucun C++/ABI à modifier.

Alternatives : conserver façades concrètes à la racine, supprimer immédiatement
le profil spécialisé sans parité, wrappers par overload, exposer ses pointeurs,
remplacer le pin par une map/bus/owner ou fusionner transport et ouverture.
Les contrats et mêmes implémentations évitent ces écarts. Revoir la suppression
du spécialisé seulement après preuve de remplacement complet ; ce lot ne
prétend pas terminer le chaînage ou unifier tous les profils natifs.

Trois sources primaires indépendantes revérifiées :
- [JLS 25 interfaces](https://docs.oracle.com/javase/specs/jls/se25/html/jls-9.html) :
  contrats de rôle, héritage et sélection d'implémentation sans état parallèle.
  [Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
  contrôle confinement/temps de vie des segments, pas la destruction d'un
  objet C opaque ; même organisme, non compté indépendamment.
- [Core Guidelines R.1/I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii) :
  contrats typés, propriétaire et libération par portée.
- [SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management) :
  propriété/emprunts et références pendantes ; sans adopter JNI/finalizers.
Ces références soutiennent les frontières et durées de vie, pas nos noms,
quotas ou une nouvelle garantie physique.

### Qualification P28

Avant migration : exécuter uniquement GroundJava pour constater le nouveau
reproducer sûr (aucun appel natif avec un pointeur libéré). Après correction
et migration : vingt tâches ciblées/OS, BindingRuntimeJava/Package,
GroundJava, VolumeJava, MixedJava, GroundSessionJava, RegionalRouteJava,
DestinationFieldJava, GroupJava, ProfileOwnerJava/Package,
ProfileRequestJava/Package, SectionRequestJava/Package,
FollowingOwnersJava/Package, GroundParityJava, VolumeParityJava, MixedParityJava.
Cinq catégories API/valeurs, thread/propriété/réentrance, ressources/erreurs,
conversions/frames et réalisation/composition/réparation. Vérifier pin pendant
listes et callbacks, exception qui restaure, parent fermé et plan vivant ;
comparer corps/codecs, registres/consommateurs, anciens JAR absents et API sans
FFM. Minecraft touché : client/contract/adapters hors serveur sur les deux OS.
Réutiliser arbres/probes/paquets ; pas de rebuild natif ou campagne Studio.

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
