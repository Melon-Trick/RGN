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
la parité C/Java complète des programmes conditionnels et les autres sous-chaînes restent à réaliser.

Cartographie de composition à poursuivre (les services réels et limites
restent ceux des documents propriétaires, pas une nouvelle architecture) :

| Chaînage | Propriétaire C++ | Java actuel | Écart |
| --- | --- | --- | --- |
| Catalogue/sélection | MovementCatalogueBuilder, NavigationConfigurationBuilder | NavigationProfile.Builder.movements | Capture native disponible ; vocabulaire de famille à composer |
| Routing/réparation | NavigationProfile et registres/NavigationBuilder | ProfileRouting et sessions | Sous-chaîne native et façade ciblée C/Java qualifiées ; composition générale restante |
| Smoothing | SmoothingSettings.chain et SmoothingRegistry | Parameters/ProfileSmoothing et Settings | Sous-chaîne native then et façade ciblée C/Java qualifiées |
| Steering/gardes | NavigationProfileBuilder::Steering, SteeringRecipeBuilder, SteeringGuardBuilder et sélecteur | ProfileSteering, SteeringRecipe, SteeringGuard, SteeringPhase | Trois blocs natifs/C/Java et transport C du programme qualifiés ; owner/préférence Java disponibles, raccord couches/chaînes/physique Java restant |
| Réalisation/évitement | MovementExecution/PathFollowing/AvoidancePhase | ouvertures/continuations/reçus | Préférence distincte de faisabilité |
| Monde/but/reprise | builders/sessions/régions | quatre chaînes rgn/dsl et services régionaux | Chaîne générale encore absente |

### Action courante — P35c2d2 : choix entier dans les profils et chaînes Java

