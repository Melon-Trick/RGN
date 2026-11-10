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
| Routing/réparation | NavigationProfile et registres/NavigationBuilder | ProfileRouting et sessions | Sous-chaîne native et façade ciblée C/Java qualifiées ; composition générale restante |
| Smoothing | SmoothingSettings.chain et SmoothingRegistry | Parameters/ProfileSmoothing et Settings | Sous-chaîne native then et façade ciblée C/Java qualifiées |
| Steering/gardes | NavigationProfileBuilder::Steering, SteeringRecipeBuilder, SteeringGuardBuilder et sélecteur | ProfileSteering, SteeringRecipe, SteeringGuard, SteeringPhase | Trois blocs natifs/C/Java qualifiés ; programme de sélection durable restant |
| Réalisation/évitement | MovementExecution/PathFollowing/AvoidancePhase | ouvertures/continuations/reçus | Préférence distincte de faisabilité |
| Monde/but/reprise | builders/sessions/régions | quatre chaînes rgn/dsl et services régionaux | Chaîne générale encore absente |

### Action courante — P35 : gardes et choix de steering durables en C++

Contexte : les sous-chaînes routing/smoothing et [steering C++/C/Java](docs/build.md#fluent-profile-sections-binding)
sont qualifiées dans leurs périmètres, avec snapshots détenus, quotas, refus,
fermetures et réalisation observée. Les décisions sont archivées dans leurs
propriétaires, dont [le transport commun](docs/architecture.md#fluent-profile-sections-binding).
Le [refus précoce de réentrance](docs/build.md#profile-composition-reentrancy)
ne lit plus un rapport non écrit. Ces résultats ne qualifient pas un programme
de conditions durable ou le grand DSL T172 complet ; backlog global 17/22.

Écart source à traiter : SteeringGuards possède le programme de conditions et
SteeringRecipe possède ses clés. SteeringSelection emprunte les compositions
choisies et leurs observations (spans/pointeurs). Les profils peuvent actuellement
posséder une recette fixe, mais ne possèdent pas une sélection complète gouvernée
par des gardes. Ne pas persister ces vues comme si elles étaient un programme.

Prochaine réalisation :
1. Lire SteeringGuardBuilder/SteeringGuards, SteeringRecipe/BoundSteeringComposition,
   SteeringSelection, le sélecteur de registre, les profils et l'ouverture/
   continuation physique. Cartographier conditions/recettes immuables versus
   observations à fournir fraîches à chaque appel, et les propriétaires réels.
2. Choisir le plus petit programme détenu réutilisant ces éléments et le même
   évaluateur, sans recopier un AST/sélecteur, créer une IA générale ou construire
   un graphe parallèle par agent. Décrire ordre/fallback explicite, capacités et
   erreurs des branches choisies/non choisies. Aucune seconde tentative physique
   implicite après refus d'une branche, aucun renouvellement de grant/autorité.
3. Définir acquisition/version, partage borné, captures/temporaires, work/PMR,
   thread/réentrance et inspections. Distinguer mémoire du programme partagé,
   observations, branche évaluée et état d'exécution. Toute modification du
   contrat natif précède sa façade C/Java ; ne pas coder le contrôle dans Java.
4. Avant code, consigner décision, alternatives/limites et trois travaux primaires
   indépendants pertinents, revérifiés. Préférer les mécanismes standards et les
   owners existants à un framework/callback bus. Support reste technique ; modes
   concrets restent sous leur famille/algorithms, assemblage à la racine.
5. Déclarer trois à cinq catégories ciblées dans tools/test/DEVELOPMENT.md :
   composition/ordre/couches ; conditions/capacités ; propriété/temporaires ;
   ressources/refus/réentrance ; réalisation Ground/Volume et continuité observée.
   Qualifier d'abord C++, puis le même contrat au transport et en Java direct/
   paquet, sans nouvel SDK, campagne générale ou régression non concernée.

Première action : lire les calculs du sélecteur et les durées de vie des vues,
puis instruire un programme réellement possédé qui réutilise leur mécanisme.
Les seules conditions existantes sont support et seuil de vitesse : les modes,
combinaisons et capacités non réalisés restent explicites. Les gardes expriment
une préférence ; corps/géométrie/contacts/physique et admission vérifient le réel.

#### Décision P35a — programme natif possédé, avant raccord aux profils

Audit du 10 novembre : selection.cpp expose déjà selectSteeringBranch pour le
forest de gardes ; recipe.cpp sait lier une recette en copiant les sept records
pointés, sans allocation. Le propriétaire physique accepte cette composition
et possède seul admission, autorité et continuation. Ces mécanismes restent
les seuls calculs. U06/U19/U25 demandent leur composition durable côté C++.

SteeringProgramBuilder reçoit des SteeringGuards déjà publiées et acquiert
immédiatement les recettes via when(recipe), dans l'ordre des racines, puis
otherwise(recipe), obligatoire et unique. Son plafond maximumChoices inclut
ce fallback ; maximumBytes borne son bloc et sa table PMR, hors gardes/recettes
déjà partagées et contrôleur de quota annoncé séparément. Aucun span emprunté,
AST dupliqué, callback utilisateur ou état d'agent n'est persisté. Publication
unique ; premier refus conservé, y compris réentrance pendant une allocation.
Les upstreams de chaque bloc partagé survivent à tous leurs propriétaires.

SteeringProgram est une valeur immuable partagée. bind(observations, état,
grant) reçoit une table fraîche de compositions exactement aussi grande que
les choix, sélectionne avec le sélecteur existant, puis lie uniquement la
recette choisie avec SteeringRecipe::bind. Le résultat possède son observation
et sa recette, rapporte branche/travail, y compris une branche refusée.
Les contenus non choisis ne sont ni lus ni validés : absence de données pour
une branche inactive n'est pas un refus. La forme de table et toutes les gardes
restent validées ; aucun échec choisi ne déclenche otherwise. Bind ne certifie
ni fraîcheur physique ni faisabilité ; le registre et l'autorité les vérifient.
Inspections des choix/gardes par valeurs partagées, pas de vues de temporaires.
Des appels distincts partagent le programme, avec grants/observations distincts ;
les builders/grants et upstreams restent soumis à leur synchronisation propre.

Pour C choix et N nœuds, construction O(C) amorti, mémoire retenue O(C) hors
blocs hérités ; sélection/validation O(N), liaison O(K) pour les caractères de
clés explicitement fournis, mémoire temporaire O(1), sans allocation au bind.
Coûts atomiques/upstream et calculs/physique ultérieurs exclus. Pas de promesse
CPU/RSS avant mesure. Copies des programmes/recettes partagent leurs payloads.

Alternatives : persister SteeringSelection laisserait des vues pendantes ;
copier chaque recette/AST par agent dupliquerait le stockage ; construire toutes
les BoundSteeringComposition à chaque appel coûterait O(C) gros records et
forcerait les observations des branches inactives ; callbacks de génération
ajouteraient protocoles/réentrance sans besoin pour ce premier contrat.
Le raccord profil devra ensuite imposer ce programme et résoudre les collisions
avec la recette fixe dans les owners existants, puis C/Java : cette unité ne
prétend pas encore fournir ce raccord ni terminer P35/T172.

Sources primaires revérifiées le 10 novembre (travaux indépendants) :
- [WG21, shared_ptr](https://eel.is/c++draft/util.smartptr.shared) : durée de vie
  du dernier propriétaire ; ne possède pas l'upstream ni ne synchronise le grant.
- [Stroustrup/Sutter, Core Guidelines I.4 et R.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  contrats typés et ownership explicite ; n'impose pas notre grammaire.
- [Reynolds 1999](https://www.red3d.com/cwr/steer/gdc99/) : séparation sélection,
  steering et locomotion ; ne prouve pas la validité physique de nos branches.
- [Abrahams, exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  publication atomique et injection des échecs ; notre API traduit les erreurs
  en statuts, sans renouvellement des ressources consommées.

Validation P35a : cinq catégories natives (ordre/composition réelle, conditions/
capacités, propriété/temporaires, quotas/injections/réentrance, physique Ground/
Volume/continuation). Régressions directes gardes/recettes et consommateur physique
modifié ; pas de campagne globale ni de qualification Java avant son raccord.

Le périmètre T172 reste corps/mouvements/domaines, recherche/réparation,
smoothing, steering/gardes, évitement/reprise, limites et agent/monde/but. Après
chaque unité : archiver contexte/décisions/preuves dans docs/, retirer les chemins
réellement remplacés avec leurs consommateurs, commit/push segmentés et poursuivre.
L'objectif global reste actif ; aucune des cinq obligations ouvertes de remaining
ne se ferme sur une qualification locale. Préserver steering utilisateur,
intégrations, licences et FlameGraph ; réutiliser arbres/caches/paquets existants.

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
