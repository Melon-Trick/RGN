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

### Action courante — P31c : capture durable des sous-chaînes C++

Contexte : la [création de profil](docs/kernel.md#native-profile-composition)
et les [demandes couplées](docs/kernel.md#native-profile-requests) sont définies
dans le C++ et consommées par C/Java. Les permissions, révisions, plafonds
simultanés et inspections passent leurs [qualifications ciblées](docs/build.md#native-profile-requests).
Ces terminaux possèdent leurs résultats mais demandent encore une configuration
pré-résolue ; ils ne réalisent pas le grand chaînage demandé par l'utilisateur.

L'exemple à rejoindre reste un profil composé depuis corps/définition hôte,
catalogue et sélection explicite, routing/réparation, smoothing ordonné,
steering multi-axes et conditions, évitement, reprise et limites, puis une
demande agent/monde/but qui ouvre les propriétaires existants. Java expose
le même contrat ; ne pas ajouter de feature fluent Java pour combler une
lacune du noyau ni changer cette cible en API de snapshots pré-résolus.

Constats à traiter :
- NavigationConfigurationBuilder emprunte common/profile/request/base,
  sélection/overrides et durées jusqu'au terminal. NavigationBuilder emprunte
  configuration/registres et plusieurs collections. Une copie de record avec
  span/string_view n'acquiert aucun propriétaire supplémentaire.
- Les snapshots résolus possèdent leurs tables et clés, mais les records
  string/vector standard restent hors des compteurs PMR. La configuration
  elle-même est encore une grosse valeur copiée : la sonde MinGW P31b donne
  1456 octets inline, sans les allocations de clés/passes. Les copies de profil/
  plan ne doivent pas imposer ces duplications pour chaque agent sans examen.
- Les recettes et gardes ont déjà des propriétaires immuables sous quotas.
  Les gardes/choix d'une sélection conditionnelle ne sont pas encore une section
  de profil durable. Les observations, cibles courantes, voisins et permissions
  propres à une proposition ne sont pas de la configuration à figer.
- MovementBody est une identité d'agent hôte. Ne pas confondre un gabarit/
  des capacités réutilisables de profil avec ce corps actif ou sa dernière
  observation. Préserver les requêtes hôte sur sa géométrie/physique réelle.

Travail :
1. Cartographier les allocations/copies et emprunts du chemin
   common -> profile -> request -> plan/session, en lisant les propriétaires
   actuels et leurs consommateurs. Distinguer données déjà partagées, valeurs
   standard copiées, collections non résolues et observations par agent.
   La cartographie de départ reste [celle du propriétaire d'architecture](docs/architecture.md#native-profile-composition).
2. Définir la première vraie capture de sous-chaînes depuis les données hôte,
   par les propriétaires existants. Examiner le partage immuable des valeurs
   de configuration complètes, les durées de vie des temporaires et les quotas
   de capture/résolution (travail, clés, passes, choix/durées, poids, octets).
   Un quota fourni seulement au terminal ne borne pas magiquement les copies
   faites par des setters antérieurs. Auditer aussi le travail linéaire des
   copies/validations standard : les crédits de parcours et compteurs PMR de
   tables ne sont pas à eux seuls un plafond CPU/mémoire du profil entier.
   Éviter un propriétaire/résolveur parallèle.
3. Comparer valeurs détenues, captures allouées sous PMR et snapshots partagés,
   avec alternatives, coût des contrôles/allocateurs, erreurs, concurrence,
   révisions et capacités. Revérifier au moins trois sources primaires
   indépendantes pertinentes et consigner les décisions AVANT code.
   Aucun nouveau choix d'architecture ne nécessite de validation étape par étape.
4. Implémenter en C++ d'abord : un chaînage stockable, sûr avec temporaires,
   qui compose réellement common/profil/demande et les services déjà disponibles.
   La stratégie de recherche/réparation, passes/modes et conditions gardent
   leurs familles ; pas de wrapper par preset ou calcul Java concurrent.
   Retirer les chemins remplacés avec les consommateurs dont la parité est
   prouvée, en inspectant builds/CI/scripts/tests et en évitant les binaires
   périmés. Ne pas supprimer GroundProfile spécialisé sans remplacement prouvé.
5. Qualifier trois à cinq catégories sur la partie changée : valeurs/types et
   couches, temporaires/copies/partage, permissions/versions/substitution,
   capture sous ressources bornées/refus atomiques, réalisation physique des
   consommateurs directs. Reprendre ensuite le même contrat dans C/Java.
   Réutiliser les arbres et packages, sans campagne générale. Profilage/
   FlameGraph si les calculs/hot paths changent ; pas de claim CPU/RSS sans preuve.

L'unique autorité et ses grants restent ceux des services actuels. Aucun budget
implicitement renouvelé, retry caché, mouvement walk/jump/dash de kernel ou option
pour un service absent. Ne pas figer le monde courant dans le profil partagé.
La sélection conditionnelle durable et toutes les portions du grand chaînage
restent dans la fin de T172, même si la première modification ne les achève pas.

Première action : lire le stockage/copie de NavigationConfiguration, son
résolveur et les captures des builders, puis consigner une tranche native
de partage/capture qui rapproche directement le grand profil utilisateur.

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