Contexte U04/U06/U19/U25 : le programme est défini et possédé en C++, imposé
par le profil natif, puis exposé par son transport C complet. Son
[owner/préférence Java](docs/kernel.md#java-steering-program-owner) est disponible ;
[décisions et alternatives](docs/architecture.md#java-steering-program-owner),
[preuves ciblées Windows/Linux](docs/build.md#java-steering-program-owner) sont
archivées. Il ne s'agit pas encore du raccord aux profils ou phases Java.

P35c2d entier reste owner/couches/chaînes/préférence/préparation/continuation
Ground/Volume. Ne pas le réduire à l'unité propriétaire déjà archivée. Le grand
DSL reste fondé sur les contrats C++ ; un opérateur sémantique absent du natif
doit d'abord y être défini, sans nouveau résolveur ou algorithme Java. L'objectif
Codex demeure actif ; les cinq obligations globales restent ouvertes (17/22).

Résultat de cette unité : les mêmes common/profile capturé/sous-chaîne/request
Java détiennent et résolvent le choix entier SteeringChoice natif (recette OU
programme), avec leurs permissions/provenances/révisions et snapshots de réparation.
Les handles sources peuvent fermer après capture ; aucune branche n'est aplatie
ou traitée comme une recette fixe. La réalisation physique Java reste l'unité
suivante de P35c2d, avec l'unique SteeringPhase/MovementExecution existant.

Audit courant à approfondir dans les sources avant modification :
- ProfileSteering n'expose que recipe/avoidance/end. NavigationSections stocke
  Optional<SteeringRecipe> et son inspection Optional<SteeringRecipe.Axes>.
  Il faut représenter le choix entier du contrat C++, pas ajouter des champs
  indépendants autorisant simultanément recette et programme.
- NativeNavigationProfile/NativeProfileBuilder possèdent capture/résolution/pins
  et arènes. NavigationSectionsWire et ProfileCompositionWire sélectionnent
  encore les exports fixes. Le transport C possède déjà ComposeSteering,
  ResolveSectionsWithChoice et InspectSectionsWithChoice ; l'ancien InspectSections
  refuse explicitement un programme au lieu de l'oublier.
- NavigationSectionReportWire possède un ReportBudget et copie déjà les clés et
  autres payloads sous maximumReportBytes. L'inspection de programme doit borner
  choix/nœuds/profondeur/clés/travail et reprendre un vrai handle retourné possédé.
  Ne pas reconstruire les recettes à partir de leurs clés ni imiter la résolution
  native en choisissant une entrée Java d'après ses origines.
- NativeSteeringProgram détient déjà Snapshot, Report, Borrow et Share ; les
  snapshots gardes/axes ne sont pas des capacités physiques. Revoir le mécanisme
  d'adoption/inspection nécessaire aux handles venant du profil : source de
  vérité native et coût de copie explicites, sans exposer de pointeurs publics.

Décisions à instruire et documenter avec alternatives/limites avant code :
1. Représentation Java typée du variant natif et de son inspection ; migration
   cohérente des sections/profils/sous-chaînes/consommateurs. Identifier les chemins
   remplacés et retirer leurs registrations obsolètes avec eux, sans compatibilité
   silencieuse ou protocole de choix parallèle.
2. Capture immédiate, Borrow jusqu'au retour incluant callbacks, adoption des
   handles d'inspection et retrait atomique après échec. Éviter Cleaner/thread GC,
   handles empruntés fermés, snapshots Java supposés représenter une résolution
   non inspectée ou perte d'owner sur quota/refus.
3. Garder le seul résolveur C++ : remplacement entier, permissions natives,
   common/profile/request et révisions de réparation. Zéro et absence distincts ;
   coût/ressources publics, aucun grant renouvelé ou retry implicite.
4. Étendre les rapports bornés de famille pour les deux alternatives. Comparer
   inspection directe native et partage de snapshots déjà prouvés, avec plafonds
   de payload/VM/wire explicites. Ne pas attribuer au profil une source de données
   fraîche, un agent, un monde ou une autorité d'exécution.

Sources de ce raccord à confronter aux contrats actuels :
- [Oracle 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  durée de vie des scopes/adresses et exceptions d'upcall contenues.
- [Stroustrup/Sutter I.4 et ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  alternatives typées, ownership explicite et capacités non empruntées.
- [Abrahams, exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  publication atomique et retrait des ressources sans remboursement de travail.
Le variant et le résolveur sont déjà des décisions natives approuvées ; ces
sources guident leur exposition, pas une seconde architecture Java. Rechercher
et consigner toute autre décision nécessaire avant sa réalisation, sans nouvelle
validation d'architecture demandée à l'utilisateur.

Prochaine action concrète : lire les owners/codecs/tests des profils/sections et
le contrat d'inspection C complet ; définir la représentation et ses budgets dans
ce fichier, puis déclarer cinq catégories ciblées avant tests dans
tools/test/DEVELOPMENT.md : layers/order, permissions/revisions, ownership,
resources et consumers. Réutiliser arbres/packages/FFM, tester Java direct ET
paquet Windows/Linux et les seules régressions directement affectées. Pas de
campagne globale native/Studio/Paper ou de SDK neuf.

Après validation : archiver contexte/décisions/preuves dans docs/, actualiser
seulement les écarts prouvés, commit/push segmentés et remplacer ce bloc par
le raccord physique Java du même programme. Ce raccord doit utiliser les exports
C existants : source choisi par le kernel, réponses physiques fixes, diagnostics
avant epoch, même autorité/frontier/grant/permis récent et Stop/reçu explicites.
Il ne faut pas de méthodes physiques factices pour compléter une interface.

#### Décision de réalisation — variant, inspection et terminal configuré

SteeringChoice est l'alternative fermée de famille C++ : les interfaces existantes
SteeringRecipe et SteeringProgram en sont les deux branches Java non sealed.
Aucun wrapper propriétaire supplémentaire ; les implémentations étrangères
restent incapables de fabriquer un handle natif. NavigationSections contient
Optional<SteeringChoice>, son rapport une inspection typée Recipe/Program de
valeurs. Le bit Java STEERING_CHOICE garde son code ABI historique ; migrer les
consommateurs au nouveau champ sans un accessor qui oublierait les programmes.
Les setters recipe/program restent les noms explicites des deux alternatives.

Un helper interne unique partage/pin/encode cette alternative par ses owners
existants. La composition capture trois rôles fixes : common, profil capturé,
steering fluent. commonSteering(settings, choice) configure le vrai common C++ ;
la sous-chaîne steering(settings).program(value) configure le profil natif.
Les sections simples restent des données empruntées jusqu'au terminal, comme
le contrat existant ; les builders propriétaires capturent leurs handles.

L'inspection C retourne une capability temporaire possédée ; le rapport en copie
les valeurs puis la détruit même au refus. Pas d'adoption durable inutile, copie
de clés recréant une recette ou résolution d'origines en Java. Le lecteur de
programme utilise Info/Choice/Guard et un parcours itératif de données O(C+N+K),
O(D) pile transitoire et O(C+N+K) snapshot. La limite maximumReportBytes existante
additionne désormais les records de programme aux clés/doubles ; utiliser les
tailles ABI de chaque record inspecté comme unités explicites, hors objets VM,
stub/contrôles fixes et allocations héritées. La profondeur/les comptes sont
bornés par ce plafond avant allocation. Ajouter maximumSteeringInspectionWork
aux Limits de sections et steeringInspectionWork au rapport : un crédit par
record programme Info/Choice/Guard copié, partagé entre snapshots principal et
réparation. Ces crédits de copie Java sont distincts du grant de résolution
natif ; aucun reset de celui-ci. Mettre à jour les appels avec des caps explicites,
pas un overload injectant un défaut caché.

Le C ComposeSteering exige actuellement un DTO de composition même pour le
builder configuré sans sous-chaînes. Ne pas fabriquer capture/révisions/quotas
pour masquer cette lacune. Étendre son cas composition==null uniquement à
layers.profile avec options.configuration, sans common/composition/additions ;
réutiliser le createProfile/resolve existant et son grant input.work. Aucun
nouvel export/layout/FFM ou nouveau résolveur. Les anciens exports restent
compatibles ; les nouveaux consommateurs Java utilisent le choix entier.
Les settings communs et les sous-chaînes exigent toujours le terminal composé.

Alternatives exclues : deux Optional indépendants recette/programme ; recettes
reconstruites à partir des snapshots ; sélection/résolution Java ; inspection
récursive non bornée ; budgets fabriqués pour convertir un builder configuré
en builder composé ; laisser un terminal public accepter des programmes puis
les perdre ou les refuser uniquement faute de transport. Retirer uniquement
les codecs/branches remplacés, pas les exports ABI encore consommés en C.

Sources primaires revérifiées avant code le 10 novembre : Oracle 25 Linker,
Stroustrup/Sutter I.4/ressources et Abrahams exception safety, liens ci-dessus.
Respectivement : scopes ABI/contenu des callbacks ; alternatives typées et owners ;
publication/retrait atomiques. Leurs trois travaux ne définissent pas nos quotas,
qui sont une décision explicite ci-dessus, ni une autorité Java concurrente.

### Critères de fin et suite de T172

Le périmètre demeure corps/mouvements/domaines, recherche/réparation, smoothing,
steering/gardes, évitement/reprise, limites et agent/monde/but. Le DSL est défini
d'abord par les contrats/builders C++ ; Java expose leurs capacités, sans
dupliquer calculs, validation physique ou protocoles d'autorité. Les services
non implémentés ne deviennent pas des options factices.

Il faut les grands chaînages possédés natifs et Java, composition cohérente des
couches et conditions, mêmes configurations/provenances/permissions, puis preuves
ciblées de réalisation Ground/Volume. Les valeurs survivent aux temporaires,
les observations ne sont pas retimestampées, les grants et l'autorité existante
ne sont ni remplacés ni renouvelés implicitement. Test d'un lot ne qualifie pas
tout le DSL ou le produit.

Après chaque unité : conserver contexte, décisions, sources et preuves dans
docs/, commit/push classique segmenté, puis remplacer son bloc courant sans
journal de tâches closes. Préserver steering utilisateur, intégrations,
licences et FlameGraph ; réutiliser arbres/paquets et borner les fichiers
temporaires. Ne fermer aucune case globale sur ce seul transport.
L'objectif Codex reste actif jusqu'à la réalisation complète du périmètre global.
