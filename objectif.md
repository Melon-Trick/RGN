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
| Steering/gardes | NavigationProfileBuilder::Steering, SteeringRecipeBuilder, SteeringGuardBuilder et sélecteur | ProfileSteering, SteeringRecipe, SteeringGuard, SteeringPhase | Trois blocs natifs/C/Java, programme imposé par profil natif et owner C qualifiés ; profils de programme C/Java et façade restants |
| Réalisation/évitement | MovementExecution/PathFollowing/AvoidancePhase | ouvertures/continuations/reçus | Préférence distincte de faisabilité |
| Monde/but/reprise | builders/sessions/régions | quatre chaînes rgn/dsl et services régionaux | Chaîne générale encore absente |

### Action courante — P35c2b : programme dans les couches et profils C

Contexte U04/U06/U19/U25 : le programme est déjà possédé et imposé par le profil
C++, avec sélection/acquisition unique et même autorité. Son
[owner C et sa préférence acquise](docs/kernel.md#steering-program-transport)
sont maintenant qualifiés ; [décisions/sources](docs/architecture.md#steering-program-transport)
et [preuves Windows/Linux](docs/build.md#steering-program-transport)
sont archivées. Le transport ne remplace pas le grand chaînage et ne qualifie
pas une façade publique Java de programme. Backlog global 17/22 inchangé.

Écart courant : introduire le même choix natif dans common/profile/request et
les sous-chaînes C, sans changer les layouts ABI 5 existants ni ajouter un
résolveur. Le programme entier remplace une recette entière sous la permission
steeringChoice existante. Les limites et provenances restent celles du kernel.

Audit actuel à poursuivre :
- navigation_sections.cpp requestedSections/readNavigationSections ne voient
  que le pointeur steeringRecipe de RgnNavigationSections ; les origines
  natives steeringChoice utilisent déjà le bit C historique de recette.
- navigation_profile.cpp compose ne raccorde que fixedRecipe dans la sous-chaîne
  Steering. Son resolve compose capture/configuration et additions distinctes ;
  ne pas court-circuiter les collisions, révisions, permissions ou les quotas.
- RgnNavigationProfileInput/options/Sections/ProfileSections/Composition sont
  des layouts publics déjà consommés. Ne pas ajouter un champ silencieusement
  ou réinterpréter un réservé. Préserver les anciens entrypoints/symboles.
- InspectSections remplit aujourd'hui les autres champs avant de refuser un
  choix programme non représentable. Le nouveau raccord doit préserver son
  contrat de sortie effacée au refus ; contrôler avant publication ou produire
  un snapshot atomique, sans laisser de pointeurs partiellement publiés.
- ProfileSteering est dans la famille Java motion/steering, et
  NativeNavigationProfile dans internal/runtime/profile. Les gardes Java sont
  des arbres de données ; elles n'ont pas d'owner SteeringGuards natif.
  Réutiliser pins/share/close et codecs de familles au raccord futur.

Prochaine réalisation :
1. Lire les parcours Create/ComposeSections/ResolveSections/InspectSections,
   l'encodage commun/profil/requête et leurs consommateurs. Définir le wire
   additif minimal du choix complet, ses durées de vie et son inspection ;
   documenter alternatives, limites et trois sources primaires indépendantes
   avant d'implémenter le nouveau contrat. Pas de nouvelle validation utilisateur.
2. Copier/partager le programme natif avec le même owner-thread et les mêmes
   règles CallGuard que la recette ; acquérir avant publication. Réutiliser
   readNavigationSections et les résolveurs existants, puis sélectionner
   recipe/program dans le builder natif. Aucun parcours de résolution parallèle.
3. Couvrir common, profil capturé, sous-chaîne de profil et requête : remplacement
   entier permis/interdit, collision, origine/révision et snapshot de réparation
   cohérents. Inspecter le choix sans le convertir en recette fixe ni contourner
   ses conditions. Fermeture de toutes les sources avant usage du profil dérivé.
4. Qualifier cinq catégories ciblées C : valeurs/couches, permissions/refus,
   propriété/thread/réentrance, ressources, consommateurs du profil et inspection.
   Déclarer le scope dans tools/test/DEVELOPMENT.md avant tests. Régénérer FFM et
   vérifier les nouveaux layouts/downcalls sur Windows/Linux ; ne reconstruire
   que les composants et consommateurs directement affectés.
5. Archiver décisions et preuves dans docs/, commit/push de l'unité qualifiée,
   puis remplacer ce bloc par la prochaine action du même contrat.

Suite impérative de P35c2, après ce raccord : façade Java propriétaire et chaînage
du programme, acquisition de la seule branche active pour préférence ET
préparation/continuation physique Ground/Volume via l'unique MovementExecution.
Les rapports conservent branche/refus/travail avant même epoch. Les scopes/pins/
buffers vivent jusqu'au retour ; aucun callback Java ne choisit une branche.
Un owner C utilisable ou une sonde FFM n'achève pas cette parité publique.

#### Décision P35c2b — choix typé additif et mêmes couches

Deux DTO nouveaux, aucun layout ABI 5 modifié : RgnSteeringChoice contient les
deux pointeurs typés recipe/program, exactement un présent. Le pointeur vers ce
DTO est optionnel : absence hérite, record vide ou double refuse. Il ne possède
rien après l'appel ; le lecteur partage immédiatement l'alternative native.
RgnNavigationSteeringLayers contient commonSettings, common, profile et
composition. Le réglage commun explicite remplace le bloc steering dérivé de
l'ancien following, pas un mélange de champs ; ses autres paramètres sont
inchangés. Les choix se résolvent common puis profil, composition séparée comme
la sous-chaîne native. Le profil capturé peut hériter des settings communs.
Un choix de composition exige les settings de cette sous-chaîne, comme la
recette actuelle. Même couche avec steeringRecipe historique et nouveau choix :
collision refusée, même si les pointeurs désignent les mêmes clés.

ComposeSteering ajoute layers au parcours ComposeSections partagé ; l'ancien
export délègue avec layers absent. common/profile/composition entrent dans le
même NavigationConfigurationBuilder/NavigationProfileBuilder sous les grants,
caps et révisions existants. Le convertisseur readNavigationSections reçoit un
choix optionnel ; requestedSections lui associe le bit historique recette,
qui désigne déjà steeringChoice dans les origines/permissions natives. Aucun
nouveau privilège ni évaluation de garde au setup.

ResolveSectionsWithChoice ajoute le choix à la requête du même résolveur.
L'autorisation externe est contrôlée avant conversion, puis la permission native
contrôle le remplacement entier. Le même snapshot de réparation et ses règles
de révision restent obligatoires. Absence ne supprime pas un choix existant.

InspectSectionsWithChoice retourne les scalaires/vues existants et exactement
un handle recette/programme possédé si la section existe ; leurs anciens
Destroy/Share suffisent. Les clés empruntées des scalaires restent liées au
profil ; le nouveau handle partagé lui survit. La création d'un handle fixe est
O(1), hors refcount/allocateur et coût de destruction du dernier propriétaire.
L'ancien InspectSections conserve sa capacité limitée à une recette et refuse
un programme AVANT de remplir la sortie. Les nouvelles sorties ne se publient
qu'après acquisition réussie ; réentrance laisse toutes les sorties intactes.
Pas d'owner générique, de second résolveur ou de registre de handles.

Mécanismes réutilisés : copyRecipe/copyChoice sous CallGuard existant ; un helper
par owner publie un handle de valeur et sert aussi à son Share public. Quatre
rôles fixes : O(1) conversion/état local, aucun parcours des C choix ou N gardes ;
les validations/captures/résolutions natives facturent leur coût séparément.
Les caps héritées bornent tables/keys ; handles et payloads déjà hérités restent
exclus comme auparavant. Contrôler que les anciens consommateurs de phase
refusent le programme au lieu de le traiter comme un choix libre. L'acquisition
physique du programme C sera la suite, pas annoncée par ce lot de configuration.

Alternatives : modifier/réinterpréter l'ABI existante exclu ; void* avec tag
exclu au profit de pointeurs typés ; trois owners concurrents ou une factory
par preset exclus ; nouvelle permission programme exclue car le choix natif est
une section entière. Un DTO contenant deux pointeurs autorise des états invalides
en C : ils sont refusés explicitement, le kernel conserve son variant typé.

Sources primaires indépendantes revérifiées le 10 novembre avant code :
- [WG21 N4861 variant](https://timsong-cpp.github.io/cppwp/n4861/variant) :
  alternative unique et durée de vie détenue ; pas un layout wire C.
- [Stroustrup/Sutter I.4 et ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  interfaces typées, responsabilités et ownership explicites ; ne prescrit pas
  les noms d'exports ou permissions RGN.
- [Abrahams, exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  publication atomique et invariants au refus ; le grant déjà dépensé subsiste.
- [Oracle 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  signatures/layouts ABI et durées de vie ; jextract et sondes réelles obligatoires.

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
