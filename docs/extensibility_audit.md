# Extensibilité transversale — ARCH-001

La [règle permanente du 29 septembre](../CODE_REVIEW.md) impose désormais une
interface explicite pour toute implémentation de comportement. Cet inventaire
historique reste une preuve bornée ; la revue/correction transversale est ouverte.

État du 26 septembre 2026, ABI 1.110 : **505 fonctions C**, **46 familles de
configuration**. Les migrations et ports recensés ci-dessous sont livrés ;
ARCH-001 est réouvert pour les nouveaux consommateurs de coordination Engine/Studio.
Les clôtures précédentes conservent leurs preuves. Ce bilan décrit le périmètre audité,
pas un pourcentage de couverture de tout comportement ou de toute plateforme.
Le nombre de fonctions ne remplace pas les contrats comportementaux.

L'[audit des catalogues d'algorithmes](algorithm_strategies.md) distingue les
implémentations, le dispatch et les conversions d'ABI. Steering, courbes,
optimiseurs, dispositions de formation et recherche Volume utilisent des stratégies séparées ;
les partitions Ground et les modèles physiques sont maintenant séparés et
qualifiés dans les rapports actuels ci-dessous. Le propriétaire du fitting est maintenant qualifié ;
le codec et les phases de frame sont séparés et qualifiés. La réconciliation
finale des propriétaires identifiés est achevée ; les dettes globales de qualité
et de validation restent sous ARCH-001, distinctes de cette migration.

PLAN-001 ajoute les [lots natifs de chemins](path_batches.md) sur provider retenu,
avec quotas, workers, annulation et résultats ordonnés C++/C/Java. Le port standalone
ne couvre pas les lots d'agents Engine ni de nouveaux contrôles du runner éditeur ;
ces consommateurs restent suivis dans PLAN-001. Les autres nouveaux algorithmes
demandés ne sont pas inclus dans la clôture historique ARCH-001.

La [résidence adaptative](terrain_residency.md) partage politique, classement,
anticipation et sélection des victimes Volume/Surface, avec C/Java et builders.
Le cache de build Ground, les leases automatiques des corridors et les contrôles
éditeur correspondants restent à raccorder sous PLAN-001.

La [coordination](navigation_coordination.md) ajoute les services autonomes de congestion
et réservations C++/C/Java. La collecte Engine/Studio et le contrôle des commandes
ordinaires Engine sont raccordés. La prévision à pas fixe, les attentes et le
freinage jusqu’au repos partagent désormais l’exécuteur Engine/Studio, avec
contrôles, persistance, rapports et chronologie. Les observations physiques complètes alimentent aussi les agents Engine, les reprises, l’arbitrage et les affectations de formation (ABI 1.94). Actions et prévention des oscillations à grande échelle restent ouvertes dans PLAN-001. CBS et ses compositions physiques ont des qualifications bornées ; la
[passation actuelle](HANDOFF.md) distingue leurs périmètres des raccordements
Ground encore ouverts. La disponibilité des briques ne qualifie pas chaque
combinaison de capacités.

La [continuation réservée](movement_continuation.md), ABI1.136, possède les
contrôleurs indépendants déjà publiés et leur transaction par frame ; captures,
checkpoint, gate réservé et intégrateur restent partagés. Les transports C/Java
ne recopient aucun algorithme. Douze variantes, sept horloges, contrats de budget,
révocation et exceptions, 42 contrats/FFM/publication par plateforme et onze
contrôles natifs finaux passent dans ce périmètre autonome.
[Cinq catégories et limites](../test/benchmarks/reports/movement-continuation-20261021/README.md).
La publication physique ordinaire Studio possède désormais son propre contrat
transactionnel : préparation, synchronisation externe puis commit des observations
et traces, sans préfixe d'acteurs sur refus. Limites utilisateur des traces et du
workspace, persistance/snapshot, contrôles et rapport sont raccordés et testés ;
formations mobiles refusent le workspace positif non pris en charge. Le solveur
peut rester partiellement synchronisé : reset exigé, aucun rollback externe promis.
[Qualification bornée](../test/benchmarks/reports/studio-actor-frame-20261021/README.md).
Le raccordement de la continuation native est explicite dans Studio, sans
réexécuter le contrôleur source : états complets, horloge native, progression par
valeur et autorisation/acquittement distincts. Permission, budgets, snapshot,
codec schéma9, panneau et rapport sont raccordés ; les capacités incompatibles
sont refusées sans repli. [Contrat](studio_reserved_execution.md).
Les permissions d'ordre/dépendances, les occupations futures et la reprise Studio
restent à intégrer/auditer sous PLAN-001/ARCH-001. Comportement/terminaison et
physique externe restent distincts.
Le témoin privé à trois mobiles ne qualifie ni les neuf grands refus Ground,
ni la physique d'un hôte externe, ni l'admission mémoire globale.

## Règle

Partager les entrées, résultats, erreurs, budgets et invariants pertinents d'une
fonctionnalité. Les stratégies portent les différences algorithmiques ; les
adaptateurs portent celles des domaines. La validation et l'orchestration communes
ne sont pas recopiées pour ajouter un mode.

Une interface virtuelle n'est pas obligatoire : fonction, politique ou type de
résultat commun peuvent suffire. Un header partagé ou un enum ne prouve pas la
substituabilité. Une capacité absente doit être identifiable et son option ne
doit pas être silencieusement ignorée.

Les modes publics et paramètres doivent traverser C++, C ABI et Java, avec les
mêmes valeurs et unités dans les builders, la sérialisation, les rapports et
l'éditeur. Sélectionner un mode intégré et fournir un algorithme personnalisé
par callback sont deux capacités distinctes à vérifier.

## Qualification des compositions

