# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif ; un lot ne ferme pas une famille.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P44f — Insertion commune et racines Java

U03/U04/U19/U25 : insérer les modèles déclarés capturés, traces et hôtes dans
les catalogues/profils sans réimplémenter leur physique en Java. Préalable
**250ae6c33**, poussé : trois prêts metadata ABI24, [32 contrôles Windows/Linux](docs/build.md#movement-snapshot-callback-loans).
Aucun record nouveau, 462 FFM Java/OS, cap jextract65536. Ce préalable n'est pas
la généralisation Java. Les autres écarts de l'[audit](docs/kernel.md#movement-binding-parity)
restent obligatoires : WorkContext/scratch/sampleInWorld avancés, sampler de
MovementBuilder indépendant et checks riches des consommateurs historiques.

#### Décisions avant code

1. Hosted et HostedMove acceptent MovementModel. Les codecs emploient le handle
commun existant ; aucune factory de jeu, description inventée ou alias ancien.
Les restrictions T13 sur les modèles opaques restent natives.
2. NativeMovementModel fournit le mécanisme commun de collecte des capsules :
une visite synchrone de chaque slot réel via le prêt existant, contrôle READY/root
et ABSENT, refus des autres statuts. Déduplication par identité Java, sans equals
hôte, par IdentityHashMap ; liste immuable finale. N slots déjà plafonnés par les
caps natifs ; refuser un compte négatif/non représentable avant allocation.
Temps attendu O(N), temporaire/retenu O(H), H <= N ; coûts VM/hôte/algorithmes
natifs exclus. Aucune registry persistante, résolution par clé ou modèle cloné.
3. Le catalogue capture ses vrais slots après succès natif, sous sa limite
maximumEntries et à partir du compte de son report. derive recapture le résultat
natif : un remplacement retire l'ancienne racine. share partage la même liste
immuable en O(1). close libère les refs après destruction native réussie. La
sélection garde son share de disponibilité existant ; le profil capture seulement
les modèles sélectionnés, principaux et de réparation, avec les nouveaux prêts.
4. Chaque création et dérivation de profil capture ses slots, pas le builder ou
l'ancien profil. Le compte natif est déjà borné par la configuration propriétaire ;
le pointeur de compte temporaire est alloué dans le scope metadata existant.
ProfileAccess prête le snapshot immuable aux plans/sessions/steering qui le
conservent dans le retainedInputs existant jusqu'à destruction du plan.
5. Un contexte de source physique conserve les racines du catalogue disponible
que son propriétaire natif détient : ses propositions peuvent utiliser chacune
de ses entrées. Ne pas confondre disponibilité avec sélection d'un profil.
Le setup technique peut transmettre ce seul snapshot sans conserver les tables.
Une requête agent remplace atomiquement ses snapshots de profil/connecteur
uniquement après succès C. Ses plans/sessions capturent les snapshots de l'instant,
pour survivre à une modification ultérieure de la requête. Conserver les racines
de contexte sans conserver un catalogue ou profil Java fermé.
6. Les gardes thread/réentrance et le nettoyage existant s'appliquent à la capture.
Si celle-ci refuse après création C, détruire l'owner non publié ; aucune fuite
ou publication partielle. Pas de renouvellement de crédits d'exécution.

Alternatives écartées : liste de wrappers dont close vide la racine, old profile
ou catalogue complet retenu, map clé-modèle Java reproduisant le résolveur,
recopie des traces et collecteur global. Le snapshot immuable conserve les seules
capsules nécessaires aux slots réels ; le comptage des metadata reste distinct
du travail natif, comme l'encodage Java. Aucun objectif CPU/GC global annoncé.

Sources primaires indépendantes relues avant code :
[draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html).
L'identité plutôt que equals suit aussi [IdentityHashMap](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/util/IdentityHashMap.html).
Ces sources motivent partage/stubs/release/identité ; nos tests prouvent les lifetimes.
Aucun code externe repris. Limites : confinement et monde hôte coopératif ; la
capture ne rend pas une trace continue ni un modèle opaque modifiable.

#### Validation et prochaine action

Implémenter ces raccords puis enrichir les cinq catégories publiques
MovementCatalogue : composition/contracts/resources/ownership/publication. Inclure
captures déclarées/traces/hôtes, wrappers fermés, versions et remplacements,
sélection et repair, refus de patches opaques, quotas exacts/réduits, thread,
nettoyage sur refus, puis commandes/reçus statiques et réparables. Vérifier
les snapshots internes de racines par identité pour éviter un test GC aléatoire.
Régressions directes : SourceCompositionChain, PreparedMovementOwnership,
GenericPreparationOwnership/Consumers, SteeringPhaseRegistryRealization/Continuation,
SourceCompositionHostJourney/HostRefusals et MovementSourceOwnership/Publication :
15 tâches par OS, noms exacts inscrits dans tools/test avant tests. Pas de nouvelle campagne C/ABI/génération, Studio ou Paper.
Formatter Java épinglé, tokens/idempotence ; types qualifiés seulement imports.
Compiler Windows puis Linux séquentiellement, tmp incrémental commun. Exclure
compile tasks uniquement après compilation explicite inchangée.

Disque : réutiliser arbres/objets/libs/outils/classes/générations, aucun SDK copié
ou rapport brut cumulé. Après jobs terminés, retirer seuls stashes/rapports
régénérables et exes hors scope après contrôles canoniques/non suivis/non liés.
Conserver FlameGraph, fixtures, licences, docs/edgn/steering.txt utilisateur et
foxglove. Archiver résultat/limites dans docs/, commit/push segmentés, puis remplacer
entièrement l'action courante. Ne pas fermer la parité ou le backlog prématurément.
