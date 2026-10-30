# Contrôle de mouvement privé

Ces headers sont privés. Les chemins publics sous `modules/rgn-engine/include/rgn` restent
stables. Les types conservent leurs namespaces et leur ownership ; le rangement
ne crée ni runtime, ni allocations, ni nouvelles identités ABI.

Le contrat public du contrôleur conserve ses méthodes : `movement_lifecycle.cpp`
porte l'installation, la maintenance et la remise à zéro de la route ;
`movement_controller.cpp` conserve validation et calcul des commandes. Ce partage
d'implémentation ne crée pas une nouvelle politique de steering.

| Package | Responsabilité | Dépendances internes autorisées |
| --- | --- | --- |
| racine | Application de commande, transaction du contrôleur, enveloppe et intention de vitesse, position cinématique | Contrats publics et services kernel |
| `reservation/` | Vues/certification des candidats, récupération/prévision, attente, publication | Réservations communes et contrats publics ; aucune implémentation CBS ou de consommateur |
| `reservation/departure/` | Options, contrat et énumération canonique des départs | Réservations communes ; les stratégies injectées ne connaissent pas la recherche CBS |
| `reservation/continuation/` | Port de lecture emprunté pour la continuation possédée d'occupations déjà publiées | Contrat public de continuation ; adaptateurs C++/C sans tableau temporaire ni ordonnanceur |
| `cbs/search/` | Contrat de recherche, moteur partagé, stratégies exacte/bornée, rétention | CBS, réservations communes, budgets/runtime et kernel partagés |
| `cbs/budget/` | Contrat d'admission, politiques fixe et temps/mémoire, dispatch immuable | Réglages publics CBS, échéances/runtime ; aucune géométrie ou implémentation du moteur |
| `cbs/domains/` | Adaptateurs du catalogue fini par options et différences relatives | Contrat partagé, services CBS et réservations ; aucune inclusion du moteur ou des stratégies de recherche |
| `cbs/pairs/` | Contacts, certificats physiques, coûts, cache et minima par paire | Contrats/services CBS, géométrie partagée et réservations |
| `cbs/coupling_bounds/`, `cbs/pair_matching/` | Bornes admissibles et groupes disjoints | Ports typés, kernel d'affectation/graphes/objectifs ; pas de duplication du moteur |
| `cbs/difference_bounds/`, `cbs/relative_bands/`, `cbs/relative_conflicts/`, `cbs/route_masks/` | Représentations et certification des contraintes/domaines finis | Ports CBS, services partagés et réservations |
| `cbs/routes/` | Support complet, normalisation et départ admissible des routes | Ports CBS, réservations ; certification avant gel de la clé |
| `formation/`, `formation/moving/` | Admission, transitions, séparation et composition des formations mobiles | Contrats publics de mouvement, réservations et kernel partagé |
| `traffic/` | Prévision du trafic et score de planning | Contrats publics et validation commune des réservations |
| `guidance/` | Propositions spatiales, support retenu et préparation/certification conditionnelles autour d’occupations immobiles ; aucune autorité de mouvement/publication | Contrats de support/géométrie, réservations et ledger partagés, port du routeur incrémental ; aucune copie du solveur |
| `schedule/` | Rollout des mouvements ordinaires/pilotés et holds communs | Contrats publics, commande du contrôleur et réservations |
| `preparation/` | Préparation ordonnée des politiques autorisées, observation des refus et résultat atomique | Contrats publics, registre de prévision, capture/rollout partagés ; aucun consommateur Studio ou transport |

Le support retenu [`guidance/preparation_support.h`](guidance/preparation_support.h)
implémente `TrajectoryConstraint` et `ClassifiedTrajectoryQueries`. La composition
fournit un terrain non nul, un snapshot non nul de corps valides et immuables,
le gabarit du mobile, la réserve et les crédits choisis par l'appelant. Elle
configure les contrôles une fois, termine la proposition avant fitting/requêtes,
puis ouvre l'exécution avant publication. Les signaux sont possédés et admis au
ledger ; les compteurs restent cumulatifs. L'accès concurrent dépend de la capacité
du terrain. Le support ne choisit ni route, ni ordre, ni permission et ne publie
aucun mouvement. Studio le compose avec les mêmes contrats que le code natif.

[`guidance/stationary_controller.h`](guidance/stationary_controller.h) compose
proposition, fitting et adaptation d'arrivée sous un contrat de requête/staging.
Le ledger et le lease d'identifiants restent explicites ; les diagnostics de
proposition sont scellés même sur refus/exception. Le support passe en exécution
uniquement sur décision du propriétaire, après sa préparation complémentaire.
Studio et le producteur conditionnel utilisent cette même chaîne native.

[`guidance/serial_preparation.h`](guidance/serial_preparation.h) adapte le port
de préparation ordonnée partagé : corps encore en attente à leur départ,
prédécesseurs à leur fin réellement prévue, snapshots immuables et marge fournie
par le propriétaire. `StationaryCohortCertificate` garde source/certificat complet
séparés de la préparation et de toute publication. Les entrées empruntées doivent
être figées avant callbacks ; les crédits restent cumulatifs. Ce composant privé
ne fournit pas encore le propriétaire public ni la récupération collective Studio.
[Qualification et limites](../../../../../../test/benchmarks/reports/stationary-cohort-preparation-20261021/README.md).

