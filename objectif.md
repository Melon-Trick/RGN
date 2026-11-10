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
| Steering/gardes | NavigationProfileBuilder::Steering, SteeringRecipeBuilder, SteeringGuardBuilder et sélecteur | SteeringRecipe, SteeringGuard, SteeringPhase | Trois blocs fluents natifs qualifiés ; nouvelle façade et gardes durables restantes |
| Réalisation/évitement | MovementExecution/PathFollowing/AvoidancePhase | ouvertures/continuations/reçus | Préférence distincte de faisabilité |
| Monde/but/reprise | builders/sessions/régions | quatre chaînes rgn/dsl et services régionaux | Chaîne générale encore absente |

### Action courante — P34 : façade de steering et gardes durables

Contexte : le [premier raccord natif de steering](docs/build.md#native-profile-steering-subchain)
complète les trois blocs existants dans NavigationProfileBuilder. Le contrat,
ses alternatives et ses sources sont dans [l'architecture](docs/architecture.md#native-profile-steering-subchain).
Routing/smoothing et leurs façades restent qualifiés dans leur périmètre P33.
P34 et T172 ne sont pas clos : une recette fixe n'est pas un programme de
sélection durable, et un champ Java existant ne prouve pas la nouvelle sous-chaîne.

Prochaine réalisation :
1. Lire rgnNavigationProfileCompose, ses options/sections et les codecs Java.
   Comparer le raccord des DTO déjà présents et un descripteur C additionnel :
   mêmes collisions, origines, quotas/work, diagnostics et acquisition des recettes.
   Ne pas contourner un quota de capture/setup ou reproduire le résolveur en Java.
   Justifier le choix par au moins trois travaux indépendants avant code.
2. Exposer un contrat de famille Java de steering qui reflète le C++ qualifié,
   réutilise NativeProfileBuilder et la capture partagée existante, conserve les
   limites publiques et libère toutes acquisitions à la faute/au terminal/close.
   Ne pas créer un owner/transport/registre concurrent ni une fonction C par helper.
3. Instruire les gardes durables côté C++ avant leur nouvelle façade :
   SteeringGuards possède le programme, SteeringSelection emprunte encore
   choices/observations. Distinguer programme stable, recettes et réglages
   immuables, observations fraîches par appel, permissions et unique autorité.
   Ne jamais conserver ces spans/pointeurs comme programme de profil.
4. Choisir le plus petit raccord entre les propriétaires existants ; décrire
   capacités, dimensions, durées de vie, travail/PMR, fautes et partage, avec
   alternatives/limites et trois sources primaires revérifiées avant modification.
   Les gardes choisissent une préférence, le corps/monde courant et l'admission
   doivent encore vérifier la faisabilité. Aucune IA générale parallèle.
5. Déclarer trois à cinq catégories ciblées avant les tests : composition/ordre/
   couches, conditions/capacités, propriété/temporaires, ressources/refus/réentrance,
   réalisation Ground/Volume et continuité observée. Qualifier le nouveau contrat
   natif d'abord, puis le même comportement C/Java, direct et paquet réutilisé.

Première action : cartographier les entrées du transport vers steering/settings,
recipe et avoidance du proxy natif ; vérifier les coûts des phases et la durée
de vie d'une recette capturée avant de coder l'adaptation. Archiver chaque unité
terminée dans les documents propriétaires, retirer les chemins réellement remplacés
avec leurs consommateurs, puis poursuivre corps/mouvements/domaines, évitement/
reprise et agent/monde/but. Continuer sans nouvelle validation d'architecture.

Arbres/caches/paquets et FlameGraph sont réutilisés ; aucune campagne générale ou
copie SDK implicite. Préserver steering utilisateur et intégrations. Le compteur
global reste 17/22 tant que ses cinq obligations ouvertes ne sont pas prouvées.

### P34 — décision du raccord C/Java avant code

Les DTO C RgnNavigationSections, décodeurs et rapports existent déjà. Leurs
champs steering/steeringRecipe/steeringAvoidance représentent exactement les
valeurs/poignée de la sous-chaîne native qualifiée. Les options.configuration
représentent cependant une entrée capturée : y rabattre les nouveaux setters
fusionnerait deux déclarations de la même couche avant leur contrôle natif.
Cela perdrait collisions, phases de quota/travail et diagnostics.

Ajouter une seule entrée additive rgnNavigationProfileComposeSections, qui reprend
la signature Compose et reçoit en plus un RgnNavigationSections optionnel pour
les ajouts fluents. Réutiliser le même createProfile/resolve/composeProfile ;
Compose historique délègue avec absence d'ajouts, reste réel et utilisé. Aucun
nouveau layout, numéro d'ABI, opcode universel ou fonction C par setter.
Le masque requestedSections existant refuse explicitement les familles d'ajouts
pas encore raccordées ; actuellement seuls les trois blocs steering sont admis.
Une recette/évitement fourni sans déclaration de settings est invalide, comme
le proxy C++. Un pointeur nul ou ensemble vide ajoute zéro bloc.

Décoder avec readNavigationSections existant, ses crédits et contexte de frame,
puis appeler builder.steering/settings/recipe/avoidance natifs AVANT le terminal.
Aucune fusion des ajouts dans l'input capturé : resolveProfile reste seul arbitre
des collisions/origines/politiques et des valeurs physiques. Les quotas existants
capture/setup/PMR agrégé/travail/publication restent distincts et inchangés ;
les clés de recettes préconstruites restent partagées, pas de nouvelle table.

Java ajoute ProfileSteering dans motion/steering et steering(SteeringSettings)
sur le builder existant. Réutiliser les records NavigationSections.SteeringSettings
et Avoidance, les codecs existants et ProfileCompositionState ; pas de calcul
ou résolveur Java. Les valeurs sont capturées par setter, settings déclaré une
fois, puis recipe/avoidance remplaçables avant terminal. La recette est acquise
par share natif avant publication, comme configuration ; son utilisateur peut
fermer immédiatement. Deux rôles fixes, au plus un handle capturé et un handle
fluent, y compris si leurs déclarations entrent en collision ensuite. Ce plafond
structurel borne les contrôles fixes hors payloads/VM ; pas de liste de recettes.

Le terminal emprunte les deux capacités jusqu'à retour, sous la même garde.
Close/faute/terminal tentent de libérer toutes les acquisitions ; une fermeture
refusée conserve son propriétaire pour close explicite et ne masque pas la cause
initiale. Encodeur d'ajouts = NavigationSectionsWire, sur le SegmentAllocator
agrégé existant ; absence = aucun buffer d'ajouts. Le nouveau symbole manque
explicitement sur une ancienne bibliothèque : aucun fallback de comportement.

Alternatives écartées : modifier la taille d'un struct ABI 5 existant, donner un
sens caché aux champs reserved, merger en Java avant validation, doubler le
transport par famille, ou persister des vues de gardes/observations. Cette unité
n'expose pas des gardes durables non encore natives.

Trois travaux indépendants revérifiés :
- [Oracle Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
  et [Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
  signatures ABI, symboles et portées des buffers. Un seul travail FFM, pas deux
  sources indépendantes ; ne garantit pas la durée de vie d'un handle C opaque.
- [WG21 shared_ptr](https://eel.is/c++draft/util.smartptr.shared) :
  plusieurs propriétaires d'un payload immuable, ressource upstream distincte ;
  justifie l'acquisition indépendante des deux rôles sans duplication des clés.
- [David Abrahams, Exception-Safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  acquisition avant publication, retrait de toutes les ressources sous faute,
  invariants préservés ; aucun crédit remboursé ou grant renouvelé implicitement.

Étendre les cinq catégories C section-request/profile-steering et Java
ProfileCompositionContract : valeurs/couches, propriété/fermeture, permissions/
collisions, quotas/erreurs/réentrance, réalisation Ground/Volume. Générer FFM sur
les deux OS, réutiliser les paquets et régressions directement concernées ; pas
de nouveau SDK/campagne kernel/Studio/Paper ni affirmation sur les gardes durables.

Le [refus précoce de réentrance](docs/build.md#profile-composition-reentrancy)
est maintenant transmis sans décoder un rapport non écrit. Pour le raccord à
deux acquisitions, préserver aussi la cause initiale si une fermeture est refusée,
et retirer un profil publié avant une faute de fermeture plutôt que le perdre.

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
