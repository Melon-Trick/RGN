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
   réellement les besoins. Aucune décision de détail n'est encore prise.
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

La priorité utilisateur reste de terminer le rangement Java, jugé fourre-tout,
avant d'ajouter de nouvelles fonctionnalités. Le périmètre de T172 reste la
composition fluide native complète et sa parité Java ; cette priorité ne le
réduit pas au rangement des packages. L'objectif global reste gouverné par le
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
- [Audit de couverture](docs/build.md#binding-contract-coverage) et backlog
  global : les services accessibles en direct ne prouvent pas le DSL entier.

Le raccord C++ de la possession des recettes par le profil est qualifié ;
son exposition C/Java, les choix conditionnels et les autres sous-chaînes
restent à réaliser. Dans les bindings, le choix est encore fourni à l'appel ;
ne pas y présenter une sélection persistante complètement configurée.

Cartographie de composition à poursuivre (les services réels et limites
restent ceux des documents propriétaires, pas une nouvelle architecture) :

| Chaînage | Propriétaire C++ | Java actuel | Écart |
| --- | --- | --- | --- |
| Catalogue/sélection | MovementCatalogueBuilder, NavigationConfigurationBuilder | NavigationProfile.Builder.movements | Terminal possédé, préparation empruntée |
| Routing/réparation | registres et NavigationBuilder | routing/repair et sessions | Pas de sous-chaîne native possédée commune |
| Smoothing | SmoothingSettings.chain et SmoothingRegistry | PlanSmoothing.Settings | Assemblage fluide de famille absent |
| Steering/gardes | SteeringRecipeBuilder, SteeringGuardBuilder, Composition et sélecteur | SteeringRecipe, SteeringGuard, SteeringPhase | Recette possédée et choix C++ détenu ; mapping C/Java du choix et gardes durables restant |
| Réalisation/évitement | MovementExecution/PathFollowing/AvoidancePhase | ouvertures/continuations/reçus | Préférence distincte de faisabilité |
| Monde/but/reprise | builders/sessions/régions | quatre chaînes rgn/dsl et services régionaux | Chaîne générale encore absente |

### Action courante — P30 : composition durable du steering par profil

Contexte : le rangement des familles Java est qualifié jusqu'aux régions et
au champ ; il n'y a plus de source de production directement sous rgn.
Les contrats publics, owners et codecs sont séparés sans changer les calculs
natifs. Revenir maintenant à U19/U25 : la recette native/Java existe et sa
réalisation physique est qualifiée, mais les ouvertures de phase reçoivent
encore le choix à chaque appel dans les bindings. Le raccord C++ du choix
durable est désormais qualifié ; le DSL n'assemble pas encore toutes les
sous-chaînes demandées.

Première unité à instruire, puis implémenter sans nouvelle validation :

1. Cartographier SteeringRecipe/BoundSteeringComposition,
   NavigationConfigurationBuilder, la résolution des profils et les terminaux
   de préparation/continuation. Décrire ce qui est possédé, copié ou emprunté,
   les ressources PMR, versions et grants ; ne pas déduire la possession d'une
   signature fluide. Réutiliser les propriétaires natifs avant l'API Java.
2. Définir la sélection durable commune/profil/requête et son exposition fluide :
   absence versus choix vide, provenance, permissions, overrides, quotas de
   résolution et bornes de partage. L'observation et le corps restent des
   entrées courantes ; une recette choisie ne vaut pas preuve physique.
3. Comparer rétention immuable dans la configuration existante, références
   temporaires et propriétaire de recettes parallèle. Consigner avant code
   chaque décision avec rationale, alternatives, limites et trois sources
   primaires indépendantes pertinentes revérifiées. Aucun second registry,
   owner de mouvement ou calcul Java ; demander seulement une intention
   produit manquante ou un changement réel de périmètre.
4. Réaliser une tranche C++ puis C/Java avec les mêmes sélecteurs et erreurs,
   fermeture des temporaires/profils avant effet, conditions/gardes disponibles
   et budgets conservés. Ne pas ajouter une syntaxe sans service réalisé.
   Les chaînes et modes restent dans leurs familles, implémentations séparées.
5. Déclarer dans tools/test/DEVELOPMENT.md trois à cinq catégories ciblées :
   propriété/durée de vie, résolution/permissions/provenance, quotas/refus,
   substitutions et effets physiques Ground/Volume/continuation effectivement
   modifiés. Qualifier les unités concernées, pas toute la campagne.

Décision P30 — raccord natif instruit avant code (9 novembre 2026) :

- Ajouter une section optionnelle steeringRecipe aux valeurs/overrides du
  résolveur existant, une permission distincte et son origine. Recette par
  valeur partagée immuable, sans table ou propriétaire parallèle. Toutes les
  couches fournies sont contrôlées, y compris celles ensuite remplacées.
  L'absence hérite comme les sections actuelles ; une recette vide ou déplacée
  n'est pas un effacement implicite et est refusée. Aucun clear de section
  ajouté à cette unité ; interrompre le mouvement reste une opération explicite.
- Le maximum de longueur existant borne chacune des six clés. La construction
  de recette conserve ses propres quotas/work/PMR et statistiques : le résolveur
  partage cette allocation déjà bornée, n'annonce pas zéro mémoire totale et
  n'alloue pas de copie des clés. Upstream/thread et dernière référence gardent
  leur contrat. Validation des six axes O(1), un handle O(1) par configuration ;
  coûts des autres sections, atomiques et allocations d'origine séparés.
- La recette résolue exige les réglages steering effectifs. Une demande ne peut
  la remplacer sans permission dédiée, même avec la même valeur ; dériver un
  snapshot ne peut élargir cette permission. Les origines/révisions distinguent
  héritage, profil et requête. Une tentative engagée n'est pas reconfigurée.
- NavigationBuilder applique la recette aux compositions de préférences et à
  l'unique préparation commune des phases/continuations. Inputs courants et
  modèles restent hôtes, même registry/physique/admission ; refus d'une clé
  contradictoire et du chemin weighted-terms qui contournerait le choix fixe.
  Bind utilise son grant courant, sans allocation ; son travail est compté,
  sans double bind dans une même préparation. Gardes existantes : sélectionner
  une branche ne permet pas d'échanger les axes du profil. La sélection durable
  de plusieurs recettes/gardes n'est pas encore cette section unique.
- Réaliser/qualifier ce raccord natif avant le mapping C/Java. Puis exposer la
  même section dans les owners/profils/requests et les terminaux existants,
  avec contrôle explicite des anciennes entrées recevant une recette à l'appel.
  La tranche C++ seule ne conclut ni P30 ni T172 ; conserver ce périmètre complet.

Alternatives : conserver un pointeur emprunté, recopier des clés à chaque
évaluation, nouveau catalogue parallèle, réutiliser la permission des paramètres
physiques, autoriser une commande courante à remplacer la recette résolue.
Le partage immuable et la permission indépendante évitent ces ambiguïtés.
Pas d'évaluation/certificat physique à la résolution ; aucune promesse CPU/RSS.
Les chaînes possédées et gardes durables restent à réaliser ensuite.

Trois sources primaires indépendantes revérifiées :
[WG21, shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
(partage, copies et dernière référence),
[Core Guidelines I.4/R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed)
(contrats typés et propriété),
[ROS 2, paramètres](https://design.ros2.org/articles/ros_parameters.html)
(validation atomique et autorité de refus ; texte de conception, pas preuve
de notre implémentation). Ces travaux motivent les mécanismes, pas la forme
de nos méthodes ni des garanties de navigation universelles.

Décision P30 — mapping C/Java instruit avant code :

- Étendre les mêmes sections typées avec la recette, sa permission et ses
  origines/axes inspectés. RgnNavigationProfileOptions reçoit une configuration
  de profil optionnelle (sections existantes + caps explicites de longueur,
  candidats following et mémoire following). Même grant/inputBytes du setup,
  même résolveur : pas de profil intermédiaire ou nouveau terminal Create.
  Cette couche profile peut remplacer les valeurs communes existantes.
- Java expose Builder.configuration(NavigationSections, ConfigurationLimits).
  steering et steeringRecipe se configurent ainsi sans following fictif.
  Les sections de création conservent les capacités de leur décodeur :
  incremental se règle par repair ; axes orientés/évitement liés à un frame
  requièrent le contexte d'orientation existant. Refuser explicitement les
  entrées non supportées, jamais les ignorer. Le DSL complet reste plus large.
- Absence de recette hérite ; pas de clear implicite. Le builder conserve une
  référence Java, la recette native reste ouverte jusqu'à resolve. Le profil
  copie ensuite son handle partagé C++ ; recette/profil sources peuvent fermer
  avant effet. Les snapshots inspectés copient leurs clés sous la limite du
  rapport et restent lisibles après fermeture.
- Pin de l'owner existant NativeSteeringRecipe avant toute lecture de données
  hôtes jusqu'au retour natif. Scope temporaire, pas nouveau propriétaire C,
  map ou payload copié ; O(1) objet Java par emprunt, flag restauré sur tous
  les retours. Recette fermée/étrangère/mauvais thread refusée ; close/opération
  imbriquée refusée pendant l'encodage et les callbacks. Appliquer le même
  scope aux terminaux ad hoc existants qui transportent ce handle.
- Copier la recette dans le décodeur C interne sous le CallGuard déjà acquis,
  après contrôle thread/handle. La copie immuable ne réutilise pas l'entrée
  publique qui refuse justement une réentrance sous ce guard. Les entrées
  publiques conservent leurs contrôles. Aucun pointeur C brut dans l'API Java.
- Une entrée ad hoc portant une autre recette n'altère pas un profil déjà
  configuré : refus explicite si les deux sélections coexistent, avant bind/
  callback. Sans sélection détenue, les services ad hoc restent disponibles.
  Le noyau garde son binding unique sous le grant courant ; préférences et
  admission restent séparées.
- Les records C changent de layout : ABI 5, génération FFM et probe du même
  en-tête, rejet des anciennes bibliothèques. Recompiler consommateurs/produits
  dans les arbres existants ; pas d'alias binaire, stub ou SDK neuf par essai.
  Retirer les anciennes signatures Java internes et adapter leurs consommateurs.

Alternatives écartées : CreateWithRecipe séparé, publication puis patch,
following obligatoire, capture d'un handle sans pin, reconstruction de recette
depuis une copie Java des axes, grant supplémentaire pour les sections.
Le raccord retenu conserve résolution atomique et stockage partagé natifs.
Les builders ne possèdent pas encore toutes les ressources du futur DSL
robotique ; la recette doit rester ouverte jusqu'au terminal de résolution.

Sources indépendantes revérifiées :
[WG21 shared_ptr](https://eel.is/c++draft/util.smartptr.shared) pour le partage,
[Arena Java 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
pour scopes/thread et les limites de leur sécurité sur les handles opaques,
[SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management)
pour la rétention des objets natifs liés, sans reprendre JNI/finalizers.
[ROS 2 paramètres](https://design.ros2.org/articles/ros_parameters.html)
complète la résolution atomique/autorité de refus. Ces références ne prouvent
ni nos layouts ABI, quotas ou garanties physiques ; les probes/tests le feront.

État courant : [raccord natif et cinq catégories qualifiés](docs/build.md#native-profile-steering-recipe).
Le contrat et les alternatives sont aussi archivés dans
[le document propriétaire](docs/kernel.md#profile-steering-recipe).
P30 reste ouverte ; aucune parité des bindings déduite du C++ seul.

Prochaine action : instruire puis réaliser le mapping C/Java de la même
section dans les owners, builders et demandes existants. Le mapping observé
a deux points à résoudre explicitement : RgnNavigationProfileOptions ne
reçoit pas les sections typées de création, et NavigationProfile.Builder
n'a pas de réglages steering autonomes (ceux-ci viennent aujourd'hui du
following ou d'une section de demande). Ne pas imposer un following fictif
pour configurer une phase locale. Utiliser le résolveur natif pour le tout ;
une ouverture intermédiaire puis un patch de profil serait une publication
supplémentaire à éviter. Définir limites/ABI, propriété et pin de recette
avant encodage, origines/permission et coexistence des entrées ad hoc,
avec les sources requises, puis coder et qualifier le raccord réellement
consommé jusqu'à l'effet Ground/Volume/continuation et fermeture des sources.

Conserver l'unique autorité et les grants ; ni renouvellement implicite,
paramètre comportemental caché, wrapper par preset ou compatibilité factice.
Réutiliser arbres/paquets/probes ; aucun profil/report/copie SDK automatique.
Ne supprimer le profil Ground spécialisé qu'après preuve de remplacement.
Les autres sous-chaînes T172 restent dans les critères ci-dessous.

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
