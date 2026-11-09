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
| Routing/réparation | NavigationProfile et registres/NavigationBuilder | routing/repair et sessions | Terminaux natifs possédés qualifiés ; entrées capturables ; vocabulaire routing à composer |
| Smoothing | SmoothingSettings.chain et SmoothingRegistry | PlanSmoothing.Settings | Passes capturables ; assemblage fluide de famille absent |
| Steering/gardes | SteeringRecipeBuilder, SteeringGuardBuilder, Composition et sélecteur | SteeringRecipe, SteeringGuard, SteeringPhase | Choix fixe C++/C/Java qualifié ; chaînage possédé global et gardes durables restant |
| Réalisation/évitement | MovementExecution/PathFollowing/AvoidancePhase | ouvertures/continuations/reçus | Préférence distincte de faisabilité |
| Monde/but/reprise | builders/sessions/régions | quatre chaînes rgn/dsl et services régionaux | Chaîne générale encore absente |

### Action courante — P32 : sous-chaînes natives de routing et smoothing

Contexte : le [snapshot résolu partagé](docs/kernel.md#shared-navigation-configuration)
et la [capture native des entrées non résolues](docs/kernel.md#captured-navigation-input)
donnent des propriétaires durables aux données. La résolution canonique conserve
permissions, révisions et validation physique. Ce socle ne fournit pas encore le
vocabulaire de grands chaînages demandé. U19/U24/U25 imposent sa définition C++
avant sa façade Java ; T172 et les cinq obligations globales restent ouverts.

Cible de cette action : rendre lisible et stockable la composition recherche/
réparation et l'ordre des passes de smoothing, en la raccordant au profil natif
et à sa résolution existante. Exemple produit à rejoindre : routing choisit
A*/Dijkstra et éventuellement LPA*/D* Lite/D* ; smoothing enchaîne explicitement
shortcut, Catmull–Rom, gradient ou spline naturelle. Ces clés sélectionnent les
vrais registres/algorithmes ; aucune fabrique par alias ou option factice.
Le profil complet, steering/gardes, reprise et agent/monde/but restent la cible
de T172, sans réduction à ces deux familles.

Décisions à instruire AVANT code :
1. Lire NavigationProfileBuilder, NavigationRepairSettings, SmoothingSettings et
   les registres. Définir le raccord d'un input capturé au profil, sans exiger
   que l'utilisateur résolve manuellement chaque section ni recopier les règles.
2. Choisir un assemblage typé et des owners de clés/passes dès leur acquisition.
   Les quotas donnés seulement après les setters ne couvrent pas des copies
   antérieures. Comparer valeurs, contexte de composition et expressions bornées,
   avec au moins trois sources primaires indépendantes, alternatives et limites.
   Réutiliser la capture/résolution disponibles ; pas de moteur de profils parallèle.
3. Préserver ordre/absence/zéro, paramétrage de chaque famille, stratégies
   extensibles et erreurs exactes du terminal. Les préférences de stratégie ne
   prouvent aucune capacité physique. Garder conditions et observations actives
   séparées des valeurs de profil ; pas d'autorité/grant retenu ou renouvelé.
4. Produire un usage C++ fluide réellement consommé par le profil et un parcours.
   La syntaxe finale peut évoluer dans le périmètre délégué, avec justification ;
   ne pas ajouter le chaînage dans Java pour contourner une lacune native.
5. Déclarer les tests ciblés avant implémentation : valeurs/ordre/couches,
   temporaires/partage, substitutions/permissions, quotas/refus et réalisation
   des consommateurs directs. Mesurer tout hot path effectivement changé, sans
   confondre compteur logique, PMR, RSS et vitesse globale.

Limites existantes à ne pas masquer : la matérialisation de settings standard
et leur publication restent hors du compteur PMR de capture ; les algorithmes
et le profil résolu gardent leurs propres ressources. Le nouveau vocabulaire
doit expliciter ses coûts et borner ses acquisitions, puis préparer le même
contrat pour C/Java. Ne pas présenter une sous-chaîne comme le DSL entier.

Préserver le document steering utilisateur, les licences et intégrations ;
réutiliser les arbres/outils. Consigner décisions ici avant code, qualifier
trois à cinq catégories, documenter dans les propriétaires puis commit/push
par unité. Remplacer ce bloc à la fin, sans journal d'actions closes.

Première action : lire les deux familles et le profil, puis écrire leur
composition et les limites d'acquisition à partir des owners désormais disponibles.


#### Décision P32 — un propriétaire de profil, deux sous-chaînes, avant code

Audit : les registres portent déjà les vrais calculs. SmoothingSettings possède
une sélection/chaîne standard ; son validateur et SmoothingRegistry garantissent
ordre, ressources et réalisation. NavigationProfileBuilder assemble déjà le
statique et la réparation ; NavigationConfigurationInput possède les données
hôtes mais ne peut pas encore recevoir la couche fluide d'un nouveau profil.
Le seul consommateur externe du layout de NavigationProfileBuilder est le
transport C navigation_profile.cpp ; Studio n'utilise pas ce builder.

Choix :
- Enrichir NavigationProfileBuilder, sans second moteur ni classe par preset.
  Un constructeur de composition reçoit un input commun capturé, les révisions
  de profil/effective, limites, grant de setup et upstream durables.
  routing().search(key, SearchLimits).repair(key, resources, revision).end()
  et smoothing(settings).then(key).then(key).end() écrivent dans SON stockage.
  Les proxies de famille empruntent ce builder, sans données/autorité autonome ;
  le builder doit leur survivre. Les clés sont copiées immédiatement sous quota,
  y compris depuis des temporaires. Un profil publié ne retient aucun proxy/grant.
- Cette syntaxe end() est un choix local de composition pour un seul owner, pas
  une norme prescrite par les sources. Les valeurs publiées restent celles du
  profil natif. Pas d'AST/callback général ou d'interpréteur supplémentaire.
  Les opérateurs/conditions et le grand agent/monde/but restent dans T172.
- Le nouvel input de composition accepte un common capturé (catalogue et sélection
  possibles), sans base/profil/requête déjà attachés. Insérer exactement UNE
  couche de profil au terminal ; refuser les doubles rôles, plutôt que masquer
  une couche invalide ou refaire un merge implicite. L'entrée resolve publique
  existante garde ses trois couches. Le raccord de profil est privé aux owners.
- La recherche et les passes héritent si la sous-chaîne n'est pas utilisée ;
  chaque search remplace sa section entière, chaque repair sa paire clé/ressources,
  then ajoute une passe dans l'ordre, doublons conservés. Une déclaration
  smoothing exige settings sans sélection préalable et un maximumPasses explicite ;
  zéro passe après sa sélection est invalide. Pas de defaults comportementaux.
  Pas de consultation/création de solveur au setup : les clés restent extensibles
  et l'absence d'un plugin est refusée par le registre au moment réel d'utilisation.
- Un seul nouveau bloc privé PMR, avec QuotaResource/SharedResourceAllocator
  existants : limite de caractères pour recherche/réparation/passes cumulées,
  limite de passes et octets vivants/pic, contrôle de quota rapporté séparément.
  Les settings copiés au setup sont fixes, leurs strings/vector restent vides.
  Partager l'adaptation fixe du smoothing avec la capture existante.
  Changer une clé remplace ses caractères dans la somme ; croissance et
  capacité réelles restent dans la limite d'allocation.
- Setup : O(K+P) en caractères/passages ajoutés et O(K+P) mémoire plus état fixe.
  Régler une clé remplaçante charge tous ses nouveaux caractères, pas seulement
  la différence. Grant chargé AVANT copie/croissance ; faute latching, garde
  busy et refus des réentrances. Le grant setup survit au premier build, qui
  scelle ce mode de builder (même en échec), sans retry ou renouvellement caché.
  Le mode historique configuration(snapshot)/repair garde son contrat existant.
  Mélanger un setter historique et le nouveau mode est refusé explicitement.
- Build matérialise les clés/passes vers les records canoniques sous SON grant
  explicite, ajoute la couche native de profil, puis reprend l'assemblage existant
  de réparation. Les permissions de stratégie/incrémental ne sont pas accordées
  implicitement. Réserver les tables du second résultat avec le restant après le
  premier et réutiliser le calcul de pic/totaux existant ; aucune publication
  partielle. Source, grant et les réglages standard gardent leurs contrats.
- Les capacités/métadonnées standard de matérialisation/publication, blocs
  hérités et coûts allocateurs restent hors du compteur PMR de setup. Ce n'est
  ni une borne RSS agrégée, ni un gain CPU annoncé. Dernière libération non O(1).
  Les profils/sessions et phases physiques continuent d'utiliser les owners actuels.
- Le layout du builder C++ change : rebuild du transport et de ses témoins C/JVM
  directs/paquet avant exécution ; ABI C opaque inchangée, pas de génération FFM.
  Aucun Studio/Paper qualifié par cette tranche ; Java ne définit aucun DSL nouveau.

Alternatives : plusieurs sous-builders propriétaires dupliqueraient états/quotas
pour deux familles simples ; des clés empruntées ou copiées dans std::string avant
limites perdraient la garantie d'acquisition. Réécrire les solveurs ou ajouter des
alias par algorithme serait hors besoin. Un arbre d'expressions et des callbacks
peuvent servir aux opérateurs futurs, mais ne remplacent pas l'ownership des données.
Le coût est une syntaxe de retour end() et une durée de vie explicite des proxies ;
ne pas les annoncer comme des sous-expressions autonomes stockables.

Sources primaires indépendantes revérifiées :
- [Nav2 Smoother Server](https://docs.nav2.org/rolling/configuration_and_development/configuration_guide/core_servers/configuring_smoother_server/)
  et [Simple Smoother](https://docs.nav2.org/rolling/configuration_and_development/configuration_guide/smoother_plugins/configuring_simple_smoother/) :
  plugins C++ partageant les ressources ; un smoothing géométrique peut casser
  une faisabilité cinématique. RGN garde sa réalisation physique obligatoire.
  Deux pages d'UN même projet, aucune dépendance Nav2 ajoutée.
- [OMPL PathSimplifier](https://ompl.kavrakilab.org/classompl_1_1geometric_1_1PathSimplifier.html) :
  plusieurs opérations de simplification, chacune avec validité et limites,
  raccourcissement distinct du lissage. Appui à l'ordre explicite dans le même
  service ; ni preuve de nos mouvements déclarés ni autorisation de retirer leurs tests.
- [WG21 memory_resource](https://eel.is/c++draft/mem.res) :
  allocation et propagation PMR, owner de ressource durable. N'impose ni end(),
  ni nos unités de travail ; ne rend pas les callbacks/allocateurs thread-safe.
- [David Abrahams, Exception-Safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  préparation puis publication tout-ou-rien et fautes à chaque allocation.
  Les crédits ne sont pas remboursés ; aucun Boost ajouté.

Qualification prévue : cinq catégories fluent (composition, lifetime, permissions,
resources, consumers), sous-chaînes sans défaut, deux recherches et trois réparations,
ordre réel de passes et substitutions, temporaires et fermetures, plafonds exacts
puis réduits, chaque allocation fautive, busy/réentrance/seal et effets des services
physiques existants. Régressions directes du profil, capture et smoothing, puis
23 C et 13 tâches JVM/OS après rebuild du layout concerné. Arbres/paquets réutilisés.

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
