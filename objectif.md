# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md).
[Backlog global](remaining.md) : l'objectif reste actif jusqu'à réalisation complète ;
une unité qualifiée ne ferme pas les obligations restantes.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P44d — Façade Java de préparation générique et diagnostics

#### Contexte et résultat requis

U03/U04/U19/U25 : le terminal Java doit composer les vrais modèles C++, les états
explicites/queries d'endpoint et la physique hôte, avec diagnostics natifs complets,
provenance et quotas. L'[audit movement](docs/kernel.md#movement-binding-parity)
reste ouvert ; le grand DSL/parité ne se réduit pas aux listes cubiques/traces.
Backlog global **17/22** : ne pas fermer une obligation pour une seule couche C.

Socle **752ebc488**, ABI **22**. Le [terminal C générique](docs/build.md#generic-movement-preparation)
et ses [choix](docs/architecture.md#generic-movement-preparation) sont archivés.
RgnMovementModel partage modèles de catalogue, traces et callbacks ; le C prépare
et conserve les queries/poses dans le RgnPlan existant jusqu'après l'exécution.
Les six records et leurs champs sont comparés C/FFM. Génération locale : **456 Java
par OS**, args **52124**, cap **65536** inchangé. Ne pas reconstruire le natif ou
régénérer sans modification de sa surface. MovementExecution reste l'autorité.

#### Prochaine action — audit Java puis contrat commun avant code

Auditer MovementPreparation/MovementSequenceRequest, NativeMovementPreparation,
NativeMovementCatalogue/Selection, NativeHostMovementModel, NativePlan.open et
les scopes de callbacks déjà utilisés. La façade indépendante actuelle ne reçoit
que listes de CubicMovement/SampledMovement et endpoints explicites ; elle ne
prouve pas le contrat générique. Exposer les handles communs via une API Java de
modèle cohérente avec le catalogue et les callbacks existants, sans nouvelle
hiérarchie d'algorithmes Java ou propriétaire d'autorité.

Comparer un owner runtime commun délégué par les factories et les protocoles
existants ; éviter deux enter/leave/close indépendants copiés. Les modèles déclarés
peuvent être capturés depuis le catalogue C déjà quota-isolé ; la factory de trace
est native, le modèle hôte garde son extension. Ne pas créer un catalogue à clé
magique pour contourner un manque de factory. Les commodités historiques doivent
composer le même service natif, pas devenir une seconde préparation.

Les roots de stubs doivent survivre à la fermeture des handles d'entrée. Une liste
de wrappers dont close vide les racines serait insuffisante : retenir les capsules
initiales de callbacks sélectionnées par le prêt C existant, sous limites, sans
catalogue entier, registry globale, monde copié ou arena globale. L'owner initial
hôte refuse sa fermeture tant que le modèle natif a des dépendants ; les captures
ordinaires se ferment indépendamment. Le collector interne actuel est couplé à
EngagementException : résoudre proprement cette frontière avant de le réutiliser
pour plusieurs services. Aucune racine ThreadLocal ne reste après l'appel.

Exposer MovementEndpointQueries/contexte/résultat sous la famille de préparation,
avec révision live et emprunts WorkContext/SourceScope existants. Les requêtes
résolvent des états ; elles ne génèrent pas les mouvements. Ne pas allouer dans
l'arena persistante un nouveau record de retour à chaque revision() : étudier un
slot fixe réutilisable sous le confinement/non-réentrance du provider. Copier
les valeurs avant le callback utilisateur, faire expirer les scopes après retour,
préserver budgets, erreurs ignorées et causes de callback dans les diagnostics.

Réutiliser le sampler de pose existant : OrientedFollowingWire et SnapshotPoseHost,
le validateur complet MovementValidator.WithTrajectory et HostCallbacks, pas un
nouveau monde physique Java. Le C garde l'adaptateur d'endpoint jusqu'après
séquence/exécution ; l'arena/stubs Java doit avoir exactement cette durée de vie.
Un changement de révision après prepare est vérifié à la première proposition,
sans commande ni effet. Ne pas geler l'epoch ni fermer les queries après prepare.

Le rapport natif conserve tous MovementSequenceStatistics, conversion/fixed owner,
source/query/cost/duration seulement avec séquence et phases préparées/pics sur
refus. L'exposer sans perte, avec facts copiés après transfert à l'autorité et
présence explicite ; NavigationPlan.Report seul ne suffit pas. Ne pas masquer la
préparation individuelle MovementPreparation/statistics : l'auditer après ce
raccord avant de déclarer la famille movement complète.

#### Décisions et qualification

L'utilisateur délègue l'architecture dans le produit : pas de validation à chaque
étape. Écrire chaque choix retenu ici avant code, avec raisons, alternatives,
limitations et au moins trois sources primaires indépendantes pertinentes.
Références de propriété déjà relues : [draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[Oracle Linker/Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html).
Compléter/recontrôler les pratiques réellement choisies. Aucun texte ne prouve nos
lifetimes, quotas ou effets ; les tests doivent les exercer.

Fixer le scope dans tools/test/DEVELOPMENT.md avant tests : cinq catégories
valeurs/diagnostics ; contrats/endpoints/pose ; ressources/refus ; ownership/thread/
réentrance ; consommateurs physiques. Tester roots après fermeture des entrées,
refus puis succès du close hôte, query revision changée avant commande, cap exact/
réduit et erreurs hôtes, puis vraies commandes/reçus sur déclarations, traces et
modèles programmés. Pas de campagne générale. Java : formatter/tokens/idempotence,
imports seuls pour types package-qualified. C++ modifié : formatter épinglé write/
check, naming ciblé et non-parsés explicites avec bases existantes. Toute évolution
ABI coordonne probes/génération/consommateurs sans relever les grants en silence.

Stockage actuel : **3 671 863 525 octets logiques (3,67 Go)**. Réutiliser arbres,
objets, bibliothèques, outils et générations actuels, aucun SDK copié ou archive
brute. Seuls les exes nécessaires sont reliés ; un fix Java seul ne relie pas tous
les tests C. Compiler Java Windows puis Linux séquentiellement : classes séparées,
tmp incrémental encore commun. Après compilation explicite inchangée, exclure ses
tasks au seul lancement de tests ciblés. PYTHONDONTWRITEBYTECODE=1 pour contrôles.
Retirer caches temporaires/exes inactifs après fin des jobs et contrôle canonique.
Préserver FlameGraph, entrées utiles Studio/profilage, licences/références,
steering.txt utilisateur et foxglove. Ne pas effacer les ressources utilisateur.

À qualification : archiver contexte, décisions, résultats et limites dans docs/,
mettre à jour audit/backlog sans cocher une obligation non prouvée, commit/push
segmentés, puis remplacer entièrement cette action. L'objectif global reste actif.
