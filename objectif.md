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
| Steering/gardes | NavigationProfileBuilder::Steering, SteeringRecipeBuilder, SteeringGuardBuilder et sélecteur | ProfileSteering, SteeringRecipe, SteeringGuard, SteeringPhase | Trois blocs natifs/C/Java, programme imposé par profil natif, owner et couches C qualifiés ; acquisition physique C et façade Java restantes |
| Réalisation/évitement | MovementExecution/PathFollowing/AvoidancePhase | ouvertures/continuations/reçus | Préférence distincte de faisabilité |
| Monde/but/reprise | builders/sessions/régions | quatre chaînes rgn/dsl et services régionaux | Chaîne générale encore absente |

### Action courante — P35c2c : acquisition physique C du programme

Contexte U06/U19/U25 : programme C++ possédé, profil natif autoritaire et
SteeringProgramQuery sont déjà qualifiés en Ground/Volume. Son
[owner C/préférence acquise](docs/kernel.md#steering-program-transport), puis son
[choix dans les couches de profils C](docs/kernel.md#profile-steering-choice-transport)
sont disponibles ; [décisions/sources](docs/architecture.md#profile-steering-choice-transport)
et [preuves Windows/Linux](docs/build.md#profile-steering-choice-transport)
sont archivées. Le grand DSL découle toujours du C++. Backlog global 17/22.

Écart à fermer : une préférence et un profil programme C ne donnent pas encore
accès à sa préparation/continuation physique acquise. Les anciens intents
isolés restent refusés, ce qui est qualifié ; leur refus ne termine pas la
réalisation. Exposer le programme via les owners et MovementExecution existants,
puis sa façade/son chaînage Java. Aucun nouveau kernel/solveur/autorité.

Audit de départ dans steering_phase.cpp :
- decodePhaseComposition traite sélection ad hoc et recette fixe ; le nouveau
  source ProgramObservations existe déjà dans steering_program.cpp et dérive du
  SteeringObservationSource natif. Ne pas ajouter un second source équivalent.
- preparePhase et continuePhase construisent/réutilisent SteeringHostWorld,
  RgnPlan et la configuration effective. Le builder natif accepte déjà
  SteeringRequest/SteeringProgramQuery ; préserver l'unique sélection/acquisition
  du programme configuré, pas un pré-bind puis composition isolée qui le contourne.
- La continuation retient une configuration et ses quotas dans
  SteeringHostWorld::Continuation. Choix programme et grant doivent suivre ce
  même propriétaire, avec nouvelles observations et mêmes révisions/arrêts.
- writePreparation et les wrappers de rapports sélectionnés doivent conserver
  branche/refus/travail même si acquire échoue avant epoch. Auditer leurs
  conditions de publication, ne pas inférer une absence de sélection d'un epoch
  absent. Les contrôles natifs de réentrance/monde périmé restent obligatoires.
- Les exports de recette standalone/profil et leurs consommateurs sont les
  régressions directes ; les nouveaux types/profils C sont déjà additifs ABI 5.

Prochaine réalisation :
1. Lire ensemble prepare/continue/decode/writePreparation, les overloads natifs,
   les holders d'observations/recettes et les fixtures de réalisation Ground/
   Volume. Définir le protocole C additif minimal, alternatives/limites et
   trois sources primaires indépendantes avant code ; pas de nouvelle validation
   utilisateur. Préserver les layouts/symboles existants.
2. Consommer le programme configuré et son query/source natif dans les mêmes
   chemins de préparation/continuation. Acquisition d'une seule branche,
   mêmes callbacks physiques/certificats/mouvements hôtes et quotas. Le source
   de données ne choisit pas la branche et ne renouvelle pas un grant.
3. Définir les durées de vie : callback/contexte/buffers jusqu'au retour du
   downcall, binding natif possédé ensuite, choix retenu par la configuration
   effective. Fermeture des programmes/profils sources avant continuation,
   sans conserver un pointeur vers un handle C fermé.
4. Déclarer cinq catégories de tests ciblées dans tools/test/DEVELOPMENT.md :
   réalisation standalone/profil, données/refus/branches inactives, ownership/
   threads/réentrance, ressources/grant, continuation et arrêt observé. Couvrir
   Ground et Volume, source manquant/exception/épuisement, monde devenu périmé,
   refus avant epoch, aucune nouvelle autorité ni fallback de branche caché.
5. Régénérer FFM pour tout ajout public, vérifier signatures/layouts et vrais
   downcalls/upcalls Windows/Linux, régressions C et JVM directement concernées,
   direct/paquet réutilisé. Aucun rebuild/campagne générale du kernel sans
   changement qui le justifie. Archiver preuves/décisions dans docs/, commit/push,
   puis remplacer ce bloc par la prochaine action du même contrat.

Suite impérative : façade Java propriétaire du programme et raccord de ses
choix aux familles/chaînes existantes, avec le même contrôle public que C++ et
les scopes/pins/codecs existants. Gardes Java = arbres de données, pas un owner
SteeringGuards natif déjà disponible. Aucun calcul/sélecteur ajouté en Java.
La parité doit couvrir préférence ET préparation/continuation physique, pas
seulement une sonde FFM interne ou un profil que le DSL ne peut pas consommer.

#### Décision P35c2c — query native dans la phase existante

Quatre exports additifs : ProgramPreparePhase standalone (handle fourni),
ProfilePrepareSteeringProgramPhase (choix configuré uniquement), puis
ProgramContinuePhase et ProgramContinueProfilePhase (choix déjà retenu, aucun
nouveau handle). Même RgnPlan, SteeringHostWorld, callbacks, rapports et grant.
Aucun layout ABI 5 existant ne change. Une continuation ne peut remplacer le
programme ni revenir à une recette libre.

Le standalone doit fixer ses settings AVANT l'acquisition. Nouveau DTO
RgnSteeringResponseSettings : pointeurs spring, planeResponseTime,
rendezvousResponseTime, complétant les champs existants du SteeringInput.
Le profil conserve ses settings résolus ; la continuation ses settings retenus.
L'extension de composition d'une branche ne peut changer ces réponses physiques.
ProgramObservations reçoit optionnellement le SteeringSettings attendu et
vérifie les réponses avant son bind. Le helper de comparaison actuel est partagé
avec les phases fixes. Les préférences standalone existantes gardent leur
contrat ; seule la nouvelle phase programme impose sa configuration préalable.

prepare/continue acceptent en interne le source programme en alternative aux
intents existants. Les entrées simples gardent leur décodage. La branche programme
crée le même ProgramObservations, passe SteeringProgramQuery directement au
NavigationBuilder, et laisse le programme configuré sélectionner/bind une seule
fois sous le même grant. Pas de sélection en transport, pré-bind puis injection
d'une composition libre ou resélection pour copier les diagnostics.

La résolution du standalone programme dépense elle aussi le grant de phase,
sans appeler le résolveur de commodité à budget séparé. Sa limite de validation
des clés est dérivée des métadonnées immuables déjà possédées (clé structurelle
de routing et maximum des recettes) ; chaque clé acquise continue à respecter
le maximumKeyBytes public du SteeringInput dans le décodeur. Pas d'augmentation
du grant, copie de clés ou parcours des branches pour calculer cette limite.

Le standalone partage son programme dans sa configuration avant appel natif.
La continuation conserve cette configuration déjà immuable ; profil, handles,
callbacks et DTO sources peuvent être fermés après chaque downcall. Le binding
possède les observations nécessaires ensuite ; le source/context et tous les
pointeurs wire restent vivants jusqu'au retour du downcall. Pas de source stocké
dans l'exécution. Corps/certificats/observations/permis restent ceux du propriétaire
existant, sans substitution d'autorité, reset de grant ou retry caché.

writePreparation écrit les diagnostics si epoch, branche OU configuration présents ; copie
l'index natif dans le rapport sélectionné même au refus avant epoch. Une erreur
du source a un coût réel et reste un refus de la branche choisie. En continuation,
le refus du builder natif doit produire son arrêt/proposal habituel sur le même
owner, sans le reconstruire. Le refus positionne interruptionRequested ;
l'émission de la commande Stop reste un Propose explicite, suivi du reçu d'arrêt
observé. Ne pas ajouter de Propose implicite dans le transport de continuation. Absence de descripteur reste un input invalide ;
descripteur avec callback absent passe par la query et son refus contrôlé.

Les nouveaux wrappers contrôlent busy avant toute mutation de sortie. Anciennes
entrées et leurs règles restent compatibles. Les callbacks physiques sont
retirés après l'appel, avec le mécanisme existant. Un monde publié périmé est
refusé avant acquisition ; une preuve hôte d'une autre révision refuse la phase.
Le monde C est sérialisé et sa révision change via PublishWorld hors appel actif ;
ne pas annoncer un observateur de monde hôte implicite pendant acquire.

Complexités propres : adaptation source/variant O(1) temps/état, aucun tableau
de branches ni second parcours de N gardes/C recettes. Le coût O(N+K) de sélection/
décodage, le travail externe déclaré, la validation physique et ses allocations
restent débités par leurs mécanismes existants. Retenir une configuration partage
ses payloads, hors coût fixe du holder et copies de settings déjà existants.

Alternatives exclues : pré-bind avant le builder physique (dédouble sélection/
contourne son contrat), source/owner parallèle, copie de programmes par phase,
settings physiques dérivés silencieusement de la branche, remplacement du handle
en continuation, réutilisation de réservés ABI ou réinitialisation des crédits.
Le petit DTO de réponses complète un trou du wire existant ; il ne duplique pas
les vitesses/caps du SteeringInput ni le bloc complet du profil.

Sources primaires indépendantes revérifiées le 10 novembre avant code :
- [WG21 N4861 variant](https://timsong-cpp.github.io/cppwp/n4861/variant) :
  alternative typée/durée de vie ; la query reste l'alternative du contrat natif.
- [Stroustrup/Sutter I.4 et ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  propriétaires et interfaces explicites ; pas d'autorité concurrente.
- [Abrahams, exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  invariants et publication atomique ; dépenses déjà faites non remboursées.
- [Oracle 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  ABI/scopes/upcalls et exceptions contenues ; vérifier génération et appels réels.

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
