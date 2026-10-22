# Préparation collective Ground possédée

Contrat PLAN-001 / ARCH-001 : composition du noyau d’ordonnancement borné,
du producteur spatial conditionnel et du certificat continu partagé. Aucun
nouveau solveur, intégrateur ou publication implicite. Le propriétaire public
C++/C/Java est [qualifié dans ce périmètre](../test/benchmarks/reports/stationary-cohort-owner-20261021/README.md) ;
ce contrat ne déclare aucun grand refus Ground corrigé.

## Entrées, permission et propriété

`prepareStationaryGroundCohort` en C++, `rgn_stationary_cohort_prepare` en C
et `RGN.prepareStationaryGroundCohort` en Java capturent les mêmes valeurs :
identités/révisions hôtes, états physiques au repos exact, profils et réglages
de contrôleur, terrain retenu avec stamp attendu, cibles, corps, observations
fixes, modes autorisés, contrôles et grant collectif. Le contrôleur source
fournit uniquement son profil et sa configuration ; aucun chemin antérieur
n’est requis, déballé ou réutilisé.

La clearance est le complément non négatif du contrat de l’oracle, comme
`MotionPlan::clearanceRadius()` : un navmesh Ground intégrant déjà le rayon peut
utiliser zéro ou une valeur inférieure au rayon du profil. Le consommateur fournit
un terrain compatible avec ce profil. Le corps de réservation reste indépendant,
au moins aussi grand que le rayon du profil ; ni ce corps, ni les sweeps, ni la
marge demandée ne sont réduits pour accepter une capture.

Le grant accorde explicitement les plafonds de corps, d’ordres et de contrôles
de certification. Zéro est invalide/non accordé. Même la déclaration C++ sans accolades
initialise les trois plafonds à zéro ; [régression et preuve](../test/benchmarks/reports/stationary-cohort-grant-init-20261021/README.md). La marge et la prévision omises
utilisent les constantes générées existantes de leurs configurations propriétaires.
Le quota physique de la prévision est cumulatif entre candidats et ordres.
Le corps global inclut mobiles et observations fixes ; les quotas géométriques
et de recherche individuels restent cumulatifs. Aucun rejet ne rembourse du travail.

Le nombre d'ordres désigne les essais visités. Quand le producteur certifie un
`noPath` stable pour un préfixe ordonné et déclare sa réutilisation, toutes les
permutations du suffixe sont exclues sans nouveaux essais. Le noyau conserve
le premier ordre admissible lexicographique, puis exige le certificat complet.
Sans cette capacité, les ordres restent visités consécutivement. Un refus de
quota, une interruption, une source périmée ou un certificat final négatif
n'autorise jamais à exclure un préfixe plus court. L'épuisement signifie que
chaque ordre a été visité ou exclu par cette preuve, pas une impossibilité MAPF.
[Régressions partagées, ressources et limites](../test/benchmarks/reports/rested-routability-20261022/README.md).

Le contrôle collectif fournit obligatoirement un ledger partagé. Les contrôles
individuels et configurations de routage utilisent ce même ledger ou aucun ledger
distinct ; leurs signaux sont conservés et la plus proche échéance s’applique.
Les observers ne sont pas pris en charge. Les tableaux, identifiants, modes,
signaux et métadonnées natifs sont admis avant allocation et avant le premier
callback de terrain. Les anciens/nouveaux stockages coexistent sous le même ledger.

Le membre C fournit un `RgnRetainedConstraint`, le membre Java un
`RetainedTrajectoryConstraint` explicite. Les contrôleurs, oracles, budgets et
signaux Java sont empruntés en groupe sans verrou pendant les callbacks. Les
sources restent vivantes jusqu’au retour ; leurs handles peuvent ensuite fermer.
Les candidats extraits ont leur durée de vie indépendante du résultat collectif.
Les exceptions étrangères C++ se propagent ; C les traduit à sa frontière.
Les callbacks Java retenus conservent leur exception originale comme cause,
selon le contrat partagé existant.

## Résultat et refus

Le certificat initial vérifie toutes les occupations au repos avec la marge
demandée, sous le même quota que les certificats ultérieurs. Des tubes initialement
superposés sont refusés avant recherche et prévision. Le certificat final couvre
attentes initiales, mouvements, occupations finales et corps fixes jusqu’au même
horizon. Les observations mobiles ne sont jamais assimilées à des corps garés.

