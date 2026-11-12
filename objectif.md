# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md).
[Backlog global](remaining.md) : l'objectif reste actif jusqu'à réalisation complète ;
une unité qualifiée ne ferme pas les obligations restantes.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P44d — Préparation indépendante générique et diagnostics

#### Contexte et résultat requis

U03/U04/U19/U25 : Java doit composer les vrais modèles et services C++ depuis le
terminal de préparation indépendant, sans être limité aux listes cubiques et
échantillonnées. L'[audit movement](docs/kernel.md#movement-binding-parity)
identifie encore les modèles arbitraires, MovementEndpointQueries par phase,
provenance et diagnostics complets. Les contextes/source builders plus riches
ne prouvent pas la parité de ce terminal. Backlog global **17/22**.

Socle 54abc6eb3, ABI **20**. Les trajectoires et engagements conservés C/Java sont
[archivés et qualifiés dans leurs lots](docs/build.md#java-movement-engagement) ;
les nouvelles décisions ne doivent pas réintroduire un propriétaire d'autorité
ou un programme physique Java parallèle. MovementExecution reste l'autorité.
L'hôte fournit ses mouvements ; aucune factory walk/jump/dash/flight dans le kernel.

#### Action immédiate — audit puis décision sourcée avant code

Comparer movement.h, movement_sequence.h et leurs consommateurs aux DTO C,
NativeMovementPreparation, MovementSequenceRequest, catalogue/profil et modèles
hôtes actuels. Tracer exactement les propriétaires et les diagnostics natifs :
MovementPreparation, refus, couverture, work/pic ; MovementSequenceStatistics,
phases préparées, scratch, mémoire retenue/contrôle, révisions source et queries.
Ne pas déclarer une absence bénigne sur la seule base de trajets qui passent.

La préparation native sait consommer un MovementModel et des phases possédant
un shared_ptr de modèle, avec cible explicite ou query d'endpoint. Le terminal
Java actuel passe par rgnPrepareGroundSequence/WithSamples. Étudier une surface
commune pour modèles déclaratifs, échantillonnés et hôtes, plutôt qu'une nouvelle
variante spéciale host-only ou une fausse copie de candidat. Réutiliser les owners
et mécanismes existants autant que leurs contrats le permettent ; aucun nouveau
handle ou protocole public n'est choisi par cette phrase.

Comparer les alternatives : généraliser le propriétaire existant de modèle,
emprunter une sélection possédée de catalogue, ou autre mécanisme commun motivé
par l'audit. Vérifier propriété des programmes/stubs, partage borné de plusieurs
modèles, échecs atomiques, thread/réentrance et fermeture. Les scopes monde,
physique et endpoint n'ajoutent pas silencieusement de racine au monde entier.
Ne pas réinitialiser les grants lors d'un rappel ou masquer les erreurs natives.

MovementEndpointQueries résout une query de phase avec révision et contexte
(initial/terminal/corps, index, temps, durée). Il ne génère pas des candidats et
n'accorde aucune autorité. Étudier les emprunts synchrones et leurs diagnostics,
sans dupliquer génération/recherche, préparation ou admission dans le transport.

Chaque choix retenu sera écrit ici avant code avec raisons, alternatives,
limitations et au moins trois sources primaires indépendantes pertinentes.
Les références de propriété déjà relues sont le
[draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[Oracle Linker/Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
et [Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html).
Recontrôler leurs pratiques et compléter pour les nouveaux contrats réellement
choisis. Aucun de ces textes ne qualifie notre code. L'utilisateur a délégué les
décisions d'architecture dans le produit : pas de validation à chaque étape.

#### Qualification et fin de cette action

Fixer le scope précis dans tools/test/DEVELOPMENT.md avant tests. Viser cinq
catégories significatives : valeurs et diagnostics complets ; contrats/endpoints ;
ressources et refus ; ownership/thread/réentrance ; consommateurs physiques réels.
Tester uniquement les composants modifiés et leurs régressions directes. Toute
évolution ABI modifie ensemble probes/layouts C, génération FFM et consommateurs.
Préserver les plafonds explicites, dont le cap jextract 65536, sans retry caché.
Formatter C++ épinglé write/check, naming ciblé avec bases existantes et non-parsés
explicites ; formatter Java avec conservation des tokens et idempotence.

La demande utilisateur de stockage s'applique à chaque essai : réutiliser les
arbres/objets/bibliothèques/outils existants, aucune copie SDK ni archive brute de
preuves. Après nettoyage du lot précédent, build contient **3 659 031 297 octets
logiques (3,66 Go)**. Supprimer les seuls caches temporaires et exécutables devenus
inutiles après contrôle canonique/processus, sans recréer tous les tests pour une
modification Java. Garder les entrées utiles FlameGraph/Studio, licences, références,
steering.txt utilisateur et foxglove. Ne pas supprimer les ressources utilisateur.

À qualification de ce périmètre : archiver contexte, décisions, résultats et limites
dans docs/, mettre à jour l'audit/backlog sans cocher une obligation non démontrée,
commit/push segmentés, puis remplacer entièrement cette action. L'objectif global
reste actif ; le résultat de P44c n'est pas un journal à recopier ici.

#### Décision avant code — propriétaire commun des modèles

L'audit trouve un seul owner opaque existant, RgnHostMovementModel : thread et
shared_ptr<const MovementModel>, fermeture refusée tant qu'un dépendant partage
le modèle. Le nom et la factory sont spécialisés host, le stockage ne l'est pas.
Le catalogue possède déjà les interpréteurs déclaratifs sous ses quotas ; ses
entrées savent fournir le même shared_ptr. La préparation de traces utilise déjà
convertSampledMove et makeSampledMovement. Généraliser cet owner en RgnMovementModel,
sans alias ancien ni second protocole. La factory host garde son nom spécifique ;
la destruction devient rgnMovementModelDestroy, commune à toutes les origines.
Le champ historique hosted de MovementDefinition garde pour cette transition sa
signification de modèle fourni par l'hôte, qu'il soit interprété ou programmé.

Ajouter une capture du modèle d'une entrée de catalogue, indépendante de son
directory et sans copie de clé/durations, avec cap du handle et inspection de
révision/coût fixe. Ajouter une création de trace sous caps séparés : handle,
conversion temporaire PMR, modèle/trace natifs et work cumulé. Le cap de trace
reste celui du descripteur existant ; les statistiques ne prétendent pas compter
les métadonnées de l'allocateur. Réutiliser le convertisseur existant avec une
ressource scratch fournie plutôt que recopier le décodage. Les captures de stubs
réutilisent le même helper host et son prêt synchrone, sans registry globale.
Les factories ne préparent pas de candidat et n'accordent aucun droit d'exécution.

Sources indépendantes relues le 12 novembre : draft C++ shared_ptr pour partage
et destruction finale ; Oracle Linker 25 pour durée de vie des stubs/arena et
layouts ABI ; Arrow C Data Interface pour contrat de libération entre runtimes.
Elles motivent une propriété explicite commune, pas une copie du protocole Arrow.
Limites : thread propriétaire, hôte coopératif et programmes externes vivants ;
shared_ptr n'apporte ni concurrence sûre ni rétention automatique d'objets Java.
Les traces copient O(S) états et leur conversion est O(S) en temps/scratch ; la
capture de catalogue garde O(1) stockage, lookup O(K log C) déjà fourni par le
catalogue, hors allocateur/callback et modèles partagés antérieurs.

Écartés : deux types opaques parallèles, alias host déprécié, rétention du
catalogue entier pour un seul modèle, création d'une déclaration sans contrôle
mémoire via le builder non quota-isolé, et variante spéciale uniquement host de
la future préparation. ABI 21 : type opaque/destroy communs, DTO de diagnostic
nouveau, probes C/FFM et consommateurs adaptés ensemble. Cette unité préalable
ne ferme pas P44d : préparation générique, endpoint queries, diagnostics de
séquence et façade Java complète restent à réaliser après qualification.

Garde de propriété précisée avant tests : le refus de destruction tant qu'un modèle
est partagé ne doit concerner que l'owner initial de callbacks (son arena externe
doit survivre). Deux captures de modèle natif ne possèdent pas ces callbacks et
doivent pouvoir libérer leurs références indépendamment ; appliquer use_count à
tous les handles les bloquerait mutuellement. L'owner commun porte donc ce rôle
interne, la factory host le sélectionne ; captures et traces libèrent normalement.
Une capture de modèle hôte doit conserver en Java sa capsule initiale via le prêt
existant. Le C continue d'imposer cette durée de vie à l'appelant. Aucun second
mécanisme de destruction ou alias public n'est ajouté.
