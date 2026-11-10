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

### Action courante — P35c2 : owners et transport du programme C/Java

Contexte U06/U19/U25 : le [profil natif impose son choix](docs/kernel.md#profile-steering-program)
et l'[acquisition native à la demande](docs/kernel.md#steering-observation-acquisition)
permet une seule sélection, une seule acquisition, un snapshot possédé et les
mêmes contrôles/autorité. Décision/alternatives/sources et preuves sont archivées
[dans architecture](docs/architecture.md#steering-observation-acquisition) et
[build](docs/build.md#steering-observation-acquisition). ABI C 5 et FFM existants
ne représentent encore que la recette fixe ; les programmes ne sont pas exposés.
Le backlog global demeure 17/22 et le périmètre T172 complet reste ouvert.

Écart concret à réaliser : construire/inspecter/partager/fermer un programme
natif depuis C/Java, le sélectionner dans les couches de configuration et les
chaînes de profils, puis acquérir uniquement les observations de sa branche
active pour préférence/ouverture/continuation Ground/Volume. Les gardes Java
sont des arbres immuables de données, pas des handles de SteeringGuards natifs.
Ne pas inventer un owner déjà disponible ou déplacer leur évaluation en Java.

Prochaine réalisation :
1. Cartographier les handles de recettes, les descripteurs de gardes, les
   sections/profils/requêtes et leurs permissions/origines, les reports de
   préférence/phase/continuation et scopes de callback. Relever les propriétaires
   qui font déjà pin/share/close, leurs threads, ressources et erreurs.
2. Définir le protocole additif minimal, alternatives/limites et trois sources
   primaires indépendantes avant code. Préserver les layouts/symboles ABI 5 ou
   versionner explicitement un changement. Aucun détournement de champs réservés,
   export par preset, conteneur C++ dans le C, second résolveur ou évaluateur.
3. Implémenter l'owner de programme à partir des builders C++ existants, avec
   acquisitions immédiates et sharing borné des recettes/gardes. Profil/requête
   remplace le même steeringChoice entier sous la permission existante ; collision
   et inspection non représentable restent explicites. C et Java n'ajoutent
   aucune capacité physique et aucun indice fourni de l'extérieur ne sélectionne.
4. Implémenter le source de transport dérivé de SteeringObservationSource :
   acquire reçoit l'index/recette du kernel, décode uniquement cette branche et
   appelle son bind sous le même grant. Pas de resélection ou décodage de toutes
   les observations inactives. Comparer données déjà encodées et acquisition via
   callback pour Java : scopes/pins/buffers vivent jusqu'au retour du downcall,
   erreurs d'upcall contenues et mémoire/wire bornés. Aucune logique de décision
   dans le codec ou le callback Java.
5. Exposer le même contrôle via les familles et chaînes Java existantes, avec
   contrats publics lisibles et vrais owners natifs. Préserver fermeture des
   sources, copies/inspections/version, erreurs de réentrance et retrait d'owners.
   Les rapports doivent conserver branche/refus/travail même si la liaison échoue
   avant qu'un epoch ne soit publié ; auditer writePreparation au lieu de supposer
   que son test epoch suffit à tous les nouveaux refus.
6. Déclarer cinq catégories ciblées : valeurs/ordre/couches ; données/capacités/
   branches inactives ; ownership/temporaires/threads ; ressources/refus/réentrance ;
   réalisation et continuation Ground/Volume après fermeture. Générer FFM quand
   le contrat public C change, comparer les nouveaux layouts et qualifier C puis
   Java direct/paquet Windows/Linux. Réutiliser arbres/caches/paquets ; reconstruire
   les seuls consommateurs réellement affectés, sans campagne globale ni SDK neuf.

Première action : lire les owners de recette et leurs exports share/close, le
wire des gardes/sections et les encodeurs Java correspondants. Définir les types
et durées de vie du programme complet avant ses exports, puis implémenter les
owners/convertisseurs et leur qualification en unités cohérentes commit/push.
Le contrat d'acquisition natif existe maintenant : le consommer directement,
sans nouvelle abstraction équivalente ni certificat/index parallèle.

Le périmètre T172 reste corps/mouvements/domaines, recherche/réparation,
smoothing, steering/gardes, évitement/reprise, limites et agent/monde/but. Après
chaque unité, archiver contexte/décisions/preuves dans docs/, actualiser les
seules preuves acquises, commit/push segmentés puis remplacer ce bloc. Aucune
case globale ne se ferme sur ce lot. Préserver steering utilisateur, intégrations,
licences et FlameGraph ; réutiliser les produits. L'objectif reste actif.

### Critères de fin et suite de T172

#### Décision P35c2a — owner C du programme et préférence acquise

Audit : les handles de recette portent déjà owner-thread/share/close et les
rapports de sélection conservent index/hasBranch. Le C des gardes ne possède
que des descripteurs empruntés ; le convertisseur de steering.cpp et le builder
natif doivent rester les seuls traducteur et validateur. Le source natif acquis
existe, mais ne possède encore aucun adaptateur C. U06/U19/U25 exigent ce raccord.

Décision : owner opaque RgnSteeringProgram, créé avec forêt de RgnSteeringGuardNode
et tableau de handles de recettes (dernier = fallback). Quotas distincts pour
conversion temporaire, gardes possédées, choix possédés, cardinalité/profondeur
et grant. Rapports distinguent ces payloads, contrôleurs et handle ; recettes
héritées exclues. Inspect retourne compteurs, axes d'un choix et copie d'un
nœud, share un nouveau handle partageant le payload, close sur son thread.
Nouveaux symboles/types seulement : aucun layout ABI 5 existant ne change.

Le convertisseur de nœuds est partagé avec la sélection C actuelle. Ajouter au
builder C++ une capture forest(span, conditions), propriétaire immédiate dans
ses quotas, permise sur builder vide. Le terminal garde l'unique validation
structurelle complète ; ne pas recopier son parcours dans le transport.
Coût O(N) copie/validation et O(N) stockage, work débité avant copie ; erreurs
et réentrance conservent le premier refus. La conversion C possède son propre
buffer O(N), retiré après capture, sans AST parallèle ni pointeur persistant.

RgnSteeringProgramObservations fournit count, callback et contexte. Le callback
reçoit l'index choisi et le crédit restant, remplit un ExtendedComposition et
retourne le couple status/issue de steering ainsi que son coût externe déclaré.
Les pointeurs de données restent valides jusqu'au retour du downcall. L'adaptateur
C dérive de SteeringObservationSource, réserve son crédit de conversion, appelle
une fois, débite spent même au refus/exception, décode cette seule composition
et bind la recette reçue. Aucun callback Java de décision, resélection, index
fourni par l'appelant ou retry. Le coût déclaré externe reste une obligation de
l'hôte, pas une mesure automatique de son CPU ; dépassement/exhaustion refusés.

Le nouveau Compose réutilise call/evaluate/writePreference et le rapport
RgnSteeringSelectionReport : index préservé même au refus avant epoch, mêmes
settings/spring/quotas, mêmes calculs C++. Il ne crée aucune autorité physique.
Les status/issue du callback se lisent depuis le catalogue reportStatus existant,
sans seconde taxonomie ; couple inconnu refusé. CallGuard et thread contrôlés
avant mutation des sorties en réentrance. Le callback ne peut détruire l'owner
actif via le C. C++ garde le pin de payload et le snapshot possédé existants.

Alternatives : champs réservés/agrandissement silencieux ABI exclus ; registre
ou arbre de gardes dupliqué exclu ; import ordinal réinterprété sans conversion
C/C++ exclu ; refaire tous les builders dans Java ou décoder les branches inactives
exclu. Le helper de capture et le convertisseur partagé sont des mécanismes
communs, sans algorithme/owner d'exécution supplémentaire. Travail O(N+C) au
setup, payload O(N+C) hors recettes héritées ; runtime une sélection O(N), une
acquisition et O(K) caractères décodés/liés, scratch propre O(1) hors source/registre.

Sources primaires indépendantes revérifiées avant code le 10 novembre :
- [WG21 N4861, span](https://timsong-cpp.github.io/cppwp/n4861/views.span) : vue
  empruntée ; la capture et les upstreams doivent être possédés explicitement.
- [Stroustrup/Sutter I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  contrats typés ; aucune implication de layout compatible C/C++.
- [Abrahams, exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  publication atomique, injection et invariants ; crédits non remboursés.
- [Oracle 25, Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  ABI, upcalls et scopes ; génération/layouts réels obligatoires avant façade.

Qualification : cinq catégories C owners/axes, ordre/acquisition, validité,
ressources et ownership/threads/réentrance ; cinq catégories natives de gardes
étendues pour la capture. Rebuild des consommateurs directs, nouveaux layouts et
downcalls FFM contrôlés Windows/Linux, régressions recettes/gardes/sections/phases
existantes. Le profil C/Java et la façade Java du programme restent la suite
du même P35c2 ; ce premier owner et sa vraie préférence ne les prétendent pas faits.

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
