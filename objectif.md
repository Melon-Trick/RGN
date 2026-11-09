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
| Catalogue/sélection | MovementCatalogueBuilder, NavigationConfigurationBuilder | NavigationProfile.Builder.movements | Terminal possédé, préparation empruntée |
| Routing/réparation | NavigationProfile et registres/NavigationBuilder | routing/repair et sessions | Terminaux natifs possédés qualifiés ; sous-chaînes non résolues à capturer |
| Smoothing | SmoothingSettings.chain et SmoothingRegistry | PlanSmoothing.Settings | Assemblage fluide de famille absent |
| Steering/gardes | SteeringRecipeBuilder, SteeringGuardBuilder, Composition et sélecteur | SteeringRecipe, SteeringGuard, SteeringPhase | Choix fixe C++/C/Java qualifié ; chaînage possédé global et gardes durables restant |
| Réalisation/évitement | MovementExecution/PathFollowing/AvoidancePhase | ouvertures/continuations/reçus | Préférence distincte de faisabilité |
| Monde/but/reprise | builders/sessions/régions | quatre chaînes rgn/dsl et services régionaux | Chaîne générale encore absente |

### Action courante — P31c2 : capture des entrées non résolues en C++

Contexte : [le stockage partagé et les captures résolues](docs/kernel.md#shared-navigation-configuration)
sont qualifiés avec [les consommateurs C/Java et CPU Studio](docs/build.md#shared-navigation-configuration).
Cela permet de conserver un snapshot sans recopier ses settings. Le grand
chaînage demandé reste à construire depuis des données hôte non résolues,
puis à exposer par les bindings ; Java n'en définit aucune sémantique propre.

U19/U25 restent la cible : corps/capacités hôte, catalogue sélectionné,
routing/réparation, passes ordonnées, steering multi-axes et conditions,
évitement, reprise/limites, puis agent/monde/but et terminal explicite.
MovementBody/observation/monde courant ne sont pas des constantes de profil.
Les services existants doivent être composés sans nouveau résolveur parallèle.

Constats d'entrée à examiner :
- common/profile/request et les choix/durées/poids/clés non résolus conservent
  des vues empruntées jusqu'au terminal. Copier un record contenant span ou
  string_view ne capture pas son contenu.
- Les nouvelles révisions paient encore des copies/validations standard.
  Les statistiques PMR de tables ne couvrent ni tout le snapshot ni le CPU
  des settings. Un quota donné au terminal ne borne pas une capture antérieure.
- Configuration/base sont maintenant capturées ; ne pas généraliser cette
  propriété aux autres setters. Registres, host queries et états actifs gardent
  leurs durées de vie propres ; aucune autorité/grant n'est implicitement renouvelée.
- Recettes/gardes ont déjà des propriétaires immuables ; sélection conditionnelle
  durable et assemblage fluent de smoothing restent distincts du profil résolu.

Travail et décisions à instruire AVANT code :
1. Inventorier les champs possédés/empruntés de NavigationSettings/Overrides,
   mouvements et following, leurs validates/copies, charges de travail et
   propriétaires. Tracer chaque sous-chaîne vers son service C++ actuel.
2. Comparer captures par valeurs, stockage PMR borné et arbre d'expressions
   immuable ; réutiliser les mécanismes existants. Documenter au moins trois
   sources indépendantes pertinentes, alternatives, unités, concurrence,
   échecs et limites avant le choix. L'architecture dans ce périmètre est déléguée.
3. Définir les limites de capture AVANT la copie de clés/passes/durées/poids :
   agrégation, allocation fixe et variable, travail parcouru, atomicité et
   durée de vie de l'upstream. Absence et zéro restent distincts ; pas de quota
   purement déclaratif, élargissement de permissions ou retry implicite.
4. Réaliser une sous-chaîne C++ stockable depuis les entrées hôte, sûre avec
   temporaires et réellement résolue par les propriétaires existants. Ne pas
   ajouter une façade Java pour contourner un manque natif, ni une classe par preset.
5. Déclarer la portée dans tools/test/DEVELOPMENT.md, qualifier trois à cinq
   catégories sur la seule tranche touchée : couches/valeurs, temporaires,
   versions/permissions, ressources/refus et réalisation des consommateurs.
   Mesurer les hot paths changés avec profils bornés si nécessaire, sans
   étendre un résultat Debug au débit de navigation ou au RSS.

Préserver les upstreams/licences, le document steering utilisateur et les
intégrations. Réutiliser les arbres et packages ; reconstruire tout consommateur
du layout C++ changé avant de l'exécuter. Archiver cette prochaine unité dans
les documents propriétaires puis remplacer ce bloc, sans journal ici.

Première action : lire les records et la résolution common/profile/request,
cartographier chaque emprunt et chaque copie avant de proposer la capture
typée la plus petite qui rapproche le grand chaînage C++ demandé.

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