La priorité actuelle est la restructuration de production avant nouvelles
fonctionnalités : chaque famille expose des contrats substituables et des
commandes/événements typés, avec propriétaire et ordre explicites. La traversée
des routes d'un membre utilise le [port commun](../modules/rgn-engine/internal/rgn/motion/control/reservation/catalog/acquisition.h)
dans Engine et Studio ; ses transitions restent privées, sans transfert implicite
d'autorité. Les adaptateurs Engine et contextes de tentative sont maintenant
décomposés dans leurs propriétaires et qualifiés dans les lots ci-dessous.
L'inventaire des autres familles reste à confronter au code actuel ; ces preuves
ne déclarent pas toute la dette transversale close.

Le [mandat des cinq contrats](../CODE_REVIEW.md#composition-par-cinq-contrats)
s'applique à ce même inventaire. Trois niveaux restent distincts : capacités
natives déclarées, contrat d'une opération et qualification du parcours complet.
Les [capacités de requête](query_capabilities.md) existantes ne sont donc pas une
preuve de compatibilité entre modèle physique, coordination et exécution hôte.
La matrice exécutable de qualification est maintenant partagée par les tests
C++/C/Java/Studio via `composition-capabilities.csv`. Elle interroge les opérations
natives réelles et distingue les refus propres à la capture hôte. Ce périmètre de
préparation stationnaire ne déclare pas qualifiées toutes les combinaisons du SDK
et ne constitue pas une nouvelle allowlist de production.

Le [raccord fermé Service/Lab](../test/benchmarks/reports/service-cohort-capabilities-20261102/README.md)
exerce maintenant cinq portes natives avec le vrai producteur physique : trente
cas à un membre par OS, six publications/Updates et24 refus avant préparation.
Le garde unique `ServiceUpdate::MovementBatch::bind/prepareIntent` reste propriétaire
des capacités ; aucun enum ou catalogue de consommateurs parallèle n'est ajouté.
Les ports `IServiceCohortPreparation`/`IServiceCohortAdmission` restent privés.
Les [cohortes mixtes à trois membres](../test/benchmarks/reports/mixed-service-capabilities-20261103/README.md)
complètent les portes négatives :30 groupes/90 membres par OS, ordres permutés,
actions et formations réellement admises, sans capture/publication physique.
La [progression scalaire de formation](../test/benchmarks/reports/formation-progress-contract-20261103/README.md) est corrigée dans son propriétaire partagé :30 variantes/cinq catégories,
neuf seuls CTests par OS et11 010 anciennes lignes Lab exactes ; assemblage de
contournement retiré. Les frontières publiques C++/C/Java/Studio restent à qualifier ;
ces preuves ne complètent pas la matrice stationnaire et ne livrent aucun mode public. La [composition du candidat de formation](../test/benchmarks/reports/formation-candidate-phases-20261103/README.md)
est maintenant décomposée en phases privées dans son propriétaire ; quatre seuls
contrats par OS et les anciennes sorties sont conservés, deux constats cognitifs
53/32 résolus. Cette extraction ne rend pas public le port collectif Service.
Le [corpus public C/Java](../test/benchmarks/reports/formation-progress-public-20261103/README.md) qualifie maintenant les opérations de formation déjà exposées :30 cas/cinq
catégories par port/OS,12 programmes à deux membres rejoués après fermeture des
entrées et18 refus typés. Six contre-épreuves par port/OS échouent avec l'ancien
propriétaire puis passent après restauration/recompilation exacte. Deux seuls
CTests et le main Gradle de formation par OS ;22 tests de scope. Cette preuve
ne couvre pas le backend physique joint privé ou la matrice stationnaire complète.
Les replays n'appliquent aucune physique hôte. Le [consommateur Studio](../test/benchmarks/reports/studio-formation-progress-20261103/README.md)
qualifie séparément15 cas/cinq catégories par OS, six rejeux/neuf refus ; ancien
producteur/consommateur refusent trois corrections tiny. Un seul CTest par OS.
L'audit corporel natif contrôle les poses cinématiques, sans qualifier un moteur
physique externe. Sa [publication commune](../test/benchmarks/reports/studio-formation-publication-20261103/README.md) est raccordée :15 balayages d'allocation/cinq catégories par OS corrigent24
préfixes partiels ;96 refus sans publication et15 erreurs de rapport après frame
complète. Quinze compositions terminales couvrent solveur/exception/allocations.
Le [refus stopping nominal est corrigé séparément](../test/benchmarks/reports/native-nominal-support-20261103/README.md) dans l'admission
commune : toute vitesse reçoit le preview du support, sans nouveau fallback ou
plafond. Six seuls contrats par OS,16 parcours Studio et36 continuations natives ;
contre-épreuve rouge sur les deux OS et refus originaux conservés. Ni rollback
solveur, physique externe ou progression générale déduits de ces parcours finis. La [qualification publique](../test/benchmarks/reports/nominal-support-public-20261103/README.md)
ajoute90 cas/cinq catégories par port/OS,36 parcours au repos et6 060 frames
identiques entre C/Java et OS ; oracles publics retenus après fermeture du monde,
aucun header privé ou algorithme Java. Quatre contre-épreuves rouges, quatre seuls
CTests/23 Python par OS et ancien propriétaire Java ; physique dense/externe
et progression collective restent hors de cette preuve individuelle.
Le constat35 de préparation est [levé par les phases propriétaires](../test/benchmarks/reports/studio-formation-preparation-20261103/README.md) : capture/traces sous admission statique, quota et publication inchangés,
un CPP strict/cognitif propre. Deux seuls CTests par OS,12 Recast à64 MiB,
16 CSV exacts/63 JSON hors CPU et travail/mémoire/111 injections identiques.
Le refus stopping471 et les autres dettes ARCH-001/KIN-001/REG-002 restent ouverts.

Première tranche : deux agents Ground aux routes croisées, CBS sur prévisions
physiques puis exécution contrôlée. Garder les réglages et modes publics existants.

| Rôle | Propriétaire existant à réutiliser | Frontière à vérifier |
| --- | --- | --- |
| `Intent` | `NavigationEngine::navigateReservationCatalog`, observations et configurations de réservation | Capturer objectifs, corps, permissions et contrôles ; ne pas confondre le succès d'un routage individuel avec l'autorisation de mouvement. |
| `Candidate` | [préparateur Engine](../modules/rgn-engine/src/engine/session/navigation_service_reservation_candidate.cpp), `ReservationReplacement`, prévision native | Contrôleurs/plans privés et sources retenues, aucune installation active sur refus. |
| `Certificate` | [publication CBS](../modules/rgn-engine/src/motion/control/navigation_cbs_publication.cpp), contraintes de plans et scheduler physique | Séparer géométrie, faisabilité du contrôleur et séparation sur l'horizon sous le corps/modèle demandés ; garder les limites du catalogue fourni. |
| `Admission` | [catalogue Engine](../modules/rgn-engine/src/engine/session/navigation_service_reservation_catalog.cpp), `publishCbsCatalogChecked`, `NavigationReservations::reserveAll` | Revalidation des générations après callbacks, publication collective puis installation des contrôleurs sans nouveau point de refus non traité. |
| `ExecutionAuthority` | Contrôleur actif Engine ou [continuation réservée](../modules/rgn-engine/include/rgn/motion/control/reserved_movement_continuation.h), selon le parcours | Un propriétaire par corps, horloge/observations exactes, application et acquittement hôte sans double intégration ; transfert explicite. |

Les [tests d'arrivée Ground](../modules/rgn-engine/tests/reservation_arrival_engine_tests.cpp)
conservent les destinations communes et ajoutent un parcours à deux destinations
croisées : dix configurations, coupure avec détour, déconnexion, annulation et
quota de points, dans les deux directions. Treize contrats Windows et la suite
Java/publication passent ; le même nouveau test passe contre le SDK figé1.138,
avec résultats observables identiques. Le rejeu Linux est maintenant qualifié
dans le [lot du catalogue commun](../test/benchmarks/reports/catalog-member-contract-20261022/README.md), avec 38 contrats par OS,
Java/publication et cinquante rapports historiques concordants par OS.
[Cinq catégories et limites](../test/benchmarks/reports/ground-composition-journey-20261022/README.md).
L'héritage des interruptions appartient à
[`inheritQueryInterruption`](../modules/rgn-engine/internal/rgn/planning/core/query_interruption.h) :
minimum des échéances absolues, rétention des signaux dans l'ordre, sans transfert
de ledger/observer ni changement de quota de travail. Les six consommateurs
Engine/Studio réutilisent ce contrat de données ; les règles de mémoire restent
dans leurs propriétaires. La concaténation préadmise des signaux de cohorte et
le contrôle propre du scheduler gardent leurs contrats distincts.
[Qualification bornée et portées](../test/benchmarks/reports/query-interruption-composition-20261022/README.md).

Le replan collectif utilise `ServicePlanning::ReservationReplanPreparation` dans
son [fichier propriétaire](../modules/rgn-engine/src/engine/session/navigation_service_reservation_replan.cpp).
Ce contexte synchrone stable possède remplacements/playbacks et prévisions ; il
emprunte contrôles et stratégie d'admission jusqu'au retour. Génération externe,
interruption puis routes proposées/courantes gardent leur ordre ; un refus de
stratégie termine avant attribution finale/installation. La table précède le
transfert des identifiants de requête. [Qualification et limites](../test/benchmarks/reports/collective-replan-owner-20261022/README.md).


Le [trafic réservé Engine](../modules/rgn-engine/src/engine/navigation_engine_reserved_traffic.cpp)
utilise `ReservedTrafficAttempt` : capture complète et source retenue, enregistrement
de tentative avant le port `ServicePlanning`, metadata de remplacement seulement
après publication native. Un refus garde l'horloge ; les callbacks synchrones et
les critères intervalle/cooldown/requête/source ne changent pas.
[Qualification du propriétaire et limites](../test/benchmarks/reports/reserved-traffic-owner-20261022/README.md).

Le remplacement Studio possède `CohortAttemptContext` dans le propriétaire de
publication existant : grant figé avant callback, autorité retenue, identité du
contrôle et trois portées de travail explicites. Les refus ne remboursent aucun
crédit ; une exception inconnue épuise le grant restant. Read-set et certificats
restent natifs, C/Java transportent leurs reçus ; commandes publiques indépendantes
distinctes, aucun plafond global caché. Entrée cognitive27→17, héritage5 et compte3.
Huit variantes adversariales passent avant/après,23 contrats/FFM/publication par OS
et revue stricte passent. Capacités composées et parcours complets sont maintenant qualifiés dans le lot
de composition ; la revue transversale reste ouverte.
[Contexte, preuves et limites](../test/benchmarks/reports/cohort-attempt-context-20261022/README.md).

Les portes du protocole de composition sont qualifiées sur les contrats
existants :48 variations de capacités par port/OS depuis les opérations natives,
24 parcours Ground individuels/denses,84 arrivées et24 refus sans publication
par OS, huit perturbations typées et autorité conservée.51 contrats historiques
Windows/31Linux, puis13 finaux/FFM/publication et deux contrats de capsules par OS ;
12 étapes Clang courantes propres. La réconciliation des propriétaires alors signalés est désormais achevée
dans le lot de revue finale ci-dessous ; les obligations plus larges
ARCH-001/PLAN-001 restent ouvertes.
[Composition, preuves et limites](../test/benchmarks/reports/composition-closure-20261022/README.md).

Les modèles véhicule et six degrés de liberté ont maintenant leurs fichiers
`motion/models/built_in/` derrière `INavigationMotionModel`, avec kernel partagé
et validation de données commune. Les209 lignes remplacées sont retirées ;
19 contrats/FFM/publication et exports par OS passent,486 configurations et7776
pas sont bit à bit identiques avant/après par OS. Six étapes Clang et Memcheck
97 allocations libérées passent ; somme d'instructions des deux pas conservée
sur le probe Linux, aucun gain CPU global revendiqué. L'inspection réconcilie
les descriptions périmées de Volume/géométrie/comportements Studio.
Le contrat partagé de partition Ground et ses trois producteurs sont qualifiés :
192 requêtes et24 refus identiques avant/après par OS,12 étapes Clang et
Memcheck104413 allocations libérées.26 contrats Linux/FFM/publication passent ;
Windows25/26 puis ports/FFM et gardes passent. Le contrat long `undulating-links`
reste non validé à600s, également dépassées par le builder original.
Le fitting possède maintenant une tentative synchrone privée et ses phases
de validation/certification/réparation partagées.1800 reçus par OS et les
callbacks/ressources sont identiques avant/après ; trois tests permanents
de durée de vie passent sur les deux versions.50 contrats/FFM/publication
par OS,12 étapes Clang et Memcheck62633+5326 allocations libérées passent.
Entrée cognitive120→2, raffinage12, bordure34→16 ; aucun seuil relevé.
Le profil conserve un surcoût mesuré de+0,0443% dans le build inclusif,
pas un gain CPU. ABI1.138 et header public conservés.
Le codec de formations compose maintenant ses étapes privées avant une seule
publication :524 reçus identiques et9 contrats avant/après par OS,137 artefacts
de parcours concordants par OS ; garde25 et Memcheck243602 libérations passent.
[Codec, cinq catégories et limites](../test/benchmarks/reports/formation-codec-stages-20261023/README.md).
Le Runner compose maintenant les phases de frame dans son propriétaire :
faits privés pending/ready/refused, ports existants et publication conservés.
43 contrats Windows dont commandes GUI de cohorte,42 Linux et desktop
Windows passent ;2863 tokens de corps/contrat conservés et garde25 passant.
[Phases Runner, preuves et limites](../test/benchmarks/reports/studio-frame-pipeline-20261023/README.md).
Les extractions de propriétaires identifiées et leur réconciliation finale
sont achevées dans ces périmètres. ARCH-001/PLAN-001 restent ouverts pour
leurs dettes globales et fonctionnelles ; aucune perfection universelle
ou progression des neuf grands Ground annoncée. [Revue finale](../test/benchmarks/reports/architecture-migration-20261023/README.md).
L’objectif général remaining a repris sur autorisation du23octobre ;les dettes
globales restent ouvertes selon le [suivi actif](../tickets.md). Le retrait des
trois assembleurs/copie Ground privés sans consommateur simplifie la surface
interne sans nouveau comportement ;[périmètre qualifié](../test/benchmarks/reports/ground-mesh-retirement-20261024/README.md).
[Fitting, cinq catégories et limites](../test/benchmarks/reports/trajectory-fitting-owners-20261022/README.md). [Contrat Ground et limites](../test/benchmarks/reports/ground-partition-owner-20261022/README.md).
[Propriétaires des modèles et limites](../test/benchmarks/reports/motion-model-owners-20261022/README.md).




L'adaptateur [Engine des réservations](../modules/rgn-engine/src/engine/navigation_engine_reservations.cpp)
possède sa capture et ses files privées dans `ReservationReconciliation`, sous le
même verrou d'opération. `ReservationAdmissionPolicy` contraint le port statique
ordinaire/catalogue ; résultats typés et callbacks restent synchrones, empruntés
et non réentrants. Les alternatives de formation réutilisent leur contrôle
cumulatif ; seules les admissions réussies publient observations/destinations.
[Contrats, tests communs et limites](../test/benchmarks/reports/engine-reservation-owner-20261022/README.md).

Les contextes privés `ServicePlanning::ReservationCatalogPreparation`
([Engine](../modules/rgn-engine/src/engine/session/navigation_service_reservation_catalog.cpp))
et `Runner::ReservationCatalogPreparation`
([Studio](../modules/rgn-studio/src/runner_reservation_catalog.cpp)) possèdent les
ressources, candidats et vues pendant leur appel synchrone. Ils composent le
même `CatalogAcquisitionDriver` ; chaque domaine garde ses captures, certificats et
contrôles existants. Non copiables/non déplaçables, ils détruisent les données
avant les leases et installent seulement après publication réussie. Les refus
conservent l'autorité antérieure ; aucun type public ni nouveau grant.
[Qualification Studio et limites](../test/benchmarks/reports/catalog-studio-owner-20261022/README.md).
Le contexte de tentative entre opérations, ses provenances et portées de quotas
restent à restructurer/qualifier.

Les appels ont des plafonds par opération ; un grant global de travail cumulé
entre la navigation initiale et son remplacement n'est pas démontré. Les
[tests du catalogue](../modules/rgn-engine/tests/cbs_catalog_engine_tests.cpp)
gardent leurs croisements Volume, distincts de ce parcours Ground. Les
[tests de continuation](../modules/rgn-engine/tests/reserved_movement_continuation_tests.cpp)
couvrent des refus et révocations de leur propriétaire autonome. Réutiliser ces
contrats et leurs oracles ; leurs qualifications ne s'additionnent pas pour
garantir toute composition avec une autorité hôte externe.

| Parcours exigé avant généralisation | Acquis utilisable | Travail restant |
| --- | --- | --- |
| Individuel simple | Routage et exécution Engine existants | Vérifier explicitement les cinq rôles et le contexte de tentative de bout en bout. |
| Coordination dense | Préparation, CBS borné, transactions et continuations existants ; premier croisement Ground C++ borné testé | Rejouer les captures de cohortes avec provenance, budget et autorité suivis ; deux agents ne qualifient pas une foule dense. |
| Perturbation pendant l'exécution | Fermeture Ground avec détour et trois refus testés en C++ ; invalidations et révocations contractuelles | Raccorder le contrôle de travail entre opérations et qualifier les ports exposés et l'acquittement hôte ; conserver état physique et autorité à chaque transition. |

Réception et notifications terminales : le [contrat partagé](../test/benchmarks/reports/terminal-ground-invalidation-20261028/README.md)
qualifie 480 situations Ground/OS et huit nouveaux parcours modèle, sans
renouvellement implicite après refus/interruption. Une nouvelle requête explicite
reste autorisée. La [primitive C/Java ABI 1.140](../test/benchmarks/reports/ground-replacement-ports-20261028/README.md)
est qualifiée sur cinq catégories, avec préfixes/layouts conservés. Les matrices
d’actions après publication/notification restent à porter. Les deux fonctions
héritées `replace` 30 / `replay` 66 restent sous ARCH-001, identiques à la base ;
le port mesure aussi LOD 33 et sonde ABI 29, également inchangés.


Les trois parcours sont maintenant qualifiés dans leurs contrats existants ;
cette campagne finie ne garantit pas toutes les compositions futures. Aucun nouveau niveau de
support public, aucun nouveau certificat universel et aucune clôture Ground
ne sont annoncés par cette cartographie. Les actions restent sous ARCH-001/PLAN-001.

## Contrats observés et écarts

Les chemins abrégés partent de `modules/rgn-engine/include/rgn/`.

| Famille | Contrat observé | Vérification / migration restante |
| --- | --- | --- |
| Données du monde | `world/geometry/geometry_provider.h`, `world/volume/volume.h` | Ingestion triangulaire et stockage volumique ont des responsabilités différentes. Auditer adaptateurs, révisions et budgets sans imposer une représentation unique. |
| Providers | `planning/core/i_navigation_provider.h` | Requêtes et déclaration `QueryCapabilities` communes Ground/Volume/Surface, streaming et repères ; Java partage `QueryableNavigation` et le marshalling de ses sources/Engine. [Options effectives et refus](query_capabilities.md), ABI 1.38. |
| Régions | `engine/navigation_engine_runtime.h`, registre de providers ; `navigation/foundation/navigation_inspection.h` | Politique Engine commune de sélection/cache. Inspection commune des régions Recast, composantes Surface et cellules libres Volume ; identités source/génération. Leurs topologies gardent leurs sémantiques et ne certifient pas le passage d'un corps. |
| Corridors | `planning/core/navigation_corridor.h` | Ground/Surface/Volume partagent cellules/sommets/faces, géométrie typée, source/révision et repère/révision jusque C/Java. Capture volumique bornée du trajet retenu et transformations des snapshots validées. Un volume de passage n'est pas un certificat corporel ; admission globale de mémoire/scratch encore ouverte. [Contrat](navigation_corridors.md). |
| Recherche, coût, heuristique | `planning/core/query_options.h`, `planning/search/` | 26 groupes déclarés C++/C/Java ; validation des refus partagée Ground/Surface. Budget d'expansion Ground et coût fixe corrigés. Politiques spatiales communes, callbacks C/Java et adaptateurs historiques Volume ; [contrat](query_policies.md). |
| Lissage et certification | `motion/trajectory/navigation_trajectory.h`, `world/geometry/trajectory_constraint.h` | Fitter et oracle partagés ; quatre courbes et trois optimiseurs composables, budgets et bindings validés dans le lot du 22 septembre ; [algorithmes](smoothing_algorithms.md). Le port `SmoothingStrategy` expose les propositions hôtes bornées via C/Java, avec le même fitter/oracle ; [contrat](smoothing_strategies.md). Le [résultat typé de segment](trajectory_query_status.md) distingue les refus par requête, avec adaptation conservative des anciens oracles et noyaux Ground/Volume partagés ; préparation ordonnée explicite livrée C++/C/Java ([contrat](movement_preparation.md)), intégration Studio et publication collective encore ouvertes. |
| Suivi et contrôle | `motion/following/`, `motion/control/`, `motion/trajectory/motion_plan.h` | Observation, plan retenu, progression et résultats partagés. Calcul de direction/courbure/vitesse consolidé pour les trois providers. Tests path-following, movement-controller, volume-motion et runner rejoués. Contact/support physique reste KIN-001. |
| Actions et modèles physiques | `motion/actions/navigation_action_system.h`, `motion/models/navigation_motion_model.h` | `INavigationActionHandler` produit un état isolé par exécution ; C/Java utilisent les actions externes possédées, acquittées avec support d'arrivée. `INavigationMotionModel` est stateless ; modèles intégrés/personnalisés et registres retenus sont exposés C++/C/Java (ABI 1.39), avec validation et adaptateur de plugin partagés. [Contrat](motion_models.md). Le runner éditeur consomme maintenant ce registre ; les contacts restent KIN-001. |
| Avoidance | `motion/intent/steering_agents.h`, `motion/avoidance/avoidance_settings.h`, solveurs ORCA/Context | Port d'intention C++ commun, handle C et propriétaire Java partagés ; politiques typées et paramètres transmis. Tests FFM et contrôle de parité ajoutés. L'intégration libre ORCA et l'intégration sur Volume de Context restent différentes ; ORCA expose un plan de vitesse par agent, utilisé par le suivi Ground et testé en Java ; la physique de contact complète reste distincte. |
| Arrivées de groupes | `planning/coordination/navigation_arrival_layout.h`, `navigation_arrival_placement.h`, `navigation_rested_arrivals.h` | Propositions individuelles sans allocation et préparation transactionnelle avec scratch admis sont deux contrats distincts. Grille et périmètre à coût minimal sous table immuable ; kernel d’affectation du framework partagé, C++/C/Java ABI1.128, choix/codec/snapshot/rapport/rendu Studio. [Contrat](arrival_placement.md). La proposition de fin de cohorte au repos, distincte de la famille de placement, est aussi exposée C++/C/Java (ABI1.129) : grant explicite, régions originales, cohorte complète, admission linéaire et sortie sans préfixe sur refus. [Qualification bornée](../test/benchmarks/reports/ground-rested-arrivals-20261018/README.md). Les services géométriques ne certifient ni terrain ni mouvement. Studio compose `IRestedArrivalRetarget` après placement initial validé : permission distincte, freinage réellement exécuté, sources/stamps, contrôle global et publication de groupe ; codec, snapshot, rapport et contrôles exposent la même configuration. [Qualification bornée](../test/benchmarks/reports/studio-rested-retarget-20261018/README.md). Support encore retenu par alias du plan source ; ownership indépendant, orchestration physique hôte C/Java, corps mixtes/inclinés et autres domaines restent ouverts sous ARCH-001/PUB-001. |
| Streaming et publication | `engine/streaming/`, `engine/world/` | Snapshots, générations et handles communs ; budgets de résidence et reconstruction spécialisés. Ground a un port Engine C/Java. Loaders Volume/Surface et archives exposés en ABI 1.49/1.50/1.52. Admission globale PUB-001 et jonctions STREAM-001 distinctes. |
| Debug, rapports, éditeur | `navigation/foundation/navigation_inspection.h`, `INavigationProvider::inspect` | Snapshots, capacités, limites, primitives et adaptateurs communs Ground/Volume/Surface, Engine, streaming et repères mobiles ; C/Java, rendu et rapports partagés. [Contrat et limites](navigation_inspection.md). Corridors ABI 1.34, régions natives Volume/Surface et quotas locaux de travail/scratch ABI 1.35. Le cache de triangles propre à Ground est supprimé. |

## Ports complémentaires livrés

| Famille | Contrat et limites |
| --- | --- |
| Providers et planners hôtes | [Providers](host_navigation_providers.md), [planners](host_navigation_planners.md), [services de callbacks](query_services.md), [résultats possédés](host_path_results.md), [Path complet](path_data.md). [Inspection/oracle hôtes](host_provider_services.md) : callbacks et snapshots possédés, ancien ABI préservé. |
| Observation, pipelines et coûts | [Observation](query_observers.md), [coûts](traversal_costs.md) ; marshalling commun, ownership natif et garde de parité. |
| Monde et streaming | [Loaders Volume](volume_streaming.md), [archives](world_archives.md), [streaming Surface](surface_streaming.md), [connectivité](coarse_routing.md), [vue Volume](immutable_volume_views.md), [résolution](regional_resolution.md). |
| Modificateurs et occlusion | [Politiques de modificateurs](navigation_modifiers.md), [occlusion autonome](dynamic_occlusion.md) ; captures et ledger locaux retenus. |
| Services de providers | [Métadonnées, capacités, inspection, estimation et oracle](provider_services.md). Le port Ground direct sans paramètres de MotionPlan et l'oracle Surface restent explicitement indisponibles. |
| Requêtes spatiales | [Projection, navigabilité, lots et échantillonnage](spatial_queries.md) ; sources vivantes/capturées, quotas et scratch. |
| Raycasts et cônes | [Résultats exacts possédés](raycast_queries.md), sources simples/multiples, parcours qualifiés et troncature native. |
| Accessibilité | [Longueurs, candidats connectés et échantillons géométriques](reachability_queries.md), mêmes politiques et builders, refus des routes partielles. |
| Tactique | [Graphes et classement natifs](tactical_queries.md), sources retenues, budgets et refus de générations périmées. |
| Tracker | [Projection et changement de cible](trajectory_tracking.md), paramètres et source retenus, décisions de replan sans nouvelle recherche. |
| Navigateur | [Orchestration autonome](autonomous_navigation.md), itinéraires, poursuite, événements et services retenus ; mêmes limites Volume natives. |
| Post-traitement | [Évaluation, validation et transformation autonomes](path_post_processing.md), même implémentation Volume, politiques et ownership ; refus des topologies/actions. |
| Réparation | [Réparation mono-Volume](route_repair.md), budgets communs, résultats possédés, refus des actions/corridors de providers. |
| Sémantique | [Zones et générations](semantic_areas.md) : filtre/coût commun Ground/Surface/Volume, métadonnées et annotations C/Java ; identité des dix catégories inchangée. |
| Consommateurs | [Revue de persistance et rapports](consumer_contracts.md), QueryPathPolicy complet, garde automatique, refus des services de session. |
| Consommateur de modèles | [Runner éditeur](editor_dynamics.md), scène, propriétés, chronologie, rapports et exécution partagent les modèles natifs. |

## Bilan du périmètre

Aucun port manquant ne reste identifié dans cet inventaire. Les helpers de
composition, stockage et allocation ne nécessitent pas chacun un handle public.
Les différences de domaines restent explicites : l'oracle Surface, le service
spatial mono-Volume ou les modes non supportés ne sont pas présentés comme
interchangeables. L'éditeur expose ses workflows Ground/Volume ; il ne devient
pas un chargeur arbitraire de callbacks.

Les cinq propriétaires World, Navigation, Planning, Motion et Engine ont des
packages et dépendances déclarés. Le validateur CMake vérifie headers publics,
internes, sources, anciens chemins, propriété de compilation et cycles. Les
tests de kernels lient Planning/Motion sans agrégat Engine/Providers. Les tests
`package-ownership`, `multi-domain`, `multi-domain-publication` et `motion-route`
passent dans la suite Windows conservée. Les frontières restent un contrôle
continu ; elles ne prétendent pas détecter toute dépendance sémantique possible.

Les codecs de requêtes, callbacks, résultats, géométrie, registres et services
retenus sont partagés. Les audits AST/PMD/jscpd distinguent les clones de corps,
les candidats normalisés et les imports ; leurs résultats et limites sont
conservés. Ce bilan ne revendique pas zéro duplication dans tout le dépôt.

## Preuves et obligations distinctes

Dernier lot : Windows **176/176** fonctionnels, minimal ciblé **5/5**, Java complet,
452 entrées et 40 configurations contrôlées ; **20/21** contrats de benchmark,
plafond streaming refusé à 329,531 / 320 ms. Les comparaisons temporelles globales
ne sont pas exécutées après ce refus. [Preuves](../test/benchmarks/reports/reservation-execution-20260923/README.md).

Lot post-traitement du 21 septembre : Windows **171/172**, minimal ciblé **2/2**, Linux ciblé **5/5** ;
Java complet Windows/Linux et minimal Windows, layouts, Spotless/Javadoc et quatre
unités clang-tidy sans diagnostic. [Preuves](../test/benchmarks/reports/postprocess-api-20260921/README.md).
Le seul refus Windows est temporel : streaming 369,384 ms > 320 ms en parallèle.
Le diagnostic isolé borné reste sous 253 ms avec contrôles stables ; il ne remplace
pas l'échec global et n'établit pas sa cause. Aucun seuil n'est modifié.
La campagne Linux antérieure 137/140 reste refusée ; les tests ciblés ne la remplacent pas.
Le dernier démarrage WSL a demandé un arrêt/relancement d'Ubuntu ; la trace est conservée.

Le comparatif historique **20/21** reste sous REG-002 ; aucune mesure isolée ne le
remplace. LINT-002 conserve ses diagnostics globaux. PUB-001, SEM-001, SURF-001,
STREAM-001 et KIN-001 couvrent respectivement les garanties de mémoire, identités
extensibles, corps Surface, jonctions et contacts physiques. Ces garanties ne
sont pas acquises par l'unification d'un contrat.

Pour chaque migration : préserver modes, unités, valeurs, erreurs et durées de vie ;
rejouer les contrats historiques, corpus externes, mondes modifiés et directions
inversées selon le périmètre. Les modifications de comportement ou performance
des benchmarks passent par le framework de non-régression.

### Lissage explicite — KIN-001, 22 septembre 2026

Quatre courbes et trois optimiseurs se composent en 12 modes ABI stables. Le fitter, l’oracle, les budgets, la conservation des endpoints et le suivi de vitesse sont partagés. C++, C, Java, popup, scènes et headless consomment ces modes ; les callbacks hôtes restent une étape distincte non sérialisable. Le correctif d’approche ne constitue pas un raccord dynamique complet des actions : conservation de l’élan, contacts et atterrissage restent KIN-001. [Contrats](smoothing_algorithms.md).

### Extension incrémentale — 22 septembre 2026

LPA* et flow fields partagent un solveur et une capture cohérente du graphe de
connectivité ; la recherche complète réutilise le même calcul du coût de portail.
C++/ABI 1.72/Java exposent les plafonds, résultats, statuts et durées de vie.
Le garde contrôle 424 fonctions et 33 configurations. Les nouveaux consommateurs
Engine/Studio, leurs contrôles/persistance/rapports/rendu et les adaptateurs des
graphes fins restent ouverts sous ARCH-001. [Contrat](incremental_routes.md).

### Extension CBS — 22 septembre 2026

Le job CBS partage capture de graphe, statuts, interruption et collision continue
avec les services existants. C++/ABI 1.73/Java exposent limites, corps individuels,
annulation, diagnostics et étapes identifiées ; le codec Java des points temporels
est partagé avec les réservations. Garde : 433 fonctions, 35 configurations.
Les adaptateurs fins, capacités par agent, admission mémoire globale, exécution,
contrôles/persistance/rapports/rendu Engine/Studio restent ouverts. Une solution
coarse n’est pas une certification physique. [Contrat](multi_agent_planning.md).

### Extension formations — 22 septembre 2026

Disposition et affectation sont autonomes, avec repère commun, statuts partagés,
annulation et sérialisation des jobs mutualisées avec CBS. C++/C ABI 1.74/Java
exposent neuf réglages, agents, slots, matrice de coûts et copie des résultats.
Parité : 443 fonctions et 38 configurations. Les corps aux cibles sont vérifiés ;
`navigateFormation` ajoute les coûts fins et prévisions physiques Engine C++/C/Java
(ABI 1.88), avec admission atomique. Deux workers ramènent le lot mesuré à environ
1,52 s pour 16 agents. L'ABI 1.90 partage la génération des places ; Studio utilise
ses providers et contrôleurs, puis l'affectation native et les réservations, avec
reprise, persistance, rapports et worker de scène. Largeur mesurée sur le terrain,
alternatives et forme en mouvement restent ouvertes. [Contrat](studio_formations.md),
[preuves](../test/benchmarks/reports/studio-formations-20260924/README.md).

### Congestion Engine — 23 septembre 2026

La même capture compose coûts hôtes et congestion pour les requêtes synchrones,
asynchrones et les recalculs. C++/C ABI 1.75/Java partagent la durée de vie retenue
et le détachement. Le garde couvre 444 fonctions et 38 configurations. À ce stade,
la collecte automatique depuis les corps, les réservations exécutées et les
consommateurs Studio restaient ouverts ; les deux dernières sections décrivent
leurs raccordements ultérieurs et leurs limites. Ce lot ne ferme ni ARCH-001 ni PLAN-001.

### Observation sans locomotion — 23 septembre 2026

`NavigationObservationSettings` sépare suivi spatial, recalcul et exécution.
Le service partage la même route/provenance ; Engine réutilise son scheduler,
sa file de destinations et ses politiques capturées. Les façades C++/C ABI 1.76/Java
exposent `noLocomotion`, le seuil et l’intervalle de récupération ; 445 fonctions
et 39 configurations sont contrôlées. Aucun contrôleur ni exécuteur d’action
n’est avancé dans ce mode. [Contrat et limites](navigation_observation.md).
Studio conserve son runner physique : contrôle et persistance de cette politique
n’y sont pas livrés. ARCH-001 et les intégrations de coordination restent ouverts.

### D* Lite et recherche CBS — 23 septembre 2026

LPA* inverse et D* Lite sont deux stratégies du même solveur retenu, configurables
par chaîne C++/Java et `RgnIncrementalSettings.algorithm` en C (ABI 1.77). Le
préfixe historique reste accepté ; le garde conserve 445 fonctions et 39
configurations. CBS partage le prédicat de collision des réservations pour les
contraintes positives et l'occupation des buts, avec un oracle joint à trois
agents. Les graphes fins, capacités des routes CBS, exécution et consommateurs
Engine/Studio restent ouverts ; ce lot ne clôture pas ARCH-001.
[Preuves](../test/benchmarks/reports/coordination-completion-20260923/README.md).

### Collecte et contrôle des réservations — ABI 1.78, 23 septembre 2026

Collecte complète, collecte Engine, publication de groupes, interpolation et
contrôle continu partagent leurs implémentations C++/C/Java. Le codec temporel
Java reste commun à CBS et aux réservations. Studio consomme la collecte via
contrôles, persistance, snapshots, runner headless, rapport et calque Trafic.
Le calque live est masqué pendant la lecture d’une frame historique, car les
observations ne sont pas encore archivées dans la timeline.

ARCH-001 reste ouvert : arbitrage de routes congestionnées, suivi physique des
horaires, adaptateurs fins incrémentaux/flow fields et formations/CBS. Une méthode
`checkStep` certifie un pas linéaire dans un tube réservé, pas le mouvement complet
d’un agent soumis au terrain et à sa dynamique.

[Contrats du lot](../test/benchmarks/reports/traffic-runtime-20260923/README.md).

### Contrôle d’exécution Engine — ABI 1.79, 23 septembre 2026

Le réglage `NavigationReservationExecution` est exposé dans les chaînes C++/Java,
ainsi que par deux fonctions C. Les 452 entrées et 40 familles de configuration
passent le garde déclaratif ; ses mutations détectent aussi la disparition d’un
champ/d’un paramètre ou du setter de réservation. Les tests Java appellent le
même moteur, avec propriété native de la source après fermeture du handle.
Le résultat absent avant contrôle ne devient pas un succès implicite.

Le contrôle refuse une commande hors de son intervalle réservé, une génération
périmée, les actions et l’observation seule. Il conserve les dérivées du contrôleur
et ne libère pas le volume occupé après refus. Le recalage d’horaires physiquement
réalisables, l’arrêt/récupération du groupe et le consommateur Studio restent
ouverts ; cette livraison ne clôture ni PLAN-001 ni ARCH-001.

[Preuves du contrôle Engine](../test/benchmarks/reports/reservation-execution-20260923/README.md).

### Arbitrage collectif — ABI 1.91, 24 septembre 2026

Le noyau `compareReservedTraffic` partage l'intégration, l'ordonnancement et le
score avec les services existants. Engine compose les politiques de requête,
Studio prépare une alternative sur worker ; tous deux admettent exactement les
horaires comparés avant remplacement. Le codec C de récupération et ses tampons
sont partagés ; Java utilise les mêmes builders et résultats immuables.
La capture de contrôleur et l'installation d'un `MotionPlan` sont aussi exposées
C/Java. Les réglages Studio, snapshots, persistance, rapport et timeline consomment
ce contrat. L'attente asynchrone ne consomme pas de pas physique.

Le garde couvre 465 fonctions et 44 configurations. Actions/modèles réservés,
réconciliation depuis une pose plus récente, graphes fins incrémentaux/flow fields
et autres consommateurs PLAN-001 restent ouverts ; ce lot ne clôture pas ARCH-001.
[Contrat](traffic_routing.md), [preuves](../test/benchmarks/reports/reserved-traffic-20260924/README.md).

### Pilotage des modèles — ABI 1.92, 25 septembre 2026

`navigation_motion_driver.h` définit la configuration et le résultat communs du
pilotage sans état. La recherche d’actionneurs est dans son unité native dédiée ;
Studio la consomme directement et compose les réglages dans `ActorDynamics.driver`.
C++/C/Java exposent les cinq champs, les modèles personnalisés et le nombre réel
d’évaluations. Les réglages et erreurs restent observables en UI, JSON et rapports.
Le garde couvre désormais 466 entrées et 45 configurations. Les prévisions
réservées des modèles et des actions restent ouvertes ; [contrat](motion_driver.md).

30 septembre, ABI 1.121 : la prévision d’intentions possède deux stratégies séparées
(destination/arrêt collectif), une table immutable et les mêmes capture, rollout,
budgets, géométrie et publication. Sélection C++/C/Java, invalidation de cache,
codec/rapport/contrôle Studio, compatibilité de l’ancienne structure C et replays
synchrones/différés contrôlés. La progression universelle des foules et les
combinaisons d’actions/modèles restent ouvertes sous PLAN-001.
