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
le raccord des gardes durables aux profils et les autres sous-chaînes restent à réaliser.

Cartographie de composition à poursuivre (les services réels et limites
restent ceux des documents propriétaires, pas une nouvelle architecture) :

| Chaînage | Propriétaire C++ | Java actuel | Écart |
| --- | --- | --- | --- |
| Catalogue/sélection | MovementCatalogueBuilder, NavigationConfigurationBuilder | NavigationProfile.Builder.movements | Capture native disponible ; vocabulaire de famille à composer |
| Routing/réparation | NavigationProfile et registres/NavigationBuilder | ProfileRouting et sessions | Sous-chaîne native et façade ciblée C/Java qualifiées ; composition générale restante |
| Smoothing | SmoothingSettings.chain et SmoothingRegistry | Parameters/ProfileSmoothing et Settings | Sous-chaîne native then et façade ciblée C/Java qualifiées |
| Steering/gardes | NavigationProfileBuilder::Steering, SteeringRecipeBuilder, SteeringGuardBuilder et sélecteur | ProfileSteering, SteeringRecipe, SteeringGuard, SteeringPhase | Trois blocs natifs/C/Java et programme possédé natif qualifiés ; raccord profil du programme restant |
| Réalisation/évitement | MovementExecution/PathFollowing/AvoidancePhase | ouvertures/continuations/reçus | Préférence distincte de faisabilité |
| Monde/but/reprise | builders/sessions/régions | quatre chaînes rgn/dsl et services régionaux | Chaîne générale encore absente |

### Action courante — P35b : programme de steering dans le profil natif