[`guidance/cohort_certificate.h`](guidance/cohort_certificate.h) fournit le
certificat continu privé sous le même port, avec vérification du read-set
injectée. Les points sont empruntés ; attentes et occupations finales sont des
vues logiques sans stockage dynamique. Le balayage de segments est partagé avec
la table de réservations ; un parcours interrompu n'est jamais un certificat.
Contrôles cumulatifs, marge et début absolu sont explicites. La capture publique,
son grant et toute publication/exécution restent aux propriétaires.
[Contrat et limites](../../../../../../test/benchmarks/reports/stationary-continuous-certificate-20261021/README.md).

L’acquisition de la cohorte de routes est partagée par Engine/Studio sous
[`reservation/catalog/acquisition.h`](reservation/catalog/acquisition.h) :
port producteur substituable, transitions synchrones typées et quota de points
restant explicite. Le noyau ne dépend ni d'Engine, ni de Studio, ni du moteur CBS.
Il prépare les bases avant les alternatives et conserve les refus terminaux ;
géométrie, prévisions, allocations, contrôles et publication gardent leurs propriétaires.

Les données de prévision appartiennent à `reservation/forecast.h` et leurs vues
empruntées à `reservation/forecast_view.h`. Les réservations ne dépendent pas du
rollout pour lire ces données. La production ordinaire est déclarée dans
`schedule/motion_rollout.h` : elle partage l'intégrateur du résultat public brut
et choisit un sink compact privé, sans retirer de points logiques. Modèles
pilotés et actions gardent leur résultat brut et leur exécuteur distinct.
La portée [`schedule/controller_proposal_scope.h`](schedule/controller_proposal_scope.h)
compose la transaction de suivi existante et le mode de freinage pour préserver
l'entrée d'un rollout spéculatif emprunté. La prévision d'intentions l'utilise
autour de son exécution mutable ; la restauration du mode précède celle du
moniteur et des curseurs. Le propriétaire garde le contrôleur et sa route stables
pendant la portée. Les buffers partiels, les crédits de travail et leur admission
restent sous la responsabilité du consommateur. Sauvegarde/restauration sont
O(1), sans allocation, copie de route ou rappel hôte ; l'intégration et les
requêtes géométriques gardent leurs coûts propres.
Le checkpoint de valeur `ControllerTrackingState` est commun à cette transaction
et à [`schedule/tracking_preview_workspace.h`](schedule/tracking_preview_workspace.h). Le workspace
ne vit que pendant un rollout ordinaire isolé : route, mode et pas fixes,
support stable et absence de réentrance. Il prolonge la queue réactive déjà
certifiée au lieu de répéter tout le préfixe, avec un stockage de pile constant.
Un état observé différent, une commande refusée ou une exception invalident le
réemploi. Aucun cache ne persiste dans le contrôleur ou entre deux rollouts.
Les catalogues Engine/Studio possèdent les buffers et composent les ressources
PMR du framework ; validation, départs et publication consomment les mêmes vues
que les entrées publiques brutes. Ressources, métadonnées et stockage restent
vivants et stables pendant tous les emprunts. Cette frontière n'établit pas une
admission mémoire transversale complète ; PUB-001 reste ouvert.

Le contrat [CBS partagé](cbs/search/contract.h) est utilisable sans moteur.
Les stratégies restent dans leurs fichiers propriétaires et satisfont ce
contrat. [Le scheduler](cbs/scheduler.h) est le port transactionnel de l'adaptateur
physique ; le scheduler fournit les services à
[la composition des domaines](cbs/domain_composition.h), sous contrat statique.
Ce module choisit les représentations et gère leur durée de vie sans inclure le
moteur ou ses stratégies. Une composition minimale du domaine d'options est
conservée uniquement dans les tests, face à l'oracle exhaustif indépendant :
[3 456 paires et mesures](../../../../../../test/benchmarks/reports/cbs-minimal-composition-20261009/README.md).
Dimensionnement des caches et comparaison des grands catalogues restent
suivis sous PLAN-001 / ARCH-001.
Ce rangement ne prétend pas résoudre les grands cas exacts ni retirer les
services dont l'utilité algorithmique doit encore être mesurée.

`tools/lint/check_motion_control_packages.py` vérifie le graphe privé complet :
includes résolus, absence de cycles, réservations indépendantes de CBS,
CBS indépendant des implémentations de formations/traffic/plannings/contrôleur,
contrat/domaines/composition indépendants du moteur. Ses sept injections de fautes sont
enregistrées dans CTest sous `rgn.motion-control-packages` et dans les scopes
de développement CBS, coordination et formations. La garde lexicale porte sur
ces headers privés ; elle ne remplace pas la revue des autres modules.

Preuves de migration et rejeux :
[rapport](../../../../../../test/benchmarks/reports/cbs-packages-20261009/README.md).

Huit anciens services hors composition native sont désormais des [références de
test](../../../../tests/include/rgn_test/cbs/readme.md). Les implémentations de
production ne dépendent pas de ce package ; les régressions restent exécutées.
