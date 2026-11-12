# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md).
[Backlog global](remaining.md) : l'objectif reste actif jusqu'à réalisation complète ;
une unité qualifiée ne ferme pas les obligations restantes.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P44c — Engagement observé conservant le modèle

#### Contexte et résultat requis

U02/U03/U04/U19/U25 : une intégration Java doit pouvoir composer les mêmes
services natifs que C++, avec faible mémoire, propriétaire explicite et physiques
hôtes. L'[audit movement](docs/kernel.md#movement-binding-parity) garde ouverts
engagement public, préparation directe et diagnostics ; backlog global 17/22.
La [validation avec trajectoire](docs/build.md#shared-physical-trajectory) et ses
[décisions](docs/architecture.md#shared-physical-trajectory) sont archivées, socle
5d9f96369. ABI 18 ; ne pas recopier ses calculs ou recréer son ancien scope.

Écart suivant vérifié dans les sources : MovementEngagement C++ conserve
observation, reçu, candidat/programme et shared_ptr du modèle. Il expose
receiptSequence/remaining/bounds sous WorkContext. MovementExecution::engagement
refuse hors phase active appliquée cohérente, en attente de reçu, sans autorité
ou pendant interruption. Garder une copie ne prolonge aucune autorité et ne
certifie pas des effets futurs. executionEngagement existe déjà dans le transport
et est consommé par coordination_phase.cpp et trace_proof.cpp ; Java
navigation.execution.MovementExecution n'expose pas cette capture indépendante.

Le DSL reste d'abord natif, ses bindings consomment les propriétaires existants.
Une observation DTO ou samplePending ne remplace pas un engagement conservé.
Ne pas fermer la parité movement en livrant seulement cette ligne : préparation
générique, endpoints hôtes et statistiques complètes restent dans la même obligation.

#### Prochaine action : audit de lifetime, contrat sourcé puis raccord

Relire movement/engagement.h/.cpp, navigation/execution et session, les propriétaires
de plans/phases et leurs consommateurs coordination/trace. Relever exactement les
conditions de présence, unités/repères, temps relatifs à l'observation appliquée,
révisions, programme, limites d'intervalle et statuts. Confirmer les contrôles
natifs existants avant de fixer le scope de régression ; ne pas dupliquer le calcul
remaining conservateur ou les bounds dans le transport/Java.

Examiner les lifetimes C/Java avant d'ajouter un handle : NativeExecution emprunte
NativePlan ; NativePlan.close invalide ses arenas et libère retainedInputs.
NativeHostMovementModel.close refuse tant que le modèle natif a des dépendants.
Une capture indépendante doit conserver les stubs/objets hôtes réellement requis
après fermeture de l'owner initial, sans recopier géométrie, graphe ou plan ni
retenir arbitrairement tout le monde. Auditer les capsules existantes catalogue,
profil, source et requête ; préférer leur ownership au nouveau registre global.
Documenter le coût des références retenues séparément de la taille du handle.

Consigner ici avant code le contrat choisi : capture optionnelle, données et
résultats natifs complets, fermeture explicite/idempotente et confinement,
propriétaire minimal des callbacks, quotas/public grants pour bounds et
statistiques utiles, refus de ressource/allocation/réentrance. Les queries ne
modifient pas le plan et ne renouvellent aucun grant d'exécution. Les captures
successives ne deviennent pas une preuve actuelle sans validation de leur version.
Une erreur ou absence n'est pas un engagement vide accepté.

Trois sources primaires indépendantes relues le 12 novembre pour cette décision :
[draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared) précise la
propriété partagée et la libération par le dernier owner ;
[Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
distingue confinement, fermeture explicite et durée de vie des segments ;
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html)
illustre une frontière ABI avec responsabilité de release explicite sans dépendre
de sa bibliothèque. Ces textes motivent les mécanismes techniques ; les contrats
RGN définissent présence/autorité et les tests devront prouver leur conservation.

Alternatives à examiner puis trancher : simple DTO sans modèle (insuffisant pour
bounds ultérieurs), emprunt limité au callback (ne remplace pas la copie C++),
owner autonome conservant seulement le modèle/stubs nécessaires, ou rétention du
plan entier (coût et couplage à justifier, pas un défaut implicite). Ne pas inventer
un cache de captures, une autorité concurrente ou une dépendance distante.
Aucune nouvelle validation d'architecture demandée : choix dans le produit délégués.

#### Qualification et fin

Avant les tests, fixer dans tools/test/DEVELOPMENT.md les seuls nouveaux contrôles
et régressions directes : cinq catégories valeurs, contrats, ressources, ownership,
consommateurs. Exercer reçus appliqués/absents/en attente, capture après avance,
changement de phase/arrêt puis fermeture de l'owner initial, modèle hôte et stubs
retenus, bounds exacts sur plusieurs intervalles, erreur de révision, grants
exacts/réduits et échec amont, thread/réentrance/close. Consommer une capture dans
un vrai parcours Ground/Volume/mixte jusqu'aux reçus sans lui conférer d'autorité.
Les consommateurs coordination/trace existants restent sur le même helper natif.
Ne pas lancer une campagne globale par défaut ni revendiquer de gain non mesuré.

Toute évolution ABI/génération met ensemble définitions, probes/offsets, FFM,
codecs et consommateurs ; mesurer le fichier d'arguments sous le cap 65536
inchangé (socle actuel 51002 octets, 444 générés par OS). Formatter C++ épinglé
write/check, naming ciblé avec bases existantes et non-parsés explicites ; format
Java tokens/idempotence/imports. Pas d'algorithme natif recopié en Java.

Arbres/objets/bibliothèques/outils existants seulement ; aucun SDK ou archive brute
par essai. Retirer les seuls exécutables devenus inactifs après qualification,
garder FlameGraph/entrées utiles, licences, références, steering.txt utilisateur
et foxglove. Archiver contexte/choix/preuves/limites dans docs/, commit/push segmentés,
puis remplacer entièrement cette tâche. L'objectif global reste entier.

#### Décision de transport après l'audit initial

Première unité nécessaire au binding complet : owner C d'une copie du vrai
MovementEngagement obtenu par executionEngagement, avec observation/reçu/remaining,
query de bounds native et destruction. Pas de copie de plan, graphe ou géométrie,
ni nouveau protocole d'autorité. La capture absente rend ABSENT avec sorties nulles.
Le cap public de capture borne sizeof(owner), hors allocateur et ressources déjà
partagées du modèle ; query bounds reçoit work/scratch explicites et rend détail
MovementStatus, présence de bounds, travail et pic mémoire. Thread propriétaire,
CallGuard partagé, erreurs terminales par query, aucune IO/cache ni retry.

ABI 19 : deux records fixes et un opaque, quatre fonctions. Extraire les codecs
MovementStatus/refus/couverture de trajectory.cpp dans movement/wire : ce sont
les mêmes tags, pas une nouvelle interprétation. Les probes, FFM et consommateur
ABI Java évoluent ensemble. Bounds appelle MovementEngagement::bounds ; remaining
n'est jamais recalculé. Le support ne reçoit aucun algorithme de navigation.

Le C garde exactement la responsabilité hôte du C++ : ses callbacks/programmes
externes doivent rester valides tant que le modèle est retenu. Le shared_ptr du
modèle ne prolonge pas à lui seul une arena FFM ; Linker.upcallStub lie le stub à
son arena. Ce socle C ne ferme donc pas P44c : avant façade Java, terminer l'audit
des racines minimales des modèles hôtes (catalogues/profils/requêtes et modèles
placés) et implémenter leur conservation indépendante. Ne pas retenir tout le
plan par facilité ni annoncer le binding complet à partir du seul C/FFM.

Ces choix reprennent les trois sources indépendantes ci-dessus, avec précision
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
sur la durée de vie des stubs. Alternatives écartées pour le transport : DTO
seul, token de callback périmé, duplication du modèle, cache global de captures.
L'owner C a taille fixe O(1) ; capture/inspect hors allocateur O(1), query garde
les coûts natifs du modèle et de l'hôte, sans promesse de coût constant global.

Précision de qualification : boundCubic utilise des intervalles de de Casteljau,
conservateurs et potentiellement plus larges que l'image exacte même d'une droite.
Deux premières assertions exigeaient à tort des extrema serrés ; les remplacer
par la couverture du trajet linéaire connu et des queries ponctuelles distinguant
les temps relatifs des captures. L'algorithme et les contrôles de sécurité natifs
ne sont pas modifiés ; ne pas annoncer une enveloppe minimale.