Contexte U06/U19/U25 : le [programme C++ possédé](docs/kernel.md#owned-steering-program)
partage maintenant gardes et recettes, lie la seule branche choisie aux observations
fraîches et consomme les grants explicites. Décision/alternatives/sources dans
[architecture](docs/architecture.md#owned-steering-program) ; preuves et limites dans
[build](docs/build.md#owned-steering-program). La sélection physique qualifiée utilise
encore ce programme explicitement depuis l'appelant. Aucun profil ne le possède et
le grand DSL T172 ainsi que les cinq obligations globales restent ouverts (17/22).

Écart à traiter : NavigationSettings/Overrides/Policy/Origins et les captures
possèdent actuellement une recette fixe. Le programme doit rejoindre ces mêmes
owners et le chaînage NavigationProfileBuilder::Steering, sans moteur de résolution,
évaluateur, autorité ou copie d'AST par agent supplémentaires. Une composition
liée librement par l'appelant ne suffit pas à imposer le choix du profil.

Prochaine réalisation :
1. Lire validation/résolution/capture des sections, completion fluide, préparation
   et continuation du steering ; cartographier la recette fixe, les permissions,
   révisions et les points d'engagement de l'autorité. Examiner aussi les
   consommateurs C/Java avant de changer les types/layouts C++ dont ils dépendent.
2. Comparer section de programme distincte et choix typé recette/programme dans
   le même bloc ; consigner au moins trois sources primaires indépendantes,
   alternatives et limites avant code. Définir précisément héritage/remplacement,
   collisions de couches, absence/zéro, acquisitions et inspections. Aucun clear
   implicite d'une contrainte ni permission physique déduite d'une préférence.
3. Faire posséder le choix immuable par les propriétaires de configuration
   existants. À l'ouverture/continuation, sélectionner et lier sous leurs contrôles
   canoniques, avec observations fraîches et un seul grant/autorité ; ne pas
   permettre de contourner le profil par une autre recette ou un index choisi.
   Préserver branche/refus, contexte de révision, reçus et arrêts existants.
4. Déclarer la portée ciblée dans tools/test/DEVELOPMENT.md : cinq catégories
   valeurs/ordre/couches, conditions/capacités, propriété/temporaires, quotas/
   refus/réentrance, Ground/Volume/continuation. Qualifier C++ d'abord ; si des
   types consommés par le transport changent, reconstruire ses consommateurs
   directement concernés. La façade du nouveau programme C/Java vient ensuite.
5. Archiver contexte/décisions/preuves dans docs/, actualiser audit/backlog avec
   les seules preuves acquises, commit/push segmentés puis remplacer ce bloc.

Première action : suivre steeringRecipe depuis configuration.h vers ses captures,
le résolveur, le builder fluent et la préparation/continuation physique ; comparer
les deux modèles d'intégration sans ajouter de protocole concurrent. Les seuls
prédicats restent support et seuil de vitesse. Corps/géométrie/contacts/physique
et admission vérifient toujours le réel ; aucune nouvelle tentative après refus.

Préserver le périmètre T172 complet (corps/mouvements/domaines, recherche/réparation,
smoothing, steering/gardes, évitement/reprise, limites et agent/monde/but). Pas de
qualification globale, Studio/Paper ou FlameGraph déduite de ce lot. Préserver
steering utilisateur, intégrations, licences et profilage ; réutiliser les arbres,
caches et paquets. L'objectif global demeure actif.

### Critères de fin et suite de T172

#### Décision P35b avant implémentation — choix typé unique

Audit du 10 novembre : douze champs de configuration/capture, dont recette,
permission et origine associées ; prepareSteeringPhase lie cette recette avant
le registre/physique, continueSteeringExecution possède seul le grant engagé.
Le C transporte uniquement la recette fixe et ses inspections ; ses consommateurs
C++ doivent être adaptés/reconstruits, sans prétendre exposer le programme en Java.

Décision : remplacer le champ natif steeringRecipe par steeringChoice, un
optional de variant<SteeringRecipe, SteeringProgram>, et renommer sa permission/
origine. Un bloc est absent (héritage) ou contient exactement un choix entier.
Profil/requête remplacent ce bloc selon le résolveur existant ; une requête doit
avoir la permission correspondante, jamais un clear implicite ou une physique
relâchée. La complétion d'un profil capturé refuse toute collision de ce même
bloc, y compris recette versus programme. Le proxy recipe/program sélectionne
la même valeur possédée, remplaçable avant son premier terminal. Aucun alias
natif déprécié : les consommateurs sont migrés ensemble, le SDK n'est pas publié.

SteeringRequest est une variante d'entrées fraîches : composition unique ou
SteeringProgramInput contenant la table de compositions. Les mêmes méthodes
compose/build/continue acceptent ce type et gardent leurs contrôles/propriétaires.
Un programme configuré exige la table et décide son index lui-même ; composition
isolée, termes pondérés ou sélection ad hoc ne peuvent pas le contourner. Une
recette fixe ou l'absence de choix exige la composition unique. La liaison
partagée délègue aux deux bind existants, sans nouvel évaluateur. Le résultat
SteeringEvaluation rapporte la branche du programme, y compris son refus.
La continuation consomme le grant de l'autorité existante, jamais celui d'un
nouveau builder ; aucun renouvellement ou deuxième essai physique implicite.

Le programme immuable conserve aussi la longueur maximale de ses clés,
calculée en O(1) par acquisition sur les six axes fixes. Le résolveur valide
alors sa forme/déplacement et ses bornes en O(1), sans parcourir les choix avant
un grant. Métadonnée et type du choix coûtent quelques octets explicites, à
mesurer ; les payloads restent partagés. Observations/table restent empruntées
uniquement pendant l'appel ; la branche liée garde son snapshot possédé.

Alternatives : un treizième champ programme imposerait deux permissions/origines
et un clear entre types ou des états contradictoires ; conserver le nom recette
pour un programme rendrait le contrat trompeur ; dupliquer les méthodes/protocoles
de build et continuation risquerait une autorité parallèle ; parcourir les clés
à chaque résolution ajouterait O(C) travail non couvert au préflight existant.
Le transport C garde ses layouts/noms de wire ABI 5 de recette fixe ; conversion
typée et refus d'une inspection non représentable, sans fallback. Le contrat
C/Java du programme sera ajouté ensuite, depuis le C++ réellement qualifié.

Sources primaires indépendantes revérifiées avant code le 10 novembre :
- [WG21, variant](https://eel.is/c++draft/variant) : alternative typée et durée
  de vie ; ne définit pas nos permissions ni nos limites physiques.
- [Stroustrup/Sutter, Core Guidelines I.4/Con](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  interfaces typées et immuables ; la métadonnée dérivée évite un second owner.
- [Reynolds 1999](https://www.red3d.com/cwr/steer/gdc99/) : choix/steering/
  locomotion séparés ; la préférence n'est pas une autorisation d'exécution.
- [Abrahams, exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  refus atomique, invariants et injection ; aucune compensation de crédits.

Qualification : cinq catégories ciblées profils/programme, régressions capture,
profils/recettes/steering concernés et consommateur physique Ground/Volume ;
rebuild/23 C et 17 JVM existants par OS pour les types natifs consommés. Ajouter
les tests positifs/négatifs du nouveau programme seulement côté C++ dans ce lot.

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
