# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md).
[Backlog global](remaining.md) : l'objectif reste actif jusqu'à réalisation complète ;
une unité qualifiée ne ferme pas les obligations restantes.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P44c — Façade Java de l'engagement conservé

#### Contexte et résultat requis

U02/U03/U04/U19/U25 : Java doit consommer le vrai MovementEngagement C++, avec
modèle/programme conservés, observation/reçu/remaining/bounds et propriétaires
explicites. La capture ne prolonge jamais une autorité et n'atteste pas des effets
futurs. Le [transport C](docs/build.md#retained-movement-engagement-transport) et
ses [choix](docs/architecture.md#retained-movement-engagement-transport) sont
archivés, socle eb5e1f6e6. ABI 19 ; génération 446 Java par OS, arguments 51248
octets sous cap 65536. Il ne s'agit pas encore d'une façade Java qualifiée.

P44c et l'[audit movement](docs/kernel.md#movement-binding-parity) restent ouverts.
La préparation indépendante générique, endpoints hôtes et diagnostics complets
restent aussi dans cette même obligation de parité. Backlog global 17/22 ; ne pas
réduire la cible aux modèles cubiques ou au seul transport déjà disponible.

#### Point de conception à résoudre, puis implémentation autorisée

NativeExecution emprunte NativePlan ; NativePlan.close libère retainedInputs et
ses arenas. Le nouvel owner C conserve seulement le vrai MovementEngagement et
son modèle partagé : aucun graphe, géométrie ou plan n'est retenu. Son contrat C,
comme celui du C++, laisse les callbacks et programmes externes à l'hôte.
NativeHostMovementModel possède les stubs FFM dans son arena ; son close natif
refuse tant que le modèle a des dépendants. Un shared_ptr C++ ne conserve pas à
lui seul les objets Java qui rendent ces pointeurs appelables.

Terminer l'audit minimal des racines : catalogue/sélection/profil/source/requête,
modèles déclaratifs/échantillonnés/hôtes et poses. Ne pas retenir le plan ou le
monde entier pour rendre l'appel facile. Vérifier les modèles réellement
atteignables par MovementEngagement::bounds : ce contrat n'appelle pas le monde
live ou une autorité et les données du programme restent celles du modèle.
Les trois implémentations directes trouvées dans les sources sont Interpreter,
SampledModel et HostMovement ; PoseInterpreter spécialise Interpreter. Confirmer
les chemins composés/placements, pas seulement cette liste de classes.

Piste à confronter aux alternatives avant code : une capsule de callbacks propre
au modèle hôte, obtenue par un prêt synchrone borné lors de la capture, permettrait
à Java de retenir seulement ce modèle/stubs, sans table globale de modèles ni
copie des configurations. Étudier un crochet de capture à la frontière du modèle
hôte et le scope de collecte Java existant ou minimal, avec fermeture/restauration
sur tous les échecs. Un éventuel accès natif au modèle capturé reste une lecture,
jamais un nouveau propriétaire du mouvement. Ne pas simuler une query de physique
pour ses effets de rétention, ni ajouter d'effet caché à revision(). Cette piste
n'est pas encore déclarée implémentée ou qualifiée.

Alternatives à trancher : racines typées déjà possédées et partagées par les
propriétaires existants ; capsule sélectionnée via le modèle ; racines explicites
fournies par l'hôte avec validation de couverture. Écarter un GC/Cleaner qui
fermerait une autorité, une arena globale permanente, un registre de pointeurs
vers objets Java, la copie des tables de géométrie ou la rétention silencieuse
du plan complet. Documenter exactement le coût transitif du root retenu, distinct
du payload de handle et de la mémoire du modèle déjà partagée.

Trois sources primaires indépendantes relues pour la frontière :
[draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared) sur propriété
partagée/libération ; [Oracle Linker/Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
sur stubs liés à une arena et confinement ;
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html)
sur responsabilité explicite de release inter-runtime. Recontrôler les pratiques
concrètes retenues (dont les scopes Java si utilisés), noter raisons, alternatives
et limites ici avant leur code. Aucun texte ne prouve la durée de vie de nos
callbacks ; les tests devront la démontrer. Pas de nouvelle demande de validation
d'architecture : choix dans le produit délégués par l'utilisateur.

#### Façade et qualification requises

Exposer une vraie capture optionnelle depuis MovementExecution, avec records
propres à movement/execution, query bounds sous grants publics, diagnostics
natifs complets, statistiques et fermeture explicite/idempotente sur le bon
thread. Les références/résultats ne doivent porter aucun token brut. Réutiliser
les owners et codecs ; ne pas doubler les calculs native remaining/bounds ni
conserver deux catalogues divergents de MovementStatus. Choisir la propriété du
codec partagé avant d'y ajouter une autre façade. Le runtime reste indépendant
de Studio et des adaptateurs Minecraft.

Fixer le scope dans tools/test/DEVELOPMENT.md avant tests : cinq catégories valeurs,
contrats, ressources, ownership, consommateurs. Exercer vraies captures FFM, reçus
absents/pending/appliqués, deux snapshots après avance, arrivée/arrêt et fermeture
des owners d'origine. Modèle hôte Java : ses callbacks restent appelables après
fermeture du plan, close du modèle refuse tant que la capture existe puis réussit,
root minimal conservé et libéré sans conserver la géométrie entière. Prévoir
queries/intervalles/révisions invalides, grant exact/réduit, scratch/échec amont
si le modèle les utilise, thread/réentrance/close et nettoyage sur échec atomique.
Consommateurs réels Ground/Volume/mixte, plans/sessions, jusqu'aux commandes/reçus ;
une capture historique ne devient pas un permis actuel. Régresser les consumers
coordination/trace et codecs réellement modifiés, sans campagne globale par défaut.

Toute évolution ABI met ensemble C, probes/offsets, FFM et consommateurs. Formatter
C++ épinglé write/check et naming ciblé avec bases existantes/non-parsés explicites ;
Java format/tokens/idempotence/imports. Garder cap jextract 65536 et quotas explicites.
Aucun fake READY, retry caché, budget implicite ou algorithme recopié en Java.

Stockage : arbres/objets/bibliothèques/outils actuels uniquement, pas de nouveau
SDK, archive brute ou cache par essai. Build reste vers 3,66 Go. Retirer les seuls
exécutables devenus inactifs après qualification. Préserver FlameGraph, entrées
utiles de profilage/Studio, licences, références, steering.txt utilisateur et
foxglove. Archiver contexte/choix/preuves/limites dans docs/, commit/push segmentés,
puis remplacer entièrement cette tâche ; l'objectif global reste entier.

#### Décision retenue avant code — prêt minimal du modèle hôte

L'audit des implémentations et des sources composées confirme que les modèles
entrants du C/Java sont Interpreter/PoseInterpreter, SampledModel et HostMovement.
Les bounds déclaratifs/échantillonnés sont autonomes ; PoseInterpreter délègue
ces bounds à Interpreter sans appeler son sampler de pose. Le modèle hôte appelle
ses stubs. Ne pas conserver monde/profil/catalogue/plan pour cette seule dépendance.

Retenir la capsule NativeHostMovementModel sélectionnée par un prêt synchrone :
getter C++ model() en lecture sur MovementEngagement, helper de la frontière hôte,
crochet optionnel borrowCallbacks de RgnHostMovementDefinition et export
rgnEngagementBorrowCallbacks. ABSENT signifie modèle sans callbacks externes,
READY signifie prêt effectué ; un modèle hôte sans crochet refuse UNSUPPORTED.
La capture C existante garde son contrat de durée de vie hôte ; le prêt est un
appel distinct. Pas d'effet caché de revision(), query de physique artificielle,
identifiant global ou type Java dans le kernel. L'accès au modèle ne donne aucune
autorité et la façade Java n'expose pas ce pointeur.

Un scope Java interne au modèle possède au plus une racine. Un ThreadLocal privé
sert uniquement de passage synchronisé pendant le downcall/upcall, avec refus de
collecte imbriquée et remove en finally/close. Le stub du modèle enregistre son
owner dans ce scope ; la capture Java le conserve ensuite directement. Une racine
absente/incohérente ne devient pas un succès. Aucun modèle n'est gardé dans le
ThreadLocal après l'appel ; la fermeture du snapshot libère seulement son propre
handle/racine, pas le modèle possédé par l'utilisateur. Son close reste refusé
nativement tant que des captures le partagent. Coûts O(1) hors callbacks/allocateur,
VM et ressources transitives déjà possédées par l'hôte.

Sources indépendantes relues : draft C++ shared_ptr, Oracle Linker/Arena 25 et
Arrow C Data Interface cités ci-dessus ;
[Oracle ThreadLocal 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/ThreadLocal.html)
précise que les valeurs restent référencées par le thread et doivent être retirées
pour ce scope court. Ces sources motivent le mécanisme, les tests devront prouver
le root minimal et les fermetures. Écartées : rétention du plan entier, parcours
parallèle des catalogues Java, registry globale de pointeurs, dépendances explicites
à deviner par l'utilisateur, arena globale ou Cleaner d'autorité.

Façade : MovementExecution.engagement(Limits) renvoie Optional<MovementEngagement>.
Info copie observation/reçu/remaining/coûts ; bounds renvoie résultat/détail natifs,
présence, work/pic sous QueryLimits publics. Fermeture explicite/idempotente,
thread et garde de réentrance. Slots FFM fixes réutilisés dans l'arena propre à la
capture, bornés au capture limit ; pas d'arena ou buffer croissant par query.
Les erreurs de query ne renouvelent pas les crédits d'exécution. MovementStatus
sort de MovementTrajectory.Detail pour devenir le catalogue fermé de la famille,
avec décodage unique dans MovementWire ; pas d'alias déprécié ou de double mapping.

ABI 20 : crochet et export, probe de tous les champs de HostMovementDefinition,
sélection FFM du callback, consommateurs C/Java coordonnés. La qualification C
précédente ne prouve pas la façade ni le prêt : ajouter les tests dédiés avant de
clore P44c. Le programme/callback hôte reste coopératif ; les allocations du host
et les captures explicites de son propre monde ne sont pas bornées par RGN.

Garde de relecture : ABSENT est réservé à un modèle natif autonome. Si un crochet
hôte renvoie lui-même ABSENT, traduire en CALLBACK_FAILURE plutôt que laisser la
façade croire qu'aucune racine n'est nécessaire. Après ce garde local, rejouer
les catégories Java ressources/ownership/consommateurs qui capturent le modèle
hôte ; les autres contrôles restent ceux du scope inchangé déjà exécuté.
