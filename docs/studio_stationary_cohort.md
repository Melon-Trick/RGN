# Transaction de cohorte stationnaire Studio

Contrat PLAN-001 / ARCH-001, [qualification ciblée](../test/benchmarks/reports/studio-cohort-publication-20261021/README.md). Ce port de composition
utilise la [préparation native possédée](stationary_cohort_preparation.md) et
la [capture d'exécution réservée](studio_reserved_execution.md#capture-avant-publication).
Il n'ajoute ni solveur, ni intégrateur, ni relance implicite.

## Permission et capacités

`Runner::prepareStationaryCohort` reçoit un grant natif, la liste explicite des
modes autorisés et le contrôle d'exécution avec son ledger obligatoire. Cet appel
est la permission du consommateur C++ hôte. Il n'est pas déclenché automatiquement
par le mode de démarrage `reserved_execution` : contrôle GUI, grant persisté et
déclenchement de récupération restent à composer. Les valeurs de configuration
existantes et les refus des anciens modes sont conservés.

La capture inclut tous les acteurs physiques activés, exactement au repos.
Les mobiles utilisent Ground, un plan et son terrain retenu, un provider encore
identifiable, une destination unique et un comportement once/idle. Les autres
membres gardent leur observation fixe. Modèles, actions, trafic, formations en
mouvement et sémantiques de requête non prises en
charge refusent explicitement. Les politiques/callbacks de coût ne sont pas
silencieusement remplacés par une recherche géométrique.

Le grant explicite choisit l'exécuteur réservé pour le groupe complet. Le mode
ordinaire (`reactiveOnly` ou `certifiedRecovery`) reste configuré dans la scène,
avec ses contrôles conservés, mais ne calcule aucune seconde commande pendant
la continuation native. Une préparation refusée conserve le pipeline ordinaire.

## Préparer, revalider, publier

`PreparedStationaryActorCohort` capture d'abord les identités, états complets,
intentions, sources, contrôles et réglages sans modifier les acteurs. La lecture
physique complète appartient à `ActorState::physicalMovementObservation` : elle
conserve orientation et support avant même l'installation d'un binding, sans
inférer de contact. L'observation historique des acteurs ordinaires reste intacte.

Le producteur natif prépare et certifie les occupations, puis la transaction
construit une table privée, les contrôleurs de support, previews et points hôtes.
L'exécuteur natif est capturé avec les futurs bindings/révisions avant installation.
Le certificat et la table utilisent les mêmes corps : marge demandée des mobiles,
corps physiques exacts des membres fixes. L'override de padding fixe ne change
pas leur contrôle d'identité complet ; les anciens consommateurs sans override
conservent leur marge de groupe pour le renouvellement des holds.

La publication revalide les callbacks de source et les interruptions, puis tout
le read-set hôte sans callback. Seuls des swaps non lançants suivent ce dernier
contrôle. La transaction garde les anciens payloads jusqu'à l'installation commune
de la table et de l'unique exécuteur par Runner. Les poses, cibles et états terminaux
ne sont pas fabriqués. Les échecs enregistrés ne sont pas effacés.

Refus et exceptions ne publient aucun préfixe. Les callbacks étrangers restent
hors traduction des refus d'allocation privés. Les opérations sont sérialisées
sur le propriétaire ; les callbacks peuvent inspecter/annuler, jamais avancer,
réinitialiser ou reconstruire l'hôte. Un publish réentrant est refusé sans invalider
son appelant. Runner refuse aussi ces mutations pendant la préparation.

## Exécution, ressources et rapports

Après publication, la continuation réservée existante est la seule autorité
physique. Le contrôle corporel et la publication de frames consomment ses états
complets ; aucun second calcul du mouvement n'est introduit. Une nouvelle demande
refusée conserve le reçu de l'exécution déjà installée. Reset retire ce reçu avec
le propriétaire précédent ; un rapport ordinaire ne garde pas cette permission.

Signaux de tous les acteurs activés et contrôle collectif sont conservés ; la plus
proche échéance s'applique, sans remise à zéro entre préparation et exécution.
Le ledger admet métadonnées, signaux, préparation/exécution natives, identifiants
et payloads de preview. La table privée et les miroirs standards de points hôtes
ont leurs plafonds publics d'agents/points distincts et restent hors de ce ledger.
Géométrie, acteurs, traces et overhead des allocateurs ont leurs contrats propres.
Cette transaction ne clôt ni PUB-001, ni une admission mémoire globale/RSS.

Pour A slots d'acteurs, M membres activés et P points d'occupation, le staging
hôte conserve O(A+P) métadonnées/points, en plus des coûts natifs. Le dernier
garde est O(A), suivi de O(M) swaps et O(1) stockage auxiliaire de commit. Callbacks,
recherche, certification, table, allocations et réclamations restent distincts ;
aucun gain CPU n'est revendiqué. Les commentaires d'implémentation détaillent
les autres coûts, notamment le nombre de signaux.

Le rapport optionnel `cohort_preparation` décrit le grant réellement demandé,
le reçu natif, les contrôles et la publication. `reserved_execution` indique
alors l'origine `stationary_cohort`, le statut runtime et le workspace effectifs.
Son délai est absolu : `maximum_seconds` est null et la présence de l'échéance
est rapportée séparément. Sans demande collective, ces ajouts restent absents.

Ce contrat n'établit pas encore la réussite des neuf grands refus Ground, un
ordonnancement complet, une physique externe approximative ou une session GUI.