Le premier conflit d'occupation initiale est conservé dans
`StationaryCohortPreparationInfo::initialConflict` en C++ et
`StationaryCohortInfo.initialConflict()` en Java. `firstIndex`/`secondIndex`
indexent les requêtes mobiles d'origine quand leur indicateur `Fixed` est faux,
ou les observations fixes quand il est vrai. Le reçu est scalaire et indépendant
des sources vivantes ; il demeure lisible sur refus alors que `members` vaut
zéro et qu'aucun contrôleur, terrain ou point de préparation n'est retenu.
Un scan interrompu/incomplet, une entrée invalide et les refus spatiaux/physiques
ultérieurs ne fabriquent pas ce témoin. Une absence de témoin n'est donc pas un
certificat de séparation. La superposition des tubes demandés ne démontre ni
pénétration des corps physiques ni impossibilité MAPF générale.

L'ABI 1.138 ajoute ce reçu à la fin de `RgnStationaryCohortInfo` : 224 octets,
préfixe 1.137 de 192 octets accepté. Les tailles et offsets antérieurs restent
inchangés ; une capacité partielle ne produit pas un reçu incomplet et les
octets futurs restent intacts. Java requiert 1.138 et conserve son ancien
constructeur de diagnostics, avec reçu vide. Le rapport Studio émet les mêmes
indices et indicateurs, sans recalcul de collision.
[Parité, compatibilité et limites](../test/benchmarks/reports/cohort-spatial-dependencies-20261022/README.md).

Les départs sériels utilisent la grille physique commune : origine
`forecast.startSeconds`, quantum `forecast.timeStep`. Le membre suivant démarre
au premier tick représentable qui ne précède pas la fin complète de son
prédécesseur, dwell demandé inclus. Une durée de hold non multiple du pas ne
permet donc pas un départ au milieu d'un pas. L'attente supplémentaire reste
inférieure à un quantum pour les horloges représentables prises en charge ;
aucune trajectoire publiée n'est retimée et aucun hold ni crédit n'est raccourci.
Une horloge non finie ou ne distinguant plus deux ticks successifs est refusée.
L'hôte conserve l'obligation d'exécuter cette même horloge et les observations
certifiées ; cet alignement ne garantit pas une physique hôte approximative.

Le succès possède les reçus dans l’ordre d’entrée, la permutation retenue, les
prévisions et leurs contrôleurs initiaux. Les points publics ajoutent logiquement
attentes et occupations terminales complètes. Les copies C sont sans préfixe
partiel : une capacité insuffisante écrit seulement le compte requis ; une requête
NULL/0 lit ce compte. Une préparation refusée possède des diagnostics mais aucun
membre, candidat ou permission publiable.

`certificates` compte les certificats d’ordres complets ; `certificateChecks`
inclut aussi la certification initiale. Les octets observés sont un point du
ledger partagé, pas un pic transitoire ou une borne RSS. Les facades ABI,
transports/copies Java, callbacks et géométries préexistantes ont leurs contrats
distincts ; cette préparation ne clôt pas PUB-001.

`sourceStatus` contrôle sources et interruptions conservées. Il ne peut pas
revalider les intentions, poses ou permissions hôtes inconnues du propriétaire.
Avant toute publication atomique, le consommateur doit aussi vérifier ces faits,
puis exécuter les attentes et holds complets. Aucune réservation, pose, progression
ou arrivée Studio n’est publiée par ce résultat.

## Architecture, coûts et limites

La capture appartient à `motion/control/guidance/cohort_capture`, séparée de la
composition publique et du port de certificat. Le producteur et l’ordonnancement
borné existants restent partagés. Pour N membres, B observations, I identifiants,
M modes et F signaux, capture/validation en O(N log N+B+I+M+F) et stockage admis
O(N+B+I+M+F). Le certificat garde son scratch scalaire O(1). Les hypothèses,
coûts des callbacks, allocations et réclamations sont détaillés dans le code.
Ces propriétés ne constituent pas un gain CPU mesuré.

Seuls Ground fixe, corps sphériques conservateurs et comportements sans action
compatibles sont pris en charge. Braking global et offset global de prévision
sont refusés : chaque membre fournit son propre centre. Sérialiser les mutations
des sources et les opérations sur le résultat. La recherche finie d’ordres et
de visibilité reste incomplète ; un refus ne prouve pas l’impossibilité MAPF.
La capture d’exécution Studio accepte désormais les contrôleurs et bindings
préparés avant leur installation dans les acteurs ; [contrat et limites](studio_reserved_execution.md#capture-avant-publication).
L’intégration Studio exige encore permission/configuration persistée, capture
fraîche, publication et exécution réservée ; les neuf grands refus restent ouverts.
