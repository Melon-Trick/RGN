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

### Action courante — P33 : transport du chaînage C++ et façade Java

Contexte : le [builder natif routing/smoothing](docs/kernel.md#native-profile-subchains)
accepte maintenant les [sections de profil capturées](docs/architecture.md#captured-profile-completion)
de même révision, complétées par blocs disjoints. La [qualification native](docs/build.md#captured-profile-completion)
couvre les douze sections, cinq catégories et leurs consommateurs Ground/Volume.
Le transport actuel résout encore common/profile puis utilise configuration/repair
du builder historique ; le nouveau vocabulaire n'est pas exposé en C/Java.

U25 exige que le C++ reste la source du DSL. Poursuivre T172 entier, sans limiter
le but aux deux familles déjà composées. Les chaînes monde/but, corps/mouvements,
steering/gardes/évitement/reprise restent dans le périmètre global.

Prochaine réalisation :
1. Lire les entrées C, layouts/exports, génération FFM, fixtures ABI et owners Java
   avant de choisir le contrat de transport. Réutiliser le décodage de sections
   et le constructeur natif ; aucun merge ni validation de navigation en Java.
2. Exposer des quotas setup/capture/composition explicites, en plus des plafonds
   de tables et du grant public. Distinguer capture, staging, publication standard
   et wire ; pas de limite comportementale cachée ou quota seulement déclaratif.
   Documenter le contrat et au moins trois sources pertinentes avant code.
3. Capturer sous les bons propriétaires. PMR temporaire détruit après ses derniers
   owners ; profils publiés indépendants des arènes, proxies et grants de setup.
   Préserver pins, thread, réentrance, permissions, origines, révisions et toutes
   les sections. Une collision de blocs dans le même profil est un refus explicite.
4. Raccorder les façades par famille aux vrais services natifs, laisser le contrôle
   avancé accessible en direct. Auditer et retirer les chemins effectivement
   remplacés avec builds/CI/tests ; aucun appel obsolète laissé dans un launcher.
5. Déclarer les tests ciblés avant implémentation : valeurs/ordre/couches,
   propriété/fermetures, permissions/versions, ressources/refus atomiques,
   réalisation Ground/Volume en direct et paquet. Rebuild/génération des seuls
   consommateurs concernés par le contrat/layout modifié, pas de campagne globale.

Les trois sources de cadrage, alternatives et limites du complément précédent
sont archivées dans docs/architecture.md#captured-profile-completion. Elles ne
remplacent pas l'étude du prochain contrat C/Java. La façade complète reste
non qualifiée. Proxies natifs empruntés au parent nommé ; setup et build ne sont
pas des autorisations physiques. Publication standard et blocs hérités restent
hors des compteurs PMR spécialisés.

Première action : cartographier les layouts/entrées C et les arènes/pins Java,
puis définir l'exposition explicite des limites et sous-chaînes du builder natif.
Préserver les documents utilisateur, réutiliser arbres/caches, documenter les
résultats dans les propriétaires et commit/push par unités cohérentes. Objectif
global actif et backlog 17/22 tant que les obligations ouvertes ne sont pas prouvées.

### P33 — décision du transport avant implémentation

Premier raccord : ajouter rgnNavigationProfileCompose, appel C synchrone vers le
constructeur composé existant. Il réutilise les entrées catalogue/options/sections
et la publication de profils ; pas d'owner C mutable supplémentaire. Les fonctions
existantes restent utilisées par leurs consommateurs et ne sont pas du code mort.
Le nouveau descriptor distingue recherche (clé + limites), réparation (clé,
ressources, révision) et smoothing (paramètres fixes + clés ordonnées). Absence
hérite ; une sélection vide ou une collision dans la couche profil est refusée.
Les clés extensibles restent des bytes explicites, jamais un enum de stratégies.
Les déclarations communes et les sections capturées ne sont pas fusionnées dans C.

Publier séparément les plafonds NavigationCaptureLimits et
NavigationCompositionLimits, plus la longueur maximale de clé de résolution.
input.work couvre conversion/capture/setup/résolution ; input.inputBytes borne
le stockage temporaire C, capture et composition ensemble via son QuotaResource.
Les quotas internes de capture/setup partagent cet upstream local ; tous leurs
owners sont détruits avant son retour. Les snapshots/tables utilisent l'upstream
durable existant et ne retiennent ni scratch, pointeur C, grant ou builder. Les
recettes empruntées restent protégées par leurs owners existants pendant l'appel.
Les statistiques distinguent conversion agrégée, capture, composition et tables ;
les capacités standard de publication et métadonnées durables ne deviennent pas
une promesse RSS. Aucun plafond implicite dérivé de la taille d'une fixture.

Le smoothing réutilise son record de paramètres. Dans cette entrée, strategies
et strategyCount doivent être nuls ; les clés viennent de la sélection ordonnée.
maximumConfigurationBytes borne les records de clés wire et leurs bytes avant
parcours ; les paramètres gradient/natural gardent le même décodage partagé.
Pas de fausse passe pour contourner la validation existante. options.repair et
la réparation de composition sont exclusifs ; une réparation commune est traduite
par la même sous-chaîne native. La permission interne de dérivation ne donne pas
de permission externe de requête.

API additive : conserver les layouts/entrées ABI 5 existants ; nouveaux records
et nouvelle fonction, sans les insérer dans un struct existant. Une ancienne
bibliothèque ABI 5 ne promet pas ce nouveau symbole ; pas de fallback silencieux.
Ajouter l'entrée au filtre jextract et vérifier sa génération et ses layouts.
La façade Java restera à raccorder après cette unité C ; ne pas la déclarer
qualifiée par une génération FFM seule.

Alternatives : un handle de builder C ajouterait destruction, état partiel et
pins persistants sans besoin pour ce setup data-only ; fusionner les sections
dans Java/C créerait une deuxième sémantique ; modifier les layouts existants
forcerait une rupture de tous leurs consommateurs ; limiter les clés aux enums
existants perdrait le contrat extensible natif. L'appel synchrone reste O(C+S+K+P)
de conversion pour C mouvements, S sélections, K caractères et P passes, auxquels
s'ajoutent les coûts déjà chargés par les builders ; pas d'optimisation CPU annoncée.

Sources primaires indépendantes revérifiées :

- [C++ Core Guidelines I.26 et I.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i26-if-you-want-a-cross-compiler-abi-use-a-c-style-subset) :
  frontière C explicite, sans conteneur STL ni exception exportée. Ne prescrit
  pas notre version ABI ou nos unités de quota.
- [Oracle Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
  et [Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
  layouts natifs, portées, confinement et responsabilité des pointeurs étrangers.
  Motive l'appel borné à l'arène et les layouts générés ; deux pages d'un même
  travail, pas deux sources indépendantes.
- [David Abrahams, Exception-Safety in Generic Components](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  invariants et publication tout-ou-rien en cas de faute. Le grant consommé n'est
  pas remboursé ; aucune dépendance Boost ajoutée.
- [WG21 memory_resource](https://eel.is/c++draft/mem.res) :
  contrat de ressource et durée de vie de l'allocateur utilisé par les conteneurs.
  Le quota et la distinction scratch/durable restent notre responsabilité.

Qualification déclarée : étendre les cinq catégories C section-request existantes
avec composition/ordre, collisions/permissions, ressources, fermeture/threads,
réalisation physique. Régressions profils/sections/mouvements et parités directes
Ground/Volume/mixte concernées. Garder les 29 contrôles natifs comme preuve du
contrat source, sans les relancer si le kernel ne change pas. Rebuild C et
génération FFM Windows/Linux, vérification des nouveaux layouts ; aucune campagne
Studio/Paper, aucune qualification de la future façade Java par ce seul lot.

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
