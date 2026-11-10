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
| Steering/gardes | SteeringRecipeBuilder, SteeringGuardBuilder, Composition et sélecteur | SteeringRecipe, SteeringGuard, SteeringPhase | Choix fixe C++/C/Java qualifié ; chaînage possédé global et gardes durables restant |
| Réalisation/évitement | MovementExecution/PathFollowing/AvoidancePhase | ouvertures/continuations/reçus | Préférence distincte de faisabilité |
| Monde/but/reprise | builders/sessions/régions | quatre chaînes rgn/dsl et services régionaux | Chaîne générale encore absente |

### Action courante — P34 : steering/gardes du profil, C++ en premier

Contexte : les [sous-chaînes routing/smoothing natives et leur façade Java](docs/build.md#java-profile-subchains)
sont qualifiées avec acquisitions de recette, diagnostics et consommateurs
physiques. Les décisions P33 sont archivées dans [leur propriétaire](docs/architecture.md#java-profile-subchains).
Le périmètre T172 reste le grand chaînage natif complet et sa parité Java ;
aucune nouvelle case globale n'est fermée par ce seul raccord (17/22).

Écart à traiter : SteeringRecipeBuilder et SteeringGuardBuilder sont déjà natifs,
mais leur composition détenue avec les réglages du profil et l'observation
courante reste distincte des sous-chaînes routing/smoothing. Une recette fixe
capturée ne prouve pas des gardes durables ni un programme de contrôle complet.
Ne pas déplacer le prochain choix dans Java avant son contrat C++.

Prochaine réalisation :
1. Cartographier NavigationProfileBuilder/ProfileComposition,
   NavigationConfigurationInput/Overrides, SteeringRecipe/SteeringGuards et les
   ouvertures prepareSteeringPhase/continuation. Distinguer programme immuable,
   observations par appel, permissions et unique autorité physique.
2. Choisir le plus petit raccord natif possédé vers les propriétaires existants :
   sous-chaîne de famille et/ou valeurs déjà capturées. Ne pas recopier les axes,
   l'évaluateur de gardes, le résolveur ou les mécanismes d'autorité. Éviter les
   fichiers qui ne font qu'aliaser une factory. Les entrées nécessaires ne sont
   pas obsolètes parce que le vocabulaire fluent n'est pas terminé.
3. Avant code, documenter chaque choix, alternatives, limites et trois travaux
   primaires indépendants pertinents, revérifiés. Préciser capacités, dimensions,
   références/lifetimes, travail/PMR, fautes et partage. Une garde choisit une
   préférence ; le corps, la géométrie, le monde courant et l'admission la vérifient.
4. Déclarer trois à cinq catégories ciblées dans tools/test/DEVELOPMENT.md :
   composition/ordre/couches, conditions et capacités, propriété/temporaires,
   ressources/refus/réentrance, réalisation Ground/Volume et continuité observée.
   Implémenter et qualifier d'abord le C++, puis adapter le même contrat C/Java.
5. Archiver les preuves dans les documents propriétaires, actualiser couverture
   et backlog uniquement avec les résultats observés, commit/push segmentés,
   puis poursuivre corps/mouvements/domaines, évitement/reprise et agent/monde/but.

Première action : examiner les sources/propriétaires ci-dessus et leurs tests
existants, puis consigner une décision concrète sourcée avant de modifier leur
contrat. Réutiliser arbres, caches et paquets ; aucune campagne générale ni copie
SDK implicite. Le steering utilisateur, les intégrations et FlameGraph restent
préservés. Continuer sans nouvelle validation d'architecture dans le produit autorisé.

### P34 — décision native avant code

Audit source : NavigationSettings/Overrides possèdent déjà steering,
steeringRecipe et steeringAvoidance. NavigationConfigurationInput::resolveProfile
assemble des blocs disjoints dans la même couche. Le storage privé
ProfileComposition ne possède actuellement que routing/réparation/smoothing.
SteeringSettings et AvoidancePhaseSettings sont des valeurs fixes ; SteeringRecipe
est une poignée immuable partagée. SteeringGuards possède le programme, mais
SteeringSelection emprunte encore ses choix/observations et son view de gardes.
Cette dernière vue n'est pas un programme de profil durable.

Réaliser d'abord le raccord natif des trois blocs existants par
builder.steering(settings).recipe(recipe).avoidance(settings).end().build(...).
Proxy par valeur dans NavigationProfileBuilder, même parent nommé, accès rvalue
interdit comme routing/smoothing. Settings est déclaré une seule fois ; recette
et évitement peuvent être remplacés avant terminal. Les setters copient leurs
valeurs/poignées immédiatement sous la garde et le grant de composition existants.
Pas de nouveau registre, résolveur, protocole d'autorité ou fichier d'alias.

Le storage PMR conserve au plus une valeur de chaque bloc ; sa taille fixe est
comptée dans maximumBytes. Aucun nouveau caractère de clé n'est copié par recipe :
son payload existant et son upstream gardent leur durée de vie et leurs compteurs
propres. Chaque mutation et adaptation terminale consomme un crédit structurel ;
O(1) temps/stockage nouveau hors refcount, allocateur et retrait du payload partagé.
Le terminal passe ces trois blocs à resolveProfile, qui refuse les collisions
avec la capture, même si les valeurs sont égales, et conserve origines/politiques.
Les validateurs natifs existants restent seuls responsables des valeurs physiques.

Alternatives écartées : ajouter un second builder de profils (protocole dupliqué),
reconstruire les axes de recette (copie/pas de nouvelle capacité), conserver des
références de settings (dangling), ou recopier ces valeurs dans Java avant leur
contrat C++. Persister SteeringSelection tel quel est aussi exclu : il contient
des spans/pointeurs sur observations courantes. Les gardes durables restent à
composer ensuite avec leurs propriétaires ; ce premier raccord ne les prétend pas
réalisées et ne clôt ni P34 ni T172. La faisabilité/admission demeure observée.

Quatre travaux indépendants revérifiés avant code :
- [C++ Core Guidelines I.4 et ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  types de rôle et détention explicite ; motive le proxy typé sans nouveau moteur.
- [WG21 shared_ptr](https://eel.is/c++draft/util.smartptr.shared) :
  copie du propriétaire partagé, pas duplication du payload. Ne possède pas
  automatiquement la ressource upstream utilisée par un objet alloué en PMR.
- [David Abrahams, Exception-Safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  invariants et publication sous faute. Le grant consommé n'est pas remboursé ;
  les callbacks d'allocateur/désallocation restent couverts par la garde existante.
- [Craig Reynolds, Steering Behaviors, GDC 1999](https://www.red3d.com/cwr/steer/gdc99/) :
  distinction sélection, steering et locomotion. Motive les observations par appel
  et la validation physique séparée ; ne prouve pas notre sûreté ni un algorithme ORCA.

Portée préalable : étendre les cinq catégories navigation-profile-fluent dans
le témoin existant : valeurs/couches, propriété/temporaires, permissions/collisions,
ressources/réentrance et consommateurs physiques Ground/Volume. Régressions
profil/capture et steering-recette directement concernées, deux OS/arbre réutilisé.
Aucun nouveau binding/ABI avant qualification native ; publier ensuite le même
contrat, sans l'annoncer déjà couvert par les tests Java P33.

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
