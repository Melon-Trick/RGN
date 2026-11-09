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

### Prochaine action

P01–P03 sont réalisés dans [les gardes possédées](docs/kernel.md#fluent-steering-guards).
P04–P06 sont réalisés dans [les recettes/liasons natives](docs/kernel.md#owned-steering-recipes),
avec cinq catégories et 24 tests ciblés par OS, dont les parcours physiques
gardés Ground/Volume et le refus sur obstacle. Les autres écarts de la table
restent ouverts.

Le [premier raccord C/Java de recette](docs/build.md#owned-steering-recipe-binding)
P07–P09 est qualifié : création/inspection/fermeture et préférence multi-axes,
cinq catégories en direct/paquet sur les deux OS, avec régressions du wire.
P10–P12 sont qualifiés dans [la réalisation de recettes](docs/build.md#steering-recipe-execution-binding) :
préparation et continuation standalone/profil, effets observés Ground/Volume,
spring, évitement déclaré et arrêt après refus physique ; cinq catégories
en direct/paquet Windows/Linux et régressions ciblées.

Priorité utilisateur actuelle : organiser Java, jugé fourre-tout, avant de
reprendre les nouvelles fonctionnalités. L'audit compte 64 fichiers directement
dans rgn, dont 16 *Wire ; loader, codecs, propriétaires, profils et familles
partagent des accès package-private. La possession des recettes par le profil,
les choix conditionnels et les autres sous-chaînes restent dans T172 mais
attendent cette remise en ordre.

Réaliser la migration par propriétaires cohérents vers navigation, movement,
motion (steering/smoothing/avoidance/controls), coordination, dsl et internal.
Le [premier lot de rangement](docs/build.md#java-binding-runtime-packages)
est qualifié : chargement/ABI et codecs communs possédés sous internal, contrôles
directionnels migrés et consommateurs Minecraft/Fabric vérifiés sur les deux OS.
63 fichiers restent à la racine ; ce résultat ne termine pas l'organisation.

Les [six valeurs communes P14](docs/build.md#java-shared-value-packages)
sont extraites dans geometry/support/movement, avec imports des consommateurs
migrés, anciens types imbriqués retirés et parité/direct/paquet Windows/Linux
qualifiés. Les modèles et codecs partagés n'importent plus ces types de Ground.

Le [smoothing P15](docs/build.md#java-smoothing-family) est maintenant séparé :
contrats publics sous motion/smoothing, borrow et conversions dans l'adaptation
interne, Contact/MovementPhase communs. Les noms périmés sont supprimés sans
alias ; cinq catégories et les régressions ciblées passent Windows/Linux.
61 fichiers restent directement dans rgn.

Le [steering de composition P16](docs/build.md#java-steering-family) est séparé :
contrats/valeurs/gardes sous motion/steering, owner natif de recette et codec
sous internal/transport/steering. Les anciens noms sont retirés, sans alias.
Neuf tâches ciblées distinctes par OS et consommateurs hors serveur passent.
Les cibles, modes et phase physique conservent encore leurs propriétaires
historiques : 57 fichiers restent directement dans rgn.

Les [cibles/modes et le snapshot P17](docs/build.md#java-steering-modes)
sont rangés : modes dans motion/steering/modes, cibles et codec partagés,
évitement/trace et owner interne séparés, observation physique dans movement.
Dix tâches ciblées distinctes par OS et les consommateurs Minecraft hors serveur
passent ; les corps de calcul/transport et protocoles physiques sont conservés.
46 fichiers restent directement dans rgn.

Le [propriétaire commun P18](docs/build.md#java-plan-execution-owners) est
séparé : NavigationPlan/MovementExecution, deux implémentations natives internes,
callbacks/diagnostics et borrows gardés. PathFollowing et permis coordonné ont
leurs contrats/codecs séparés. Les 21 tâches ciblées par OS, régressions de read/
failure et consommateurs Minecraft passent. 42 fichiers restent dans rgn.

Les [déclarations communes P19](docs/build.md#java-movement-declarations) sont
rangées sous movement, avec leur codec physique commun ; les anciens types
imbriqués sont retirés. Les douze tâches Java ciblées passent sur les deux OS,
avec champs/encodages et résultats physiques conservés.

Les [façades physiques P20](docs/build.md#java-physical-motion-contracts) sont
séparées : SteeringPhase/Trajectory, OrientedFollowing et NavigationOptions
exposent leurs contrats de famille, l'owner et les codecs restent internes.
Seize tâches ciblées passent par OS, avec thread/expiration de trajectoire et
noms obsolètes vérifiés. 39 fichiers restent directement sous rgn.

La [coordination P21](docs/build.md#java-coordination-proof-contracts) est rangée :
GroupStart/GroupStop et contrat PermitProtection, owner interne ; les données de
population et preuves réellement communes appartiennent à l'évitement.
Évitement/adaptation n'importent plus coordination. Huit tâches ciblées et
adaptateurs Minecraft hors serveur passent par OS. 36 fichiers restent sous rgn.

Les [demandes P22](docs/build.md#java-request-family-packages) sont rangées :
configuration/navigation et rapports purs, codecs internes ; SearchStrategy/
IncrementalStrategy communs et codes C explicites. Quatorze tâches ciblées
passent par OS, champs/conversions/budgets et 29 associations C conservés.
29 fichiers restent directement sous rgn.

Le [profil P23](docs/build.md#java-profile-owner-contract) est séparé :
NavigationProfile/Builder, owner interne et ouvertures typées dans les
providers. Le pin couvre encodage/callback et préserve les formes de refus ;
vingt tâches distinctes passent par OS. 27 fichiers restent sous rgn.

Les [déclarations P24](docs/build.md#java-preparation-family) retirent les
réglages/quotas physiques de Ground : movement/preparation et navigation/search
possèdent séquences et graphes hôtes, codecs communs extraits sans changement
des opérations natives. 25 fichiers restent directement sous rgn.

Les [requêtes P25](docs/build.md#java-host-validation-contracts) séparent
MovementValidator/AnchorValidator des hosts Ground/Volume, déplacés dans leurs
familles. Les adaptateurs de domaine réutilisent l'unique collecteur de faute
et les mêmes arènes ; les valeurs Region sont pures. 23 fichiers restent
directement sous rgn.

Les [entrées P26](docs/build.md#java-provider-inputs) rangent les trois
requêtes et les codecs de domaine. MovementPreparation possède les deux
terminaux communs via son unique implémentation interne ; leurs anciens
chemins et les douze forwards sont retirés. 17 fichiers restent sous rgn.

Les [sessions P27](docs/build.md#java-session-ownership) ont trois contrats
publics, un propriétaire commun et ses deux variantes internes. Les résultats
sont communs, le codec est interne et les anciennes racines retirées.
Treize fichiers restent directement sous rgn.

Prochaine action : ranger les providers Ground/Volume/Mixed et leur profil
Ground spécialisé, maintenant que les factories de sessions sont internes.
Sortir les ouvertures de MixedProfileWire du codec et réutiliser les mêmes
objets/factories natifs ; aucune raw API dans les contrats, façade/owner/map
ou protocole concurrent par overload. Vérifier aussi codecs et opérations de
frame/host Mixed encore dans le planner. Les familles régionales/champ sont
la suite du rangement. Qualifier les composants modifiés et leurs seules
régressions directes dans les arbres/paquets existants ; conserver l'unique
autorité, arènes/callbacks/grants/reçus et les cadres P23–P27.
La possession durable des recettes par profil et les autres sous-chaînes
restent dans T172, après cette priorité de rangement.
Le backlog global reste à 17/22 points clos ; ses cinq grandes obligations
ouvertes ne sont pas clôturées par une famille supplémentaire de smoothing.

### Cartographie vérifiée et première unité native

| Chaînage | Propriétaire C++ | Java actuel | Écart |
| --- | --- | --- | --- |
| Catalogue/sélection | MovementCatalogueBuilder, NavigationConfigurationBuilder | NavigationProfile.Builder.movements | Terminal possédé, préparation empruntée |
| Routing/réparation | registres et NavigationBuilder | routing/repair et sessions | Pas de sous-chaîne native possédée commune |
| Smoothing | SmoothingSettings.chain et SmoothingRegistry | PlanSmoothing.Settings | Assemblage fluide de famille absent |
| Steering/gardes | SteeringRecipeBuilder, SteeringGuardBuilder, Composition et sélecteur | SteeringRecipe, SteeringGuard, SteeringPhase | Recette possédée C/Java qualifiée ; raccord durable des gardes/profils/phases restant |
| Réalisation/évitement | MovementExecution/PathFollowing/AvoidancePhase | ouvertures/continuations/reçus | Préférence distincte de faisabilité |
| Monde/but/reprise | builders/sessions/régions | quatre chaînes rgn/dsl et services régionaux | Chaîne générale encore absente |

P01 — Première unité : SteeringGuardBuilder produit SteeringGuards, forêt
immuable possédée, avec all/any/negate/test/end et un terminal build. Elle écrit
le préordre du sélecteur existant ; aucun AST retenu, VM ou évaluateur bis.
Les prédicats restent ceux réellement disponibles (support/seuil de vitesse).

P02 — Limites explicites branches/nœuds/profondeur/octets et grant partagé fourni
à la création. Le builder publie une fois puis se scelle ; toute faute est
mémorisée. Opérateurs binaires, negate unaire, scopes end explicites. Les liens
parents permettent O(N) construction, O(1) parcours temporaire et O(N) stockage,
hors contrôles/allocateur. Croissance/pic du vecteur bornés, aucun retry/grant neuf.

P03 — Réutiliser SharedResourceAllocator + QuotaResource : stockage partagé,
upstream survivant aux résultats, contrôle de quota survivant au dernier handle
faible. Exposer octets demandés/pic et contrôle séparé, sans les appeler RSS.
La vue emprunte le résultat ; view sur temporaire interdite. La validation de
forêt/prédicat passe dans detail/ et sert au builder comme au sélecteur.

Alternatives : AST partagé (allocations par nœud et double représentation),
templates d'expression (formes runtime/compilation plus complexes), copie de
forêt par opérateur (risque O(N²)). Le préordre à scopes les évite, au prix d'un
end explicite. Des opérateurs plus riches pourront produire ce même format ;
ils ne sont pas annoncés par ce premier lot. T172 demeure ouverte.

Sources indépendantes revérifiées pour P01–P03 :
- [Core Guidelines R.20/I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r20-use-unique_ptr-or-shared_ptr-to-represent-ownership) :
  ownership/types explicites, sans garantie automatique de quota.
- [WG21 memory_resource](https://eel.is/c++draft/mem.res) :
  allocation/désallocation/durée de vie ; le budget reste un contrat RGN.
- [Boost Spirit, composition](https://www.boost.org/doc/libs/latest/libs/spirit/doc/html/spirit/qi/reference/operator.html) :
  assemblage de primitives et alternative expression-template ; aucun code repris
  ou dépendance et aucun contrat de parser appliqué à nos mouvements.
Oracle Stream ci-dessus rappelle que les vérifications obligatoires ne s'élident pas.

Cinq catégories natives : logique, refus, propriété, ressources exactes,
composition. Rejouer les sélecteurs directs ; le format/emprunt C et Java
demeurent identiques. Les autres sous-chaînes et la réalisation d'ensemble
C++/Java restent à traiter dans T172.

### P04–P06 — Recette possédée et liaison des observations

L'audit compte six clés empruntées dans SteeringComposition (radial, tangentiel,
linéaire, normal, facing, drive), et sept pointeurs d'observation : mouvement
de cible, facing observé, cible facing mobile, prédiction, attitude cible,
vitesse angulaire cible et repère orbital. Les autres champs sont des valeurs.

P04 — SteeringRecipeBuilder possède immédiatement les clés fournies, même
temporaires, sous limites explicites de caractères totaux/octets et grant.
Il expose les six axes et le composant normalVelocity sans clé. Construction
scellée/atomique avec le même quota partagé standard que les gardes, sans
nouveau registre ni paramètre comportemental par défaut. Refuser les bases
linéaire/radiale/drive incompatibles et normal + normalVelocity.

P05 — La recette durable ne retient aucune observation. bind reçoit le contrat
SteeringComposition existant comme paramètres/observations empruntés pour cet
appel seulement : ses clés peuvent être absentes/vides ou identiques à la
recette, jamais remplacer silencieusement ses axes. Les blocs sélectionnés
normal/facing/drive et normalVelocity doivent correspondre à la recette.
Le résultat BoundSteeringComposition possède les sept observations par valeur,
les autres paramètres copiés et un handle partagé des clés. view reconstruit
tous les pointeurs vers ce résultat ; copie/déplacement ne conservent aucun
pointeur vers l'ancien objet. Une vue ne survit pas à son propriétaire/mouvement.

P06 — Aucun re-timestamp, extrapolation, requête monde, changement de corps/
autorité ou calcul de steering dans bind. Une liaison réussie prouve seulement
la possession des entrées. Le registre/constructeur physique existants gardent
fraîcheur, repères, capacités, réglages et admission. Une nouvelle époque exige
une nouvelle liaison d'observations ; copier une observation périmée ne la
rafraîchit pas. Travail O(B) pour les caractères de clés fournis à comparer,
copie de sept records et pile O(1), sans allocation de liaison. La taille
inline est un coût réel à mesurer, pas une mémoire nulle par assertion.

Alternatives : conserver des références hôtes dans le profil (dangling/stale),
cloner des observations dans la recette durable (fraîcheur masquée), allouer
chaque liaison sur le tas (churn), doubler tous les DTO d'axes/observations
(parallélisme de schémas). Le contrat canonique et une liaison par valeur
évitent ces coûts ; la recette de ce lot possède les choix d'axes, pas encore
toute la composition conditionnelle/profil/DSL. T172 demeure ouverte.

Sources indépendantes revérifiées :
- [Reynolds 1999](https://www.red3d.com/cwr/steer/gdc99/) : sépare choix,
  steering et locomotion ; une préférence n'admet pas un mouvement physique.
- [Core Guidelines R.20/I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r20-use-unique_ptr-or-shared_ptr-to-represent-ownership) :
  ownership/types et durées de vie explicites, sans garantie automatique de quota.
- [WG21 span](https://eel.is/c++draft/views.span) : une vue n'est pas propriétaire ;
  le contrat d'une liaison possédée doit donc être distinct de celui de sa vue.
Les références PMR/composition de P01–P03 restent applicables. La documentation
ROS consultée était inaccessible et n'est pas présentée comme une source lue.

Qualification native de P04–P06 : cinq catégories axes/liaison, propriété,
fraîcheur/erreurs, limites exactes et composition avec gardes/services.
Conserver le format C/Java existant ; le raccord effectif aux profils et au
binding de recette fera partie de la suite de T172, pas d'une fausse clôture.

Précision de P04 après audit de SteeringRegistry.contains(key, axis) :
build reçoit le registre et vérifie existence/rôle de chaque clé sans exécuter
les callbacks. Une recette inconnue ne doit pas sembler disponible. Le registre
n'est pas retenu : une évaluation dans un autre registre reste contrôlée par
celui-ci. Les coûts de lookup standard s'ajoutent à la copie des caractères.

### P07–P09 — Transport des recettes natives

P07 — Un handle C opaque possède exactement la SteeringRecipe native et son
thread créateur ; création/inspection/destruction et composition synchrones
passent par le garde de réentrance existant. Java expose un builder fluide et
AutoCloseable, jamais un calcul d'algorithme. La fermeture est explicite sur
le thread propriétaire ; pas de finalizer ni de partage implicite. Les clés
d'inspection C sont empruntées jusqu'à destruction, Java en copie un snapshot
borné. Le résultat de préférence n'est pas une admission physique.

P08 — Un overlay de taille fixe complète seulement les clés canoniquement
absentes {null,0} depuis la recette. Les six axes restent soumis au décodeur
existant puis à SteeringRecipe.bind, avec un même WorkBudget ; aucune clé
explicite ou malformée n'est remplacée. Les blocs d'observation normal/facing/
drive restent obligatoires si sélectionnés ; aucune observation synthétique,
aucun timestamp renouvelé. Le remplissage et la copie sont O(1) en axes,
la validation et les comparaisons O(B) en octets de clés. Les deux lectures
(décodage puis liaison) sont débitées, pas de grant renouvelé.

P09 — Ajouts de symboles/DTO uniquement : ABI 4 et anciens layouts conservés.
Le plafond natif maximumBytes vise les allocations demandées du payload du
builder existant ; handle fixe et contrôle de quota sont rapportés séparément,
sans prétention de borne RSS. Le wire Java possède sa limite distincte.
Les registres builtin déjà exposés sont utilisés ; les callbacks arbitraires
de registre C++ ne deviennent pas disponibles par cette façade.
Première unité transport : création, inspection et préférence composée C/Java,
avec et sans spring. Raccord physique/profil/continuation reste à réaliser
ensuite dans les propriétaires existants, sans nouvelle autorité. Ne pas
déclarer T172 finie sur cette seule unité.

Alternatives : sérialiser/reconstruire la recette à chaque agent (copies et
budgets de setup répétés), conserver les pointeurs de l'arène Java (dangling),
réécrire les axes en Java (deux comportements), modifier les vieux DTO
(rupture ABI inutile), laisser le GC décider du nettoyage (quota nondéterministe).
Le handle natif et l'overlay canonique évitent ces chemins, au prix d'une
fermeture explicite et d'un coût fixe de handle visible.

Sources indépendantes relues pour ce raccord :
- [Oracle Java 25 FFM](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/package-summary.html) :
  arènes confinées et durée de vie des buffers d'appel ; une arène Java ne
  possède pas automatiquement un objet C++ créé par une fonction native.
- [Core Guidelines R.20/R.21](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r20-use-unique_ptr-or-shared_ptr-to-represent-ownership) :
  ownership explicite et partage seulement nécessaire ; le handle possède la
  recette qui partage déjà son stockage immuable, sans nouveau graphe.
- [SWIG 4.3, ownership et références de membres](https://www.swig.org/Doc4.3/Java.html#Java_memory_management) :
  comparaison avec les proxies générés et leur gestion de mémoire ; le chapitre
  sur les membres montre le risque d'un enfant survivant à son parent natif.
  Aucun changement de générateur ni reprise de code SWIG ; jextract reste
  le générateur du transport FFM et Java copie les inspections.

### P10–P12 — Recette dans la réalisation existante

P10 — Étendre les points de composition des helpers privés preparePhase et
continuePhase, puis leurs entrées standalone/profil, avec une recette native
optionnelle. Le décodeur partagé produit une BoundSteeringComposition locale
qui survit jusqu'au builder physique. Aucun résultat de préférence intermédiaire
retransformé en drive et aucune seconde autorité. La recette reste un choix
d'axes ; les observations et le mouvement sont fournis pour chaque phase.
Ce lot accepte une composition directe avec recette ; les sélections/gardes
de recettes durables restent un lot ultérieur, sans option factice.

P11 — L'ouverture utilise le grant de plan ; la continuation utilise uniquement
son reste et la configuration retenue. Le mouvement du profil demeure une clé
sélectionnée ; corps/contacts, pose, évitement et preuve de frontière traversent
les contrôles existants. Aucun changement de réglages par la recette.
La liaison est locale, le handle n'est pas conservé par la phase. Fermer recette
ou profil après préparation est permis ; fermer la recette dans un callback
est refusé par CallGuard et conserve le handle. Un échec de préparation ou de
continuation ne publie pas d'effet et ne relâche pas l'autorité déjà engagée.

P12 — Ajouter des fonctions C, sans modifier les DTO ABI 4, pour préparer et
continuer standalone/profil avec recette. Java fournit des surcharges dans les
façades existantes et un terminal preparePhase sur SteeringRecipe ; conversions,
callbacks, rapports et ouverture restent partagés. Une recette doit être
ouverte sur son thread pour chaque appel ; la phase peut lui survivre.
Alternatives rejetées : attacher un handle Java emprunté au plan (dangling),
retenir des observations dans le profil (fraîcheur masquée), composer puis
recalculer un drive (double pipeline/budget), copier le protocole de phase.

Sources primaires indépendantes revérifiées :
- [Reynolds 1999](https://www.red3d.com/cwr/steer/gdc99/) : séparation choix/
  steering/locomotion ; une préférence n'est pas une réalisation physique.
  Ce modèle ne prouve pas nos garanties de collision ou de reçus.
- [Oracle Arena Java 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
  borrows confinés à l'appel et durée de vie explicite ; pas de pointeur
  d'arène retenu par la recette/phase, ni de fermeture pendant son accès.
- [Core Guidelines R.20/R.21](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r20-use-unique_ptr-or-shared_ptr-to-represent-ownership) :
  propriétaires explicites ; réutiliser l'autorité existante et la liaison
  possédée, sans duplication du plan. Les quotas restent propres à RGN.

Qualifier cinq catégories : effets physiques Ground/Volume, refus (géométrie/
fraîcheur/capacité), ownership/réentrance, ressources, continuation observée.
L'hôte ExecutionDriver existant intègre les accélérations ; il ne remplace pas
un serveur réel ni une collision générique pour toute géométrie.

Constat d'implémentation P11 : un refus de préflight (clé contradictoire)
laisse la frontière disponible ; une erreur pendant la préparation physique
de continueSteeringExecution mémorise le problème dans l'autorité et exige
son arrêt. Ne pas présenter cette dernière comme réessayable avec des entrées
corrigées. Les essais distinguent le refus de fraîcheur à l'ouverture, le préflight qui
préserve une continuation et l'échec physique qui impose un arrêt observé
(ExecutionDriver.Braking). Ne pas assouplir le moteur pour rendre ce dernier
réessayable.


### P13 — Organisation Java prioritaire demandée par l'utilisateur

Cible de packages documentée dans docs/architecture.md : familles publiques,
mécanismes techniques internes et FFM généré distincts. Un seul produit Gradle
rgn-java-bindings ; les packages ne deviennent pas des sous-projets Gradle.
Aucun calcul de navigation ne quitte C++. La migration des profils attend.

Première unité : NativeLibrary possède exactement l'ancien chargement canonique,
le verrou et la vérification ABI. NativeStatus possède l'unique traduction
bidirectionnelle des codes, et GeometryWire les valeurs communes de transport.
Ces mécanismes vivent sous internal/runtime et internal/transport, sans
conserver d'arène/données hôtes. Les façades les consomment ; les anciennes
méthodes de chargement/codage sont retirées. GroundWire garde les adaptations
de domaine et délègue ses valeurs communes au codec unique.
PlanarControls migre sous motion/controls avec tous ses consommateurs actifs.
Les 63 autres fichiers racine ne sont pas prétendus déjà rangés.

Alternatives : tout déplacer puis rendre public chaque accès (frontières
artificielles), un module Gradle par classe/famille (graphe inutile), emballer
tout dans une seconde façade Java (doublons), réécrire les owners pour le seul
rangement (risques sans preuve). On extrait les mécanismes réellement communs
avant leurs consommateurs, avec une petite première famille complète.
internal est une convention de support non public ; en classpath, le nom
n'est pas une protection JVM. Aucun JPMS automatique ou contrat d'exports
n'est annoncé dans cette unité.

Sources indépendantes revérifiées :
- [JLS 25, chapitre 7](https://docs.oracle.com/javase/specs/jls/se25/html/jls-7.html) :
  visibilité des types/imports/packages ; un sous-package n'a pas de privilège
  d'accès aux membres du parent. Le déplacement doit respecter les propriétaires.
- [Spring Modulith, fundamentals](https://docs.spring.io/spring-modulith/reference/fundamentals.html) :
  API, implémentation interne et dépendances explicites par fonctionnalité ;
  comparaison d'organisation, aucune dépendance Spring ou modèle de bean introduit.
- [Gradle Java Library](https://docs.gradle.org/current/userguide/java_library_plugin.html) :
  séparation des dépendances API/implémentation d'une bibliothèque ; ne prescrit
  pas nos noms de packages et ne rend pas nos classes internes privées.

Qualification : chargement/ABI, codes fermés et refus inconnus, valeurs/absence
de support, mémoire/durées de vie, contrôles directionnels natifs. Java direct/
paquet Windows/Linux et bench client consommateur ciblé ; vérifier le retrait
du vieux nom dans le JAR, sans campagne de serveur ou de Studio.

### P14 — Valeurs communes indépendantes de Ground

Extraire six types, sans changer leurs composantes ou leur ordre :
geometry.Vec3/Bounds/Triangle ; support.Revision/Status ; movement.State.
Géométrie et état de mouvement sont des valeurs publiques de leurs familles.
support reçoit ici les identités/version et le statut du protocole partagé,
sans algorithme, réglage comportemental, callback ou autorité. La révision
correspond au SourceRevision C++ sous support ; le codec ABI demeure interne.

Les familles/contrats/adaptateurs consomment ces types directement. Retirer les
types imbriqués GroundRequest et GroundPlanner et toutes leurs références
actives, sans alias de compatibilité ou nouveau wrapper. Le SDK est encore
en refonte ; le nom binaire Java change, les DTO C/ABI 4 et calculs C++ restent
inchangés. Leurs égalités sont celles des nouveaux records immuables, les
ordres/composantes/statuts et les conversions conservés. Aucun auto-clamp,
nouvelle tolérance ou validation de valeur n'est ajouté au rangement.

Alternatives : conserver l'imbrication Ground (dépendance artificielle), créer
Common.Types (fourre-tout déplacé), dupliquer les records par domaine (parité et
copies), aliaser d'anciens types (deux contrats/dépréciations). Les contrats
par famille évitent ces problèmes ; les autres types de mouvement encore
imbriqués et le protocole des plans restent à auditer pour les lots suivants.
Sources indépendantes revérifiées : JLS 25 chapitre 7 (imports/visibilité),
Spring Modulith fundamentals (frontières fonctionnelles) et Gradle Java Library
(un seul produit, dépendances API/implémentation). Liens et limites dans
docs/architecture.md#java-family-packages ; aucune dépendance nouvelle.


### P15 — Famille smoothing et frontière de borrow

Priorité utilisateur : ranger Java avant de nouvelles fonctionnalités de profil.
PlanSmoothing et le contrat SmoothingPass vont sous motion/smoothing ; leur
sérialisation et le handle FFM emprunté vont sous internal/transport/smoothing.
SmoothingPass devient une interface de capacités, avec les mêmes opérations et
records ; seule l'implémentation interne détient le token et l'arène confinée.
Aucun token constructeur public, seconde autorité, copie du solveur ou allocation
de wrapper supplémentaire. Le passage emprunté reste invalide hors callback et
sur un autre thread. Les cinq stratégies restent des valeurs pures ; leur
association aux constantes C appartient au convertisseur interne.

Prérequis communs : extraire Contact et MovementPhase sous movement (ancien
GroundPlanner.Phase), avec leurs composantes inchangées. MovementWire possède
l'unique association des contacts et le décodage de phase, délégué par GroundWire.
Un rôle technique CallbackStatus partage uniquement le signalement de l'échec
et l'écriture bornée du travail ; HostCallbacks garde ses adaptations Ground et
son état de faute unique. Aucune méthode du propriétaire Plan n'est ouverte.
BindingFailures reçoit la fabrication de l'erreur de quota avant appel ; le
constructeur public de diagnostic PlanningException(Report, Throwable) ne donne
aucun accès à un handle/grant. Les autres constructeurs restent internes.

Alternatives : déplacer les classes sans séparer FFM/contrat (couplage conservé),
rendre tout public (protocoles exposés), injecter des lambdas de décodage partout
(dépendances masquées et allocations), dupliquer les contacts/callbacks (divergence),
extraire le propriétaire de plan entier avant le smoothing (lot démesuré).
Le nom interne n'est toujours pas une protection JVM en classpath. Ces nouveaux
noms binaires exigent recompilation des consommateurs ; aucune ABI C ne change.

Sources indépendantes revérifiées :
- [JLS 25, packages](https://docs.oracle.com/javase/specs/jls/se25/html/jls-7.html)
  et [Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
  visibilité entre packages et durée de vie/thread du borrow. Même éditeur,
  une seule source indépendante dans ce décompte.
- [Spring Modulith fundamentals](https://docs.spring.io/spring-modulith/reference/fundamentals.html) :
  séparer contrat fonctionnel et implémentation ; comparaison sans dépendance Spring.
- [SWIG 4.3, Java memory management](https://www.swig.org/Doc4.3/Java.html#Java_memory_management) :
  distinguer proxy et propriété native, et éviter la destruction d'une référence
  empruntée. Comparaison de bindings, sans adopter SWIG/JNI ou sa politique GC.

Validation ciblée : compiler tous les consommateurs ; smoothing natif via
NaturalCubic/SectionRequest direct et paquet, borrows du callback et quotas,
parité Ground/Volume/Mixed pour les phases/contacts partagés, runtime et
SteeringRecipePhase en régression directe, Windows/Linux. Minecraft hors serveur
seulement si ses imports changent. Pas de nouveau benchmark, campagne Studio,
reconstruction native ou qualification de toute la navigation déduite.


### P16 — Steering : contrat de composition et recette possédée

L'audit constate trois couplages différents : valeurs/codec de Steering,
arbre immuable de gardes lu par le codec, et handle de recette utilisé par la
préparation/continuation. Les opérations physiques de SteeringPhase restent
liées au protocole privé de Plan ; ne pas déplacer ce propriétaire en ouvrant
ses entrées raw pour faire compiler.

Déplacer Steering, SteeringGuard et SteeringRecipe dans motion/steering.
SteeringWire rejoint internal/transport/steering, avec la traduction unique
des issues et les lectures de rapports ; les constantes C quittent l'enum
publique. Ses méthodes techniques sont publiques dans le namespace interne
pour les adaptateurs de familles, sans nouvel accès au plan/grant. Le catalogue
des issues conserve l'ordre, les codes explicites et le fallback OTHER actuel.

SteeringGuard expose une inspection structurelle immuable : kind, predicate,
enfants, tailles cached ; branches et sélection restent des snapshots bornés.
Le codec lit ces valeurs sans setter ni nouveau View alloué par noeud.
Ces données rendent aussi les chaînes inspectables par le futur DSL/Studio.
Aucun visiteur générique, sérialiseur public FFM ou interpréteur Java ajouté.

SteeringRecipe devient un contrat AutoCloseable ; sa Builder garde ses valeurs,
thread et usage unique. NativeSteeringRecipe implémente le contrat et conserve
exactement le handle, thread, création/inspection, budgets, nettoyage et close
natifs. Les adaptateurs internes n'acceptent comme recette native que cette
implémentation, après contrôle thread/close ; aucune conversion de l'identité
d'un objet Java en pointeur. Pas de wrapper/owner supplémentaire par recette.
Les signatures publiques n'exposent pas MemorySegment ou native-token.
Une implémentation tierce du contrat ne constitue pas une recette RGN valide.

Les factories de préparation physique sur SteeringPhase deviennent des
terminaux publics recevant uniquement Request/Host/Boundary/recette : les
façades existantes délèguent toujours à ce pipeline unique. Ces opérations
valident physiquement leurs données ; aucune méthode handle/enterNative/
adoptExecution du plan n'est rendue publique. Le constructeur de diagnostic
ExecutionException(Status, Throwable) devient public, sans autorité.
SteeringTargets, service stateless existant, reçoit un constructeur public ;
son déplacement et celui des modes qui dépendent du snapshot d'évitement
attendent l'organisation cohérente de ces propriétaires. Ce lot ne prétend
pas avoir migré la phase physique, les cibles ou tous les modes de steering.

Alternatives : champs raw rendus publics (rejet), map globale objet->handle
(rétention/concurrence), réflexion friend (mécanisme custom inutile), deuxième
pipeline de préparation (divergence), wrapper qui doublerait l'owner, ou grosse
réécriture simultanée de tous les propriétaires de navigation (lot non borné).
L'interface + implémentation interne garde un objet propriétaire, avec cast
contrôlé au seul raccord interne. internal reste conventionnel sur classpath,
pas une garantie JPMS. Changement de noms binaires Java, ABI C 4 inchangée.

Sources primaires indépendantes revérifiées :
- [JLS 25 chapitre 7](https://docs.oracle.com/javase/specs/jls/se25/html/jls-7.html) :
  packages et visibilité, sans privilège du sous-package. Les interfaces
  publiques ne cachent pas automatiquement un package interne en classpath.
- [SWIG Java memory management](https://www.swig.org/Doc4.3/Java.html#Java_memory_management) :
  distinguer proxy, objet possédé et références empruntées ; comparaison sans
  nouvelle dépendance ni remplacement de FFM par JNI.
- [C++ Core Guidelines I.11/R.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i11-never-transfer-ownership-by-a-raw-pointer-t-or-reference-t) :
  expliciter la propriété et ne pas la déduire d'un pointeur nu ; rapprochement
  avec les owners natifs, pas règle de layout des packages Java.

Validation : compilation de tous les consommateurs, Steering/Guards/Recipe et
RecipePhase direct/paquet, profils et runtime en régressions directes,
Windows/Linux ; catégories valeurs, ownership/thread, validité/fraîcheur,
ressources et composition/effets. Contrôler absence des anciens noms, fermeture
source après préparation, fermeture refusée en callback, grant restant et
refus de recette étrangère. Minecraft hors serveur si ses imports changent.
Aucun nouveau build natif/campagne Studio ou assertion de gain CPU.


### P17 — Cibles/modes, observation commune et population d'évitement

Contexte : les huit façades SteeringTargets/Field/Queue/Section/Side/Traffic/
Yield/Flock partagent les valeurs physiques et les snapshots, pas le protocole
du plan. Leur appartenance à rgn est artificielle. Les déplacer sans exposer
planHandle ou multiplier les wrappers prépare la suite de la composition native.

Organisation : SteeringTargets rejoint motion/steering ; les sept façades de
modes (dont Flock) rejoignent motion/steering/modes. Ce sont des adaptateurs
publics des calculs natifs, pas des réimplémentations Java des algorithmes.
Les lectures/rapports et l'arène bornée de cibles partagés vont dans
internal/transport/steering/TargetWire ; aucun helper FFM rendu public dans
SteeringTargets pour permettre l'accès depuis le sous-package modes.
Les conversions géométriques réutilisent GeometryWire, sans déléguer à Ground.

Observation rejoint movement avec body/source/version/time/state/owner inchangés.
C'est l'état physique daté utilisé par steering, population et exécution, pas
une autorité du planner Ground. MovementWire reçoit les deux conversions
existantes ; ExecutionWire leur délègue. L'absence du propriétaire est codée
par son flag, distincte d'une révision de valeur zéro. Aucun défaut, clamp ou
validation de données introduit. L'identité/propriété du plan n'est pas déduite
de cette valeur déclarée par l'hôte.

AvoidanceSnapshot devient un contrat sous motion/avoidance ; son unique objet
propriétaire est NativeAvoidanceSnapshot dans l'adaptation interne de famille.
Build consomme toujours les mêmes valeurs et quotas, copie dans le propriétaire
natif, puis libère l'arène temporaire. Le raccord interne fait un cast vérifié
et contrôle thread/close, sans transformer un objet Java externe en handle.
Les adaptations Root et modes utilisent ce même raccord. Close reste explicite,
idempotent après succès, sur le thread propriétaire et refusé pendant l'usage
natif lorsque son CallGuard l'interdit. Ne pas créer un wrapper par utilisateur
du snapshot ou conserver ses entrées Java. AvoidanceTrace rejoint aussi avoidance.

GroupWire rejoint internal/transport/coordination : préflights, acteurs, rapports
et callback de bornes, sans accès aux propriétaires d'exécution. Ses conversions
d'observation/géométrie sont partagées. GroupStart/GroupStop restent à organiser
avec les propriétaires dont ils empruntent les handles ; leurs métadonnées
publiques existantes restent consommées, sans classe de compatibilité copiée.
Aucune méthode du plan ou de GroundExecution n'est ouverte pour ce rangement.

Alternatives : Observation dupliquée par domaine (divergence), helper par champ
(fragmentation), map objet->handle (rétention), snapshot wrapper supplémentaire
(coût et double durée de vie), exposition raw dans la façade publique, ou fusion
du steering, ORCA et admission en un service (responsabilités mélangées).
Choix : réutiliser MovementWire et un owner de snapshot, distinguer cibles/modes/
composition et garder un codec de cibles partagé. Les packages internes restent
conventionnels en classpath ; pas de promesse JPMS. Les noms binaires Java
changent et exigent recompilation, sans changement de DTO/ABI C 4.

Sources indépendantes revérifiées :
- [Reynolds 1999](https://www.red3d.com/cwr/steer/gdc99/) : steering local,
  locomotion et choix de haut niveau distincts ; justifie le rangement des
  préférences de flock/queue avec les modes, pas une garantie de collision.
- [Oracle Arena Java 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
  mémoire confinée, fermeture et accès sur son thread. L'owner natif survivant
  au transfert n'est pas l'arène de sérialisation Java ; nos quotas sont distincts.
- [SWIG Java memory management](https://www.swig.org/Doc4.3/Java.html#Java_memory_management) :
  distinguer objet possédé, proxy et emprunt ; comparaison sans adopter SWIG/JNI.
  Aucune de ces sources n'impose nos noms de dossiers ou nos budgets.

Validation ciblée : compiler tous les consommateurs ; runner modes réutilisant
SteeringPhaseContract et FlockBatchContract sans Following/OrientedFollowing,
direct/paquet. Composition/cibles direct/paquet, GroupJava (codec/preuves/trace/
snapshot), RecipePhase direct/paquet, Runtime direct/paquet. Cinq catégories :
valeurs et préférences ; effets Ground/Volume ; validité/fraîcheur/callbacks ;
ownership/thread/close/recette et snapshot étrangers ; ressources/batches/preuves.
Contrôler absence des anciens noms, conservation des corps de conversion/
création/close, observation owner absent/zéro et relecture de buffer. Minecraft
hors serveur si ses imports changent, sans campagne Studio ou nouveau build natif.


Constat de compilation P17 : DestinationField partage aussi l'encodage de
FieldSteering.Observed. Le corps existant rejoint SteeringWire.writeFieldObservation,
consommé par les deux façades ; aucune méthode FFM rendue publique sur le mode.
Régression directe ajoutée : testDestinationFieldJava, sans campagne régionale.


### P18 — Contrats Plan/exécution et borrow commun

Audit : Plan et GroundExecution possèdent les états de thread/arène/busy et
les buffers de l'unique autorité ; sessions, phase steering et following
consomment leurs opérations internes. Les déplacer en ouvrant handle/enter/
leave sur les façades publiques serait une régression d'encapsulation.

NavigationPlan (navigation) et MovementExecution (navigation/execution)
deviennent les contrats publics génériques, avec rapports/diagnostics et
données d'exécution existants. NativePlan et NativeExecution sont les deux
objets existants déplacés sous internal/runtime/navigation, sans façade/owner
supplémentaire. MovementExecution ne devient pas Closeable : la fermeture
demeure possédée par Plan/Session/Phase, comme avant. Une implémentation Java
externe ne produit pas un handle ; les raccords internes vérifient les types.
Les enums d'exécution deviennent purs, avec codes explicites dans ExecutionWire.

HostCallbacks rejoint internal/transport/navigation et garde l'unique faute,
les callbacks et leurs arènes. NativePlan.open centralise le transfert/cleanup
existant, avec le même retainNoPath. PlanWire possède les lectures communes
de rapports, déléguées par GroundWire. Les diagnostics sont constructibles
publiquement, sans pointeur/grant ; les refus métier sont inchangés.

PlanAccess constitue le raccord technique commun : borrow exclusif AutoCloseable
reprend les contrôles enter/leave et reset d'erreur existants ; read vérifie
thread/état sans entrer en exécution ni effacer la faute. Les ressources sont
fermées dans l'ordre précédent (transfert puis borrow). Un borrow fermé ou
lu depuis un autre thread est refusé. Pas de map globale, réflexion friend,
reset de budget, implicit retry ou deuxième autorité. Le grant reste natif.
Le borrow ajoute O(1) objet temporaire aux appels inter-familles ; les opérations
fréquentes de NativeExecution gardent leurs accès directs privés à NativePlan
dans le même package, donc pas de wrapper ajouté par propose/acknowledge.
Aucun chiffre d'octets JVM/CPU ne sera affirmé sans mesure.

PathFollowing devient un contrat de réglages/résultats sous motion/following.
Ses conversions, guide/admission partagés vont dans FollowingWire interne ;
les appels d'admission réutilisent l'entrée déjà gardée par Plan ou Session,
sans tenter un second borrow réentrant. L'exécution déjà admise est adoptée via
les mêmes buffers. Les autres familles consomment le raccord commun, sans
méthode raw rendue publique sur leurs contrats.

Alternatives : rendre tout public (rejet), wrapper Plan+backend supplémentaire
(double vie), map d'owners (rétention/concurrence), lambdas qui doublent tous les
appels du hot path, et réécriture des protocoles natifs (hors besoin). Interfaces
+ owners internes + borrow standard séparent contrat/mécanismes. Les noms Java
changent sans alias ; C/ABI 4 et politiques physiques/budgets restent inchangés.
internal reste conventionnel en classpath ; aucune promesse JPMS.

Sources primaires indépendantes revérifiées :
- [Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
  durée de vie, thread et fermeture ; ne définit ni notre grant ni nos reçus.
- [SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management) :
  séparer proxy/owner/emprunt et éviter une destruction du pointeur emprunté ;
  comparaison sans nouvelle dépendance SWIG/JNI.
- [Core Guidelines R.1/R.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii) :
  portée du contrôle de ressource, propriété explicite, pas une preuve de
  collision ou de coût Java ; try-with-resources applique la portée côté Java.

Qualification du propriétaire réellement modifié : chargement/valeurs/lifetimes,
plan/exécution, following, sessions/réparations, steering, groupes et régions,
avec consommations/échecs et callbacks ; composants Java directement dépendants
sur Windows/Linux, sans campagne C++/Studio. Vérifier cinq catégories :
valeurs/effets, erreurs/quotas, ownership/thread/close, réentrance/callbacks,
transfert/continuation/réparation et refus d'owners étrangers. Scopes exacts
à retenir dans tools/test/DEVELOPMENT.md après inspection des runners existants.


Constat d'intégration P18 : le permis coordonné était sérialisé par
PhaseCoordination et partagé avec PermitProtection. Les mêmes corps rejoignent
ExecutionWire.writePermit/writePermitMetadata ; les modèles purs se rangent
sous coordination. Aucun peer owner raw dans le contrat public. Les scopes
OwnerAccess/FollowingOwners réutilisent les fixtures/contrats existants et
qualifient les nouveaux borrows sans inventer un nouveau moteur de test.


### P19 — Déclarations de mouvement et codec commun

Les mêmes déclarations sont consommées par Ground, Volume, Mixed, sources
échantillonnées et phases steering, mais sont encore imbriquées dans Ground.
Les types rejoignent movement : CubicMovement (ancien GroundRequest.Move),
MovementMetric, EndpointSupport, SampledMovement et SampledMovementStep.
Le nom CubicMovement exprime le modèle borné actuellement interprété, sans
prétendre décrire toute extension MovementModel C++ ou comportement hôte.
Les noms/ordre/types des composantes et règles de validation restent inchangés.

MovementWire détient les trois écritures natives existantes et les associations
C explicites des deux enums. GroundWire délègue pour ses consommateurs de
domaine ; aucun codec concurrent ou record de compatibilité. Les contrats
publics sont purs, sans FFM ou dépendance à un planner. Le sampled reste emprunté
pendant prepare puis copié par le natif ; pas de copie supplémentaire Java ou
nouvelle allocation par champ. Toutes les entrées existantes conservent unités,
durées en ticks et bornes de sweep.

Alternatives : garder les modèles sous Ground (dépendance fausse), dupliquer
par domaine (divergence), alias dépréciés, universaliser tous les mouvements
dans un DTO neuf (changement produit), ou un convertisseur par champ.
Choix : conserver les descriptions actuelles et un codec physique de famille.
Les noms binaires changent et nécessitent recompilation ; C/ABI 4 inchangé.

Sources indépendantes revérifiées :
- [JLS 25 packages](https://docs.oracle.com/javase/specs/jls/se25/html/jls-7.html) :
  appartenance/imports et visibilité ; ne prescrit pas nos noms.
- [Core Guidelines I.4/SF](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  contrats typés et responsabilités cohérentes ; rapprochement avec le
  MovementBuilder C++ existant, pas justification d'une seconde logique Java.
- [Reynolds 1999](https://www.red3d.com/cwr/steer/gdc99/) :
  locomotion physique distincte des préférences de steering ; ce cadre ne
  prouve ni modèle physique universel ni collision pour toutes les formes.
Sources locales : movement_builder.h et sampled_movement.h, interpréteurs
déjà disponibles, pas nouveaux algorithmes.

Qualification ciblée : runtime/valeurs et anciens noms absents du JAR,
parités Ground/Volume/Mixed, déclarations/sampled, phases de recettes et modes,
Windows/Linux ; cinq catégories valeurs, physique, refus/ressources,
ownership/lifetimes, composition/continuation. Compilation de tous les
consommateurs et adaptateurs Minecraft modifiés hors serveur. Pas de campagne
C++/Studio ou de nouvelle reconstruction native.


### P20 — Contrats de phase physique et following orienté

U06/U19/U25 et la priorité de rangement demandent de conserver les services
natifs et de rendre leurs propriétaires lisibles. SteeringPhase expose le
contrat de phase sous motion/steering ; NativeSteeringPhase conserve l'objet
actuel, son plan/exécution, les grants et les mêmes trois scopes PlanAccess.
Les ouvertures statiques typées délèguent ; les entrées raw de profil restent
internes. Aucun deuxième propriétaire, algorithme, retry ou autorité.

Trajectory devient une interface read-only sample/bounds. NativeTrajectory
conserve le token, le thread, les deux buffers et le flag d'expiration ; même
objet par callback, expiration dans finally. Les callbacks retenus réutilisent
leurs buffers fixes. Aucun handle/token/FFM sur ce contrat public, pas de copie
de trajectoire. Les types/données/constructeurs et diagnostics restent identiques.
Les opérations de continuation, faute avant/après effet, publication du monde
et fermeture gardent les contrôles existants.

OrientedFollowing rejoint motion/following pour ses valeurs et callbacks ;
OrientedFollowingWire possède conversions/adapters et réutilise le validator
physique. NavigationOptions devient une valeur sous navigation et son codec
rejoint internal/transport/navigation. Les géométries et mouvements utilisent
leurs codecs communs, sans accès GroundWire dans la phase générique. Ne pas
rendre les tokens/borrows publics pour compiler ; seuls raccords techniques
nécessaires à leurs familles sous internal, convention de classpath existante.

Alternatives : déplacer les trois fourre-tout intacts, laisser une façade
racine/alias, wrappers supplémentaires, protocole de callback dupliqué, map
globale de handles ou nouvel évaluateur Java. Le contrat + implémentation
interne conserve un owner, exige recompilation des noms binaires et ne donne
pas une sécurité JPMS. L'ABI C 4 et les corps C++ ne changent pas ; aucun gain
CPU/mémoire annoncé par ce rangement.

Trois sources primaires indépendantes revérifiées :
- [Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
  durée de vie et confinement/fermeture ; motive les scopes explicites, pas les
  garanties de physique ou de quotas RGN.
- [SWIG, Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management) :
  distinction proxy propriétaire/emprunt et références retenues. Comparaison
  d'ownership, sans reprendre son finalizer, JNI ou gestion implicite du GC.
- [Reynolds 1999](https://www.red3d.com/cwr/steer/gdc99/) :
  steering distinct de locomotion/réalisation ; ne prescrit ni nos packages
  ni une preuve universelle de collision.

Qualification ciblée : cinq catégories valeurs/API, effets/refus physiques,
ressources, ownership/thread/callbacks, continuation/profils/session. Les
runners existants BindingRuntime, SteeringRecipePhase, SteeringModes,
FollowingOwners, ProfileSteering et parités vérifient les seuls composants
directement dépendants sur Windows/Linux, direct/paquet quand disponible.
Renforcer l'absence de FFM dans les contrats et la durée de vie de Trajectory.
Compiler les consommateurs ; l'inspection P20 constate qu'aucun source
platform-test ne consomme ces trois types, donc aucun adaptateur modifié ou
banc Minecraft relancé. Pas de campagne C++/Studio ou de reconstruction native.


### P21 — Coordination et preuves communes Java

U02/U19/U25 et la priorité de rangement imposent des propriétaires cohérents,
sans algorithme multi-agent Java. GroupStart/GroupStop rejoignent coordination
pour leurs Member et vérifications typées ; GroupWire contient leur transport.
PermitProtection est le contrat AutoCloseable, State/Report purs ;
NativePermitProtection conserve l'enregistrement, six buffers/handle/arène/
thread, effets hôtes et refus de fermeture engagée. Quatre codes d'état C
explicites, sans ordinal transmis ni nouvelle allocation par lecture.

L'inspection montre que l'évitement local empruntait ses données au groupe.
Actor/Metadata (ancien Snapshot)/Separation appartiennent donc à l'owner
AvoidanceSnapshot ; SeparationProof possède ProofEpoch/ProofLimits/Limits/
Report et BoundsQuery/BoundsResult. Les codecs/preflights/acteurs/callbacks
communs et le transport d'AvoidanceTrace vont à SeparationWire. Aucun record
dupliqué, alias, wrapper ou map globale. Évitement/adaptation indépendants
de coordination ; formats C historiques Group conservés, ABI 4 inchangé.

Alternatives : fourre-tout déplacé intact, dépendance de l'évitement au groupe,
DTO/codecs dupliqués, module common global ou factory par overload.
Le propriétaire de population et le contrat de preuve partagés suivent les
usages réels ; aucun nouveau framework, grant/retry ou gain CPU/JVM annoncé.
Noms binaires changés, recompilation requise ; internal conventionnel en classpath.

Trois sources primaires indépendantes revérifiées :
- [Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
  mémoire confinée, fermeture et expiration explicites.
- [SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management) :
  propriétaire/emprunt et références retenues, sans reprendre finalizer/JNI.
- [Core Guidelines I.4/R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  contrat typé et ressources explicites, confrontés au noyau existant.
[JLS 25](https://docs.oracle.com/javase/specs/jls/se25/html/jls-7.html)
complète visibilité/packages. Ces sources motivent propriété et lifetimes ;
elles ne prouvent ni collision universelle ni publication atomique hôte.

Huit tâches/OS : BindingRuntime, Group, Coordination et FollowingOwners,
direct/paquet. Cinq catégories valeurs/API, physique/refus, ownership/thread,
ressources/erreurs, composition/reçus. Coordination réutilise les anneaux
Ground/Volume et vérifie confinement/fermeture/cap de la protection ;
FollowingOwners conserve engagement/révocation/freinage sous reçus.
Minecraft modifié qualifié hors serveur sur les deux OS ; pas de campagne
C++/Studio ou reconstruction native. Corps complets de preuve/trace/owners
et codecs comparés à la base, types/diagnostics et budgets conservés.


### P22 — Demandes/configuration et choix de recherche Java

U04/U19/U25 et la priorité de rangement placent NavigationRequest,
NavigationSections et MovementRequest ensemble sous navigation/configuration.
MovementRequest est un composite de résolution (limites/rapport de navigation,
permissions, catalogue/profil), pas une primitive physique à placer dans
movement. Les records, copies immuables, absence/zéro, validations, provenance
et permissions restent identiques ; résolution/physique restent natives.

Les quatre codecs/rapports rejoignent internal/transport/configuration.
Seuls leurs raccords techniques nécessaires sont publics dans internal ;
helpers et budgets de copie restent privés. Les conversions communes viennent
de GeometryWire plutôt que de GroundWire ; aucun nouveau codec propriétaire
par champ ou logique de permission Java.

Les choix statiques GroundRequest.Strategy et incrémentaux NavigationSession.Strategy
sont déjà partagés par toutes les familles. SearchStrategy et IncrementalStrategy
rejoignent navigation/search, purs ; SearchWire détient leurs cinq codes C.
Ce sont les choix fermés du format C actuel, pas un catalogue universel des
stratégies enregistrables natives. Les enums Issue/Section des demandes sont
aussi purs ; 13 diagnostics et 11 bits C restent explicites dans leurs codecs.
L'ordinal Java ne devient jamais un code C. Aucun nouvel algorithme de recherche.

Alternatives : garder le composite sous movement (dépendance inversée vers
configuration/navigation), multiplier les records par domaine, laisser
stratégies communes sous Ground/Session, enum public couplé au transport,
alias dépréciés ou nouveau moteur de résolution. Les propriétaires cohérents
et codecs existants évitent ces écarts, sans nouveau framework ou handle raw.
Noms binaires changés, recompilation requise ; internal conventionnel sans JPMS.
ABI C 4, algorithmes, grants et comportements inchangés ; pas de gain CPU/JVM annoncé.

Sources primaires indépendantes revérifiées :
- [JLS 25 packages](https://docs.oracle.com/javase/specs/jls/se25/html/jls-7.html) :
  appartenance, imports/visibilité et dépendances des contrats.
- [Core Guidelines I.4/SF](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  interfaces typées et responsabilités cohérentes, rapprochées du noyau existant.
- [SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management) :
  distinguer données copiées et owners/emprunts ; sans reprendre JNI/finalizers.
Elles motivent contrats/ownership, pas nos noms, les quotas ou une preuve
universelle de collision. Conserver les diagnostics/budgets d'inspection
existants et vérifier les champs/associations de codes à la base.

Quatorze tâches ciblées/OS : BindingRuntime, ProfileRequest, MovementRequest,
SectionRequest direct/paquet ; GroundJava, trois parités C/Java Ground/Volume/
Mixed, GroundSessionJava et RegionalRouteJava. Cinq catégories valeurs/API,
permissions/refus, ownership/version/copie, quotas/diagnostics et réalisation/
composition/réparation. Compiler tous les consommateurs ; adapter les imports
Minecraft hors modules et les vérifier hors serveur. Pas de campagne C++/Studio
ou reconstruction native. Anciens types/chemins retirés sans alias.


### P23 — Contrat, builder et propriétaire de profil Java

U04/U19/U25 et la priorité de rangement séparent NavigationProfile sous
navigation/profile (interface, six records et interface Builder) de
NativeNavigationProfile sous internal/runtime/profile. Le builder interne
conserve les champs/copies/chaînages actuels, sans DTO intermédiaire ou getters
techniques publics. Le profil natif garde le handle et les rapports copiés ;
un enfant reste indépendant de la fermeture de son parent, le plan de celle
du profil. Métadonnées déjà possédées consultables après fermeture conservées.

Les ouvertures réelles Ground/Volume/Mixed et sessions sont placées dans
leurs planners existants, via terminaux typés openResolvedProfile/
openResolvedProfileSession. L'interface conserve les commodités de profil.
Aucune signature publique ne contient de FFM ; les factories raw de sessions
restent privées à leur package actuel. Le codec commun NavigationProfileWire
rejoint internal/transport/profile ; le descripteur Volume va à VolumeWire.
Les providers seront rangés ensuite, sans nouvelle façade/fichier racine.

ProfileAccess.Borrow est le raccord interne spécialisé, comme PlanAccess :
vérifie implémentation native/thread/fermeture, bloque close et une seconde
opération du même profil pendant préparation/encodage/callback. Expire en
try-with-resources ; un close depuis un autre thread ne relâche pas l'emprunt.
Cette garde est nécessaire pour ne pas garder un pointeur après fermeture
réentrante pendant la lecture d'une collection hôte avant l'appel C.
Les résolutions de requête et phases steering utilisent la même garde.
Refus explicite REENTRANT à travail zéro avant effet : préparation retournée
avec diagnostic et sans phase pour steering, exception de résolution/close
comme auparavant, sans reset/grant neuf ;
erreur/exception restitue le scope. Aucun transfert de propriété au borrow.

Un objet Java O(1) temporaire par ouverture/résolution, aucun tableau/map
retenu ; ce coût VM est distinct des crédits/octets natifs et non mesuré
comme RSS/CPU. Les calculs/résolution, copies natives, buffers/cleanup et
quotas existants restent les mêmes. Pas de nouveau framework ni autorité.

Alternatives : exposer les helpers FFM publics des contrats, propriétaire
interne laissé à la racine, DTO/copieurs par champ du builder, map de handles,
callback friend générique ou owner supplémentaire. Contrats typés, providers
existants et borrow spécialisé évitent ces chemins. Noms binaires changés,
recompilation requise ; internal conventionnel en classpath, sans JPMS.
ABI C 4 et C++ inchangés. Ne pas rouvrir les principes déjà approuvés.

Trois sources primaires indépendantes revérifiées :
- [Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
  durée de vie/confinement/fermeture ; le pointeur opaque d'une ressource C
  demande en plus son propre contrôle d'ownership.
- [SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management) :
  propriétaire/emprunt et références pendantes ; comparaison sans JNI/finalizers.
- [Core Guidelines R.1/I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii) :
  ressources gérées par portée et contrats explicites, confrontés au noyau.
Elles motivent la propriété et les scopes, pas nos noms, quotas ou collision
universelle. Préserver les opérations natives et comparer leurs corps.

Vingt tâches/OS : BindingRuntimeJava/Package, ProfileOwnerJava/Package,
ProfileRequestJava/Package, MovementRequestJava/Package, SectionRequestJava/Package,
ProfileSteeringJava/Package, SteeringRecipePhaseJava/Package, FollowingOwnersJava/
Package, trois parités Ground/Volume/Mixed, GroundSessionJava.
Cinq catégories valeurs/API et builder, thread/lifetime/propriété, réentrance/
exceptions, quotas/diagnostics et réalisation/transfert/réparation.
ProfileOwner réutilise les fixtures existantes ; couvre fermeture réentrante
pendant préparation, owner étranger refusé, scope expiré/thread et restauration.
Compiler tous les consommateurs. L'inspection P23 constate qu'aucun adaptateur
platform-test n'utilise ce profil ; aucune modification ou campagne Minecraft.
Pas de campagne C++/Studio ou reconstruction native.

### P24 — Déclarations et encodage de préparation indépendants de Ground

Constat vérifié : GroundSequenceRequest fournit aussi les réglages physiques
du profil commun, de Volume et des essais Minecraft de vol. SampledSearchRequest
décrit un graphe hôte sans mesh, mais son contrat et son encodage restent à la
racine/GroundWire. Le C++ possède déjà MovementSequenceRequest,
MovementSequenceLimits et MovementChecks sous movement ; ce rangement ne crée
ni algorithme ni capacité nouvelle.

Décision : movement/preparation possède MovementSequenceRequest et sa Phase,
PreparationSettings (quatre tolérances/pas physiques) et PreparationLimits
(huit quotas de préparation). Settings/Limits deviennent des records communs
nommés, plutôt que des membres d'une requête de domaine. navigation/search
possède SampledSearchRequest et ses Node/Edge/Limits. Conserver exactement
composantes, ordre, valeurs, diagnostics négatifs, surcharge sans sampledMoves,
indexation cubic puis sampled et emprunt des listes pendant l'appel ; copies
natives existantes après ouverture. Ne pas introduire de List.copyOf ou
validation supplémentaire par opportunité.

PreparationWire sous internal/transport/preparation reprend descripteur commun,
phase et copies/quota de modèles échantillonnés. SampledSearchWire sous
internal/transport/search possède encodage du graphe/descripteur de recherche
et réutilise ce descripteur commun. MovementWire possède encodage tableau de
modèles cubiques et contrôle de cardinalité communs. GroundWire perd ces
mécanismes, sans copie concurrente ni alias de compatibilité. Tous les appels
gardent encodage et C d'origine, y compris les noms ABI historiques Ground.
Les terminaux prepare/open et GroundHost restent provisoirement dans leur
owner existant ; leur migration avec les providers est l'action suivante,
pas une indépendance totale des services déjà acquise.

Alternatives : conserver des réglages sous Ground ou imbriqués dans une
séquence (faux propriétaire pour profils/Volume), dupliquer par domaine,
nouveau framework de préparation, wrappers d'anciens types. Les quatre valeurs
publiques et codecs par responsabilité réutilisent le noyau et les owners.
Noms binaires changés, recompilation requise ; aucun raw FFM public ajouté.
Pas de gain CPU/mémoire annoncé. Parcours O(V+E) du graphe et O(M+S) des
modèles/pas, O(1) état local hors buffers/copies natifs déjà bornés ;
réorganisation de code, sans nouvelle allocation par élément.

Trois sources indépendantes primaires revérifiées :
- [JLS 25 packages/imports](https://docs.oracle.com/javase/specs/jls/se25/html/jls-7.html) :
  cohésion, visibilité et noms des contrats ; imports des types communs.
- [Core Guidelines I.4/SF](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  contrats typés et responsabilités ; rapprochés des contrats C++ actuels.
- [SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management) :
  distinguer valeurs empruntées et copies/owners natifs ; sans adopter JNI
  ni finalizers. Ces références soutiennent les frontières, pas nos noms,
  quotas ou une preuve universelle de validité physique.

Qualification ciblée avant clôture : quatorze tâches/OS, BindingRuntimeJava/
Package, GroundJava, GroundParityJava, VolumeJava, VolumeParityJava,
MixedParityJava, GroundSessionJava, ProfileRequestJava/Package,
ProfileSteeringJava/Package, RegionalRouteJava et DimensionJava.
Cinq catégories API/valeurs, physique/graphe/2D-3D, ownership/copie/thread,
quotas/refus et composition/profils/réparation. Audit normalisé des records,
descripteurs, helpers déplacés et autres corps consommateurs ; anciennes
classes et classes imbriquées absentes des deux JAR, API publique sans FFM.
Adapter les consommateurs Minecraft concernés et vérifier hors serveur
client/contract/adapters sur les deux OS. Réutiliser arbres et paquets ;
aucun C++/ABI modifié, aucune campagne Studio ou reconstruction native.

### P25 — Requêtes physiques communes et adaptateurs de domaine

Constat : GroundHost mélange sampling canonique de polygone, validation de
phase et validation d'ancre ; VolumeHost utilise sa Validation, et les
sessions/profils/régions utilisent son Validator. MovementWorld et
GroundStateSampler sont déjà des responsabilités distinctes en C++.
VolumeHost.Region charge en plus des codes FFM depuis une donnée publique.

Décision : rgn.movement.MovementValidator est le contrat fonctionnel de phase,
avec son record Validation(status, work). AnchorValidator dans movement
possède la validation exacte d'état et réutilise ce résultat. GroundHost
sous navigation/ground et VolumeHost sous navigation/volume étendent
MovementValidator : ils ajoutent respectivement sample/Sampler/Sample et
classify/Classifier/Region/Classification, sans recopier validate. Les types
publics restent sans FFM et les valeurs Region sont utilisables avant load.
Pas de nouveau World prétendant exposer plus de possibilités que l'ABI actuelle.

HostCallbacks conserve l'unique collecteur d'erreur par owner et les upcalls
communs validator/anchor. Son descripteur preparationHost ne contient que la
validation ; le nom/layout C historique RgnGroundHost reste ABI 4. GroundHostWire
interne au transport/ground possède sample et assemblage du host Ground ;
VolumeHostWire interne au transport/volume reprend host/classifier/classify.
Les cinq codes Region sont explicites dans ce codec, jamais l'ordinal Java.
Tous les callbacks gardent même statut, travail, conversion d'exception et
arène. La session conserve sampler dans l'arène de l'appel, validator snapshot
dans snapshot et validator live dans lifetime ; aucune fermeture/transfert
ou nouvelle autorité. Pas de bus, map de handles ou wrapper owner.

prepare(MovementSequenceRequest, MovementValidator) n'exige plus de sampler.
La fonction C déclarée vérifie seulement host->validate ; le chemin conserve
ses modèles/phases/quota et le plan natif. Les terminaux communs sont encore
dans GroundPlanner ; leur déplacement fait partie du rangement suivant,
sans rétablir une méthode dépréciée. Adapter tous les consommateurs, pas d'alias.

Alternatives : validation sous Ground, copies par domaine, superinterface qui
exige une requête de mesh pour toute phase, classe World/builder concurrent,
codes FFM dans les enums publiques. Les petits contrats de rôle et codecs
existants évitent ces couplages. Recompilation Java requise, internal est une
convention classpath sans JPMS ; ABI/C++ inchangés, aucun gain CPU/RSS annoncé.
Adaptation O(1) par callback hors calcul hôte et buffers fixes de conversion ;
aucun nouveau stockage retenu ou allocation par élément de navigation.

Trois sources indépendantes primaires revérifiées :
- [JLS 25 interfaces](https://docs.oracle.com/javase/specs/jls/se25/html/jls-9.html) :
  sous-typage, méthodes héritées et contrats fonctionnels sans classe commune.
  [Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
  précise arènes/upcalls et frontière d'exception ; même organisme, non compté
  comme quatrième source indépendante.
- [Core Guidelines I.4/I.25/SF](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  rôles substituables et responsabilités, confrontés aux contrats C++ existants.
- [SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management) :
  contrats empruntés, rétention et propriétaires, sans adopter JNI/finalizers.
Sources de principes et limites, pas preuve des noms, quotas ou physique.

Seize tâches ciblées/OS : BindingRuntimeJava/Package, GroundJava, VolumeJava,
MixedJava, GroundSessionJava, RegionalRouteJava, DestinationFieldJava, GroupJava,
ProfileOwnerJava/Package, ProfileSteeringJava/Package, GroundParityJava,
VolumeParityJava et MixedParityJava. Cinq catégories valeurs/contrats avant
load, effets/refus/callbacks, ownership/thread/réentrance, quotas/diagnostics
et composition/réparations/régions. Contrôle des corps/conversions/arènes et
des cinq codes conservés ; anciens types/classes imbriquées absents des JAR.
Minecraft touché : client/contract/adapters hors serveur sur Windows/Linux.
Réutiliser les arbres/probes/paquets. Pas de rebuild natif ou campagne Studio.

### P26 — Entrées des providers et préparation indépendante du domaine

U19/U25 et le rangement prioritaire imposent des responsabilités de famille,
sans exposer des pointeurs pour déplacer un fichier. Inventaire : les providers
partagent des constructeurs/factories package-private avec les sessions ; les
rendre publics exposerait des Arena/MemorySegment. GroundWire garde encore
douze forwards de valeurs communes employés hors Ground. GroundRequest.Up
contient six codes natifs et les données Attempt/AttemptLimits utilisées par
le profil commun appartiennent encore au propriétaire GroundProfileHandle.

Décision : GroundRequest, VolumeRequest et MixedRequest rejoignent
navigation/ground, volume et mixed. Attempt/AttemptLimits deviennent membres
de GroundRequest. L'audit des fixtures complète celui de production :
from est aussi consommé par de nombreux tests de profils/sessions ; conserver
cette factory typée, publique dans le nouveau record (même corps/ordre de
champs), plutôt que recopier sa conversion. NamedMove/SetupLimits restent au
profil Ground spécialisé ; ce lot ne supprime pas un service utilisé.

GroundWire/GroundProfileWire rejoignent internal/transport/ground, VolumeWire
internal/transport/volume. Les méthodes inter-familles du transport interne
sont publiques uniquement dans internal ; les helpers restent privés.
Retirer les forwards GeometryWire/MovementWire/PlanWire et adapter leurs
consommateurs aux codecs communs. Le mesh garde ses conversions propres.
Up est pur ; les six associations C explicites sont dans GroundWire, sans
ordinal ni chargement natif nécessaire pour les données publiques.

Le contrat MovementPreparation sous movement/preparation reçoit les deux terminaux
existants prepare(sequence, MovementValidator) et open(sampledGraph,
MovementValidator). load(Path) réutilise NativeLibrary et sélectionne l'unique implémentation
stateless NativeMovementPreparation sous internal/runtime/preparation ;
aucun wrapper/DTO par appel et contrat sans FFM, même dans ses types imbriqués.
Aucun propriétaire de ressource supplémentaire : l'ouverture
garde l'unique NativePlan, ses callbacks/cleanup/quota. Retirer les deux
anciens terminaux et leur helper de GroundPlanner, sans alias, réencoder
les consommateurs réels et conserver les appels C historiques inchangés.
Les providers/sessions et MixedProfileWire restent provisoirement à la
racine tant que leurs accès d'ownership sont liés ; leur migration demeure
à faire, avec contrats publics sans FFM et owner interne, pas une exemption.

Alternatives : exposer constructeurs/factories raw des sessions, codecs
publics de façade, forwards communs par domaine, requêtes dépendant d'un
owner de profil, wrappers des anciens terminaux ou moteur supplémentaire.
Données/transport/opérations réelles sont séparés, sans nouveau framework.
Noms binaires changés, recompilation Java requise ; internal classpath
conventionnel, pas de sécurité JPMS. ABI 4/C++ inchangés. Les copies/contrôles
et les parcours O(V+E), O(M+S), O(1) état local hors buffers/copies natifs
bornés restent identiques ; une façade Java stateless par load, aucun gain
CPU/RSS annoncé.

Trois références primaires indépendantes revérifiées :
- [JLS 25 packages](https://docs.oracle.com/javase/specs/jls/se25/html/jls-7.html) :
  imports/visibilité/cohésion, pas besoin d'un module Gradle par package.
- [Core Guidelines I.4/SF](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  contrats typés et séparation calcul/composition, confrontés au noyau existant.
- [SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management) :
  séparer données d'entrée et propriétaires/emprunts natifs sans adopter JNI/
  finalizers. Ces références soutiennent les frontières, pas nos noms,
  quotas ou une garantie physique nouvelle.

Dix-sept tâches ciblées/OS : BindingRuntimeJava/Package, GroundJava, VolumeJava,
MixedJava, DimensionJava, GroundSessionJava, RegionalRouteJava,
DestinationFieldJava, GroupJava, ProfileRequestJava/Package,
ProfileOwnerJava/Package, GroundParityJava, VolumeParityJava, MixedParityJava.
Cinq catégories API/valeurs avant load, physique/graphe/frames, propriété/
copies/thread, quotas/erreurs et composition/réparation/régions. Comparer
corps des trois requêtes/records, codecs et terminaux, six codes Up, autres
consommateurs ; anciens types/terminaux absents des JAR, contrats sans FFM.
Minecraft modifié : client/contract/adapters hors serveur, deux OS.
Arbres/probes/paquets existants réutilisés ; pas de rebuild C++/Studio.

### P27 — Contrats de session et propriétaires internes

U19/U25, le rangement Java et l'ownership approuvé imposent un contrat public
sans arène/pointeur, tout en conservant une session/un plan/une autorité.
NavigationSession contient aujourd'hui six records et les opérations natives ;
GroundSession possède aussi cinq types de résultats communs utilisés par
Volume/Mixed. Ses factories et le constructeur de la base partagent rgn.
Les rendre raw publics dans ces contrats n'est pas une solution de migration.

Décision : navigation/session/NavigationSession devient une interface avec
ses opérations publiques inchangées et onze types de valeurs communs
(six existants plus Change/Report/Disposition/Repair/Admission). GroundSession
sous navigation/ground étend le contrat et conserve Input. MixedSession sous
navigation/mixed étend le contrat, conserve Crossing/Ports et ports().
Les six Disposition deviennent des valeurs pures avant load ; leur décodage
explicite non ordinal appartient à SessionWire interne. Conserver diagnostics,
ordre/champs/validations, zéro versus absence et signatures de fermeture
sans nouvelle exception checked. Aucun alias des anciennes racines.

NativeNavigationSession sous internal/runtime/session reprend le même état,
constructeur, protocole Factory/OpenSession et corps complets des opérations.
NativeGroundSession/NativeMixedSession reprennent leurs propriétaires concrets,
sans façade objet supplémentaire ni délégation des méthodes de session.
Le constructeur/factories techniques raw deviennent accessibles uniquement
dans les classes internal, jamais les contrats publics. Les planners existants
sélectionnent ces mêmes implémentations réelles ; aucun SessionAccess, map,
événement ou owner concurrent. SessionWire rejoint internal/transport/session ;
ses conversions sont communes, ses entrées Ground/Volume restent explicites.

Conserver exactement : PlanAccess et son thread/borrow/fault ; instance unique
MovementExecution ; buffers/close ; snapshot initial possédé ; staged fermé
sur refus/exception et ancien snapshot libéré seulement après committed ;
callbacks live en lifetime ; fermeture du plan avant snapshot, sans fermer
ce dernier si le plan refuse. Ports immuables conservent leur lecture après
close comme auparavant. Grants, reçus, budgets de copie/réparation, C/ABI 4 et
C++ inchangés. Adaptation de la réflexion du fixture vers l'owner interne
réel, sans hook de cycle de vie public ni assouplissement des critères.

Alternatives : constructeurs raw dans les contrats, classe publique porteuse
de FFM, wrapper par owner, copies des résultats par domaine, nouvelle map/
protocole de session. Interfaces et propriétaires existants évitent ces
coûts/risques. Recompilation Java requise, internal classpath conventionnel,
pas de confinement JPMS. Aucun objet/protocole supplémentaire par opération,
mêmes parcours et buffers bornés ; aucun gain CPU/RSS annoncé. Décodage de
six valeurs en O(1), sans table par appel ; coût d'initialisation FFM distinct.

Trois sources primaires indépendantes revérifiées :
- [JLS 25 interfaces](https://docs.oracle.com/javase/specs/jls/se25/html/jls-9.html) :
  séparation contrat/implémentation et héritage de contrats sans état.
  [Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
  précise confinement/fermeture ; même organisme, pas une source indépendante.
- [Core Guidelines R.1/I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii) :
  propriétaire de ressource explicite, libération par portée et contrats typés.
- [SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management) :
  propriété versus emprunt, rétention et références pendantes ; sans adopter
  JNI/finalizers. Ces textes motivent les frontières, pas nos noms, quotas
  ou une nouvelle garantie d'exécution physique.

Dix-huit tâches ciblées/OS : BindingRuntimeJava/Package, GroundSessionJava,
VolumeJava, MixedJava, GroupJava, RegionalRouteJava, GroundParityJava,
VolumeParityJava, MixedParityJava, FollowingOwnersJava/Package,
ProfileOwnerJava/Package, ProfileRequestJava/Package, SectionRequestJava/Package.
Cinq catégories valeurs/contrats avant load, thread/propriété/fermeture,
snapshot/callback/exception, quotas/diagnostics et physique/composition/
réparation. Comparer tous les corps, champs, factories/cleanup et codecs,
six codes Disposition ; anciennes familles/classes imbriquées absentes des
JAR, contrats sans FFM. Les tests existants inspectent déjà les scopes réels,
le refus gardant le snapshot et sa destruction après adoption.
Minecraft touché : client/contract/adapters hors serveur, deux OS.
Arbres/probes/paquets existants ; pas de rebuild C++ ou campagne Studio.
