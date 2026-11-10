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
| Steering/gardes | NavigationProfileBuilder::Steering, SteeringRecipeBuilder, SteeringGuardBuilder, SteeringProgramBuilder et sélecteur | ProfileSteering, SteeringChoice, SteeringRecipe, SteeringGuard, SteeringProgram, SteeringPhase | Trois blocs natifs/C/Java et transport C du programme qualifiés ; owners/préférences/couches/chaînes Java qualifiés ; préparation/continuation programme Java restantes |
| Réalisation/évitement | MovementExecution/PathFollowing/AvoidancePhase | ouvertures/continuations/reçus | Préférence distincte de faisabilité |
| Monde/but/reprise | builders/sessions/régions | quatre chaînes rgn/dsl et services régionaux | Chaîne générale encore absente |

### Action courante — P35c2d3 : préparation et continuation physiques Java

Contexte U04/U06/U19/U25 : le programme et ses profils sont définis en C++,
transportés en C, puis exposés par les
[owners/préférences Java](docs/kernel.md#java-steering-program-owner) et
[choix entiers de profils/chaînes Java](docs/kernel.md#java-profile-steering-choice).
[Décisions/sources](docs/architecture.md#java-profile-steering-choice) et
[preuves ciblées](docs/build.md#java-profile-steering-choice) sont archivées.
La présence de ces owners et inspections n'expose pas encore les phases Java.

P35c2d entier reste owner/couches/chaînes/préférence/préparation/continuation
Ground/Volume. Sa dernière réalisation doit raccorder les quatre opérations
physiques déjà qualifiées en C, sans réduire T172 au programme de steering.
L'objectif global reste actif et les cinq obligations de remaining restent
ouvertes (17/22). Le grand chaînage corps/mouvements/domaines/recherche/réparation/
smoothing/steering/évitement/reprise/limites/agent/monde/but reste à achever.

Résultat visé : préparations et continuations programme Java standalone/profil,
consommées par les mêmes chaînes/owners, autorité MovementExecution et grants
retenus. Les handles programme/profil sources peuvent fermer après ouverture.
Chaque phase sélectionne une fois dans le kernel, acquiert seulement les données
choisies, réalise/admet la trajectoire et garde ses diagnostics. Aucun algorithme,
choix de branche ou autorité Java parallèle.

Audit de départ à vérifier dans les sources :
- SteeringPhase et NativeSteeringPhase possèdent déjà préparation/continuation,
  callbacks hôte, pins/arènes, frontier, permis, Propose, Stop et reçus observés.
  Les contrats Request/ProfileRequest/NextPhase gardent trois intents nullable
  avec requireIntent. Il faut représenter la vraie query native, pas fabriquer
  une composition vide pour passer ce contrôle ou dupliquer la machine d'exécution.
- Les exports C ProgramPreparePhase, ProfilePrepareSteeringProgramPhase,
  ProgramContinuePhase et ProgramContinueProfilePhase existent. Le standalone
  reçoit ResponseSettings ; profil et continuation gardent leurs réglages résolus.
  Le C refuse les réponses de branche incompatibles et garde la même autorité.
- SteeringProgramWire détient déjà acquisition, scope/thread, débit déclaré,
  containment de tous les Throwable et buffers jusqu'au retour du downcall.
  Réutiliser ce mécanisme avec le wire du propriétaire physique, pas un codec
  d'upcall concurrent. NativeSteeringProgram/NativeSteeringChoice détiennent pins
  et shares ; un snapshot d'inspection n'est pas une nouvelle capability native.
- Point à instruire : le callback C actuel reçoit branche/crédit, mais pas la
  recette sélectionnée que reçoit déjà SteeringObservationSource en C++.
  Le codec direct utilise le snapshot de son owner Java. Un profil résolu n'a
  pas à recopier tout son programme/forêt à chaque phase pour fournir ces axes.
  Examiner acquisition de métadonnées choisies, partage immuable et contrôle
  de cardinalité/version sans résolution Java, appels réentrants d'inspection,
  scan des branches inactives ou budget ajouté silencieusement. Une lacune de
  transport se corrige depuis le contrat natif, sans inventer une query Java.
- Après refus natif d'une continuation : interruptionRequested sur le même owner,
  Propose explicite pour produire Stop, puis reçu d'arrêt observé. Pas de commande
  implicite, remplacement d'owner ou renouvellement de grant. Un permis retenu
  doit avoir une révision plus récente ; les temps de commandes sont relatifs
  à la phase, observations/epoch absolus dans l'horloge hôte.

Décisions à documenter avant code avec alternatives/limites et au moins trois
travaux primaires indépendants : représentation typée de l'intent physique/query,
réponses fixes et acquisition des axes choisis ; partage des callbacks/scopes/
rapports existants ; caps de copie/wire/travail/contrôles fixes et propriété au
refus. Préférer une alternative native commune aux paramètres nullable concurrents.
Les signatures/records ABI 5 existants ne changent pas silencieusement ; si un
complément de transport est nécessaire, le rendre explicite/additif et migrer
les consommateurs sans laisser de faux parcours de succès ou code mort.

Sources de départ à confronter au code actuel :
- [Oracle 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  scopes ABI, durée des buffers et exceptions d'upcall contenues.
- [Stroustrup/Sutter I.4 et ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  alternatives typées, ownership, capacités et données empruntées distinctes.
- [Abrahams, exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  publication/retrait atomiques et conservation des invariants au refus.
Compléter les sources pour toute nouvelle décision ; ne pas compter plusieurs
pages d'un même travail comme trois références. Architecture déléguée : pas de
nouvelle validation d'architecture à demander à l'utilisateur.

Prochaine action concrète : lire contrats/codecs/owners/tests physiques complets,
clarifier le point de métadonnées du source, consigner la décision ici et déclarer
cinq catégories ciblées dans tools/test/DEVELOPMENT.md avant tests : réalisation
Ground/Volume standalone/profil, validité/erreurs/réponses, propriété/scopes,
ressources exactes puis insuffisantes, continuation/arrêt observé. Java direct et
paquet Windows/Linux, régressions des seuls consommateurs modifiés, arbre/paquets
réutilisés ; aucune campagne globale Studio/Paper/kernel, SDK neuf ou artefact
implicite. Commenter les optimisations avec coûts et exclusions au point d'emploi.

Après qualification : archiver contexte/décisions/preuves dans docs/, actualiser
l'audit/backlog seulement sur preuves, commit/push segmentés et remplacer ce bloc
par la prochaine lacune réelle du grand DSL T172. Ne pas fermer le DSL global
ou l'objectif sur les seuls programmes et profils.

#### Décision P35c2d3a — données choisies et transport partagé

Le contrat C++ existant reste la source de vérité : acquire reçoit la recette
choisie. Ajouter en ABI 5 un RgnAcquireSteeringData et un RgnSteeringDataSource
(user + callback) qui transmettent un RgnSteeringRecipeInfo emprunté pendant
le callback. Aucun tableau d'observations et aucune cardinalité de tableau
appelant : la query native reçoit le nombre de choix de son programme configuré
immuable. Les gardes, validations et grants restent ceux du kernel ; pas de
sélection dans le transport ou d'inspection réentrante.

Cinq exports additifs nommés ComposeSource/PrepareSourcePhase/
PrepareSteeringProgramSourcePhase/ContinueSourcePhase/ContinueSourceProfilePhase
composent les mêmes opérations que les exports existants. L'adaptateur interne
ProgramObservations reçoit un std::variant fermé (absent, ancien descripteur,
nouveau source). Le C++ fournit directement recipeInfo de la recette reçue du
kernel, sans second lookup de branche ni nouveau propriétaire. Les anciens C
consommateurs restent actifs et conservent leurs contrôles de cardinalité ;
ce ne sont ni des stubs ni un second moteur. Les records/signatures existants
restent identiques, aucune utilisation de champs réservés.

Java utilise le nouveau source et le même SteeringProgramWire pour préférence
et futures phases. Retirer son encodage d'upcall devenu obsolète. Acquisition.recipe
copie paresseusement les seuls axes choisis ; le scope/thread reste obligatoire.
Les clés copiées comptent dans maximumWireBytes sous maximumKeyBytes, hors objets
VM/contrôles/stub fixes. Un refus de lecture reste mémorisé même si le source
attrape l'exception : pas de dépassement de quota ignoré. Débit déclaré au refus/
exception et tous Throwable contenus, y compris finalisation des vues.
Le source natif, ses pointeurs de sortie et son contexte vivent jusqu'au retour
du downcall ; la vue recette d'entrée ne s'échappe pas du callback. Les valeurs
Axes retournées sont possédées ; pas de pointeur FFM dans les contrats publics.

Complexités : adaptation de trois alternatives et métadonnées six axes O(1)
et état fixe ; copie Java O(K) pour les K octets des seules clés demandées.
Pas de scan/copie des N gardes/C choix par phase, heap natif de métadonnées,
registre global, cache d'identités ou autorité supplémentaire. La sélection et
la physique gardent leurs coûts natifs et leur grant initial ; le travail VM
ne devient pas une mesure CPU dans le ledger natif.

Alternatives : TLS/current-recipe getter exclu (contexte dynamique et inspection
spéciale réentrante) ; copier/cache du programme entier exclu (coût O(N+C),
versions et caps supplémentaires) ; inspection complète avant chaque phase
exclue ; rupture ABI 6 inutile alors que les C existants sont consommés et testés.
Les wrappers restent dans les propriétaires de transport, pas un fichier par alias.

Sources primaires indépendantes revérifiées avant code le 10 novembre :
- [Oracle 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  ABI explicite, scopes et exceptions d'upcall contenues.
- [WG21 variant](https://eel.is/c++draft/variant) : alternative fermée, stockage
  de la valeur et durée de vie, sans framework ou allocation polymorphe supplémentaire.
- [Abrahams exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  publication/retrait atomiques et invariants après erreur, sans remboursement.
Ces sources soutiennent la conception du transport, pas une nouvelle décision
de kernel. P35c2d3 entier reste préparation/continuation publiques Java ; cette
première unité doit qualifier le source C/FFM et le codec partagé avant leur raccord.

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
