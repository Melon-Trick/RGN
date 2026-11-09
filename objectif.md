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
| Routing/réparation | NavigationProfile et registres/NavigationBuilder | routing/repair et sessions | Sous-chaîne native bornée qualifiée ; façade C/Java à raccorder |
| Smoothing | SmoothingSettings.chain et SmoothingRegistry | PlanSmoothing.Settings | Sous-chaîne native then qualifiée ; façade C/Java à raccorder |
| Steering/gardes | SteeringRecipeBuilder, SteeringGuardBuilder, Composition et sélecteur | SteeringRecipe, SteeringGuard, SteeringPhase | Choix fixe C++/C/Java qualifié ; chaînage possédé global et gardes durables restant |
| Réalisation/évitement | MovementExecution/PathFollowing/AvoidancePhase | ouvertures/continuations/reçus | Préférence distincte de faisabilité |
| Monde/but/reprise | builders/sessions/régions | quatre chaînes rgn/dsl et services régionaux | Chaîne générale encore absente |

### Action courante — P33 : parité C/Java de la composition native

Contexte : [les sous-chaînes natives routing/smoothing](docs/kernel.md#native-profile-subchains)
sont qualifiées sur les registres/parcours Ground et Volume et leur propriétaire
reste NavigationProfileBuilder. Le [transport reconstruit et ses consommateurs](docs/build.md#native-profile-subchains)
restent compatibles, mais ne proposent pas encore ce nouveau contrat. U25 exige
C++ comme source et le même contrôle accessible depuis les bindings.

Le périmètre reste T172 entier : profil complet avec corps/mouvements/domaines,
recherche/réparation, smoothing/steering, conditions/évitement/reprise, limites,
agent/monde/but et réalisation. La parité de cette tranche ne réduit pas ce but.

Audit à poursuivre AVANT code :
1. Lire resolveProfile dans le transport et les builders Java de familles.
   L'actuel C traduit un commun et des NavigationOverrides profil, résout le
   snapshot, puis utilise le mode historique du builder natif. Le nouveau mode
   natif attend un common capturé et possède sa couche de profil : ne pas perdre
   les blocs typés existants ni contourner son refus des doubles rôles.
2. Définir le raccord natif minimal qui préserve TOUS les blocs déjà exposés,
   permissions, origines, versions et quotas, sans assembler un profil parallèle
   dans C/Java ou appliquer les surcharges dans le commun pour les masquer.
   Instruire tout complément natif nécessaire au même propriétaire, avec
   alternatives, limites et trois sources primaires indépendantes avant code.
3. Capturer les données/owners lors des appels fluent, protéger pins/arènes/
   fermetures/réentrance et lier chaque PMR durable au bon owner. Pas de span
   temporel retenu, perte de précision, quota uniquement déclaratif ou source
   de défauts Java séparée du C++. Distinguer setup, tables et publication standard.
4. Raccorder les chaînes Java par famille au contrat C issu du kernel ; même
   contrôle disponible en direct si la façade fluide ne le couvre pas encore.
   Retirer seulement les chemins remplacés avec tous leurs consommateurs
   après audit builds/CI/scripts/tests. Aucun calcul de recherche/lissage en Java.
5. Déclarer une qualification ciblée de trois à cinq catégories : valeurs/ordre/
   couches, propriété/fermetures, permissions/versions/substitution, ressources/
   refus atomiques, effets physiques/direct et package. Rebuild complet des seuls
   consommateurs de toute ABI/layout modifié ; pas de campagne générale ou Paper.

Les sous-chaînes actuelles sont des proxies empruntés à un parent nommé ; leurs
retours sont des valeurs, leurs clés sont possédées. Les grants setup et build
ne deviennent pas des autorisations physiques. Les copies/capacités standard de
publication restent hors des compteurs PMR spécialisés ; aucune promesse mémoire
globale ou de naturalité générale ne peut être déduite des tests actuels.

Préserver steering utilisateur, licences et intégrations ; réutiliser arbres,
caches et paquets. Consigner les choix ici avant code, documenter les résultats
dans les propriétaires puis commit/push segmentés. L'objectif reste actif
et le compteur global reste 17/22 tant que les obligations ouvertes ne sont pas prouvées.

Première action : cartographier les blocs du profil C/Java vers les deux modes
natifs et choisir la voie de composition qui préserve leur sémantique complète.

### P33 — décision de raccord instruite avant code

L'audit du transport confirme douze sections natives : strategy, search, checks,
sequence, execution, path, incremental, steering, smoothing, following,
steeringAvoidance et steeringRecipe. Les options communes et la couche profil
restent distinctes ; la réparation possède sa révision et son snapshot. Les
catalogues/sélections ont déjà leur capture bornée. Le transport ne doit pas
transformer une section de profil en réglage commun pour satisfaire le builder.

Premier complément nécessaire : le constructeur composé accepte aussi un input
capturé common + profile, seulement lorsque sa révision profil correspond
exactement à celle du constructeur. Ses sous-chaînes complètent cette UNIQUE
couche avec des sections disjointes. Deux déclarations du même bloc sont une
erreur, même si leurs valeurs paraissent égales : pas de priorité implicite,
fusion récursive ou valeur invalide masquée. Base, requête et movementRequest
restent refusés. L'ancien cas de refus pour deux révisions de profil reste refusé.
Les origines communes/profil et les permissions de requête restent celles du
résolveur canonique. Une absence hérite ; zéro est conservé.

L'assemblage privé transfère les sections déjà possédées, sans nouveau catalogue
de sections ni propriétaire. Les douze champs typés sont parcourus une fois sous
le grant de résolution : O(F), F fixé par NavigationOverrides, et O(1) mémoire
auxiliaire ; capture/adaptation des clés, passes, poids et publication gardent
leurs coûts et plafonds distincts. Les snapshots ne retiennent pas le grant.
Les PMR et modèles partagés gardent leurs durées de vie existantes. Aucun ABI C
ni layout public n'est ajouté dans ce premier complément ; le raccord C/Java
suivant devra publier des quotas de capture/composition explicites, sans inventer
de plafonds dérivés cachés à partir du nombre de sections.

Alternatives écartées : rabattre les surcharges dans common perd les origines ;
laisser C/Java fusionner créerait une deuxième sémantique ; conserver un snapshot
déjà résolu comme base du nouveau constructeur masque le rôle et ne transmet pas
les entrées capturées ; une priorité last-wins entre deux déclarations du même
profil rend les erreurs dépendantes de l'ordre d'adaptation. La complétion
disjointe est un choix RGN, pas une règle universelle des sources suivantes.

Trois travaux primaires indépendants revérifiés pour ce raccord :

- [C++ Core Guidelines, I.1/I.4/I.5 et R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  contrats typés, préconditions explicites et propriété gérée par les ressources.
  Motive le même record natif et le refus explicite des collisions ; ne prescrit
  ni nos révisions ni la stratégie de fusion choisie.
- [OMPL, Planner, setup/checkValidity/setProblemDefinition](https://ompl.kavrakilab.org/classompl_1_1base_1_1Planner.html) :
  distingue paramètres, problème, préparation et recherche ; changer un problème
  peut exiger de vider l'état. Motive la conservation des rôles et validations
  du propriétaire existant ; OMPL n'apporte pas nos quotas ou profils immuables.
- [Oracle Java 25, Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
  portée temporelle, fermeture et confinement des segments. Le prochain binding
  doit capturer avant fermeture et respecter les propriétaires ; une référence
  Java ou un proxy fluent ne prolonge pas automatiquement un pointeur C. Cette
  source ne définit pas la composition des sections natives.

Qualification de ce complément avant raccord : étendre les cinq catégories
fluent existantes, garder les cinq capture et les consommateurs smoothing
directs. Vérifier toutes les sections, collisions, révisions/rôles, durées de vie,
permissions et limites atomiques, puis recherches/préparations Ground/Volume
avec ces inputs. Ce résultat ne qualifiera pas encore une nouvelle façade Java.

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
