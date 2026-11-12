# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md).
[Backlog global](remaining.md) : l'objectif reste actif jusqu'à réalisation complète ;
une unité qualifiée ne ferme pas les obligations restantes.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P44d — Préparation indépendante générique et diagnostics

#### Contexte et résultat requis

U03/U04/U19/U25 : Java doit consommer tout MovementModel depuis le terminal de
préparation indépendant, sans limitation aux listes cubiques/échantillonnées.
L'[audit movement](docs/kernel.md#movement-binding-parity) garde ouverts modèles
arbitraires, MovementEndpointQueries par phase, provenance et diagnostics complets.
Les contextes/source builders plus riches ne prouvent pas cette parité directe.
Backlog global **17/22** ; le résultat du préalable ne clôt pas P44d ou T172.

Socle **b6f1d483e**, ABI **21**. Le [propriétaire commun C des modèles](docs/build.md#shared-movement-model-owner)
est disponible pour catalogue, trace et callbacks hôtes ; ses
[choix et limites](docs/architecture.md#shared-movement-model-owner) sont archivés.
Réutiliser cet owner, les modèles/interpréteurs et les scopes existants ; aucun
nouveau propriétaire d'autorité ou programme physique Java. MovementExecution
reste l'unique autorité. L'hôte décrit ses mouvements ; pas de factories nommées
walk/jump/dash/flight dans le kernel. Les captures de callbacks conservent seulement
leur owner initial, pas le catalogue, plan ou monde entier.

#### Prochaine action — terminal générique et endpoints, puis façade

Auditer puis raccorder les phases du MovementSequenceBuilder aux handles de modèle
communs : cible explicite, query d'endpoint ou objectif général, durée et état
complet. Une query d'endpoint résout un état sous révision et crédits ; elle ne
génère pas des trajectoires et n'accorde aucun droit d'exécution. Le kernel valide
la jonction, le corps et la trajectoire. Conserver ses refus et statuts exacts,
sans fallback, renouvellement de grant ou modèle spécial à une fixture.

Le C possède actuellement declared_sequence.cpp et RgnPlan.declared ; le Java
NativeMovementPreparation.prepare ne consomme que MovementSequenceRequest avec
listes cubiques/traces et endpoints décrits. Choisir la surface générique commune
après comparaison avec les propriétaires actuels. Écarter une nouvelle variante
host-only, un faux DTO de candidat ou une seconde implémentation de préparation.
Les éventuelles commodités historiques doivent déléguer au même service natif.
Aucun nouveau format public ou type de cible n'est encore choisi ici.

**Point de lifetime constaté dans le code :** rgnExecutionAdmit passe aujourd'hui
nullptr comme MovementEndpointQueries au constructeur de la séquence déclarée.
Le MovementExecution natif relit queryRevision dans son admission : si la séquence
en porte une, le provider doit toujours être présent et sa révision cohérente.
Ne pas raccorder seulement resolve pendant prepare puis libérer ses callbacks.
Définir le propriétaire de l'adaptateur/requête de révision jusqu'à destruction
réelle du plan/exécution, avec ordre de libération explicite. La séquence native
ne conserve elle-même ni monde ni queries ; ses candidats/modèles restent partagés.

Les callbacks doivent réutiliser WorkContext/SourceScope, les services physiques
et codecs de trajectoire existants, avec crédits/scratch cumulés, échecs latched,
thread/réentrance et expiration des emprunts. La physique de l'hôte reste celle
qui certifie puis applique le mouvement. Distinguer monde de planning et état
courant lorsque le terminal/exécution les requièrent.

Exposer les vrais diagnostics natifs plutôt que NavigationPlan.Report seulement :
MovementPreparation/status/refusal/statistics et MovementSequenceStatistics
(work, preparedPhases, peakScratchBytes, residentBytes, peakRetainedBytes,
controlBytes), provenance source/query et présence de résultat. Vérifier les
champs réellement conservés par les contrats avant de promettre une information.
Les facts copiés ne sont pas une nouvelle certification après changement du monde.

Java : prévoir un contrat de modèle commun aux origines déclaratives, traces et
callbacks, façades de préparation/endpoints complètes et fermeture explicite.
Les plans doivent garder les racines nécessaires aux modèles et queries après
fermeture des handles d'entrée. Retenir une simple liste de wrappers dont close
vide leurs racines serait insuffisant : conserver la capsule initiale des stubs
sélectionnée, sous quota et sans table globale ou copie de géométrie. Les erreurs
de construction doivent libérer atomiquement handles, scopes et racines partielles.

#### Décisions sourcées avant code et qualification

L'utilisateur délègue l'architecture dans le produit convenu : pas de validation
à chaque étape. Écrire ici chaque choix avant code, avec raisons, alternatives,
limitations et au moins trois sources primaires indépendantes pertinentes.
Les références de propriété relues sont le
[draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[Oracle Linker/Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
et [Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html).
Recontrôler les pratiques des nouveaux raccords et compléter selon les décisions
réellement retenues. Aucun texte ne qualifie à lui seul notre code.

Fixer le scope dans tools/test/DEVELOPMENT.md avant tests : cinq catégories
valeurs/diagnostics ; contrats/endpoints ; ressources/refus ; ownership/thread/
réentrance ; consommateurs physiques. Inclure endpoints modifiés entre préparation
et admission, racines après fermeture des entrées, cap exact/réduit et erreurs
hôtes, puis commandes/reçus réels. Un test de séquence seule ne prouve pas l'autorité.
Tester uniquement les composants modifiés et leurs régressions directes ; pas de
campagne générale par défaut. Toute évolution ABI coordonne probes de tous les
champs, FFM et consommateurs. Garder les quotas publics et le cap jextract **65536**.
Formatter C++ épinglé write/check, naming ciblé avec bases existantes et non-parsés
explicites ; Java format/tokens/idempotence/imports.

Stockage : **3 661 852 653 octets logiques (3,66 Go)** dans build après le préalable.
Réutiliser arbres, objets, bibliothèques et outils actuels, sans SDK copié ni archive
brute de preuve. Seuls les exécutables nécessaires au scope seront reliés. Supprimer
les caches temporaires et exécutables devenus inutiles après qualification et
contrôle canonique/processus. Éviter les .pyc des contrôles via
PYTHONDONTWRITEBYTECODE=1. Préserver FlameGraph, entrées utiles Studio/profilage,
licences, références, steering.txt utilisateur et foxglove ; ne pas effacer les
ressources utilisateur pour gagner artificiellement de la place.

À qualification : archiver contexte, décisions, résultats et limites dans docs/,
mettre à jour audit/backlog sans cocher une obligation non prouvée, commit/push
segmentés, puis remplacer entièrement cette action. L'objectif global reste actif.
