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
| Steering/gardes | NavigationProfileBuilder::Steering, SteeringRecipeBuilder, SteeringGuardBuilder et sélecteur | ProfileSteering, SteeringRecipe, SteeringGuard, SteeringPhase | Trois blocs natifs/C/Java, programme natif et son transport C complet qualifiés (owner/couches/physique) ; façade Java du programme restante |
| Réalisation/évitement | MovementExecution/PathFollowing/AvoidancePhase | ouvertures/continuations/reçus | Préférence distincte de faisabilité |
| Monde/but/reprise | builders/sessions/régions | quatre chaînes rgn/dsl et services régionaux | Chaîne générale encore absente |

### Action courante — P35c2d : façade Java propriétaire et chaînage du programme

Contexte U04/U06/U19/U25 : le programme est défini d'abord en C++, possédé et
imposé par son profil, puis exposé par
[owner/préférence C](docs/kernel.md#steering-program-transport),
[couches de profils C](docs/kernel.md#profile-steering-choice-transport) et
[préparation/continuation physique C](docs/kernel.md#steering-program-phase-transport).
[Décisions et sources](docs/architecture.md#steering-program-phase-transport),
[preuves ciblées Windows/Linux](docs/build.md#steering-program-phase-transport)
sont archivées. Les quatre vrais downcalls FFM physiques passent en direct/paquet ;
ce n'est pas encore une façade publique Java. Le périmètre global reste 17/22.

Écart à fermer : exposer le programme avec son vrai owner et la même composition
native dans les familles/chaînes Java, les couches common/profile/request et
la préférence/préparation/continuation Ground/Volume. La façade doit rester
lisible et complète, sans calcul/validation/sélection concurrents ni nouvelle
autorité. Le grand DSL reste fondé sur C++ ; une opération sémantique absente
du contrat natif doit d'abord y être définie, pas inventée seulement en Java.

Audit initial lu dans les sources :
- SteeringRecipe est un contrat AutoCloseable de famille avec limites/axes/
  rapport et builder de valeurs ; NativeSteeringRecipe possède handle/thread,
  snapshot, Borrow et Share, sans FFM dans les contrats publics.
- ProfileSteering n'a que recipe/avoidance/end ; NavigationSections stocke
  Optional<SteeringRecipe> et son inspection Optional<SteeringRecipe.Axes>.
  Ce modèle doit représenter le même choix entier que SteeringChoice C++, pas
  faire passer un programme pour une recette ou fusionner ses branches.
- NativeNavigationProfile possède déjà capture, résolution, pins de recettes
  et scopes d'arènes. Les codecs de sections et composition sélectionnent
  encore les anciens exports fixes. Réutiliser ces parcours/permissions/
  provenances et migrer leurs consommateurs ensemble, sans nouveau résolveur.
- SteeringGuard est un arbre immuable de données Java. Il ne possède pas un
  handle SteeringGuards natif ; réutiliser son encodage borné de forêt sans
  évaluateur Java, parcours récursif non borné ou AST parallèle au runtime C++.
- NativeSteeringPhase/SteeringPhase savent déjà préparer/continuer les recettes,
  retenir les callbacks physiques, observer le frontier et appliquer les reçus.
  Les exports programme gardent le choix dans la configuration ; leurs
  continuations ne prennent aucun nouveau handle ni nouveau grant.

Prochaine réalisation :
1. Lire les contrats/owners/codecs ci-dessus et leurs tests ciblés, les limites
   de wire/payload, règles Borrow/thread/close et travail externe de callbacks.
   Définir la façade typée, ses alternatives/limites et trois sources primaires
   indépendantes avant code. Architecture déléguée, pas de validation à redemander.
2. Exposer construction/inspection/partage/fermeture du programme via ses vrais
   owners C/C++. Les gardes et recettes sont acquises immédiatement sous quotas,
   survivent aux builders/sources et ne restent pas des handles empruntés fermés.
   Représenter le choix complet dans les mêmes sections/profils/requêtes et
   sous-chaînes natives ; retrait cohérent des chemins remplacés.
3. Exposer l'acquisition de données choisies par le kernel : callback reçoit
   seulement branche/recette et crédit restant, retourne ses observations et
   coût déclaré. Aucune décision de branche Java, encodage des branches inactives,
   remboursement de crédits ou exception traversant un upcall. Scopes/pins/
   buffers jusqu'au retour ; binding possédé ensuite. Limites/wire publics.
4. Raccorder les mêmes préférences et opérations physiques C++ en standalone/
   profil, puis continuation sur le choix déjà retenu après fermeture des
   programmes/profils sources. Même SteeringPhase/autorité/frontier/grant/reçus.
   Réponses physiques fixes, diagnostics de branche/refus/travail avant epoch,
   permis récent, Propose et reçu de Stop explicites ; pas d'effet caché.
5. Déclarer cinq catégories ciblées avant tests : valeurs/couches/ordre,
   observations/erreurs/capacités, ownership/thread/réentrance, ressources,
   physique/continuation Ground/Volume. Java direct ET paquet Windows/Linux,
   régressions de recettes/profils/phases directement affectées. Pas de campagne
   globale native, Studio/Paper, SDK neuf ou rapports implicites.
6. Archiver décisions/preuves dans docs/, actualiser seulement les preuves
   acquises et audit de couverture, commit/push segmentés puis remplacer ce bloc.
   Une capacité présente dans FFM interne ne suffit pas à qualifier son contrat
   Java public. Ne pas réduire T172 ou le backlog au seul programme de steering.

#### Première unité P35c2d1 — owner Java et préférence acquise

P35c2d entier reste owner/couches/chaînes/physique ; cette unité fournit un vrai
programme Java utilisable en préférence avant de migrer ses consommateurs.
SteeringProgram vit dans motion/steering, NativeSteeringProgram possède ses
handles dans internal/transport/steering et SteeringProgramWire encode ses appels.
Aucun algorithme, évaluation de garde, FFM public ou nouvelle autorité Java.

Le builder apparie guard/recipe en données et compose les deux builders natifs
déjà disponibles (capture de forêt puis programme). when/otherwise acquièrent
immédiatement une recette partagée native ; fermer la source ne détruit pas
l'entrée capturée. Limites publiques gardes/choix/octets conversion/wire/travail,
même grant de setup pour acquisition et capture puis Create C. Snapshot Java
immuable d'axes/gardes, inspection valide après close et partage du programme
sans reconstruire ses recettes. Les sources originales restent indépendantes.

Le builder est AutoCloseable car il possède des captures natives avant build.
Succès terminal : programme indépendant puis captures libérées immédiatement.
Échec/abandon : close explicite sur le même thread ; une fermeture réentrante
refusée conserve les captures encore possédées pour fermeture après l'appel,
sans file globale de cleanup ni Cleaner sur un thread étranger. Le premier
refus de setup est conservé ; pas de retry implicite ou grant réinitialisé.
Montrer try-with-resources dans les exemples/tests.

Les données par branche viennent d'ObservationSource.acquire(Acquisition).
Acquisition est une vue limitée au callback/thread : index choisi, axes possédés
et crédit externe restant, avec consume. Ce crédit déclare le coût hôte, pas une
mesure CPU. Un dépassement ignoré par le source empoisonne le débit envoyé au C,
donc le grant natif refuse quand même. spent est envoyé aussi au refus/exception.
Le source retourne observations ou status/issue ; la recette est imposée en C++.

SteeringProgramWire reçoit le même SteeringWire borné pendant tout le downcall,
encode seulement la composition choisie et garde les buffers jusqu'au retour.
Toutes les exceptions d'upcall sont contenues. Evaluation conserve rapport natif,
branche et cause optionnelle sans pointeur emprunté. Les règles C de couple
status/issue inconnu restent autoritaires. Réutiliser le catalogue d'issues
existant dans les deux sens, pas un second catalogue.

La forêt de gardes est encodée par un helper commun extrait de guardSelection :
parcours itératif O(N), état transitoire O(D), pas d'évaluation Java ni tableau
d'observations inactives. Setup Java conserve O(C) captures/snapshots et les
expressions immuables bornées ; les VM headers/refcounts/allocateurs sont exclus
des octets wire/payload et documentés. Travail de setup adapté facturé avant
capture et transmis en restant au C ; encoding VM runtime reste hors crédits
natifs, borné par les limites wire/clés comme les codecs existants.

Alternatives : garder des handles empruntés jusqu'à build exclu ; copie de clés
reconstruisant des recettes exclue ; Cleaner/thread GC exclu pour owner-thread ;
décoder toutes les branches ou choisir en Java exclu ; façade sans calcul natif
ou méthodes physiques factices exclues. Les interfaces de profils/phases seront
raccordées ensuite dans P35c2d, sans prétendre ce contrôle déjà public.

Sources primaires indépendantes revérifiées le 10 novembre avant code :
- [Oracle 25 Linker et scopes](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  ABI et exceptions contenues dans les upcalls ; [AutoCloseable](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/AutoCloseable.html)
  précise le retrait explicite. Ces pages forment un même travail documentaire.
- [Stroustrup/Sutter I.4 et ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  contrats typés et propriétaires, pas d'équivalent Java à un propriétaire emprunté.
- [Abrahams, exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  publication atomique, refus et libération des captures sans rembourser les crédits.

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
