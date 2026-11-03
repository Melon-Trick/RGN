# Carte des frameworks et helpers du projet

Point d'entrée pour trouver un contrat, un service partagé ou son adaptateur.
Cette carte décrit les emplacements réels, pas une certification de conformité.
Les règles permanentes sont dans [CODE_REVIEW.md](../CODE_REVIEW.md).

## Support natif

La lecture du `support/` de la copie locale RFUI, le 2 novembre 2026, montre
une séparation utile entre moteur, backends et adaptation JNI réutilisable.
`jni_utf8`, `jni_binding_struct` et `jni_callbacks` nomment des responsabilités
de transport ; `_common.h` les rassemble pour leurs consommateurs. Le dossier
contient aussi des adaptateurs d'extensions et un checkpoint de composition :
son contenu ne constitue donc pas un kernel indépendant du domaine. La recette
`scripts/native/CMakeLists.txt` les compile dans la même bibliothèque que le moteur
et les extensions ; un dossier distinct n'établit pas seul une frontière de cible.
Cette lecture porte sur les sources, sans qualification de RFUI ni copie de code.

Dans RGN, conserver ces propriétaires existants :

| Besoin | Emplacement et frontière |
| --- | --- |
| Mécanisme technique indépendant du domaine | [`framework`](../modules/rgn-engine/include/rgn/framework/readme.md), avec headers privés sous `internal/rgn/framework` et implémentations sous `src/framework` ; cible `rgn_framework`. |
| Transport C partagé | [`ffi/framework`](../modules/rgn-engine/src/ffi/readme.md) : ownership, transport et exécution ; les algorithmes natifs ne dépendent pas de leur adaptateur C. |
| Conversion propre à une fonctionnalité | Son souspackage `ffi/agents`, `ffi/motion`, `ffi/world`, etc. ; inclure le contrat requis directement. |
| Logique et orchestration de navigation | Leur propriétaire natif `motion`, `planning`, `engine`, etc., derrière son contrat ; aucune implémentation dans les aides de transport. |
| Adaptation Java | Packages internes de `rgn-java`, consommant l'ABI C par FFM ; les helpers JNI de RFUI ne sont pas nécessaires à cette frontière. |
| Fixtures et assertions | `modules/rgn-engine/tests` ou `test/lab/tests/support`, sans dépendance depuis la production vers les fixtures. |

Les [cibles natives](../modules/rgn-engine/cmake/modules.cmake) et le
[contrôle d'architecture](../modules/rgn-engine/cmake/validate_architecture.cmake)
matérialisent les propriétaires et les dépendances autorisées. Réutiliser leur
contrôle lors d'une extraction ; ne pas regrouper tout le support dans un header
global ou ajouter un module Gradle par famille. Aucun déplacement de sources,
changement de binding ou passage de test n'est revendiqué par cette comparaison.

## Carte des propriétaires

L'identité sérialisée des revues appartient à `tools/lint/check_duplication_review.py` :
un déplacement du module Java conserve l'identité, les lectures/diagnostics restent
physiques et les fragments/occurrences restent authentifiés. [Contrats ciblés](../test/benchmarks/reports/review-source-identity-20261030/README.md).
Le [graphe de build](gradle_build.md) compose trois produits : paramètres/lease
natifs dans `gradle/cmake-module.gradle` et `NativeBuildLease` sous `buildSrc`,
adaptateur dans `tools/build/gradle_native.py`. Celui-ci réutilise cache/outils et
sélection de `tools/test/development.py` ; CMake reste propriétaire de la compilation.
Les valeurs de politique C/plugins partagent
[`visitPathPolicy`](../modules/rgn-engine/internal/rgn/engine/plugins/plugin_query_configuration.h) :
un seul mapping de champs et deux projections de valeurs, sous les contrats de
[configuration des plugins](plugin_query_contract.md#configuration).
Le décodeur refuse zéro et conserve les autres identités inconnues jusqu'à `QueryOptions::valid()` ;
le port C (`ffi/queries/path_conversion.cpp`) refuse ensuite la requête.
Permissions, callbacks et autorité d'exécution restent dans leurs adaptateurs,
sans nouveau catalogue de modes ni état publié par ce helper de valeurs.
Les ports-tests C partagent [le contrôle et le diagnostic littéral](../modules/rgn-engine/tests/c_api_test_check.h) :
conditions évaluées par l’appelant,écriture synchrone sur un stream emprunté,
sans dépendance aux algorithmes du SDK. Le [contrat C11/C++20](../modules/rgn-engine/tests/c_api_test_check_tests.c)
est raccordé au scope `bindings` ;[preuves et limites](../test/benchmarks/reports/c-check-diagnostics-20261024/README.md).
Les parcours de saut Ground C++ partagent leur
[fixture de préparation/vol/contact/acquittement](../modules/rgn-engine/tests/include/rgn_test/ground_jump/fixture.h).
`ground-jump-journey` conserve sa matrice historique ; `ground-jump-publication`
exerce le transfert après changement de source, sans dupliquer la géométrie ou
le contrôleur témoin. Scope ciblé `ground-landing-publication` ; aucun composant
de production n'est câblé par cette fixture de test.
Les ports publics réutilisent aussi une [fixture C](../modules/rgn-engine/tests/include/rgn_test/ground_jump/c_fixture.h)
et une [fixture Java](../modules/rgn-java/src/test/java/fr/vriege/rgn/JavaGroundJumpFixture.java)
pour les parcours historiques, publications possédées et notifications terminales.
Le scope `ground-action-ports` et le main Java `JavaGroundActionPublicationTest`
restent ciblés sur ces consommateurs ; physique/contact simulés par l'hôte,
sans algorithme ni propriétaire de production supplémentaire.
Les kernels Ground adaptés conservent leurs [ports d’allocation Builder](../modules/rgn-engine/internal/rgn/navigation/ground/build/ground_builder_allocation.h)
et [Query](../modules/rgn-engine/internal/rgn/navigation/ground/query/ground_query_allocation.h),
ainsi que leurs callbacks d’assertion. La registration stocke des pointeurs empruntés
à l’instance liée du kernel ;dispatch synchrone,sans synchronisation interne ni
rétention du code/contexte. L’appelant sérialise les remplacements et conserve des
paires compatibles avec tous les blocs encore détenus. Chaque argument nul restaure
indépendamment le défaut ;free nul n’appelle aucun backend. Les assertions gardent
leurs règles `NDEBUG`/désactivation et leurs faits texte/fichier/ligne ;aucune autorité
de mouvement n’est transférée. Ces ports privés ne sont pas un service par monde.
[Contrat,matrice et limites](../test/benchmarks/reports/ground-hook-contracts-20261024/README.md).
Le même port possède le conteneur privé partagé :stockage candidat RAII,copies profondes,
initialisation et croissance vérifiées avant engagement. `reserve` retourne un bool ;
mutateurs/constructeurs lèvent uniquement leur fait de stockage privé sur refus,
intercepté aux cinq frontières bool régions/contours/détail. Les exceptions étrangères
restent étrangères ;destructeurs/free non levants et alignement des callbacks requis.
Le workspace de sweeps réutilise ce propriétaire,son ancien helper de croissance est retiré.
Les sorties privées peuvent rester partielles sur false ;seule l’admission du provider
publie le maillage complet. Aucune autorité de mouvement ni nouveau bus.
[Contrat,cinq catégories et limites](../test/benchmarks/reports/ground-storage-contract-20261024/README.md).
Le [propriétaire géométrique du maillage](../modules/rgn-engine/src/navigation/ground/build/ground_builder_mesh_internal.h)
partage orientation/distances exactes64 bits et préparation pure des coordonnées/comptes
avant encodage16 bits. Les contours non encodables refusent sans allocation ni mutation
de sortie ;triangulation,fusion et pontage réutilisent les mesures sans dispatch parallèle.
Le [contrat de bornes Query](../modules/rgn-engine/internal/rgn/navigation/ground/query/ground_query_bounds.h)
essaie la quantification BV avec bool explicite et sortie intacte sur refus ;le
[visiteur partagé](../modules/rgn-engine/internal/rgn/navigation/ground/query/ground_query_tile_polygons.h)
emploie alors les bornes flottantes existantes,avec sommets de détail comme le producteur BV.
Portée physique,arrêt anticipé et exclusion off-mesh conservés ;aucune nouvelle autorité.
[Cinq catégories et limites](../test/benchmarks/reports/ground-mesh-coordinates-20261024/README.md).
Le [producteur privé des points du corridor](../modules/rgn-engine/src/navigation/ground/query/ground_query_straight_path.cpp)
possède l’émission bornée :fusion d’une position égale avant contrôle de place,
refus avant écriture d’une nouvelle position et succès terminal à capacité exacte.
L’extracteur conserve les portails/échantillons obligatoires et refuse les sorties
partielles ;aucun préfixe admis ni transfert d’autorité de mouvement. Le même
contrat privé alimente le provider et ses transports,sans algorithme Java.
[Qualification et limites](../test/benchmarks/reports/ground-straight-capacity-20261024/README.md).
La canonisation d'un point détaillé appartient au
[contrat Query `roundSurfacePoint`](../modules/rgn-engine/internal/rgn/navigation/ground/query/ground_query_mesh.h),
partagé par l'attachement des actions et l'extraction du corridor. Le calcul reste
unique, sans recherche d'étage ni tolérance spatiale ; le module numérique dépend
explicitement des primitives pures Foundation. L'attachement vérifie ensuite son
rayon avant publication. Les vues de liens attachés lisent les vertices publiés ;
les diagnostics non attachés conservent leur cible de génération.
Les anciens assembleurs privés de plusieurs maillages et leur copie sans consommateur
sont retirés ;la fusion active des polygones pendant la construction reste dans
le propriétaire géométrique partagé. Les identités de timers survivants sont conservées.
[Découverte et qualification](../test/benchmarks/reports/ground-mesh-retirement-20261024/README.md).
Les politiques de construction Ground passent par le [propriétaire de préparation](../modules/rgn-engine/internal/rgn/navigation/ground/build/ground_build_configuration.h) :
validation scalaire partagée par `GroundBuildSettings::valid()` et le build, conversions
vérifiées et aires exactes64 bits sans réduction de la plage publique. Le build capture
une valeur d’intention complète avant callbacks ; préparation, grille et politique de
requête publiée consomment la même valeur. La primitive d’arrondi de grille existante
reste partagée, avec refus de quota distinct du dépassement d’index/octet natif.
Ports C/Java natifs, admission existante et autorité de mouvement conservées ; aucun
second moteur, aucun tableau régional élargi. [Contrat et limites](../test/benchmarks/reports/ground-build-configuration-20261024/README.md).
Le [propriétaire streaming Ground](../modules/rgn-engine/src/engine/streaming/ground/ground_navigation_stream.cpp)
capture aussi la politique de build par valeur avant les callbacks de géométrie.
La politique streaming est déjà possédée par `effectiveSettings` ; builds, refinement,
fingerprint et publication consomment une même intention. Les mutations appelantes
restent disponibles pour une nouvelle demande explicite, sans renouvellement du
grant en cours. [Ownership et limites](../test/benchmarks/reports/ground-stream-intent-20261026/README.md).
L'identité privée des tuiles inclut leurs six coordonnées de construction ; une
modification de plage verticale invalide le raster concerné sans remplacer les
tuiles étrangères à une mise à jour partielle. La transaction et les refus restent
chez ce propriétaire. [Cache et limites](../test/benchmarks/reports/ground-stream-bounds-20261026/README.md).
La [préparation du repère raster](../modules/rgn-engine/internal/rgn/navigation/ground/build/ground_raster_frame.h)
appartient à Ground : contrat pur léger, enclosure XY par résolution et refus
de représentation/quota ; son implémentation réutilise la préparation de grille
existante. Le stream retient le repère au commit, garde Z explicite et capture
l'union exacte fine/grossière. Les layouts denses sont mémorisés même avant leur
premier triangle ; l'adaptateur emprunté conserve la capacité contiguë prouvée.
Pas de nouveau moteur, réglage ni autorité de mouvement. [Qualification et limites](../test/benchmarks/reports/ground-raster-owner-20261026/README.md).
Le [catalogue et son générateur](../tools/config/generate_navigation_config.py)
décrivent la borne angulaire ouverte et la capacité de polygonisation existantes ;
le [record Java](../modules/rgn-java/src/main/java/fr/vriege/rgn/navigation/ground/GroundNavigationConfig.java)
valide les invariants de valeur sans recopier les capacités du backend. La fixture
CSV générée reste réservée aux tests et rejouée contre les vrais ports natifs.
[Qualification des trois bornes](../test/benchmarks/reports/ground-domain-bounds-20261024/README.md).
Le [contrat privé d'encodage des spans](../modules/rgn-engine/internal/rgn/navigation/ground/build/ground_builder_rasterization_contract.h)
partage la préparation pure après clipping entre triangles, quads et boîtes.
Arrondis/épaisseur historiques conservés ; représentation vérifiée avant cast,
sans saturer une géométrie ni imposer de hauteur globale aux bornes inutilisées.
Le résultat privé distingue entrée invalide et allocation refusée ; provider et
Engine conservent la cause jusqu'aux transports. Le heightfield candidat reste
privé sur refus, sans publication ni transfert d'autorité. O(1) par préparation,
hors parcours, allocation/fusion et destruction ; aucun gain CPU revendiqué.
La préparation horizontale réutilise ce même propriétaire privé : projection
bornée avant cast et clipping à la grille avant le parcours des cellules.
Indices horizontaux bornés, normales avec repli de plage et clipping qualifiés
dans leur [périmètre Windows/Linux, mémoire, corpus et CPU](../test/benchmarks/reports/ground-raster-integration-20261025/README.md) ;
aucune clôture globale de la rasterisation n'en est déduite.
[Cinq catégories et limites](../test/benchmarks/reports/ground-raster-encoding-20261024/README.md).
Le propriétaire valeur Java `GroundNavigationConfig` et ses constructeurs compatibles
acceptent les bornes nulles de polygonisation déjà prises en charge nativement. Le codec
existant conserve leurs bits ;le snapshot de callback Engine réutilise ce même propriétaire.
Le catalogue partagé porte leurs minima0 ;les conversions/capacités restent natives.
[Qualification ciblée et limites](../test/benchmarks/reports/java-ground-zero-bounds-20261024/README.md).
Le [contrat privé des régions](../modules/rgn-engine/src/navigation/ground/build/ground_builder_regions_internal.h)
porte `isInteriorRegionId` : zéro non assigné et bit haut réservé aux bordures.
Les producteurs de balayage et watershed le consomment avant filtrage/publication
d’une nouvelle région ; une tentative de remplissage sans région ne consomme
pas d’identité. Prédicat pur O(1) temps/mémoire, sans quota, allocation ou callback ;
candidats, scratch, filtres et publication restent chez leurs propriétaires.
[Frontière encodable et limites](../test/benchmarks/reports/ground-region-identity-20261025/README.md).
La [préparation des capacités compactes](../modules/rgn-engine/internal/rgn/navigation/ground/build/ground_builder_compact_capacity.h)
valide les index/comptes réellement encodés, sans allocation ni quota implicite. Le
[kernel de compaction](../modules/rgn-engine/src/navigation/ground/build/ground_builder_compact.cpp)
retourne un refus typé sur les connexions non encodables ; les colonnes vides restent
canoniques. Le provider conserve la publication existante. Les partitions monotone/layers
partagent leur [workspace de sweeps](../modules/rgn-engine/src/navigation/ground/build/ground_builder_regions.cpp),
avec croissance selon les IDs rencontrés et refus d’allocation/encodage avant publication.
Aucun nouveau mode ni propriétaire d’exécution ; [contrats et limites](../test/benchmarks/reports/ground-compact-capacity-20261024/README.md).
L’érosion des candidats Ground utilise un seul [kernel de distance](../modules/rgn-engine/internal/rgn/navigation/ground/build/ground_builder_erosion.h),
sous contrat statique `DistanceStorage` ;le [point d’entrée adapté](../modules/rgn-engine/src/navigation/ground/build/ground_builder_erosion.cpp) choisit la plus petite
représentation sans perte depuis le rayon demandé. Le masque n’est modifié qu’après
allocation et calcul ;un refus d’allocation conserve le masque candidat,et le provider garde son admission
atomique existante. Aucun accès à l’autorité d’exécution ni algorithme dans les ports.
Pour c cellules/n spans :O(c+n),scratch n×1/2/4 octets,aucune rétention ;métrique chamfer
2/3 héritée,allocateurs/callbacks exclus de ces coûts. Les quotas/défauts restent ceux
des propriétaires publics. [Régression et limites](../test/benchmarks/reports/ground-erosion-width-20261024/README.md).
Le marquage/offset, le filtre médian et l’ancien pipeline privé de couches sans
consommateur sont supprimés. Ils ne correspondent pas à la [partition publique
`layers`](../modules/rgn-engine/src/navigation/ground/partition/layers.cpp), conservée derrière
`RegionPartitionInput`. L’outil optionnel `modules/rgn-engine/tools` et sa CI soak sont conservés ;
[preuve de retrait et limites](../test/benchmarks/reports/ground-unused-kernels-20261024/README.md).
Les offsets déterministes `getJitterX/Y` du builder Ground appartiennent au
[contrat géométrique de détail](../modules/rgn-engine/internal/rgn/navigation/ground/build/ground_builder_mesh_detail_geometry.h).
Ils calculent leurs valeurs sans état ni allocation ;le builder les emploie dans
ses seuls candidats de maillage,avant certification/publication.
Le même propriétaire porte `edgeSampleCount` : calcul ordinaire conservé,
repli de plage binary64 et capacité vérifiée avant conversion/incrément.
Le builder fournit ses capacités existantes ; helper pur O(1), sans état,
allocation ni callback, sans nouveau mode ou réglage public.
[Régression publique, revue et limites](../test/benchmarks/reports/ground-detail-sampling-20261025/README.md).
Le même contrat définit `HeightPatchView`, `heightPatchCoordinate`,
`heightSearchRadius`, `detailGridRange` et `sampleHeight` : fenêtre empruntée
synchrone, conversions représentables avant cast et refus sans sortie partielle.
Le helper conserve centre, premier anneau utile et ordre des égalités ; rayon
borné à la géométrie, O(1+R+K) pour R anneaux et K cellules visitées, O(1) mémoire,
sans allocation ni callback. Le builder conserve candidats, stockage et publication ;
aucune autorité de mouvement n'est ajoutée au contrat de valeurs.
[Qualification et limites](../test/benchmarks/reports/ground-detail-height-20261025/README.md).
[Source,équivalence et limites](../test/benchmarks/reports/ground-sampling-owner-20261024/README.md).
L’acquisition de la cohorte de routes appartient au contrat privé
[`CatalogAcquisitionDriver`](../modules/rgn-engine/internal/rgn/motion/control/reservation/catalog/acquisition.h).
Engine et Studio injectent leurs producteurs : géométrie, captures, prévisions et
propriété des candidats restent aux adaptateurs. Le noyau consomme les transitions
synchrones typées retenu/ignoré/terminé/refusé, conserve le quota logique de points
entre membres, prépare toutes les bases puis visite les alternatives par ordinal. Publication CBS et
autorité d'exécution restent séparées ; le reçu précise le catalogue fini fourni,
sans grant global de travail ni garantie sur les alternatives omises.
L'héritage des interruptions appartient à
[`inheritQueryInterruption`](../modules/rgn-engine/internal/rgn/planning/core/query_interruption.h) :
minimum des échéances absolues, rétention des signaux dans l'ordre, sans transfert
de ledger/observer ni changement de quota de travail. Les six consommateurs
Engine/Studio réutilisent ce contrat de données ; les règles de mémoire restent
dans leurs propriétaires. La concaténation préadmise des signaux de cohorte et
le contrôle propre du scheduler gardent leurs contrats distincts.
[Qualification bornée et portées](../test/benchmarks/reports/query-interruption-composition-20261022/README.md).

La sélection optionnelle d'une route appartient au [départ commun](../modules/rgn-engine/internal/rgn/motion/control/reservation/departure/search.h) : plage explicite avant
les politiques statiques de recherche, sans lecture de charge optionnelle vide
dans le filtre généré. Ordre, callbacks et crédits restent communs aux deux vues.
[Diagnostic, contrats et portée](../test/benchmarks/reports/cbs-route-range-20261022/README.md).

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
et validation de données commune. Leur ajusteur compose désormais le
[contrat privé de rollout](../test/benchmarks/reports/motion-driver-rollout-20261031/README.md) :
`motion/models/motion_driver_rollout.h`, adaptateur stateless sur pile dans
`navigation_motion_driver.cpp`. Le [port facultatif de proposition](../test/benchmarks/reports/motion-driver-proposal-20261101/README.md)
appartient au même fournisseur : calcul borné depuis sa source fermée après refus,
puis évaluation par les portes natives/additionnelles existantes. Aucun fit déjà
accepté ne le sollicite ; stateless conserve unsupported. Aucune autorité physique
ou ABI public ajouté. Le [fournisseur physique capturé](../test/benchmarks/reports/actuator-hold-witness-20261101/README.md)
compose les helpers purs `test/lab/src/physics/velocity_servo_proposal.h` et
`velocity_control_map.h` : faits d’actionnement possédés, inverse libre puis replay
réel sous les portes communes. La map et ses huit consommateurs dépendent de ce
propriétaire de calcul, sans exiger le driver pour une séquence pure. Capture+16
octets admis sous le même budget ;40/48 parcours privés par OS, huit refus
conservés. La [source intermédiaire de replay](../test/benchmarks/reports/physical-source-scope-20261101/README.md)
est possédée par `JoltPhysicsBranch::withCurrentSource` : portée non copiable,
même worker, snapshot courant dans la partie libre du buffer admis ; mêmes
contrats de replay/rollout, read-set World initial conservé. Aucun buffer ou
worker supplémentaire, aucun restore au retrait ; root et reentry refusés
pendant la portée, crédits cumulés non remboursés.90 variantes/cinq catégories
et48 parcours exacts par OS ; metadata/buffer inchangés. L’anticipation physique
compose maintenant le [propriétaire commun de prévision pilotée](../test/benchmarks/reports/driven-prefix-owner-20261101/README.md),
`motion/control/prediction/driven_preview.h`. Ses deux ports statiques préparent
le préfixe et la commande depuis la source initiale : limite du contrôleur,
retrait des mutations de prévision, travail vérifié puis publication locale du
suivi/origine. Quatre faits de sortie, pas de pose future publiée ou de World
retenu ; erreurs/refus sans retry ou remboursement. La boucle inline stateless
est supprimée, sans nouveau mode/ABI ; quatre seuls consommateurs et60 requêtes
Recast par OS exacts. Le [raccord physique](../test/benchmarks/reports/physical-driven-preview-20261101/README.md)
`test/lab/src/physics/driven_prediction.h` compose ce contrat avec le concept
`ContinuingPhysicsBranch` : une reprise initiale puis une source scoped par pas,
commande finale sur le rollout initial. Travail cumulatif, report/erreurs sans
application ; aucune allocation propre ni worker supplémentaire. Le
[contrat discret piloté](../test/benchmarks/reports/driven-discrete-preview-20261101/README.md)
partage désormais le déclencheur natif et réutilise la phase `supportBrake` du
contrôleur après refus de préfixe, via `ControllerIntentAccess::supportBrake`.
Fitting/support/reçu gardent leurs portes, mode persistant et suivi cinématique
historique inchangés. Le [déclenchement latéral](../test/benchmarks/reports/ground-preview-admission-20261101/README.md)
réutilise le contrat de marge du provider : rayon de réponse et lookahead
configurés, requête de prévision seulement, jamais certificat/admission.
46/48 parcours par OS, les42 réussites du parent conservées ; quatre seuls CTests
directs,12 variantes/cinq catégories enrichies et60 requêtes Recast par OS.
Deux refus restent ouverts.33 piles GDB du thread principal, CSV/stdout exacts ;
coût physique accru conservé, pas de gain CPU déduit. Aucun contact public généralisé. Le [noyau de sélection partagé](../test/benchmarks/reports/motion-control-search-20261031/README.md)
`motion/models/motion_driver_search.h` consomme `MotionControlEvaluator` et rend
`MotionControlSelection` : état local, faisabilité/sondage/acceptation bornés,
  [modèle couplé local](../test/benchmarks/reports/control-coupling-20261031/README.md)
  après seul échec fini, puis [sondes et modèle du domaine actif](../test/benchmarks/reports/control-poll-20261031/README.md)
  utilisant les mêmes diagonales/termes croisés/solveur. Les propositions restent
  évaluées par le contrat original. Le [stencil partagé à un ou deux axes](../test/benchmarks/reports/control-face-20261031/README.md)
  conserve l’ordre isolé et couvre ensuite les plateaux couplés sous la même
  borne de crédits. La [projection d’objectif](../test/benchmarks/reports/control-objective-20261101/README.md)
  réutilise ensuite le raffinement par métrique ; seules les évaluations réelles
  alimentent la sélection, jamais le score consultatif. Aucun monde, réglage
  ou autorité ajouté. Le driver garde validation, objectif/limites, rollout,
travail cumulatif et dernière évaluation immédiate. Le [port privé de contrainte](../modules/rgn-engine/internal/rgn/motion/models/motion_driver_target.h)
`IMotionDriverConstraint` évalue une prévision immédiate sous source fermée,
sans publication. La porte native qualifie d’abord la dynamique et conserve
sa violation/travail sur refus ; seuls les candidats ainsi admissibles interrogent
la politique supplémentaire. Coût/objectifs et évaluations physiques gardent leurs
propriétaires. Le [filtre du propriétaire de mouvement](../modules/rgn-engine/src/motion/control/navigation_driven_motion.cpp)
réutilise le même oracle/rayon que l’admission finale, avec refus typés et état
local au fit ; aucun World/callback ne sort dans le résultat. [Qualification et profils](../test/benchmarks/reports/driven-support-selection-20261031/README.md). [Cinq catégories et trois seuls consommateurs par OS](../test/benchmarks/reports/motion-driver-constraints-20261031/README.md),
anciennes sorties/CSV identiques, six revues propres. Support/publication Ground restent chez leur propriétaire ; la politique est
maintenant raccordée sans règle par scène ni nouveau mode public.
Le [garde numérique partagé](../test/benchmarks/reports/motion-search-nonfinite-20261031/README.md)
écarte les paraboles non finies avant tout appel au provider ; les sondages déjà
évalués et leur travail restent consommés. Quatre catégories42/42/42/42,
rouge/vert et quatre seuls contrats directs par OS ; sorties/CSV conservés.
Le filtre spatial est qualifié dans le seul périmètre cité ; ancien chemin
inline supprimé, stratégies, défauts et budgets conservés.
L’adaptateur de contact public et les parcours complets restent à qualifier.
Les209 lignes remplacées sont retirées ;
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
L’objectif général remaining est repris à la demande utilisateur le 23 octobre ; les extractions qualifiées restent acquises, les dettes globales restent ouvertes.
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

Les observations de continuation Studio sont capturées/restaurées/comparées par
[l'admission des acteurs](../modules/rgn-studio/src/actors/runtime/admission.cpp), avec
le noyau natif d'identité du mouvement et les champs modèle/programme/source.
[Document](../modules/rgn-studio/include/rgn_editor/scene/document.h) possède une identité
opaque, partagée par ses copies/snapshots et distincte à chaque nouveau chargement.
[Runner](../modules/rgn-studio/src/runner_continuation.cpp) épingle cette source avec
configuration, horloge, révision du monde et observations avant remplacement ;
exécution et rapport ont leurs pins séparés. Une instance vide prépare seulement
un candidat. [SceneJob](../modules/rgn-studio/src/jobs/scene_job.cpp), via `preparePinned`,
conserve une capture immuable unique et impose le reçu origine/version/read-set
indépendamment du préparateur substituable. L'import reçoit le document source,
sans ancienne surcharge scalaire. [Application](../modules/rgn-studio/src/application_jobs.cpp)
revalide origine et destination avant publication. Les requêtes étrangères sont
refusées avant cancellation/révocation ; les éditions de même source doivent
toujours avancer sa révision. [Qualification ciblée et limites](../test/benchmarks/reports/studio-document-source-20261028/README.md).
Aucune étape ne transfère une action engagée ni ne réessaie une capture périmée.

Le [parcours C++/Java](sdk_development.md) relie ces propriétaires au catalogue
consultable et composable de validation. Sa [pipeline multi-agent](sdk_development.md#pipeline-globale-de-navigation-multi-agent)
situe l'orchestration de groupe au-dessus des services individuels. Les cinq
rôles du [mandat de composition](../CODE_REVIEW.md#composition-par-cinq-contrats)
sont réalisés par les propriétaires de cette carte, sans framework parallèle ;
les limites de composition encore ouvertes restent suivies. `tools/test/development_scopes.py`
porte uniquement sélection/composition ; `development.py` garde l'exécution.
`development_inventory.py` possède le contrat Git global ou à chemins déclarés :
pathspecs littéraux partagés, inventaire sans cache et timeout ; aucun choix de
test dans ce port. [Qualification ciblée](../test/benchmarks/reports/scoped-inventory-20261027/README.md).
Son constructeur `git_read_command` partage le refus du rafraîchissement
optionnel de l’index entre inventaire et whitespace ; `numstat` garde la
comparaison réelle du contenu et les noms NUL littéraux. Aucun état Git
persistant modifié. [Preuve rouge/verte et limites](../test/benchmarks/reports/scoped-git-readonly-20261101/README.md).
Les gardes CMake composent l’inventaire de sources de `modules/rgn-engine/cmake/source_inventory.cmake`
et le contrat de résolution de `modules/rgn-engine/cmake/include_resolution.cmake`.
`validate_architecture.cmake` possède leur contexte de répertoires pendant la
configuration de ses arbres matérialisés immuables ; le point d’entrée sans
contexte conserve ses observations fraîches. Les fichiers et liens symboliques
finaux restent observés à chaque résolution, sans cache persistant de fichiers.
[Contrat, mesures et limites](../test/benchmarks/reports/cmake-include-directories-20261029/README.md).

La [transaction collective Studio](studio_stationary_cohort.md) réutilise le port
de cycle de vie `retireRestedArrivalRetarget` : détachement après publication,
audit de transfert et token RAII retenant les anciens propriétaires. Ce port
appartient à `coordination/arrival`, séparé des algorithmes et de l'exécuteur natif.

Le [rangement privé du contrôle de mouvement](../modules/rgn-engine/internal/rgn/motion/control/readme.md)
sépare réservations communes, moteur/domaines CBS, formations, trafic et
plannings. Le contrat CBS et les domaines n'importent pas le moteur ; les
réservations communes n'importent pas CBS. La garde CTest
`rgn.motion-control-packages` vérifie ces frontières et les cycles d'includes.

## Fondations et services natifs

Le [port typé des requêtes de segment](trajectory_query_status.md) complète
`TrajectoryConstraint` sans modifier son interface booléenne. Ground/Volume
gardent un noyau unique ; Studio compose la provenance de ses supports. Le
transport C/Java conserve ce résultat par requête, sans état d'erreur partagé.
Le dispatch des services fournisseurs possède son assemblage dans
`ffi/abi/native_api_provider_dispatch.cpp`, derrière `ffi/abi/provider_dispatch.h` ;
la publication/version de la table complète reste au dispatch principal.

La [continuation réservée](movement_continuation.md), sous
`motion/control/reservation`, possède les contrôleurs de routes indépendantes
déjà publiées. Elle compose la capture et le checkpoint partagés, le gate
réservé et l'intégrateur existants. Le port privé
`reservation/continuation/entry.h` permet aux adaptateurs C++/C de geler leurs
entrées directement dans le même propriétaire admis ; Java ne transporte que
les valeurs. Ni ordonnanceur ni contrat de formation ne sont ajoutés au kernel.

Le prédicat [`exactNonnegativeSum`](../modules/rgn-engine/internal/rgn/framework/math/binary64_exact_sum.h)
prouve une addition binary64 non négative sans arrondir l'intervalle autorisé.
Il refuse dépassement, résultat inexact et arithmétique non prise en charge ;
les quatre modes IEEE sont conservés, avec subnormaux graduels requis.
Son contrat est distinct du certificat dyadique CBS existant : la continuation
l'utilise pour faire correspondre exactement l'horloge et le pas physique.
Il ne fournit ni politique de cadence ni tolérance cachée.

Le propriétaire privé [`ControllerCapture`](../modules/rgn-engine/internal/rgn/motion/control/schedule/controller_capture.h)
appartient au contrôle de mouvement, sous `motion/control/schedule`. Les intentions
physiques et la préparation de contrôleurs partagent ce service. Il compose
le snapshot natif du contrôleur et les admissions existantes des identifiants
sur les ledgers local/partagé. Les remplacements sont forts et comptent les
anciens/nouveaux tableaux simultanés ; le contrôleur est détruit avant restitution
des crédits. Les entrées stables empruntent un propriétaire constant, les rollouts
leur copie mutable. Un ledger absent préserve la capture autonome non budgétée ; le
contrat `intent-controller-capture` vérifie la durée de vie et les refus.

La [préparation ordonnée](movement_preparation.md) appartient à
`motion/control/preparation`. Elle compose les politiques enregistrées et le rollout
partagé, observe les refus du vrai support et conserve un contrôleur initial plus sa
prévision. Les budgets, échéances et crédits ne sont pas réinitialisés entre essais.
Le transport C appartient à `ffi/motion`, le transport Java à
`internal/motion/schedule` ; aucun des deux ne recopie l'algorithme.

La portée privée [`ControllerProposalScope`](../modules/rgn-engine/internal/rgn/motion/control/schedule/controller_proposal_scope.h)
appartient à `motion/control/schedule`. La prévision d'intentions la compose autour
du rollout mutable pour préserver son entrée : mode de freinage restauré avant
le moniteur et les curseurs de la transaction `ControllerStepTransaction`.
Le contrôleur et sa route restent stables pendant l'emprunt. La sauvegarde et
la restauration utilisent un stockage de pile constant, sans allocation ni
copie de route ; buffers, travail et publication restent au consommateur.
Cette portée ne sélectionne aucune politique d'amélioration de paire.

Le checkpoint de valeur `ControllerTrackingState`, dans le même header que la
transaction, centralise la capture/restauration des curseurs, de la frontière privée
d'approche retenue et du moniteur. Le certificat arrondi de `movement_controller.cpp`
reçoit le même fait d'arrêt que la mise en forme : l'arrêt répare sa réponse
physique dans une grille, le suivi garde sa progression vers la cible et ses
huit combinaisons de projection. Stencil inchangé (extent4), O(L³) candidats,
O(L) pile sans allocation ; aucun droit d'arrêt instantané ou de publication
sans balayage. [Contrat et preuves](../test/benchmarks/reports/braking-response-lattice-20261027/README.md).
Le [contrat de prévision ordinaire](../modules/rgn-engine/internal/rgn/motion/control/prediction/algorithm.h)
emprunte ce contrôleur et deux ports du même noyau : suivi et freinage de support.
Une table immuable sélectionne `tracking.cpp` ou `braking_prefix.cpp`, partage
l'intégration bornée dans `prefix.h` et déclare les capacités pilotées. Le
contrôleur conserve validation et transaction ; les stratégies n'allouent ni
route ni tableau de commandes et ne retiennent aucun emprunt. Le choix public
est conservé dans les snapshots et configurations C/Java/Studio ; seul le suivi
réactif autorise le réemploi de sa queue. Voir le [contrat](movement_prediction.md).
Le [`TrackingPreviewWorkspace`](../modules/rgn-engine/internal/rgn/motion/control/schedule/tracking_preview_workspace.h)
l'utilise pour la queue d'un préfixe réactif déjà certifié. Sa durée de vie est
celle d'un seul `rolloutMotion` synchrone : contrôleur isolé, route/mode/pas
constants, support immuable, callbacks et observateurs non réentrants. Seul
l'état physique attendu bit à bit autorise le réemploi ; déplacement, refus ou
exception invalident le certificat. Deux états et un checkpoint sur pile, sans
cache par agent, copie de route ou restitution de travail. Schedules publics,
stockage compact privé et intentions physiques partagent ce rollout ; les
modèles pilotés gardent leur exécuteur. Les appels publics `update` conservent
  leur prévision complète.

L'[identité exacte des états](../modules/rgn-engine/internal/rgn/motion/constraints/movement_state_identity.h)
est commune à ce réemploi et à l'identité des prévisions de réservation : champs
binary32, zéros signés, orientation et support, sans comparaison de padding ni
fusion approximative. L'égalité de mouvement linéaire utilisée par l'admission
d'intentions conserve sa sémantique distincte ; elle ne remplace pas cette identité.

La [réserve de séparation](../modules/rgn-engine/internal/rgn/motion/constraints/separation_rounding.h)
reste dans `motion/constraints` : coefficients numériques historiques nommés,
magnitudes absolues et contrat pur O(1), partagés par évitement réciproque,
certification des prévisions et guidage. Ce n'est ni un réglage physique ni une
garantie de progression indépendante du repère ; les prévisions ajoutent leur
propre réserve d'intégration. [Diagnostic borné et limites](../test/benchmarks/reports/ground-frame-diagnosis-20261103/README.md).

La [transaction de remplacement de prévisions](../modules/rgn-engine/internal/rgn/motion/avoidance/intents/intent_forecast_replacement.h)
appartient au même sous-package. `replaceIntentForecasts` reçoit K remplacements
ordonnés empruntés dans un groupe complet ; l'appel par paire est son adaptateur
à deux entrées sur pile. Le même noyau certifie les essais entre eux et contre
chaque participant inchangé, réserve toutes les fins puis échange les payloads
sans allocation ni callback. Les observations/identités restent dans leurs slots ;
les crédits et capacités appartiennent au cache. Les politiques appelantes
gardent l'autorisation de sélectionner les acteurs : ce service n'autorise aucun
déplacement de corps garé et ne publie aucun mouvement hôte. Le reset/amorçage des essais est partagé
par `motion_intent_cache.h` et `motion_intent_forecast.cpp`, les comparaisons de
validation par `intent_admission_policy.h`. La [politique d’amélioration de paire](../modules/rgn-engine/internal/rgn/motion/avoidance/intents/stopping_pair_improvement.h)
reste dans `strategies/stopping_pair_improvement.cpp`, séparée du journal et de
l’ordre d’orchestration de `stopping_forecast.cpp`. Deux captures par témoin,
prévisions physiques communes, quotas communs ; le verdict final appartient au
propriétaire du groupe complet. Aucun nouveau mode public ni réglage.
Le prédicat `unchangedPreparation`, sous `intent_admission_policy.h`, partage
le read-set initial entre complétion différée et admission explicite. La sortie
certifiée peut corriger la préférence capturée ; les suffixes gardent leur
alignement exact. [Contrat et régressions C++/C/Java](../test/benchmarks/reports/prepared-initial-admission-20261021/README.md).

Le [certificat d’arrondi affine binaire32](../modules/rgn-engine/internal/rgn/framework/math/binary32_affine_rounding.h)
compare exactement l’erreur à la même borne des deux opérations, à partir des
valeurs primitives. Propriétaire : `framework/math`, moteur dyadique borné partagé,
aucune navigation/allocation ni mutation du mode flottant. Le service de position
cinématique garde l’identité du pas publié et appelle ce certificat seulement
sur refus de sa voie rapide ; contrôleur, prévisions et évitement réciproque le
consomment par cette interface commune. Les 150 variantes C++ et leurs consommateurs sont qualifiés dans le
[périmètre retenu](../test/benchmarks/reports/kinematic-affine-rounding-20261019/README.md), sans nouveau réglage de tolérance.
Le rejeu dédié de ces milieux via les transports C/Java reste sous ARCH-001.

Le même [propriétaire de position](../modules/rgn-engine/internal/rgn/motion/control/kinematic_position.h)
sépare le lift commun d'une préférence et la proposition Cartésienne adjacente
après filtrage : calculs purs O(1), aucune autorité. Le contrôleur partage son
prédicat de certification entre nominal et proposition, conserve le nominal au
refus et exclut freinage/facing ; la représentation ne remplace jamais les bornes
V/A/J ou le support retenu. [Contrats ciblés et limites physiques](../test/benchmarks/reports/ground-rounded-step-20261029/README.md).

L'[enveloppe de vitesse](../modules/rgn-engine/internal/rgn/motion/control/velocity_envelope.h)
est le contrat de calcul partagé du contrôleur et des stratégies d'arrivée/détour.
Elle prépare les sphères de contraintes, propose via le
[projecteur interchangeable](../modules/rgn-engine/internal/rgn/motion/constraints/velocity_projection.h),
puis exige le [certificat cinématique strict](../modules/rgn-engine/internal/rgn/motion/constraints/kinematic_velocity_bounds.h)
sur la vitesse et ses dérivées binaire32 réelles. L'inset numérique s'applique
une fois, borné par les rayons et recouvrements de paires ; O(B²) temps/O(1)
mémoire, B=3 ici. Cette borne nécessaire ne certifie pas la faisabilité jointe.
Une ancre de freinage non certifiable sélectionne un objectif de repos projeté,
sans arrêt instantané, relèvement des limites ou budget supplémentaire.
Ce calcul pur ne publie rien ; admission, source/observation et autorité
restent aux propriétaires. [Preuves ciblées et limites](../test/benchmarks/reports/velocity-lens-20261027/README.md).
Le constructeur `visitKinematicVelocityLattice` appartient au certificat partagé
`motion/constraints/kinematic_velocity_bounds.h` : tranches de sphères avec deux
coordonnées fixées, puis bornes/milieu arrondis et callback strict emprunté.
Même rayon/limites, somme du centre de jerk en double pour la proposition ;
ni intervalle vide ni épuisement ne prouve l'impossibilité. O(n²+nE) hors
callbacks, O(n) mémoire auxiliaire et aucune retenue ; E=4/n=9 conserve la borne
de 729 candidats du helper métrique remplacé, avec 108 octets de lignes.
Le prédicat physique existant reste identique, sans allocation ou publication
ajoutée. [Contrat, consommateurs et qualification ciblée](../test/benchmarks/reports/physical-lookahead-20261027/README.md).

Le même certificat possède `minimumNormJerkProposal`, proposition pure de norme
minimale de la sphère de jerk formée en double : O(1), sans allocation ni
autorité. Après échec des réparations existantes seulement, l’enveloppe
rejoue sa grille couplée autour de ce point : au plus 729 certificats purs
supplémentaires, O(E²) travail/O(E) pile, E=4 conservé. Aucune faisabilité
n’est accordée sans le prédicat strict inchangé. Le travail maximal sur refus
augmente ; aucun gain CPU global revendiqué. [Qualification ciblée et limites](../test/benchmarks/reports/jerk-rest-overlap-20261028/README.md).

La [construction segment/plan binaire32](../modules/rgn-engine/internal/rgn/framework/math/binary32_plane_intersection.h)
appartient également à `framework/math`. Son admission vérifie l'environnement
IEEE/arrondi au plus proche et les subnormaux ; l'appelant le conserve jusqu'à
l'utilisation, sans callback intermédiaire. Les intersections sont arrondies
depuis leur valeur rationnelle : filtre d'intervalles binaire64, puis moteur
dyadique borné existant en cas d'ambiguïté. Les 19 mots dérivent du domaine
binaire32 et du degré deux, sans réglage ou allocation. Le clipping Ground
consomme ce contrat valeur ; il conserve la géométrie dans son candidat privé,
sans publication, bus d'événements ni autorité de mouvement supplémentaires.
[Qualification du noyau et limites](../test/benchmarks/reports/binary32-plane-construction-20261024/README.md).

Le [prédicat de séparation temporelle](../modules/rgn-engine/internal/rgn/framework/math/timed_linear_separation.h)
compare les segments affines depuis les valeurs primitives, sans monde hôte.
Filtre d'intervalles puis calcul dyadique borné ; signe à trois valeurs, frontière
laissée au consommateur, aucune allocation ni mutation du mode flottant.
L'[encadrement binaire64](../modules/rgn-engine/internal/rgn/framework/math/detail/binary64_interval.h)
consomme le [contrat adjacent partagé](../modules/rgn-engine/internal/rgn/framework/math/normal_float_neighbor.h)
par symétrie de signe, sans helper parallèle ni réglage. Bits, flags/errno et
arrondis sont comparés à la bibliothèque hôte ; temps/stockage O(1) par appel.
[Équivalence, consommateurs et mesures ciblées](../test/benchmarks/reports/interval-neighbor-20261019/README.md).

Le [certificat de droite projetée](../modules/rgn-engine/internal/rgn/framework/math/projected_line_separation.h)
compose ces intervalles dans `framework/math` : primitives binary64 et rayon complet,
preuve de séparation stricte ou résultat inconnu, sans allocation ni monde hôte.
Le contrat de corde `StationarySpherePair` l'emploie après les trois axes larges ;
proposant stationnaire natif, fitting et support retenu Studio partagent ce service.
Le toucher, le prédicat précis, les crédits et la publication restent aux propriétaires.
O(1) par paire, parcours O(C×B) inchangé ; aucune nouvelle politique sélectionnable,
configuration ou ABI. [Preuves et limites](../test/benchmarks/reports/stationary-projected-bound-20261020/README.md).

Le contrat de valeur `LinearRadiusSum` conserve les deux rayons primitifs ;
les réservations, l'index/paires CBS et le MAPF utilisent ce prédicat, la corde
stationnaire garde sa politique de toucher autorisé. Le cache conserve son
layout et une identité exacte ; rejets larges et propositions de témoins ont
une autorité distincte. [Intégration, cinq catégories et limites](../test/benchmarks/reports/continuous-contacts-20261018/README.md).
Les autres consommateurs physiques, notamment la validation des formations,
restent à auditer.

Le port [`SerialCohortPreparation`](../modules/rgn-engine/internal/rgn/planning/coordination/serial_cohort.h)
sépare préparation conditionnée par un préfixe, certification du groupe et publication.
Son [noyau](../modules/rgn-engine/src/planning/coordination/serial_cohort.cpp) partage permutations
bornées, contrôles capturés, retrait des candidats et résultat sans préfixe partiel.
L'ordre concerne la préparation, sans imposer une exécution sérielle. Le domaine
reste responsable des chemins, occupations, crédits cumulés et certificats ; la
réutilisation exige une faisabilité stable sous le même préfixe et la même source.
L'[adaptateur de réservations](../modules/rgn-engine/src/planning/coordination/reservation_batch_scheduler.cpp)
désactive cette réutilisation pour conserver ses reconstructions, rappels et
capacités historiques. N membres, K ordres et F signaux : O(K×N×(1+F)) de travail
d'orchestration, O(N+F) de stockage temporaire ; callbacks, géométrie, allocations
et réclamation ont leurs coûts distincts. Aucun arbre conservé, nouveau défaut ou
nouvelle identité ABI ; ce port ne fournit pas encore les candidats spatiaux Ground.

Le
[diagnostic de représentation](../test/benchmarks/reports/forecast-representation-20261018/README.md)
conserve un contre-exemple de suppression avant délai. Le contrat privé
[`ReservationPointReadView`](../modules/rgn-engine/internal/rgn/planning/coordination/points/read_view.h)
rend chaque point logique par valeur ; l'index de trajectoire n'expose plus de
pointeur contigu. Le propriétaire garde la source immuable et vivante ; la vue
emprunte un `span` brut ou compact, sans allocation, callback ou calcul
flottant. Lectures et construction O(1), stockage de vue O(1) ; captures CBS,
charges, délais et maintien terminal conservés. Le témoin d'emprunt opaque sert
aux tests de durée de vie, jamais d'identité géométrique ou de cache.
[Qualification ciblée et limites](../test/benchmarks/reports/logical-point-read-20261018/README.md).
Le record privé [`PackedReservationPoint`](../modules/rgn-engine/internal/rgn/planning/coordination/points/packed_point.h)
retient les cinq mots des primitives, sans calcul flottant ni suppression
d'échantillons. Ce format mémoire de 20 octets n'est pas un encodage portable.
Le propriétaire [`MotionForecast`](../modules/rgn-engine/internal/rgn/motion/control/reservation/forecast.h)
remplit son buffer compact avec le même intégrateur que le résultat public brut.
Les [vues de prévisions](../modules/rgn-engine/internal/rgn/motion/control/reservation/forecast_view.h)
empruntent les métadonnées et les points sous le même contrat de lecture ; les
tableaux propriétaires restent stables jusqu'à la publication. Les catalogues
Engine et Studio composent ces propriétaires pour les contrôleurs ordinaires ;
modèles pilotés et actions gardent leurs résultats bruts existants sans copie
supplémentaire. Leur admission préalable reste partielle sous PUB-001.

Le décorateur PMR [`AdmissionPeakMemoryResource`](../modules/rgn-engine/internal/rgn/framework/memory/admission_peak_memory_resource.h)
observe le ledger après allocation réussie et avant retour au conteneur ;
l'ancienne et la nouvelle capacité sont encore retenues. La ressource amont
assure l'admission locale/partagée et reste propriétaire de la libération.
Ce décorateur O(1) n'ajoute ni allocation ni récupération et ne modifie pas
le layout de la ressource générique. Le propriétaire et ses vues gardent leur
ressource vivante jusqu'à destruction. Croissance du buffer O(N) en temps et
stockage ancien/nouveau, ajout amorti O(1), lecture O(1) ; coûts de l'allocateur
distincts. La composition ordinaire passe31contrats finaux et FFM/publication
par plateforme, replays et comparatifs ; aucune clôture globale mémoire ou CPU.
[Contrats, mesures et limites](../test/benchmarks/reports/owned-forecast-points-20261018/README.md).
Le prototype par séries reste refusé en timing.


Le contrat public [`MovementController`](../modules/rgn-engine/include/rgn/motion/control/movement_controller.h)
sépare son [cycle de vie](../modules/rgn-engine/src/motion/control/movement_lifecycle.cpp)
(construction, installation/remplacement des routes, maintenance et remise à zéro)
des validations et du [calcul des commandes](../modules/rgn-engine/src/motion/control/movement_controller.cpp).
Les méthodes conservent leur corps et leur ownership ; aucune stratégie ni
allocation supplémentaire n'est introduite par cette extraction. Les fonctions
chaudes de validation restent dans l'unité de calcul. Le garde de taille CMake
reste inchangé ; cette séparation ne qualifie pas les détours géométriques.

La [prévision de suivi](../modules/rgn-engine/src/motion/control/movement_prediction.cpp)
compose la transaction de curseurs/progrès et le même pas physique du contrôleur.
Le nombre de pas spéculatifs reste borné par la configuration publique ; les
requêtes hôtes conservent leurs coûts et leurs débits. Le [visiteur de grille
flottante](../modules/rgn-engine/internal/rgn/motion/constraints/float_lattice.h), dans
`motion/constraints`, partage l'énumération numérique entre ce noyau et la
projection des vitesses d'évitement. Ses deux lignes locales de coordonnées ne
sont pas un cache de route ni une rétention par agent. Le contrat isolé
`rgn.float-lattice` vérifie l'ordre, les bits, les sorties anticipées et les
exceptions ; il ne certifie pas une progression générale ou la physique hôte.


Le [calcul de stockage des identifiants du contrôleur](../modules/rgn-engine/internal/rgn/motion/agent/controller_identifier_storage.h)
appartient au profil d’agent ; prévision/rollout et Studio partagent le même
compteur d’IDs, sans dépendance vers un consommateur. [Ownership qualifié](../test/benchmarks/reports/controller-identifiers-package-20261018/README.md).

Le [kernel retenu incrémental](../modules/rgn-engine/internal/rgn/planning/incremental/route_state_kernel.h)
porte l’état/file sérialisés communs de LPA*/D* Lite derrière le contrat statique
`RouteGraphView` : identité stable, coûts, heuristique et adjacences ordonnées.
L’[adaptateur de snapshot matérialisé](../modules/rgn-engine/internal/rgn/planning/incremental/route_state.h)
conserve la topologie immuable partageable ; aucun algorithme n’est recopié dans
une représentation de graphe. L’orchestrateur conserve préparation, publication
et choix de stratégie ; primitives inline, mêmes ledgers, aucun service global. Le port privé
[`RouteExecution`](../modules/rgn-engine/internal/rgn/planning/incremental/route_execution.h)
emprunte les contrôles déjà publics du provider pour préparer/réparer/publier,
sans les retenir dans l’état ; façade directe sans contrôle conservée. Rounds
CPU complets, safe points GPU et refus sans préfixe sous le même contrat.
[Qualification et limites](../test/benchmarks/reports/incremental-cooperative-20261018/README.md). [Extraction qualifiée](../test/benchmarks/reports/incremental-state-kernel-20261018/README.md). [Port de graphe et limites](../test/benchmarks/reports/incremental-graph-port-20261020/README.md).

Le [noyau de propositions finies de points de passage](../modules/rgn-engine/internal/rgn/planning/core/query_waypoint_route.h)
compose les sous-requêtes du provider direct et de la matérialisation Ground
retenue. Cette dernière emprunte des portions du corridor dirigé capturé,
sans nouveau solveur ou budget d'expansion. Le domaine conserve projection,
coûts, géométrie et filtre ; le noyau commun admet la composition et applique
les limites/contrôles. Le propriétaire revalide sa génération avant retour.
[Régression et limites](../test/benchmarks/reports/retained-waypoint-refinement-20261022/README.md).

Le contrat public de [guidage Ground stationnaire](../modules/rgn-engine/include/rgn/motion/control/navigation_stationary_ground.h)
compose observations immuables, contrainte de terrain, géométrie native et routeur
retenu ; aucune autorité de mouvement ou publication de contrôleurs. Son graphe
fini de candidats n'est pas une preuve de complétude. Le ledger capturé admet les
buffers dynamiques ; contrôles, quotas et résultats sans préfixe restent explicites.
Le [contrat privé d’exécution](../modules/rgn-engine/internal/rgn/motion/control/guidance/execution_contract.h)
valide capacités et partage du ledger avant staging C et géométrie native.
`RouteExecution::writeNodes` partage la reconstruction de la façade et utilise
le scratch déjà admis du propriétaire. Le certificat scalaire de bornes est dans
[`linear_separation.h`](../modules/rgn-engine/internal/rgn/planning/coordination/linear_separation.h),
également consommé par les enveloppes d'intentions physiques. Aucun moteur de
recherche ou oracle de séparation recopié ; l'intégration produit reste distincte.
[Périmètre et limites](../test/benchmarks/reports/ground-guidance-kernel-20261018/README.md).
La composition de visibilité possède une table immuable et le
[contrat statique de préparation/sortie](../modules/rgn-engine/internal/rgn/motion/control/guidance/stationary_preparation.h).
Les politiques [matérialisée](../modules/rgn-engine/internal/rgn/motion/control/guidance/materialized_visibility.h)
et [différée](../modules/rgn-engine/internal/rgn/motion/control/guidance/deferred_visibility.h)
ont chacune leur source privée ; admission/publication, géométrie et graines sont
communes. La [vue différée](../modules/rgn-engine/internal/rgn/motion/control/guidance/deferred_visibility_graph.h)
et son [certificat/réparation](../modules/rgn-engine/internal/rgn/motion/control/guidance/deferred_visibility_search.h)
utilisent le noyau `RouteGraphView` existant, sans recherche copiée. Choix explicite
C++/C/Java/Studio ; défaut matérialisé conservé, aucun fallback batch/GPU.
[Qualification ciblée et limites](../test/benchmarks/reports/ground-deferred-visibility-20261020/README.md).
Les patterns de seeds sont enregistrés sous le contrat privé
[`StationarySeedSink`](../modules/rgn-engine/internal/rgn/motion/control/guidance/stationary_seeds.h) :
coins puis, seulement sur `noPath`, médianes/sorties entre paires proches.
Si un de ces graphes isole une extrémité, `stationary_endpoints.cpp` propose
les contacts et sorties de tangentes proches ; seules les arêtes touchant un
nouveau sommet sont alors certifiées, sans refaire les anciennes paires.
La table native associe chaque famille à sa phase et sa cardinalité.
Les implémentations `stationary_corners.cpp`, `stationary_gaps.cpp` et
`stationary_endpoints.cpp` proposent ;
le collecteur commun certifie/admet, le routeur commun cherche. Le registre porte
les cardinalités structurelles utilisées par C++/C/Java ; aucune formule du
catalogue n’est recopiée dans les consommateurs. Quotas de paires/expansions
cumulatifs, mémoire séquentielle et publication atomique restent au propriétaire.
La marge de proposition des coins et tangentes appartient au contrat privé
[`stationary_seed_geometry.h`](../modules/rgn-engine/internal/rgn/motion/control/guidance/stationary_seed_geometry.h) ;
elle ne remplace jamais le certificat de chaque point et corde. Ces familles
finies ne constituent pas un graphe complet de tangentes et d'arcs circulaires.


Le certificat de chord stationnaire, ses réserves d'intégration float et son
filtre large sont partagés dans
[`stationary_sphere_chord.h`](../modules/rgn-engine/internal/rgn/motion/constraints/stationary_sphere_chord.h).
Le proposant natif et le support de trajectoire Studio utilisent cette même règle,
sans dépendance de Motion vers Studio. Le filtre conserve la séparation étroite
native et ses garanties ; il ne certifie pas les pairs mobiles.

La sortie admise pour les consommateurs de plans est
[`OwnedStationaryGroundPath`](../modules/rgn-engine/internal/rgn/motion/control/guidance/owned_stationary_path.h).
Elle partage le même noyau et les mêmes gardes que la sortie publique vers un span.
Le port statique de sortie sépare préparation privée et publication sans callback ;
le graphe/recherche est libéré avant l'admission des P points réels. Studio ne
dimensionne plus un buffer d'après le nombre de seeds du graphe et ne recopie plus
une sortie Vec3 intermédiaire. Le lease de source reste présent jusqu'à son adoption
par MotionPlan ; budgets de propriétaire et coûts de destruction restent distincts
d'un plafond RSS. Ce helper interne n'ajoute aucun mode public ni ABI.

Le [layout de route](../modules/rgn-engine/internal/rgn/motion/trajectory/motion_route_layout.h)
partage la règle pure d'ordre des plages Ground avec MotionPlan. Deux indices
adjacents exposent une corde ; ils ne prouvent aucune connexion. Le certificat
`GroundTrajectoryConstraint` vérifie cette corde contre l'union sélectionnée,
y compris en mode linéaire. Une union refusée ne publie pas deux feuilles omettant
le connecteur. Points, snapshots, gabarits baked et quotas restent conservés.
Le certificat valide chaque vue avant déduplication et conserve son incidence
locale ; il partage uniquement les connexions prouvées par arête 3D opposée
ou recouvrement coplanaire. La propriété des arêtes reste attachée aux vues retenues.
Les distances XY de frontière appartiennent au helper privé pur
[`ground_surface_distance.h`](../modules/rgn-engine/src/motion/trajectory/ground_surface_distance.h) ;
le certificat conserve seul ses vues, incidence, clipping et décisions de support.
Une face couvrant toute la corde termine la preuve centrale sans préparer le BFS ;
les vérifications de rayon/frontière restent communes et obligatoires.
[Audit, complexités et mesures](../test/benchmarks/reports/ground-view-incidence-20261026/README.md).
Une courbe refusée peut conserver la feuille complète et sa contrainte valide,
avec statut `fittingFailed` explicite et certification ordinaire des pas.
Le propriétaire `MovementController::permitsPrediction` applique la stratégie
configurée aux courbes et plans discrets munis de support retenu. Une prévision
discrète refusée ne peut pas être rejouée comme une anticipation de courbe ;
les checkpoints et le freinage certifié restent les propriétaires existants.
[Qualification ciblée et limites](../test/benchmarks/reports/ground-discrete-prediction-20261026/README.md).
Le propriétaire NavigationPathFollower reconnaît la progression observée sur le
rayon sortant avec tolérance/fenêtre publiques, sans traverser un changement
d'espace entrant ou sortant ni remplacer le certificat de support.
[Qualification de progression et limites](../test/benchmarks/reports/ground-linear-progress-20261026/README.md).
Sa préparation commune refuse les discontinuités et portails non découpés avant
mutation ; `MovementController::setPath` et le port C partagent cette admission.
Les propriétaires de composition/exécution gardent seuls les actions et transferts.
Le kernel partagé `trajectory_projection.h` conserve la première branche
strictement ordonnée et distingue observation physique et target virtuel.
Les six anciennes arrivées prématurées sont corrigées dans le
[suivi ordonné](../test/benchmarks/reports/ordered-trajectory-window-20261027/README.md).
Le calcul pur [`PrefixCapture`](../modules/rgn-engine/internal/rgn/motion/trajectory/prefix_capture.h)
certifie ensuite un préfixe bloquant complet dans la tolérance de waypoint ;
son [implémentation](../modules/rgn-engine/src/motion/trajectory/curve_prefix_capture.cpp) compose
les intervalles numériques partagés, sans état ni autorité de publication.
Le [localisateur d'arc](../modules/rgn-engine/internal/rgn/motion/trajectory/arc_location.h)
partage exactement les mêmes ties et paramètres entre sampling et certificat.
`TrajectoryTrackingProducer` reste le producteur géométrique ; la transaction
existante possède admission/rollback et le contrôleur possède l'exécution.
[Contrats et limites](../test/benchmarks/reports/curve-prefix-capture-20261027/README.md).

Le port privé [`MotionPlanSupportAccess`](../modules/rgn-engine/internal/rgn/motion/trajectory/motion_plan_support.h)
retient le propriétaire réel de la contrainte déjà présente dans un plan ; les
wrappers à un segment suivent la même sémantique que `constraint()`. Il ne crée
pas de certificat global pour les composites. Le propriétaire d'arrivées Studio
conserve séparément l'alias source pour son read-set transitoire, puis construit
le remplacement avec le support indépendant ; la courbe et le plan antérieurs
peuvent ainsi être libérés après le commit collectif. Aucune dépendance d'une
contrainte fournie par l'hôte n'est supprimée implicitement.
[Ownership et limites](../test/benchmarks/reports/plan-support-ownership-20261018/README.md).
Les observations physiques et les deux adaptateurs de formations utilisent aussi ce
port ;les façades MotionPlan seulement propriétaires d’oracle sont retirées.
Le compositeur Editor [makeGroundBodySupport](../modules/rgn-studio/include/rgn_editor/ground_motion.h)
sépare cet ownership de la correction/fitting des routes. Son interface conserve
les stamps,le score de place et la capacité concurrente des oracles injectés.
[Consommateurs et limites](../test/benchmarks/reports/support-consumers-20261018/README.md).

Le [contrat de budget CBS](../modules/rgn-engine/internal/rgn/motion/control/cbs/budget/contract.h)
sépare les politiques fixe et temps/mémoire de leur composition immuable.
L'admission d'exécution et les caches consomment ce port ; les ledgers PMR
existants restent propriétaires des limites en octets. La capacité de cache
automatique vient de la cardinalité du domaine et reste plafonnée en mémoire.
Le [convertisseur d'échéance relative](../modules/rgn-engine/include/rgn/framework/execution/relative_deadline.h)
est un calcul pur partagé entre cette politique et le transport C d'exécution :
origine fournie, durée positive représentable, pas d'allocation ni lecture
d'horloge. L'addition entière vérifie le débordement, y compris lorsque
`long double` a la précision binary64. L'échéance est coopérative ; le nouveau
délai couvre capture/recherche/sortie après préparation des routes.

Le noyau de recherche Volume réutilise `GridNeighbourSupport` dans
[`search_context.h`](../modules/rgn-engine/internal/rgn/planning/search/search_context.h).
Le producteur [`grid_search_runner.h`](../modules/rgn-engine/internal/rgn/planning/search/grid_search_runner.h)
compose un certificat géométrique de quatre octets à partir des voisins de la même
expansion, du même rayon et de la même connectivité. Les callbacks restent évalués
dans leur ordre ; les contrôles de révision restent chez la publication de la recherche.
Aucune conservation entre expansions ni sélection par terrain. La capture retenue
continue d’utiliser le contrôle direct sans certificat.
[Contrats et mesures](../test/benchmarks/reports/cbs-volume-support-20261010/README.md).

Le [contrat `OrderedBinary64UpperBound`](../modules/rgn-engine/internal/rgn/framework/ordering/upper_bound_contract.h)
porte une recherche ordonnée binary64 synchrone, sans allocation ni callback retenu.
La [composition statique](../modules/rgn-engine/internal/rgn/framework/ordering/upper_bound.h)
sélectionne l'[estimation vérifiée avec repli binaire](../modules/rgn-engine/internal/rgn/framework/ordering/guarded_interpolation_upper_bound.h).
Chaque lecture est admise avant consultation. Les petites plages gardent leur
recherche binaire ; un premier élément déjà exclu conserve son encadrement.
Le curseur de contact et l'indice de trajectoire fournissent leurs comparaisons
exactes sur horloges brute/décalée. Ni géométrie ni navigation dans ce service,
aucun état partagé ou mode public supplémentaire.
[Contrats, variantes et limites](../test/benchmarks/reports/cbs-time-upper-bound-20261011/README.md).

La propagation des départs CBS utilise
[`ReservationDifferenceDeparturePropagation`](../modules/rgn-engine/internal/rgn/motion/control/cbs/difference_bounds/bounds_contract.h)
et son [implémentation sur matrice fermée](../modules/rgn-engine/internal/rgn/motion/control/cbs/difference_bounds/closed_departure_propagation.h).
Callbacks empruntés, minimum unaire monotone, arêtes facturées ; le parcours
complet reste le repli au-delà de64. Après insertion d’une contrainte, le
[contrat renforcé](../modules/rgn-engine/internal/rgn/motion/control/cbs/difference_bounds/seeded_contract.h)
sépare la [propagation depuis la nouvelle demande](../modules/rgn-engine/internal/rgn/motion/control/cbs/difference_bounds/seeded_propagation.h).
La [fermeture sous contrat](../modules/rgn-engine/internal/rgn/motion/control/cbs/difference_bounds/edge_closure_contract.h)
admet le [parcours dense](../modules/rgn-engine/internal/rgn/motion/control/cbs/difference_bounds/dense_edge_closure.h)
et les [cellules affectées](../modules/rgn-engine/internal/rgn/motion/control/cbs/difference_bounds/affected_edge_closure.h),
injectées par le domaine relatif. Parent fermé/admis et départs satisfaits,
vue enfant transitoire ; listes locales sans allocation, aucun callback échappé,
clé canonique ou résultat publié muté. `ReservationDelayBands` consomme les
contrats et garde l’admission commune, sans recopier les kernels.
[Cinq catégories et limites](../test/benchmarks/reports/cbs-incremental-constraint-20261010/README.md).

Le port `CbsPairConflictOracle` du [contrat CBS](../modules/rgn-engine/internal/rgn/motion/control/cbs/search/contract.h)
certifie une paire ;son service peut aussi alimenter les caches de la
[composition relative](../modules/rgn-engine/internal/rgn/motion/control/cbs/domain_composition.h).
La géométrie et l’enrichissement restent chez ce propriétaire, avec les charges
partagées. Une consultation sans effet sur le rang n’est pas une lecture
inutile :le [garde des ressources](../test/benchmarks/reports/cbs-dominated-selection-rejected-20261009/README.md)
conserve28 contre-exemples. Leurs [effets sont attribués](../test/benchmarks/reports/cbs-cache-effects-20261009/README.md) :
consultations déplacées vers les bornes, misses remplaçant les hits, mêmes
partitions. Une séparation inspection/résolution reste à vérifier sous
ARCH-001 ; aucun nouveau port public ajouté. L’enrichissement positif
compose `ReservationContactBand` dans les services communs de coordination.
Le [contrat sonde/factory](../modules/rgn-engine/internal/rgn/planning/coordination/contact_bands/probe_contract.h)
sépare le [parcours positif](../modules/rgn-engine/internal/rgn/planning/coordination/contact_bands/positive_scan.h),
le [curseur](../modules/rgn-engine/internal/rgn/planning/coordination/contact_bands/cursor.h),
la [sonde fixe](../modules/rgn-engine/internal/rgn/planning/coordination/contact_bands/fixed_probe.h)
et le [suivi de contact](../modules/rgn-engine/internal/rgn/planning/coordination/contact_bands/following_probe.h).
Le suivi consomme la sonde fixe ; ses prédictions sélectionnent des feuilles réelles,
chaque bit positif passe par l’oracle canonique chargé. Admission locale pure,
absence sans preuve de clearance, callbacks/vues empruntés synchrones et état local
copiable ; aucune allocation ou nouvelle identité ABI. Le renderer reconnaît ce
souspackage et conserve les noms historiques pour ses anciennes données.
[Cinq catégories, ressources et limites](../test/benchmarks/reports/cbs-contact-following-20261010/README.md).

La sélection de travail entre deux bornes CBS utilise
[`CbsMatchingPassWorkEligibility`](../modules/rgn-engine/internal/rgn/motion/control/cbs/pair_matching/work_eligibility_contract.h)
et le port optionnel de [matching](../modules/rgn-engine/internal/rgn/motion/control/cbs/pair_matching/matching_contract.h).
Le domaine compose une politique valeur ;
[`CbsSnapshotPhysicalPairWork`](../modules/rgn-engine/internal/rgn/motion/control/cbs/pair_matching/snapshot_physical_pair_work.h)
possède ses identités route/départ et bits clairs pour un prepare, sans heap,
callbacks ou nœuds retenus. Une normalisation recrée la politique ; chaque
paire reste précédée de l'admission commune. Positifs et étendues non représentables
utilisent la politique physique. Ce port ne certifie pas la faisabilité.
[Substitutions, ressources et vrais profils](../test/benchmarks/reports/cbs-pass-clear-reuse-20261013/README.md).

Le [transport CBS Java](../modules/rgn-java/src/main/java/fr/vriege/rgn/internal/coordination/cbs/NativeCbsQuery.java)
porte le codec ABI et l’emprunt synchrone du ledger. La carte de packages déclare
ses quatre dépendances et ses six packages consommateurs ; les imports inverses
restent refusés. [Garde corrigé](../test/benchmarks/reports/java-cbs-transport-20261009/README.md).

Les alternatives CBS d'Engine et Studio utilisent le contrat privé
[`reservation_route_occupancy.h`](../modules/rgn-engine/internal/rgn/engine/session/reservation_route_occupancy.h).
Sa politique immutable `NavigationQueryPolicy` ajoute un coût aux régions de
départ/but des autres corps ; elle ne remplace pas la certification temporelle.
Le noyau [`spatial_pressure.h`](../modules/rgn-engine/internal/rgn/planning/coordination/spatial_pressure.h)
calcule l'intégrale de pression partagée avec la congestion. Les captures sont
facturées aux budgets de préparation et partagés ; les repères mobiles ne
reçoivent pas de pression exprimée dans le monde fixe.
Son workspace `SpatialPressureSegment` reste local à un appel de politique :
rejet conservateur du coût nul, oracle scalaire en repli, distance paresseuse
réutilisée. Aucun certificat de collision, buffer retenu, callback ou réglage
supplémentaire ; ordre des additions conservé.
[Boucles, contrat et limites](../test/benchmarks/reports/spatial-pressure-loops-20261012/README.md).

La [calibration CBS du 12 octobre](../test/benchmarks/reports/cbs-budget-calibration-20261012/README.md)
sépare la préparation du monde, le catalogue et le scheduler. Le coût dominant
mesuré appartient au service partagé [VolumeClearanceField](../modules/rgn-engine/internal/rgn/world/clearance/volume_clearance_field.h),
implémenté dans [world/clearance](../modules/rgn-engine/src/world/clearance/volume_clearance_field.cpp)
sur la vue empruntée [VolumeOccupancyView](../modules/rgn-engine/internal/rgn/world/occupancy/volume_occupancy_view.h).
Le [kernel partagé](../modules/rgn-engine/internal/rgn/world/clearance/voxel_obstacle_distance.h)
dépend du concept ReadonlyVoxelOccupancy : vue stable synchrone, empruntée,
lecture de cellules et masque exact des huit x d'une rangée de page alignée.
Les stockages [PagedVoxelSet](../modules/rgn-engine/internal/rgn/world/spatial/paged_voxel_set.h)
et [PagedVoxelCounter](../modules/rgn-engine/internal/rgn/world/spatial/paged_voxel_counter.h)
portent cette lecture ; la vue réunit leurs bits sous le même snapshot, sans
retenir de pointeur de page. Le kernel visite uniquement les bits occupés, dans
l'ordre x initial, avec bornes de rangées et arithmétique arrondie identiques.
La projection de rangée appartient à `gridVoxelRowClosestPoint`, dans le même
kernel de géométrie de grille ; le dot binary32 est la primitive existante.
Le seuil [`RoundedDistanceThreshold`](../modules/rgn-engine/internal/rgn/navigation/foundation/distance.h)
porte son contrat numérique et son carré binary64 exact, local à une requête,
renouvelé après réduction, sans allocations/rétention.
[Kernel qualifié](../test/benchmarks/reports/clearance-inline-row-kernel-20261013/README.md) :
Volume10/CBS-Recast24/mouvement-Studio12, FFM et contrôle natif huit triplets ;
−19,0% sur le mixte observé, aucun gain de travail abstrait CBS revendiqué.
Caches/propagation/verrouillage restent conservés
dans le field. [Qualification par pages](../test/benchmarks/reports/volume-clearance-pages-20261012/README.md) : cinq catégories, rouge/vert, trois builds et replays conservés ; −21.1% sur le grand mixte contrôlé. Aucun mode CBS ni stockage ajouté ; les huit grands exacts restent des limites documentées hors du périmètre de clôture accepté.

Le [sampler](../modules/rgn-engine/src/motion/trajectory/navigation_trajectory_sampling.cpp)
lit un segment immuable durant chaque appel ; sa dérivée brute locale sert à
la vitesse/courbure, tandis que le repli et la normalisation restent sur la
tangente. Noyau polynômial partagé, aucune rétention/allocation ou sélection
de mode ajoutée. [Sampling qualifié](../test/benchmarks/reports/trajectory-derivative-reuse-20261013/README.md) :
cinq catégories, mouvement-Studio12/CBS-Recast24/FFM et comparatif huit triplets ;
−1,8% sur cette préparation mixte, sans extrapolation au solveur.

Le [certificat d'intervalle de courbe](../modules/rgn-engine/internal/rgn/motion/trajectory/curve_certificate.h)
emprunte réglages, oracle typé et scratch du fitter ; un même noyau de majorant
Bezier/balayage sert aux réparations historiques et aux passages finaux plus fins.
Le [sélecteur de candidats](../modules/rgn-engine/internal/rgn/motion/trajectory/uncertified_curve_candidate.h)
emprunte les deux buffers privés stables et disjoints du fitter : original puis
dernier réparé, après conservation des incumbents. Échanges O(N), stockage ajouté
O(1), sans allocation/admission ni modification du Path source. Facteurs et
métadonnées restent possédés par l'appelant ; aucune vue ne survit au fitting.
Gardes de source, crédits et publication restent dans `NavigationTrajectory`.
Seul un refus géométrique autorise la subdivision et le candidat suivant ;
aucun midpoint seul ne certifie une courbe. Pas de famille sélectionnable,
défaut ou nouvelle surface C/Java ; leurs consommateurs partagent le noyau.
[Qualification et limites](../test/benchmarks/reports/curve-repaired-certificate-20261020/README.md) :
72 variantes réparées supplémentaires, 72 originales et 72 incumbents conservés,
76+6 contrats par OS, FFM/publication et 12 grands replays sans perte ; aucune
réparation collective. Le propriétaire privé
[`FittingAttempt`](../modules/rgn-engine/internal/rgn/motion/trajectory/fitting/attempt.h)
conserve l’incumbent, les pins et les étapes ordonnées ; le
[kernel partagé](../modules/rgn-engine/internal/rgn/motion/trajectory/fitting/pipeline.h)
porte validation, objectif, passage certifié, sélection et réparation pure.
Les buffers restent locaux dans leur ordre de destruction original ; les vues
restent synchrones. Les ports SmoothingStrategy/TrajectoryConstraint ne changent pas.
Ce même propriétaire compacte les positions consécutives exactement égales de la
proposition privée après le callback et avant tangentes/certification ; source,
métadonnées, compte du callback et quotas bruts conservés. Aucun epsilon de soudure
ni retrait de visite non adjacente ; une proposition stationnaire refuse.
[Qualification des knots et limites](../test/benchmarks/reports/trajectory-knot-continuity-20261026/README.md).
Le sampler partagé complet/position conserve tout intervalle d’arc positif ; il
normalise les dérivées non nulles, avec hypot double hors de la plage ordinaire
de norme carrée. Calcul pur O(1), localisation O(log A), aucune allocation ni
nouvelle autorité. [Spans positifs et limites](../test/benchmarks/reports/trajectory-small-span-20261027/README.md).
[Fitting qualifié et limites](../test/benchmarks/reports/trajectory-fitting-owners-20261022/README.md).

Le follower consomme les réglages typés de son propriétaire ; ses défauts
proviennent des groupes runtime.controller/runtime.agent du schéma généré.
La fabrique Java d’arrivée utilise ce même défaut ; les conversions C/Java
et le contrôleur conservent les choix explicites. [Défauts du follower sous contrat](../test/benchmarks/reports/follower-config-source-20261012/README.md).

La proposition terminale optionnelle de
[`avoidance/intents/stopping_arrival.h`](../modules/rgn-engine/internal/rgn/motion/avoidance/intents/stopping_arrival.h)
emprunte le contrôleur et ses réglages via `ControllerIntentAccess` ; son
[implémentation](../modules/rgn-engine/src/motion/avoidance/intents/strategies/stopping_arrival.cpp)
réutilise, pour les buts distincts, la loi native pure
[`following/arrival_speed.h`](../modules/rgn-engine/internal/rgn/motion/following/arrival_speed.h).
La proximité des régions est un critère d'éligibilité ; préfixes, enveloppe
cinématique et certificat collectif jusqu'au repos restent dans leurs services
communs. Aucun état, quota ou dispatch n'est ajouté aux consommateurs.
[Qualification et limites](../test/benchmarks/reports/ground-nearby-arrivals-20261017/README.md).

Les propositions de routes réservées partagent le port
[`ReservationRouteCandidateContext` / `ReservationRouteCandidateResult`](../modules/rgn-engine/internal/rgn/engine/session/reservation_route_candidates.h).
La table immuable choisit exclusions spatiales ou sous-régions d’arrivée ; les
requêtes, prévisions physiques, budgets et publications restent dans leurs
services communs. Engine et Studio consomment le même port ; C/Java transmettent
la sélection. [Capacités et ownership](arrival_subregions.md).

Le calcul géométrique est possédé par
[`planning/coordination/arrival`](../modules/rgn-engine/internal/rgn/planning/coordination/arrival/arrival_layout.h) :
observations empruntées, résultat de sous-région et port statique `ArrivalLayoutStrategy`.
[`grid_arrival_layout.cpp`](../modules/rgn-engine/src/planning/coordination/arrival/grid_arrival_layout.cpp)
contient l'unique grille ; la contenance fermée appartient au contrat de valeur.
L'adaptateur Engine garde les capacités Ground/repère fixe et la traduction vers
les requêtes réservées. Le kernel ne dépend ni d'Engine, ni de CBS, ni de Studio ;
il n'alloue pas et ne certifie pas le terrain ou l'arrivée. Le
[service géométrique public](../modules/rgn-engine/include/rgn/planning/coordination/navigation_arrival_layout.h)
accepte une vue de lecture synchrone immuable, sélectionne la stratégie par
table et expose les mêmes refus C++/C/Java en ABI1.127. Le transport C emprunte
des records à stride explicite via `ffi/framework/transport/strided_structure_array.h` ;
il vérifie alignement et arithmétique sans copier le tableau. L'adaptateur
[réactif Studio](reactive_arrival_placement.md) prépare les routes dans une
transaction propriétaire : snapshot immuable, requêtes injectées sous contrat
statique, staging via `SharedBudgetVector` et publication sans exception.
Les records privés ne retiennent que le payload publié ; les requêtes utilisent
chacune un `ActorState` temporaire, sans recopier les historiques d'exécution.
Les buts publics restent distincts des sous-régions d'exécution. Cette
orchestration réactive complète par les hôtes C/Java reste non qualifiée.
Le [snapshot d'acteur](../modules/rgn-studio/include/rgn_editor/actors/runtime/actor_state.h)
termine son observation seulement après construction de l'exécuteur : les samples
bruts de corridor devenus redondants sont libérés, les points bruts, la topologie
et les diagnostics sont conservés. Le plan/session d'action reste propriétaire
de sa source complète ; ses corrections de points ne remplacent pas les points
du résultat de requête. Application, rendu et timeline consomment ce même contrat
d'observation, sans nouveau calcul natif ni changement de l'API SDK.

Le [service de groupe admis](arrival_placement.md) appartient au même souspackage :
`ArrivalPlacementContext` / `ArrivalPlacementStrategy` séparent l’orchestration
et les implémentations. Une table `StaticAlgorithmTable` commune au framework
sélectionne grille ou périmètre à coût minimal. Le service de propositions
individuelles conserve son contrat sans allocation ; le groupe emploie des
buffers PMR linéaires, les services partagés d’admission/pic et le kernel
`framework/assignment` primal-dual, sans matrice de coûts conservée. Le port de
publication emprunté évite un second tableau de transport natif en C. Le reader
C commun reste dans `ffi/coordination`, avec les primitives de stride dans
`ffi/framework`. Cette opération est exposée C++/C/Java en ABI1.128. Studio
compose les contrôles et la préparation native puis requête les routes ; aucun
algorithme d’affectation n’est recopié dans l’éditeur ou Java.
Le placement initial Studio peut précéder les réservations explicitement activées :
`Runner::admitGroup` compose la transaction de placement, puis le propriétaire de
réservations certifie les contrôleurs préparés avant le premier pas. Leurs quotas
restent distincts ; aucun moteur ni réglage n’est recopié. Le catalogue consomme
la destination active par ses adaptateurs de valeur dans `runner_reservation_catalog.cpp`,
puis réutilise le confinement et la fabrique de contrôleur natifs. Les remplacements
au repos/stationnaires restent refusés sous réservation faute de transaction commune.

Le [contrat de fin de cohorte au repos](arrival_placement.md#fin-de-cohorte-au-repos)
reste un calcul géométrique distinct dans `planning/coordination/arrival` :
snapshot complet emprunté, autorité explicite sur chaque endpoint généré,
repos exact et confinement dans les régions originales. Il réutilise le port
`NavigationArrivalPlacementOutput`, la règle de confinement commune et les
services PMR/admission/pic/annulation. C et Java transportent les mêmes données
en ABI1.129 ; le writer de sous-région est commun aux deux transports C.
Il ne sélectionne pas un algorithme de packing et ne publie pas de contrôleurs.
La transaction physique et les stamps restent propriétaires. Studio compose
[`IRestedArrivalRetarget`](../modules/rgn-studio/include/rgn_editor/coordination/arrival/rested_retarget.h)
et son implémentation dans `coordination/arrival`, hors intentions asynchrones.
La préparation dépend du port privé
[`IArrivalPlanPreparation`](../modules/rgn-studio/src/coordination/arrival/plan_preparation.h),
avec entrée gardée, configuration possédée par valeur et résultat temporaire
admis au ledger. Son garde pur `configurationCurrent` relit la permission ordonnée
après le dernier oracle, avant les swaps et sans callback. `ArrivalForecastWork`
porte les crédits cumulatifs du groupe ; `prepareArrivalMovement` consomme le SDK
natif, admet une copie initiale du contrôleur sélectionné et conserve le diagnostic
typé. La liste explicite appartient au propriétaire de guidance pendant tout le
freinage ; aucune stratégie physique n’est réimplémentée dans Studio.
La composition injecte le préparateur stateless
[`RestedEndpointPreparation`](../modules/rgn-studio/src/coordination/arrival/rested_endpoint.cpp).
Le port privé
[`IArrivalRecoveryPolicy`](../modules/rgn-studio/src/coordination/arrival/recovery_policy.h)
sépare éligibilité, capacités, cible et politique de nouvelle tentative. Le
coordinateur conserve freinage, permissions, stamps et swaps de groupe ;
[qualification et limites](../test/benchmarks/reports/arrival-plan-preparation-20261018/README.md).
La composition de guidance stationnaire est dans son fichier propriétaire
[`stationary_guidance.cpp`](../modules/rgn-studio/src/coordination/arrival/stationary_guidance.cpp).
Elle partage la transaction et l'admission des identifiants, conserve les cibles
initiales et compose la
[chaîne native de préparation](../modules/rgn-engine/internal/rgn/motion/control/guidance/stationary_controller.h)
partagée avec le producteur conditionnel. Proposition, fitting et adaptation du
contrôleur ne sont plus recopiés dans Studio. Son support partagé appartient
au module natif `motion`, sans dépendance envers Studio. Le contrat
[`StationaryGuidanceSupport`](../modules/rgn-engine/internal/rgn/motion/control/guidance/preparation_support.h)
retient le terrain, un snapshot partagé des corps garés et les contrôles possédés.
Proposition/fitting partagent le quota de préparation ; les requêtes d'exécution
sans recherche parcourent le snapshot borné, avec compteurs atomiques cumulatifs.
Worker uniquement si le terrain autorise les requêtes concurrentes, sans verrou
autour des callbacks. [Configuration et limites](studio_stationary_guidance.md).
Le filtre de sémantique des requêtes appartient à `arrival/plan_preparation` ;
guidance individuelle et cohorte le partagent. La capture de preview admise
appartient à `motion_preview`, séparée de la politique de récupération ; les
deux consommateurs retiennent le même lease par vue aliasée.
Cette autorisation indépendante n'est pas une stratégie de packing ; les
contrôles, le codec et le rapport consomment la même configuration. La prévision
terminale native dans `motion/control/schedule/terminal_preview.h` réutilise
`rolloutMotion` avec un sink constant et les contrôles empruntés ; le calcul
commun des identifiants de contrôleur appartient à `motion/agent`, partagé par
la prévision d'intentions et cette transaction.

Le [producteur spatial conditionnel](../modules/rgn-engine/internal/rgn/motion/control/guidance/serial_preparation.h)
satisfait le port de préparation ordonnée, avec un certificat de cohorte injecté.
Il garde les prédécesseurs à leur fin prévue et les suivants au départ ; marge,
contrôles et crédits sont explicites et cumulatifs. Les snapshots d'un plan ne
changent pas à la préparation du suivant. Ce producteur privé n'est pas une
autorité de publication/exécution. La [capture propriétaire publique](stationary_cohort_preparation.md)
et son grant C++/C/Java sont qualifiés dans le périmètre ABI1.137 : capture
avant callbacks, résultat possédé et contrôles cumulatifs ; [preuves et limites](../test/benchmarks/reports/stationary-cohort-owner-20261021/README.md).
La [transaction Studio](studio_stationary_cohort.md) compose la capture hôte,
une table privée, le propriétaire natif et le commit sans préfixe dans
`coordination/cohorts/cohort_publication`. Son mécanisme partagé appartient à
[`publication_workspace`](../modules/rgn-studio/src/coordination/cohorts/publication_workspace.h) :
contrôles, staging des résultats natifs sous `PreparedCohortTrajectories`, table,
capture, read-set et swaps. Le [reçu commun](../modules/rgn-studio/include/rgn_editor/coordination/cohorts/cohort_publication_types.h)
reste distinct du producteur stationnaire ; aucun routage n'est copié. Marge et
horloge utilisent le grant figé natif. [Validation et limites](../test/benchmarks/reports/cohort-publication-workspace-20261022/README.md).
Le [freinage initial](initial_braking_cohort.md) fournit un second producteur
dans `coordination/cohorts/braking_cohort` : capture des contrôleurs avant oracle,
prévisions natives dans leur mode existant, puis le même workspace de publication.
`runner_initial_braking` sélectionne explicitement cette composition ;
`coordination/reservations/actor_continuation` possède le renouvellement commun.
Il retient l'identité de freinage capturée pour maintenir l'occupation au repos
sans tronquer une route ordinaire en attente ni fabriquer une arrivée.
Le port optionnel `IReservedActorContinuation::restedHandoff` emprunte le contrôle
figé et compare les observations attendues via le
[readback natif](../modules/rgn-engine/internal/rgn/motion/control/reservation/continuation/entry.h).
Il ne duplique ni contrôleurs ni états attendus. Le préparateur stationnaire
soustrait/débite le travail cumulé et retient l'autorité héritée ; le workspace
revalide cette autorité après les callbacks. Runner ne garde que l'orchestration.
`cohort_policy` possède son grant
persisté ; le port configuré de Runner appelle la même transaction, sans nouvelle
recherche ou physique. Le codec de modes est partagé dans
`serialization/movement_prediction_modes_json.h`, les contrôles et libellés dans
`panels/movement_prediction_controls` ; leurs copies privées sont retirées.
Le panneau `panels/cohort_controls` est un consommateur de ces contrats, séparé
du package de composition sans dépendance vers Runner/GUI. La scène10, son snapshot
et les rapports conservent la permission ; chargement/reset ne l'invoquent pas.
La capture physique complète reste dans `ActorState`, les frames dans le service
de publication et l'exécution dans le port de continuation réservé. Le
freinage/déclenchement automatique après blocage reste sous ARCH-001/PLAN-001.
[Qualification et limites](../test/benchmarks/reports/stationary-cohort-preparation-20261021/README.md).

Le [certificat continu](../modules/rgn-engine/internal/rgn/motion/control/guidance/cohort_certificate.h)
implémente ce même port, avec un vérificateur de read-set injecté. Il lit les
prévisions et représente attentes/occupations finales sans copier leurs points.
Les réservations et ce certificat utilisent le balayage commun de
[`continuous_reservation_collision.h`](../modules/rgn-engine/internal/rgn/planning/coordination/continuous_reservation_collision.h),
avec contrôle explicite de complétude. Scratch scalaire O(1), contrôles cumulatifs ;
source, propriété des entrées et publication restent séparées.
[Contrat et limites](../test/benchmarks/reports/stationary-continuous-certificate-20261021/README.md).

La capture `guidance/cohort_capture` possède les profils, sources, observations,
modes et contrôles avant callbacks ; `cohort_preparation` compose les ports
existants et représente les occupations complètes sans recopier les prévisions.
Les transports C/Java restent des consommateurs. Les codecs Java de contrôle,
configuration incrémentale, états et prévisions sont partagés ; l'emprunt collectif
reste itératif et le chemin individuel ne crée pas de listes de groupe.
Qualification de cette surface publique en cours ; aucune exécution collective
Studio ni borne RSS globale n'est déduite du certificat privé.

La fabrique de contrôleur de sous-région et le contrôle de capacité Ground fixe
appartiennent à
[`motion/control/arrival/controller.h`](../modules/rgn-engine/internal/rgn/motion/control/arrival/controller.h)
et son implémentation Motion. Engine et Studio les consomment ; l'ancien
`navigation_reservation_route_controller.cpp` est retiré. Le calcul de sphère
corporelle conservatrice reste dans `actors/body` côté Studio, sous le nom
`bodyEnclosingRadius`, partagé par placements, formations et réservations.

La reprise de réservations Studio garde son contrat de transition privé
`Runner::ReservationRecoveryRequest` dans `runner.h` : réconciliation, freinage
explicite ou reprise. `runner_reservations.cpp` compose les prévisions et la
publication natives existantes. Le repli configuré vers un freinage appartient
à la réconciliation ; une reprise impossible conserve l’occupation précédente
et signale le refus. Cette transition d’exécution n’est pas un nouvel algorithme
CBS, ni une politique cachée de budget.

Les contrats publics sont sous `modules/rgn-engine/include/rgn`, les helpers
privés sous `modules/rgn-engine/internal/rgn`, les implémentations sous
`modules/rgn-engine/src`. Ces trois arbres suivent les mêmes propriétaires de fonctionnalités.

| Besoin | Emplacement actuel | Point d'entrée |
| --- | --- | --- |
| Kernel technique sans dépendance métier | [framework](../modules/rgn-engine/include/rgn/framework/readme.md) | Module `rgn_framework`, lié et testé sans navigation ni Engine |
| Ordre lexicographique intégral | [integral_sequence.h](../modules/rgn-engine/internal/rgn/framework/ordering/integral_sequence.h), consommateurs [flags CBS](../modules/rgn-engine/internal/rgn/motion/control/cbs/domains/options.h) et [masques/matrices](../modules/rgn-engine/internal/rgn/motion/control/cbs/domains/relative.h) | Calcul pur noexcept sur spans readonly empruntés ; signedness et valeurs complètes, puis longueurs. Kernel standard avec comparateur scalaire stateless, aucune allocation/callback hôte/budget/identité ABI ; utilisable sans navigation/Engine, pas de comparaison de représentation mémoire ni de suppression de diagnostic |
| Codec de deux mots entiers | [contrat de vues](../modules/rgn-engine/internal/rgn/framework/memory/word_storage_contract.h), [codec](../modules/rgn-engine/internal/rgn/framework/memory/unsigned_word_pair.h) | Deux cellules uint32 admises, mot bas d’abord, résultat uint64 sans alias/allocation/charge ; validation d’étendue et synchronisation chez l’appelant. Utilisé par le graphe CBS et le ring d’identité ; kernel isolé et canaries readonly/mutable |
| Normes des vecteurs de fondation | [contrat `Vec3`](../modules/rgn-engine/include/rgn/navigation/foundation/navigation_types.h), [calcul partagé](../modules/rgn-engine/src/navigation/foundation/navigation_types.cpp) | Valeur pure : carré float brut distinct de la norme et de la direction. Carré normal : opérations historiques conservées ; plage fragile finie : élargissement binary64 et division avant rétrécissement. Epsilon du consommateur inchangé, aucune allocation, autorité ou dépendance hôte ; O(D) temps/O(1) stockage pour D=3. Noyau `rgn.vector-norm` isolé des providers/Engine ; [preuves et limites](../test/benchmarks/reports/vector-norm-range-20261029/README.md) |
| Plancher intégral de clique uniforme | [kernel](../modules/rgn-engine/internal/rgn/framework/math/integral_clique_floor.h), [preuve/conversions dyadiques](../modules/rgn-engine/internal/rgn/framework/math/exact_dyadic_sum.h) | Calcul pur uint64/noexcept sans navigation ; résultat absent sur overflow, conversion exacte sur grille certifiée séparément. Oracle commun indépendant et test framework isolé ; ne résout pas le graphe pondéré général |
| Références de supports CBS | [contrat](../modules/rgn-engine/tests/include/rgn_test/cbs/pairs/pair_cost_support_contract.h), [options unaires](../modules/rgn-engine/tests/include/rgn_test/cbs/routed_cost_options.h), [jointure complète](../modules/rgn-engine/tests/include/rgn_test/cbs/pairs/complete_pair_cost_support.h), [compatibilité disjointe](../modules/rgn-engine/tests/include/rgn_test/cbs/pairs/disjoint_pair_support_compatibility.h) | Références de test uniquement : énumération unaires, jointure complète et compatibilité des groupes. Ports empruntés et résultat PMR ; kernels natifs vivants réutilisés, aucune composition de production. [Retrait et tests conservés](../test/benchmarks/reports/cbs-test-reference-retirement-20261011/README.md) |
| Noyau privé CBS : preuves retenues et propagation temporelle | [contrats, sources et cinq catégories](../test/benchmarks/reports/cbs-proof-retention-20261011/README.md), [modèle de coût écarté](../test/benchmarks/reports/cbs-cost-master-20261011/README.md) | Diagnostic optionnel hors production : LearnedBooleanSolver/BooleanTheory, registres sous RetainedObjectiveBounds, sélection sous ActivityDecisionQueue et retard des descendants sous CertifiedCostCone et appartenance active sous ConditionalEdgeIndex ; choix par composition, affectation technique commune et snapshots exacts des bornes. Huit fixtures GCC/Clang ASan/UBSan, oracles, substitutions et interruptions ; huit grands modèles encore refusés aux caps initiaux et deux replays bornés de l’index refusés ; quatre refus physiques antérieurs conservés. Aucun mode public ou remplacement activé ; parité et admissions publiques non qualifiées |
| Historique et groupes CBS retenus | [contrat d’étendue](../modules/rgn-engine/internal/rgn/motion/control/cbs/coupling_bounds/history_extent_contract.h), [politiques fixe/admise et kernel](../modules/rgn-engine/internal/rgn/motion/control/cbs/coupling_bounds), [source](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/pair_history_storage.h), [port retained](../modules/rgn-engine/internal/rgn/motion/control/cbs/pair_matching/retained_matching_pair_contract.h), [composition](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/pair_matching.h) | Ownership query-local emprunté, mots déjà admis, identités complètes/canaries ; metadata choisit uniquement des probes encore payées. Triangle puis extension uniforme à quatre derrière contrats, parcours/validation/somme communs, objectif entier complètement certifié ; absence/incomplet décline. Aucun pool ni mode ABI ajouté |
| Identifiants typés génériques | [framework/identity](../modules/rgn-engine/include/rgn/framework/identity) | `typed_identifier.h` ; identités C++ existantes conservées |
| Unités et valeurs de navigation | [navigation/foundation](../modules/rgn-engine/include/rgn/navigation/foundation) | `navigation_types.h` et `navigation_identity_values.h` ; IDs persistés intégrés partagés C++/C et contrôlés avec Java, significations métier hors kernel |
| Cellules uint32 empruntées | [contrats](../modules/rgn-engine/internal/rgn/framework/memory/word_storage_contract.h), [projection typée](../modules/rgn-engine/internal/rgn/framework/memory/member_word_view.h) | Vues synchrones sur membres uint32 admis, sans casts/padding/allocation, const slots readonly, préfixes hors capacité absents avant span ; propriétaire pinne les objets, clients possèdent indices/init/reset/synchronisation et sémantique, aucune identité ou certification de navigation |
| Budgets mémoire et ownership des allocations | [framework/memory](../modules/rgn-engine/include/rgn/framework/memory), [helpers privés](../modules/rgn-engine/internal/rgn/framework/memory) | `RetainedMemoryBudget`, `OwnedBudgetMemoryResource` ; les constructeurs de plan/courbe capturent une propriété locale du ledger avant les callbacks hôte, chaque enfant/admission conserve cette identité. Aucun nouveau framework : le constructeur contraint partage une capture RAII privée et le fitter ; son ledger explicite couvre aussi les plans préparés encore vivants, distinct de la rétention Engine. [Admission native et limites](../test/benchmarks/reports/constrained-plan-construction-20261018/README.md). Les contrats de préparation et rétention restent distincts ; [qualification ciblée et limites](../test/benchmarks/reports/memory-ledger-callbacks-20261018/README.md) |
| Catalogue immuable de stratégies | [static_algorithm_table.h](../modules/rgn-engine/internal/rgn/framework/dispatch/static_algorithm_table.h) | `StaticAlgorithmTable` ; partagé par les stratégies natives et Studio |
| Adjacence indexée immuable | [indexed_adjacency.h](../modules/rgn-engine/internal/rgn/world/topology/indexed_adjacency.h), [composition entrante](../modules/rgn-engine/src/planning/incremental/navigation_incremental_routes.cpp) | Contrat de données/projection pure `IndexedEndpoint` ; un buffer offsets/indices au ledger, ordre original, vues constantes empruntées, ownership mobile non copiable et admission/libération partagée. Noyau lié au framework seul ; entrées LPA*/D* et sorties `GraphStorage` réutilisent le contrat, après validation immuable des endpoints. [Sorties, publication et ownership](../test/benchmarks/reports/connectivity-packed-adjacency-20261014/README.md). [Qualification](../test/benchmarks/reports/incremental-packed-adjacency-20261014/README.md) |
| Clé complète de la frontière LPA*/D* | [frontier_key.h](../modules/rgn-engine/internal/rgn/planning/incremental/frontier_key.h), [moteur partagé](../modules/rgn-engine/src/planning/incremental/navigation_incremental_routes.cpp) | Estimation, Score coût/sauts, puis ID immuable chez le tas ; calcul frais du focus/offset conservé, aucune réparation d'un ordre inchangé, aucune rétention/allocation/configuration. Contrat de valeur pur, policies/dispatch/budgets communs conservés. [Qualification](../test/benchmarks/reports/incremental-unchanged-frontier-20261014/README.md) |
| File prioritaire stable et retrait des tâches | [framework/scheduling](../modules/rgn-engine/internal/rgn/framework/scheduling) | `PriorityWorkQueue`, indépendante de la navigation |
| Annulation composée et échéance | [framework/execution](../modules/rgn-engine/include/rgn/framework/execution) | Vue empruntée et polling sans allocation ; max désactive l’horloge, annulation prioritaire, échéance finie consultée à chaque poll ; `QueryControl` conserve ownership/observateur, planning traduit les statuts. [Qualification ciblée](../test/benchmarks/reports/execution-unlimited-clock-20261012/README.md) |
| Ordonnancement des requêtes | [engine/scheduling](../modules/rgn-engine/internal/rgn/engine/scheduling), [contrat public](../modules/rgn-engine/include/rgn/engine/scheduling) | `NavigationQueryScheduler`, admission et cycle de vie métier |
| Registres typés et handles à génération | [engine/registry](../modules/rgn-engine/include/rgn/engine/registry), [mécanismes génériques](../modules/rgn-engine/internal/rgn/framework/registry) | `SlotRegistry` technique ; registres de providers/politiques/modèles dans leur domaine |
| Configuration chaînée | [engine/configuration](../modules/rgn-engine/include/rgn/engine/configuration) | Setups typés ; valeurs par défaut dans [config](../config/navigation.schema.json) |
| Contrats de requête et contrôle d'exécution | [planning/core](../modules/rgn-engine/include/rgn/planning/core) | Providers, planners, budgets et interruption |
| Présence dans une transaction de graphe | [MultiDomainPlanner](../modules/rgn-engine/src/planning/multi_domain/multi_domain_planner.cpp) | Le propriétaire existant prête un marqueur sous son verrou récursif ; tête TLS sans destructeur ni conteneur alloué. Retrait avant déverrouillage, y compris sur exception ; vues de travail réservées au thread écrivain, snapshots publiés pour les autres. Insertion O(1), appartenance/retrait O(k) pour k planners actifs, deux pointeurs par propriétaire. Aucune nouvelle publication, autorité ou politique ; [contrats et preuves ciblés](../test/benchmarks/reports/graph-thread-lifetime-20261028/README.md). |
| Coût des transitions multidomaines | [route_search_support.h](../modules/rgn-engine/internal/rgn/planning/multi_domain/route_search_support.h) | Contrat de valeur pur partagé par les recherches avant/bidirectionnelle : ordre des additions conservé, borne depuis un coût provider non négatif, aucune estimation omise pour une requête partielle. O(1) sans allocation/rétention ; read-set, admissions et autorité d'exécution restent chez leurs propriétaires. [Mesures et limites](../test/benchmarks/reports/domain-route-cost-20261024/README.md) |
| Tentative de recherche bidirectionnelle | [bidirectional_route_search.cpp](../modules/rgn-engine/src/planning/multi_domain/bidirectional_route_search.cpp) | Propriétaire privé synchrone : indices, fronts, labels, compteur cumulé et read-set ; étapes de préparation, guidage/vérification, relaxation et matérialisation distinctes. Interface conservée ; guidage jusqu’à la première route complète sous le même quota cumulé, puis vérification bidirectionnelle avec le reliquat. Ni publication de mouvement ni nouvelle autorité. [Ordonnancement, preuves et limites](../test/benchmarks/reports/route-feasible-first-20261027/README.md). [Revue, conservation et limites](../test/benchmarks/reports/bidirectional-owner-20261027/README.md) |
| Propositions spatiales de politique et composition de route | [capacité](../modules/rgn-engine/internal/rgn/planning/core/query_waypoint_proposals.h), [port et limites](../modules/rgn-engine/internal/rgn/planning/core/query_waypoint_route.h), [composition](../modules/rgn-engine/src/planning/core/query_waypoint_route.cpp) | Propositions finies empruntées ; chaque segment utilise la recherche native et le filtre conservé. Réemploi de `PathComposer`, minimum de coût fini, refus sans préfixe, scratch supplémentaire admis ; Ground possède le quota d'expansions cumulé et les gardes de publication. La politique rectangulaire appartient à Engine/session ; aucun algorithme Engine importé dans Ground. [Qualification et limites](../test/benchmarks/reports/ground-policy-detours-20261018/README.md) |
| Routage incrémental retenu | [contrat public](../modules/rgn-engine/include/rgn/planning/incremental/navigation_incremental_routes.h), [politiques](../modules/rgn-engine/internal/rgn/planning/incremental/search_policy.h), [noyau partagé](../modules/rgn-engine/src/planning/incremental/navigation_incremental_routes.cpp), [snapshot](../modules/rgn-engine/internal/rgn/world/topology/connectivity_snapshot.h) | LPA* inverse/D* Lite : g/rhs, clés, budgets et publication communs ; relaxation locale de l’arête changée, scan complet sur dégradation, ordre ascendant des sorties sous contrat. Backend batch séparé ; [qualification ciblée](../test/benchmarks/reports/incremental-edge-relaxation-20261012/README.md) |
| Réservations et coordination | [planning/coordination](../modules/rgn-engine/include/rgn/planning/coordination), [motion/control](../modules/rgn-engine/include/rgn/motion/control) | Planification, certification puis exécution physiques |
| Composition des domaines CBS | [contrat](../modules/rgn-engine/internal/rgn/motion/control/cbs/search/contract.h), [composition physique](../modules/rgn-engine/internal/rgn/motion/control/cbs/domain_composition.h) | Admission relative et factories de ressources sous contrat statique ; recherche injectée, PMR et comptabilité communs empruntés. Scratch relatif libéré avant restartGeneral ; refus propagés, aucun moteur, diagnostic ou publication dans ce module. Scheduler physique comme consommateur ; 141 substitutions et frontières qualifiées ; référence minimale de composition uniquement en test, 3456 paires face à l’oracle exhaustif et 24 refus. Surcoût relatif mesuré sur les petits catalogues ; dimensionnement des caches et grands catalogues encore à qualifier |
| Choix de conflit CBS physique | [contrat](../modules/rgn-engine/internal/rgn/motion/control/cbs/search/contract.h), [premier conflit](../modules/rgn-engine/internal/rgn/motion/control/cbs/first_conflict.h), [contrat de rang](../modules/rgn-engine/internal/rgn/motion/control/cbs/conflict_selection/rank_contract.h), [arrivées maximales](../modules/rgn-engine/internal/rgn/motion/control/cbs/conflict_selection/largest_arrival.h), [scan payé](../modules/rgn-engine/internal/rgn/motion/control/cbs/conflict_selection/ranked.h), [composition possédée](../modules/rgn-engine/internal/rgn/motion/control/cbs/conflict_selection/configured.h) | Politiques statiques empruntant certificats et budgets du contexte ;composition par valeur/table immuable dans `ReservationCbsScheduler`, premier conflit pour exact/facteur1, arrivées cumulées maximales pour boundedArrival facteur>1. Scan certifié payé/annulable, absence après toutes les paires, ties historiques ;rang ordinal distinct des preuves de collision/coût. Moteur partagé relatif/général, aucun callback/allocation/nœud/mode ABI supplémentaire ;[qualification ciblée](../test/benchmarks/reports/cbs-arrival-conflicts-20261007/README.md) |
| Admission temporelle CBS | [time_domain.h](../modules/rgn-engine/internal/rgn/motion/control/cbs/time_domain.h) | Contrats de valeur fenêtre/horizon ; appelés après validation du groupe, aucune allocation/rétention de callback ; mêmes timestamps, contrôles et plafonds pour routes fixes/catalogues |
| Admission de sortie CBS | [output_admission.h](../modules/rgn-engine/internal/rgn/motion/control/cbs/output_admission.h) | Étendue vérifiée du payload standard et leases locale/partagée ; `ReservationCbsScheduler` conserve leur scope jusqu'au dernier contrôle ; aucune éviction/rétention de callback, refus et rollback explicites |
| Matérialisation de sortie CBS | [output_payload.h](../modules/rgn-engine/internal/rgn/motion/control/cbs/output_payload.h) | Valeur scratch PMR possédée, resource empruntée ; conversion hold/horizon et copie standard sous lease, métadonnées/identités conservées ; scheduler garde contrôle final et publication |
| Certificat des extrémités CBS fixes | [fixed_endpoints.h](../modules/rgn-engine/internal/rgn/motion/control/cbs/fixed_endpoints.h) | Calcul pur sur vues validées, paire chargée dans l'ordre ; initial commun ou buts exacts sans région de destination, aucune allocation/callback retenu ; absence distincte d'un certificat de trajectoire mobile |
| Occupation physique CBS | [contrat](../modules/rgn-engine/internal/rgn/motion/control/cbs/search/contract.h), [implémentation](../modules/rgn-engine/internal/rgn/motion/control/cbs/physical_occupancy.h), [diagnostics](../modules/rgn-engine/internal/rgn/motion/control/cbs/occupancy_admission.h) | Concept statique, vues/cache/contrôles empruntés sous verrou ; tiers avant participants fixés, propre restriction ignorée ; diagnostic distinct de l'oracle, aucun callback alloué ou retenu |
| Capacité retenue CBS | [retained_capacity.h](../modules/rgn-engine/internal/rgn/motion/control/cbs/retained_capacity.h) | Valeur PMR non copiable possédant les identités remplacées ; tiers/points/capacité calculés sur snapshot emprunté sous verrou ; cardinalité maximale des catalogues capturée dans la boucle des propriétaires, sans charge/allocation ajoutée ; croissance, ordre des refus et caps conservés, aucun indice/trajectoire copié |
| Rejet spatial des indices CBS | [reservation_spatial_bounds.h](../modules/rgn-engine/internal/rgn/planning/coordination/reservation_spatial_bounds.h) | Contrat de calcul pur : segment/jointure conservateurs, rejet uniquement si séparation certaine ; projections positives de norme 2, négatives de norme √3 et somme de leurs normes au carré égale à quatre fois celle du déplacement. Calcul des écarts partagé, sommes vers le bas et rayons vers l’extérieur ; 72 octets, aucune allocation ni mode sélectionnable. Le consommateur indexé conserve les feuilles de premier contact/témoin exactes et ses charges. Garde de compatibilité bit à bit/flags sous quatre FENV ; essai conditionnel sur axes nuls rejeté ([preuve](../test/benchmarks/reports/cbs-spatial-rounding-guard-20261013/README.md)). Formule et ordre conservés, pas vers zéro / +∞ désormais fourni par le kernel partagé ci-dessous |
| Phases de premier contact CBS | [contrats](../modules/rgn-engine/internal/rgn/planning/coordination/reservation_contact_phase_contract.h), [stratégie](../modules/rgn-engine/internal/rgn/planning/coordination/contact_phases/chronological_first.h), [adaptateur indexé](../modules/rgn-engine/internal/rgn/planning/coordination/reservation_trajectory_index.h) | Oracle exact par phase et stratégie statique substituable ; attente/attente, phases mixtes puis mouvements, arrêt après un premier contact certifié. Géométrie, feuilles, stockage et charges restent dans l’index ; callbacks synchrones empruntés, aucune translation de racine, allocation ni mode ABI ajouté |
| Capture des indices CBS | [trajectory_capture.h](../modules/rgn-engine/internal/rgn/motion/control/cbs/trajectory_capture.h), [occupant indexé](../modules/rgn-engine/internal/rgn/motion/control/cbs/indexed_occupant.h) | Valeur non copiable : conteneurs/bornes PMR possédés, points empruntés sous verrou ; ordre/identités/charges partagés, annulation et refus libèrent le scratch, aucune recherche/publication |
| Propositions de témoin indexé | [contrat](../modules/rgn-engine/internal/rgn/planning/coordination/witness_hints/contract.h), [temps de corde commun](../modules/rgn-engine/internal/rgn/planning/coordination/witness_hints/chord_time.h), [corde globale](../modules/rgn-engine/internal/rgn/planning/coordination/witness_hints/global_chord.h), [demi-routes](../modules/rgn-engine/internal/rgn/planning/coordination/witness_hints/partitioned_chords.h) | Politiques statiques possédées par le service de paire ; temps proposés seulement, certification des feuilles réelles et repli complet dans l’index commun. Aucun premier contact promis, aucune allocation de requête ; raffinements et traversées payés, refus propagés. Corde globale conservée pour les appels historiques de l’index, demi-routes choisies explicitement dans la composition physique CBS |
| Contacts des paires CBS | [contrats](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/contact_contract.h), [géométrie](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/pair_geometry.h), [premier contact](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/cached_first_contact.h), [témoin](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/pair_witness.h), [diagnostic](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/pair_contact_diagnostic.h), [enrichissement](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/pair_contact_enrichment.h) | Contrats statiques existence/premier contact distincts ; services synchrones empruntés sous verrou, kernels continus/bande partagés, diagnostic chez le consommateur, certificats positifs uniquement |
| Graine et recherche de départ par route | [contrats](../modules/rgn-engine/internal/rgn/motion/control/reservation/departure/search_contract.h), [graine](../modules/rgn-engine/internal/rgn/motion/control/reservation/departure/conservative_tick_seed.h), [recherche](../modules/rgn-engine/internal/rgn/motion/control/reservation/departure/lazy_route.h), [composition](../modules/rgn-engine/internal/rgn/motion/control/reservation/departure/default_search.h), [catalogue](../modules/rgn-engine/internal/rgn/motion/control/reservation/departure/search.h) | Contrats statiques consommés : graines par valeur, route/callbacks empruntés synchrones, ordre arrivée/route/tick et ceiling chargés avant acceptation. Précision du quantum certifiée avant raccourci, sinon zéro et scan entièrement facturé ; aucun callback/allocation/identité retenus. Ce kernel est consommé par CBS ; la priorité partage le prédicat physique de repos, sans changer sa règle collective |
| Admission des départs CBS | [contrats](../modules/rgn-engine/internal/rgn/motion/control/cbs/search/contract.h), [service](../modules/rgn-engine/internal/rgn/motion/control/cbs/earliest_departure.h), [kernel](../modules/rgn-engine/internal/rgn/motion/control/reservation/departure/search.h), [capacité physique/ordre](../modules/rgn-engine/internal/rgn/motion/control/reservation/departure/options.h) | Acceptation injectée, minimum inclusif et exclusion stricte, énumération paresseuse partagée ; capacité de route imposée distincte, callbacks empruntés, repos commun à la priorité sans changer sa règle collective |
| Cache booléen relatif CBS | [sélection](../modules/rgn-engine/internal/rgn/motion/control/cbs/relative_conflicts/slot_selection_contract.h), [représentation](../modules/rgn-engine/internal/rgn/motion/control/cbs/relative_conflicts/key_layout_contract.h), [composition](../modules/rgn-engine/internal/rgn/motion/control/cbs/relative_conflicts/key_layout_selection.h), [complète](../modules/rgn-engine/internal/rgn/motion/control/cbs/relative_conflicts/keys/full_width.h), [compacte](../modules/rgn-engine/internal/rgn/motion/control/cbs/relative_conflicts/keys/packed_actor16_routes6.h), [stockage](../modules/rgn-engine/internal/rgn/motion/control/cbs/relative_conflicts/boolean_storage.h), [enrichissement](../modules/rgn-engine/internal/rgn/motion/control/cbs/relative_conflicts/enrichment_contract.h) | Contrats statiques explicites ; politique possédée const et layouts sans état. Kernel PMR query-local, non copiable/mobile ; hash logique complet, fallback facturé et capacité constante.56→32 octets, gain98304 sur cinq replays ; premier contact distinct. Deux slots privé toujours refusé contre la nouvelle référence, [cinq catégories](../test/benchmarks/reports/cbs-relative-key-layout-20261006/README.md) |
| Certification des bandes relatives CBS | [contrat](../modules/rgn-engine/internal/rgn/motion/control/cbs/relative_bands/contract.h), [scan exact](../modules/rgn-engine/internal/rgn/motion/control/cbs/relative_bands/exact_contiguous.h), [composition](../modules/rgn-engine/internal/rgn/motion/control/cbs/band_certification.h), [orchestrateur](../modules/rgn-engine/internal/rgn/motion/control/cbs/relative_bands/delay_bands.h) | Cache et oracle empruntés synchrones sur domaine relatif admis, indices/routes complets, composante entière contiguë maximale sans combler un départ sûr ; chaque lookup et query physique conserve sa charge. Décision valeur sans PMR/référence retenue ; l’orchestrateur possède le cache et insère uniquement le certificat complet, contrôle/refus sans publication partielle |
| Stockage des masques de routes CBS | [contrat et mutations](../modules/rgn-engine/internal/rgn/motion/control/cbs/route_masks/storage_contract.h), [mot commun](../modules/rgn-engine/internal/rgn/motion/control/cbs/route_masks/unsigned_word.h), [octet certifié](../modules/rgn-engine/internal/rgn/motion/control/cbs/route_masks/certified_byte.h), [mot complet](../modules/rgn-engine/internal/rgn/motion/control/cbs/route_masks/full_word.h), [composition](../modules/rgn-engine/internal/rgn/motion/control/cbs/route_mask_storage.h) | Largeur typée choisie une fois d’après la cardinalité maximale capturée : octet jusqu’à huit routes, uint64 sinon. Refus explicite si une disposition privée ne représente pas son catalogue ; identités, sous-ensembles, ordre numérique et calculs uint64 conservés. Domaine propriétaire du vecteur PMR ; normalisation et partition partagent le kernel de mutation, aucun algorithme/contrôle/ABI dans le stockage |
| Matrices de différences CBS | [contrats](../modules/rgn-engine/internal/rgn/motion/control/cbs/difference_bounds/bounds_contract.h), [dense](../modules/rgn-engine/internal/rgn/motion/control/cbs/difference_bounds/dense.h), [diagonale implicite](../modules/rgn-engine/internal/rgn/motion/control/cbs/difference_bounds/zero_diagonal.h), [int8 certifié](../modules/rgn-engine/internal/rgn/motion/control/cbs/difference_bounds/bounded_int8.h), [int16 certifié](../modules/rgn-engine/internal/rgn/motion/control/cbs/difference_bounds/bounded_int16.h), [mot signé commun](../modules/rgn-engine/internal/rgn/motion/control/cbs/difference_bounds/bounded_word.h), [indexation commune](../modules/rgn-engine/internal/rgn/motion/control/cbs/difference_bounds/zero_diagonal_view.h), [composition](../modules/rgn-engine/internal/rgn/motion/control/cbs/difference_bounds_layout.h), [admission](../modules/rgn-engine/internal/rgn/motion/control/cbs/difference_bounds/constraint_contract.h), [stratégie fermée](../modules/rgn-engine/internal/rgn/motion/control/cbs/difference_bounds/closed_edge_admission.h), [composition admission](../modules/rgn-engine/internal/rgn/motion/control/cbs/difference_constraint_admission.h), [kernel](../modules/rgn-engine/internal/rgn/motion/control/cbs/relative_bands/delay_bands.h) | Vues synchrones empruntées, étendue admise avant PMR ; diagonale canonique zéro, stockage signé int8 si cap≤127, int16 si cap≤32 767, sinon int64, certifié sur la plage complète, arithmétique int64 et ordre logique/physique préservés. Lecture immuable et mutation partagent l’indexation ; admission pure chargée avant clone, décision valeur consommée sur parent inchangé/copie exacte, sans callback ni vue retenue. Fermeture et propagation partagées, mêmes contrôles ; sélection une fois par le maximum admis, snapshots immuables possédés par le domaine relatif paramétré, aucun callback/allocation/identité ABI dans les dispositions |
| Composition mémoire CBS | [propriétaire](../modules/rgn-engine/internal/rgn/motion/control/cbs/search_memory.h), [pic PMR](../modules/rgn-engine/internal/rgn/framework/memory/peak_budget_memory_resource.h) | Propriétaire RAII stable non copiable/non mobile ; ledgers local/partagé et ressources dans leur ordre de durée de vie, aucun reclaim sous verrou ; mesure du pic générique via `std::pmr::memory_resource`, avant libération du stockage ancien |
| Plancher admissible CBS hérité | [inherited_lower_bound.h](../modules/rgn-engine/internal/rgn/motion/control/cbs/inherited_lower_bound.h), consommé par [moteur commun](../modules/rgn-engine/internal/rgn/motion/control/cbs/search/kernel.h) | Contrat de calcul pur sur estimations absolues finies : maximum admissible sur une partition qui raffine le parent ; appliqué avant insertion, clés retenues immuables, objectifs des feuilles exacts. Identité canonique par contraintes/options ; aucun stockage, oracle ou mode ABI ajouté, restartGeneral ne transporte pas le plancher entre domaines |
| Réduction des plages de contact | [contrats](../modules/rgn-engine/internal/rgn/planning/coordination/reservation_contact_range_contract.h), [plage entière](../modules/rgn-engine/internal/rgn/planning/coordination/contact_ranges/full_range.h), [fenêtre commune](../modules/rgn-engine/internal/rgn/planning/coordination/contact_ranges/overlap_window.h), [composition](../modules/rgn-engine/internal/rgn/planning/coordination/contact_ranges/default_range.h), [index](../modules/rgn-engine/internal/rgn/planning/coordination/reservation_trajectory_index.h) | Réduction statique synchrone sur fenêtres chronologiques admises ; seuls des enfants existants temporellement disjoints sont écartés, identités conservées, waits/feuilles inchangés. Endpoint/contrôle empruntés, aucun stockage/callback retenu ; chaque descente et paire réduite passent par l’admission partagée. Oracle continu et choix par nombre de segments communs, aucune identité ABI ajoutée |
| Métadonnées privées CBS | [contrat owner](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/metadata_contract.h), [cache query-local](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/pair_estimate_slots.h) | Mots typés indépendants dans les entrées existantes56/64, PMR inchangé ; getters noexcept sans admission/allocation, vide avant première lecture payée, owner stable non mobile ; certificats/évictions préservent les mots ; le consommateur compose l’historique admis dans ce même pool, sous contrats d’indices et d’étendue |
| Graphe d’indices de paires CBS | [contrats source/hint](../modules/rgn-engine/internal/rgn/motion/control/cbs/coupling_bounds/triangle_hint_contract.h), [contrat de rétention](../modules/rgn-engine/internal/rgn/motion/control/cbs/coupling_bounds/cycle_retention_contract.h), [graphe/parcours](../modules/rgn-engine/internal/rgn/motion/control/cbs/coupling_bounds/pair_cycle_hint.h), [ring](../modules/rgn-engine/internal/rgn/motion/control/cbs/coupling_bounds/word_pair_identity_retention.h), [façade](../modules/rgn-engine/internal/rgn/motion/control/cbs/coupling_bounds/retained_pair_cycle_hint.h), [étendue](../modules/rgn-engine/internal/rgn/motion/control/cbs/coupling_bounds/history_extent_contract.h), [composition](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/pair_history_storage.h) | Rétention stateless/default nonthrowing injectée au moteur unique ; préfixes empruntés/pinnés, graph64 et identités complètes indépendants des certificats. Word ring et étendue fixe/admise sélectionnés actuellement, aucun pool ni callback retenu ; chaque coût utilisé reste sous probe payé, présence du cache non activée |
| Provenance positive des identités CBS | [contrat](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/positive_observation_contract.h), [slots](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/pair_estimate_slots.h), [preuves/refus](../test/benchmarks/reports/cbs-positive-observation-20261006/README.md) | Événement fourni après observation complète positive payée ; bool readonly/noexcept distinct du coût et de la présence complète, bits route/minimum séparés, invalidation à chaque publication/éviction. Même pool/slots56/64 et mots intacts ; composition courante en mots, sélecteur privé par cache refusé+2 000 scratch |
| Présence des identités complètes CBS | [contrat](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/retained_identity_contract.h), [stockage commun](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/pair_estimate_slots.h), [validation/encodage](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/pair_slot_encoding.h) | Getter const/noexcept booléen sans admission/allocation/certificat : identité entière actuelle route/masque et complétude indépendante, noPath compris. Partial/éviction/collision/unsupported déclinent ; prédicats partagés avec le port payé, aucune référence échappée. Sélection nouvelle non activée ; le consommateur doit encore payer chaque certificat utilisé |
| Identités privées des slots CBS | [contrat](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/cache_key_contract.h), [complet](../modules/rgn-engine/internal/rgn/motion/control/cbs/pair_cache_keys/full_width.h), [acteurs32](../modules/rgn-engine/internal/rgn/motion/control/cbs/pair_cache_keys/packed_actor32.h), [moteur PMR](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/pair_estimate_slots.h), [composition](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/pair_cache_storage.h) | Politiques stateless/noexcept sans allocation : six mots logiques exacts, deux indices denses32 dans un mot sinon fallback64 ; masques/ticks/payloads IEEE restent64. Moteur de slots unique sous contrat de stockage, propriétaire query-local non copiable, lecture payée avant capacité/PMR et copies indépendantes des évictions ; 2 048 slots et hash inchangés, aucun ID hôte/ABI/algorithme dans la disposition ;160 admissions et12 reprises après refus sur deux layouts, capacité figée/annulation/PMR qualifiés GCC13 et Clang22 ASan/UBSan. [Gardes de robustesse](../test/benchmarks/reports/cbs-generalization-20261009/README.md) |
| Minima de paires CBS | [contrats](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/estimate_contract.h), [résultat payé typé](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/route_pair_paid_estimate_contract.h), [noyau](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/route_pair_minimum.h), [composition](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/shared_probe_route_pair_minimum.h), [stockage](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/pair_estimate_slots.h), [identité](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/pair_query_identity.h), [encodage](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/pair_slot_encoding.h) | Oracle ordinaire/primé et stockage sous concepts, [domaine](../modules/rgn-engine/internal/rgn/motion/control/cbs/domains/relative.h) possédant sa stratégie injectée/move-only sous contrat et invocation const, oracles/snapshot empruntés pour l’appel ; une lecture physique partagée, premier scalaire conservé, complétudes indépendantes. estimate expose le résultat copié du même calcul,projection historique coût sous contrat sans nouvelle lecture ;partiel de masque non utilisable comme gain positif,aucun crédit de replay. [Contrats CI](../modules/rgn-engine/tests/cbs_paid_estimate_fixture.h) et [cinq catégories](../test/benchmarks/reports/cbs-paid-estimate-contract-20261006/README.md). [Composition CI](../modules/rgn-engine/tests/cbs_pair_minimum_composition_fixture.h) et [cinq catégories](../test/benchmarks/reports/cbs-minimum-composition-20261006/README.md), empreinte du domaine par défaut conservée144/8 Clang-GCC Linux. [Diagnostic privé du pli payé](../test/benchmarks/reports/cbs-paid-fold-observation-20261006/README.md) : contrats/ownership et fenêtres bornées,3 260 graphes certifiés sans gain supplémentaire ; aucune activation ni coût gratuit. [Publication/inclusion privée](../test/benchmarks/reports/cbs-minimum-publication-20261006/README.md) : plancher hérité distinct du minimum canonique, mêmes acteurs/ticks/snapshot ; capture complète de prepare/parent et couverture connue renforçable, lectures/mémoire/calcul encore à admettre avant essai intégré. Pool PMR non copiable/non mobile de min(2 048, maximumNodes) slots 64 octets sur Linux x86_64 ; présence séparée des bits du coût, sans sentinelle, accounting par `entryBytes`, snapshot immuable, copies synchrones, masques/ticks complets ; aucun callback retenu ni mode ABI ajouté |
| Sélection des adresses CBS | [contrat](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/slot_selection_contract.h), [référence de test premier scalaire](../modules/rgn-engine/tests/cbs_first_scalar_pair_slot_reference.h), [masque complet](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/full_mask_pair_slot.h), [composition](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/shared_probe_route_pair_minimum.h) | Politique pure statique par valeur, aucun contexte retenu ni allocation ; kernel de hash du framework partagé. Une seule lecture payée/primée, identités/complétudes vérifiées indépendamment des collisions ; choix de stockage privé, aucune identité ABI ajoutée. La production compose le masque complet ; le premier scalaire est conservé uniquement dans les fixtures de régression, sous le même contrat et avec le même kernel. Les preuves historiques de 5 120 cas et quatre régressions rouge/vert restent conservées |
| Coûts et enveloppes de départ de paires CBS | [contrat](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/cost_bound_contract.h), [composition scalaire](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/fixed_route_pair_cost_bound.h), [admission partagée](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/earliest_fixed_pair_admission.h), [contrat à routes fixes](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/fixed_pair_envelope_contract.h), [référence de l’enveloppe](../modules/rgn-engine/tests/include/rgn_test/cbs/pairs/fixed_route_pair_envelope.h), [façade scalaire](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/radial_pair_exclusion_bound.h), [kernel radial partagé](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/nearest_radial_pair_escape.h), [certificat de départ/contrat](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/escape_contract.h), [mémorisation](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/memoized_pair_cost_bound.h), [choix canonique](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/cost_bounds.h) | Coût d’arrivée avec quantum positif commun, relaxation des trous/exclusions supplémentaires ; complétude distincte de faisabilité globale. Stratégie possédée par valeur, contexte emprunté synchrone ; cache query-local dépendant du concept, première lecture/priming/plafond/annulation communs. Aucun mode public, stockage ou géométrie ajouté ; 64 substitutions/refus et replays exacts ; options admises/fenêtre/rayon copiés définissant deux corners de départ, distincts de la complétude scalaire ; inconnus sans composante retiennent le plancher unaire, seul noPath exact retire l’enveloppe ; 52 992 cas/48 000 feuilles/387 096 préfixes Clang/GCC, aucun stockage ajouté. Agrégation complète qualifiée hors moteur ; objectif canonique corrigé par preuve dyadique/encadrement |
| Références d’enveloppes de routes CBS | [contrats de couverture/objectif](../modules/rgn-engine/tests/include/rgn_test/cbs/pairs/route_pair_envelope_contract.h), [réduction des corners](../modules/rgn-engine/tests/include/rgn_test/cbs/fixed_pair_objective_floor.h), [traversée](../modules/rgn-engine/tests/include/rgn_test/cbs/pairs/route_pair_envelope_minimum.h) | Références de test uniquement : couverture complète des masques et réduction des corners dans l’objectif canonique. Ports synchrones, valeurs copiées et aucune géométrie dupliquée. [Retrait et tests conservés](../test/benchmarks/reports/cbs-test-reference-retirement-20261011/README.md) |
| Capacité temporelle/objective CBS | [contrat](../modules/rgn-engine/internal/rgn/motion/control/cbs/domains/time_admission_contract.h), [admission lattice](../modules/rgn-engine/internal/rgn/motion/control/cbs/lattice_relative_time_admission.h) | Scan complet déjà payé des horloges sous verrou, temps relatifs et preuve d’objectif distincts ; absences séparées, callbacks synchrones non retenus, 405 domaines/11 664 préfixes et substitutions |
| Voisins flottants vers zéro / +∞ | [normal_float_neighbor.h](../modules/rgn-engine/internal/rgn/framework/math/normal_float_neighbor.h) | Contrat pur équivalent à nextafter(x,+0) ou nextafter(x,+∞) ; normale binary64 intérieure par magnitude et signe encodés, kernel partagé sans duplication. Layout vérifié, zéros/subnormales/frontières de débordement/infinis/NaN/autres formats et fast-math via bibliothèque. Aucun état, allocation, mutation du mode FENV ni réglage ; flags/errno conformes à la bibliothèque, consommé par écarts/sommes et seuils du rejet spatial. Les projections binary32 gardent la bibliothèque. [Contrats et mesures](../test/benchmarks/reports/cbs-upward-float-step-20261013/README.md) |
| Arithmétique dyadique et encadrement | [inspection](../modules/rgn-engine/internal/rgn/framework/math/dyadic_lattice.h), [preuve](../modules/rgn-engine/internal/rgn/framework/math/exact_dyadic_sum.h), [plafond multiplicatif conservateur](../modules/rgn-engine/internal/rgn/framework/numeric/conservative_factor_ceiling.h), [arrondis](../modules/rgn-engine/internal/rgn/framework/math/nonnegative_float_bounds.h) | 16414 plafonds binary64 contrôlés par rationnels exacts sur quatre builds ;facteur possédé par la famille, admission vérifiant le support IEEE/nearest/subnormales et réutilisation de down ;trois modes d'arrondi incompatibles refusés sans mutation. Helpers techniques sans navigation/allocation : lattice, mantisse/exposant/ticks vérifiés et modes numériques explicites ; 12 240 admissions rationnelles et 847/3 388 contrôles d’arrondi |
| Topologie de graphe en mots | [kernel et contrat readonly](../modules/rgn-engine/internal/rgn/framework/graph/triangle_free_cycle.h), [oracle CI/ADL](../modules/rgn-engine/tests/triangle_free_cycle_fixture.h), [preuves](../test/benchmarks/reports/cbs-triangle-free-cycle-20261006/README.md) | Vues const/noexcept empruntées, graphe simple undirected0..64 intégralement vérifié avant classification ; composantes cycliques sans triangle, aucun poids/coût/allocation/feasibility. Invalides/étendue non supportée déclinent. Le [collecteur CBS](../modules/rgn-engine/internal/rgn/motion/control/cbs/coupling_bounds/current_retained_identity_graph.h) copie sur pile les identités positives courantes depuis les mots partagés ; le [choix de travail](../modules/rgn-engine/internal/rgn/motion/control/cbs/pair_matching/triangle_free_cycle_opportunity.h) satisfait le contrat d’éligibilité et la composition centrale l’injecte. Observations mathématiques toujours payées |
| Raffinement retenu CBS | [contrat de raffinement](../modules/rgn-engine/internal/rgn/motion/control/cbs/pair_matching/matching_refinement_contract.h), [preuve objectif](../modules/rgn-engine/internal/rgn/motion/control/cbs/pair_matching/matching_objective_proof_contract.h), [composition](../modules/rgn-engine/internal/rgn/motion/control/cbs/matching_refinement.h), [opportunité](../modules/rgn-engine/internal/rgn/motion/control/cbs/pair_matching/retained_identity_opportunity.h), [borne](../modules/rgn-engine/internal/rgn/motion/control/cbs/coupling_bounds/retained_assignment_bound.h) | [Conversion unaire](../modules/rgn-engine/internal/rgn/motion/control/cbs/coupling_bounds/exact_unary_arrival_units.h) et [graphe entier](../modules/rgn-engine/internal/rgn/motion/control/cbs/coupling_bounds/integer_weight_assignment_bound.h) sous [contrats](../modules/rgn-engine/internal/rgn/motion/control/cbs/coupling_bounds/integer_weight_graph_bound_contract.h), stratégies possédées/injectées au collecteur ; provenance de cache séparée du calcul, affectation/cycles uniques, [cinq catégories](../test/benchmarks/reports/cbs-shared-graph-kernel-20261006/README.md). [Réemploi canonique privé et observation des intervalles](../test/benchmarks/reports/cbs-canonical-reuse-20261006/README.md) : index16 sur pile, source/cache/minimum/domaine/composition sous contrats et kernels injectés ; buffers privés supprimés mais coût encore refusé ; observer de bandes distinct de son I/O et analyse hors moteur, quatre unités strictes≤17, aucune activation. [Filtre de couverture privé et diagnostic courant](../test/benchmarks/reports/cbs-cover-diagnosis-20261006/README.md) : kernel pur, contrat et stratégie possédée séparés, dominance sans heap ni lecture physique,623 raffinements évités mais coût total refusé ; observer allocation-free et I/O séparée, quatre unités strictes ; aucune activation. [Historique hérité PMR16 privé refusé](../test/benchmarks/reports/cbs-inherited-history-refused-20261006/README.md) : contrats/transaction/plancher/composition séparés, source canonique conservée, coût de travail/mémoire trop élevé ; aucune activation. Domaine propriétaire des politiques injectées ; fold en mots primaire et maximum des bornes complètes. Métadonnées readonly empruntées distinctes des coûts payés ; inconnue=demande0, noPath uniquement sur observation complète payée. Objectif exact immuable/0..64, matrice et workspace PMR temporaires ; lectures pures, checks du kernel au plus64 lectures, refus numériques/capacité explicites. Aucun mode public/ABI/Java ajouté ; solveur rectangulaire possédé/injecté, préférence libre sélectionnée dans la composition centrale, aucun départage spécifique dans le collecteur |
| Certification entière de cycles | [kernel et contrat des vues](../modules/rgn-engine/internal/rgn/framework/math/integral_permutation_cycle_floor.h), [régression CI](../modules/rgn-engine/tests/assignment_cycle_floor_fixture.h), [preuves](../test/benchmarks/reports/integral-cycle-floor-20261006/README.md) | Vues immuables const/noexcept empruntées, permutation vérifiée avant tout poids, somme des ceilings par cycle disjoint sur demandes entières ;0..64 et débordements/refus explicites. Aucune allocation/navigation/feasibility/potentiel flottant ; le consommateur certifie objectif et poids. Framework isolé et matcher partagé, consommateur CBS qualifié dans son [périmètre retenu](../test/benchmarks/reports/cbs-retained-assignment-20261006/README.md) |
| Affectation rectangulaire | [contrats domaine/politique](../modules/rgn-engine/internal/rgn/framework/assignment/linear_assignment_contract.h), [étendue/stockage](../modules/rgn-engine/internal/rgn/framework/assignment/linear_assignment_workspace.h), [kernel](../modules/rgn-engine/internal/rgn/framework/assignment/primal_dual_assignment.h), [formation consommatrice](../modules/rgn-engine/src/planning/coordination/navigation_formation.cpp), [preuves](../test/benchmarks/reports/shared-assignment-20261006/README.md) | Coûts non négatifs/infini et contrôle empruntés sur snapshot stable, départage injecté, six allocations query-local historiques avec allocator fourni/PMR comptabilisé ; forme admise avant sentinel. Pas de géométrie/ABI/callback retenu ; composition injecte la politique, consommateurs certifient objectif/publication. Potentiels non finis refusés, précision numérique appartient au contrat du consommateur ; [kernel unique](../modules/rgn-engine/internal/rgn/framework/assignment/primal_dual_kernel.h), [contrat de départage](../modules/rgn-engine/internal/rgn/framework/assignment/column_preference_contract.h), ordre ascendant historique et [préférence libre](../modules/rgn-engine/internal/rgn/framework/assignment/free_column_assignment.h) possédés. CBS injecte la préférence libre ; formations gardent les traces historiques. Optimum/capacité/annulation communs, [cinq catégories](../test/benchmarks/reports/cbs-free-column-20261010/README.md) Protocole statique de travail indépendant du départage :`preserve` conserve les traces historiques ;`omitZero` garde un checkpoint par pas nul et retire uniquement les écritures sans effet. Préférence libre CBS optée à la composition,ordre ascendant inchangé ;workspace frais et finitude des pas non nuls sous contrat. [Régression et ressources](../test/benchmarks/reports/assignment-zero-potentials-20261016/README.md) |
| Sélection du travail de matching CBS | [contrat](../modules/rgn-engine/internal/rgn/motion/control/cbs/pair_matching/work_eligibility_contract.h), [adaptateur physique](../modules/rgn-engine/internal/rgn/motion/control/cbs/pair_matching/physical_pair_work.h), [parcours partagé](../modules/rgn-engine/internal/rgn/motion/control/cbs/coupling_bounds/first_positive_disjoint_groups.h), [preuves](../test/benchmarks/reports/cbs-pair-work-20261006/README.md) | Après admission de travail/membre libre et avant coûts/certificats, nœud const. False décline une contribution, ne certifie ni clearance/faisabilité/noPath. Géométrie chez le domaine, kernel/somme/validation communs ; injection par clique, aucun pool/callback retenu ni mode/ABI Java |
| Matching de borne CBS | [contrats](../modules/rgn-engine/internal/rgn/motion/control/cbs/pair_matching/matching_contract.h), [groupes](../modules/rgn-engine/internal/rgn/motion/control/cbs/coupling_bounds/disjoint_group_contract.h), [parcours unique](../modules/rgn-engine/internal/rgn/motion/control/cbs/coupling_bounds/first_positive_disjoint_groups.h), [exact](../modules/rgn-engine/internal/rgn/motion/control/cbs/pair_matching/exact_dyadic_disjoint.h), [conservateur](../modules/rgn-engine/internal/rgn/motion/control/cbs/pair_matching/first_positive_disjoint.h), [gain réel](../modules/rgn-engine/internal/rgn/motion/control/cbs/coupling_bounds/pair_real_cost_gain.h), [plancher](../modules/rgn-engine/internal/rgn/motion/control/cbs/coupling_objective_floor.h), [composition](../modules/rgn-engine/internal/rgn/motion/control/cbs/pairs/pair_matching.h) | La composition fournit au domaine la stratégie exacte uniquement avec preuve complète du même objectif/snapshot ; encadrement générique sinon, certificat entier à deux termes consommé directement. Normalisation avant gel, PMR query-local détruit au retour/refus, budgets et slots64 inchangés ; aucune géométrie, callback ou mode ABI dupliqué |
| Préparation/support des routes CBS | [contrats](../modules/rgn-engine/internal/rgn/motion/control/cbs/routes/support_contract.h), [collecteur](../modules/rgn-engine/internal/rgn/motion/control/cbs/routes/complete_route_support.h), [normalisation](../modules/rgn-engine/internal/rgn/motion/control/cbs/routes/route_support_normalization.h), [minimum unaire](../modules/rgn-engine/internal/rgn/motion/control/cbs/routes/route_mask_departure.h), [domaine relatif](../modules/rgn-engine/internal/rgn/motion/control/cbs/domains/relative.h) | `ReservationCbsDomain::prepare` normalise uniquement les nœuds non admis, clés ensuite immuables ; preuves complètes noPath sur snapshot/fenêtre et départ nul, inconnus conservés. Collecteur fixe 1 024 octets stack, aucun callback/indice/allocator retenu ; réduction stricte puis matching/objectifs communs, refus sans publication, aucun mode ABI ajouté |
| Admissions de recherche CBS | [contrats](../modules/rgn-engine/internal/rgn/motion/control/cbs/search/contract.h), [travail](../modules/rgn-engine/internal/rgn/motion/control/cbs/execution_admission.h), [arrivée](../modules/rgn-engine/internal/rgn/motion/control/cbs/arrival_objective.h), [points](../modules/rgn-engine/internal/rgn/motion/control/cbs/point_admission.h) | Concepts exigés par le contexte commun ; contrôles/callback/compteur empruntés, objectif final repos partagé, aucune allocation ni publication ; existence bool/contact optionnel sous le même port sans consommer le temps |
| File Open et ordre CBS possédés | [port Open/Factory](../modules/rgn-engine/internal/rgn/planning/coordination/frontier/open_contract.h), [ordre](../modules/rgn-engine/internal/rgn/planning/coordination/frontier/order_contract.h), [factory de recherche](../modules/rgn-engine/internal/rgn/planning/coordination/frontier/search_factory_contract.h), [factory heap](../modules/rgn-engine/internal/rgn/planning/coordination/frontier/binary_heap_factory.h), [ordre exact](../modules/rgn-engine/internal/rgn/motion/control/cbs/search/exact_order.h), [port focal](../modules/rgn-engine/internal/rgn/planning/coordination/frontier/focal_contract.h), [file focal](../modules/rgn-engine/internal/rgn/planning/coordination/frontier/focal.h), [contrat de famille](../modules/rgn-engine/internal/rgn/motion/control/cbs/search/contract.h), [catalogue de recherche](../modules/rgn-engine/internal/rgn/motion/control/cbs/search/algorithms.h), [heap exact](../modules/rgn-engine/internal/rgn/planning/coordination/frontier/binary_heap.h), [admission](../modules/rgn-engine/internal/rgn/planning/coordination/cbs_frontier.h), [preuves](../test/benchmarks/reports/cbs-open-contract-20261007/README.md) | Owner query-local PMR non copiable/mobile, comparateur possédé par valeur, factory empruntée uniquement à la construction et élision garantie ;port substituable push/pop/empty/clear. Admission/quota/clés/rebind restent dans CbsFrontier ;CBS physique et MAPF gardent leurs domaines et garanties. Factory liée aux types par valeur possédée ;racine/admission enfant dans le moteur commun22→11. [Preuves de composition](../test/benchmarks/reports/cbs-search-composition-20261007/README.md). Familles publiques exact/boundedArrival (ABI1.124), implémentations séparées et configuration possédée ;[preuves publiques](../test/benchmarks/reports/cbs-bounded-public-20261007/README.md). EES et ses ports exclusifs retirés ; sélection des conflits au retrait sous le contrat existant, sans modèle appris ni observation retenue. Identité2 refusée. [Preuve du retrait](../test/benchmarks/reports/cbs-ees-removal-20261009/README.md). Heap exact/ordre/allocations historiques conservés ;clear libère les payloads et peut garder la capacité |
| Rétention des états CBS développés | [contrat](../modules/rgn-engine/internal/rgn/motion/control/cbs/search/retention/contract.h), [clé possédée](../modules/rgn-engine/internal/rgn/motion/control/cbs/canonical_search_key.h), [nœud entier](../modules/rgn-engine/internal/rgn/motion/control/cbs/search/retention/whole_node.h), [clé complète](../modules/rgn-engine/internal/rgn/motion/control/cbs/search/retention/canonical_key.h), [composition](../modules/rgn-engine/internal/rgn/motion/control/cbs/node_retention.h), [frontière partagée](../modules/rgn-engine/internal/rgn/planning/coordination/cbs_frontier.h) | Politique statique après tous les enfants, options/contraintes immuables complètes ; extraction avant move noexcept, même set node handle/PMR propriétaire, chevauchement payé, aucun travail/réadmission. Allocation refusée, alias forts et move throwing gardent le nœud ; frontier vide sans allocation. Préconditions série, équivalence/nonthrowing/pas d’alias faible/raw ni réentrance ; résultat explicite. MAPF conserve sa clé propre, aucun mode ABI ou algorithme de route dans cette gestion de propriété |
| Préparation géométrique du suivi | [tracking_intent.h](../modules/rgn-engine/internal/rgn/motion/following/tracking_intent.h), [follower](../modules/rgn-engine/src/motion/following/navigation_path_follower.cpp) et [trajectory_tracking.h](../modules/rgn-engine/internal/rgn/motion/following/trajectory_tracking.h) | `TrackingIntent`/`TrackingApproach` : proposition géométrique et borne d'approche, jamais certificat. Le follower compose observation de curseur, sélection statique et préparation ; [steering_visibility.h](../modules/rgn-engine/internal/rgn/motion/following/steering_visibility.h) partage les prédicats/sommes/distances purs. `normalizedSteeringDirection`/`cornerSteeringDirection` proposent la bissectrice extérieure3D des jambes, sans axe vertical, allocation ou autorité. [Sept contrats et parcours physiques](../test/benchmarks/reports/corner-aperture-20261031/README.md). Les samplers ordinaire et de coin retenu utilisent le même contrat optionnel et le même oracle/budget ; seule une observation ultérieure consomme le coin. `SteeringRefinement` porte un waypoint exact du même espace pour la seule avant-dernière requête : préfixe de bissections et origine finale conservés, aucun grant ou curseur consommé. [Refus avant fit et régressions](../test/benchmarks/reports/intent-refusal-20261031/README.md). Aucun nouvel owner ou état retenu. [Qualification ciblée](../test/benchmarks/reports/retained-corner-continuation-20261031/README.md). `TrackingPreference` est la valeur cap/vitesse préparée par `TrackingIntent::preference` : aperçu filtré sans support retenu, cible/vitesse géométriques avec support physique, caps d'approche et de corde conservés. Orientation/dynamique/publication restent au contrôleur/exécuteur ; ancien helper de vitesse retiré. [Ownership et refus conservés](../test/benchmarks/reports/tracking-preference-20261028/README.md). Le producteur possède aussi l'endpoint terminal visible/ordonné via `setTerminal`, partagé avec la courbe ; un preview/intermédiaire ne l'accorde pas. `ControllerIntent` transporte ces faits privés sans rétention. `control/arrival/terminal_response.h` propose une réponse discrète à état complet O(1), sans allocation ni nouveau quota ; contrôleur/certificats/exécuteur gardent leurs autorités. `following/trajectory_tracking.cpp` partage la borne énergétique de courbure avec sa distance d’arc ; `control/velocity_intent.h` possède `ExactRestCapture`/`prepareExactRestCapture`, calcul pur de zéro vitesse puis relâchement d’accélération à position constante, réutilisé par la préparation et le contrôleur. Aucun grant de support/publication ni nouveau rollout ; [preuves](../test/benchmarks/reports/tracking-curvature-capture-20261028/README.md). Direction, borne géométrique et réponse terminale sont des étapes pures séparées ; [qualification](../test/benchmarks/reports/terminal-response-20261027/README.md). Un index privé conserve le virage retenu après avance du curseur, jusqu'au passage observé de son plan entrant ou sortie de l'horizon utilisateur ; copie/rollback dans `ControllerTrackingState`. O(D+1) pour D doublons entrants, O(1) mémoire, aucun nouvel oracle/allocation. Préparation source O(K), coûts de support/prévision séparés. Source immuable, autorité inchangée ; tailles C++ 368/760, transports conservés. Noyau hérité cognitif 113 et autres scans partiels sous ARCH-001 ; [preuves et limites](../test/benchmarks/reports/retained-approach-frontier-20261027/README.md) Le helper privé `representableIntentVelocity` du contrôleur conserve une intention déjà mobile ; la correction commune sur son rayon reste réservée au déplacement entièrement perdu par arrondi. La correction cartésienne partielle reste après filtrage sous certificat partagé ; aucune permission latérale ajoutée au suivi orienté. Calcul pur partagé par préparation ordinaire/terminale, sans nouvel owner public ; [preuves et limites](../test/benchmarks/reports/controller-intent-representation-20261029/README.md) |
| Visibilité des cibles de suivi | [steering_visibility.h](../modules/rgn-engine/internal/rgn/motion/following/steering_visibility.h), consommé par le follower discret et `movement_controller.cpp` | Contrat statique de sampler et oracle `TrajectoryConstraint` empruntés ; origine optionnelle possédée par valeur immuable, longueur du raccord décomptée avant le preview, certifiée dans les mêmes R+1 sondes. Projection de la jambe active dans son propriétaire discret, sans allocation ni changement de curseur/ABI |
| Projection du suivi de courbe | [trajectory_projection.h](../modules/rgn-engine/internal/rgn/motion/following/trajectory_projection.h), consommé par `movement_controller.cpp` | Projection continue dans la fenêtre ordonnée, sans allocation ni oracle ; indépendante du rayon d'arrivée, progression monotone portée par le contrôleur |
| Lecture de position des courbes | [position_sampling.h](../modules/rgn-engine/internal/rgn/motion/trajectory/position_sampling.h), implémenté dans [navigation_trajectory_sampling.cpp](../modules/rgn-engine/src/motion/trajectory/navigation_trajectory_sampling.cpp) et consommé par la projection | Contrat privé de valeur empruntant une courbe immuable : même présence et mêmes bits de position que la lecture complète, garde de frame partagé ; seule la courbure non retournée est omise. Localisation commune O(log A) pour A échantillons d’arc, frame O(1), sans cache/allocation/oracle ni changement d’ABI ou de réglage. Lecture complète conservée pour les cibles et l’anticipation de courbure. Contrat testé par la cible interne dédiée `rgn.trajectory-position`, sans exposer les headers privés aux tests publics de lissage ; qualification ciblée sous PLAN-001/ARCH-001 : 107 contrats par plateforme, oracle bit à bit, replays/benchmarks et quatre profils ; [périmètre et limites](../test/benchmarks/reports/trajectory-position-read-20261019/README.md) |
| Préparation du corps piloté | [navigation_driven_motion.cpp](../modules/rgn-engine/src/motion/control/navigation_driven_motion.cpp), [pas privé](../modules/rgn-engine/internal/rgn/motion/control/preparation/driven_step.h), [contrat public du reçu](../modules/rgn-engine/include/rgn/motion/control/navigation_driven_step_receipt.h) | Calcul backend/parking puis suivi/support/publication partagés. `prepareDrivenStep` compose maintenant un sélecteur privé `IDrivenIntentSelection` après intention native et avant modèle : corps, différé sans publication, capacité indisponible. Le SDK garde le sélecteur nul ; Lab choisit son protocole terminal complet avant fit. Origine vide et suivi restauré sur différé/refus/exception ; admission physique toujours extérieure. [Quatre contrats par OS et observations conservées](../test/benchmarks/reports/terminal-intent-selection-20261031/README.md). Le pas consomme `IMotionDriverRollout` ; l’entrée publique compose le stateless et conserve son anticipation. `ControllerStepTransaction` garde le checkpoint sans copie de géométrie ; admission extérieure requise si le candidat dépend encore du read-set/permissions de l’hôte. Origine vidée avant travail et donnée seulement au candidat complet, sans autorité physique. [Six contrats, quatre catégories et limites](../test/benchmarks/reports/driven-step-composition-20261031/README.md). Le [refus physique prédit](../test/benchmarks/reports/ground-prefix-braking-20261101/README.md) choisit désormais le freinage transitoire commun avant fit pour chemin discret ou trajectoire retenue, y compris les polylines optimisées ; aucune preuve de continuation future ni nouvelle autorité déduite. Six contrats directs par OS,60 variantes natives/cinq catégories et96 anciens parcours passants ; deux traces anciennes modifiées par OS,matrice corporelle14/15 dans cette preuve datée ; elle termine ensuite15/15 avec la [continuation d’arrêt retenue](../test/benchmarks/reports/ground-tracking-stop-20261101/README.md), sans qualification physique publique. |
| Producteur de candidat piloté et admission réservée | [driven_response.h](../modules/rgn-engine/internal/rgn/motion/control/preparation/driven_response.h), [navigation_reserved_driven_movement.cpp](../modules/rgn-engine/src/motion/control/navigation_reserved_driven_movement.cpp) | `IDrivenMovementPreparation` emprunte un producteur synchrone sans World ni autorité ; l’adaptateur modèle réutilise le driver existant. Admission de réservation,attente explicite et transaction du curseur restent communes,travail conservé après refus et exception brute. Deux CTests avant/après par OS,30 substitutions/cinq catégories,huit revues et36 anciennes lignes exactes ; aucun nouveau port public ni cadre Engine parallèle. Le [contexte Engine injecté](../test/benchmarks/reports/engine-preparation-context-20261101/README.md) emprunte maintenant un tuple producteur/réglages/observation ; seule la composition lit le modèle public. Aucun tuple ni provider ne s’échappe de l’update,suivi/attente/admission/reçus inchangés,aucun état par agent ajouté. Capture physique Lab vers cette admission encore à qualifier. [Contrat et limites](../test/benchmarks/reports/driven-preparation-owner-20261101/README.md). |
| Reçu du pas service piloté | [navigation_driven_step_receipt.h](../modules/rgn-engine/include/rgn/motion/control/navigation_driven_step_receipt.h), [navigation_service.h](../modules/rgn-engine/include/rgn/engine/session/navigation_service.h), [movement_command.cpp](../modules/rgn-engine/src/engine/session/execution/movement_command.cpp) | Surcharge publique `drive(..., receipt)` sur le propriétaire existant : origine et certificat optionnel, capturés avant changement du curseur. Absence sans proposition applicable, acquittement observé distinct d’une prédiction. Préparation, admission et quotas gardent leurs propriétaires. Ancien accès privé supprimé ; C et Java exposent le reçu en ABI1.141, consommateur Studio raccordé dans son périmètre, application physique encore ouverte. [Qualification](../test/benchmarks/reports/driven-public-contract-20261030/README.md). |
| Reçu du pas façade | [navigation_engine.h](../modules/rgn-engine/include/rgn/engine/navigation_engine.h), [service_step.h](../modules/rgn-engine/internal/rgn/engine/execution/service_step.h), [step.cpp](../modules/rgn-engine/src/engine/execution/step.cpp) | Surcharge publique `drive(..., receipt)` : sortie vidée avant callbacks et reçu local jusqu’à la frame finale applicable. `executeServiceStep` sélectionne une seule commande du service ; file, async et publication gardent leurs propriétaires. Accès ami supprimé, aucun état retenu ni autorité physique ; pas de dépendance Runtime vers façade. [Qualification](../test/benchmarks/reports/driven-public-contract-20261030/README.md). |
| Admission physique synchrone ou différée | [avoidance/intents](../modules/rgn-engine/internal/rgn/motion/avoidance/intents), [contrat public](../modules/rgn-engine/include/rgn/motion/avoidance/prepared_avoidance_intents.h) | `IntentStep`, `IntentRuntime`, `IPhysicalAvoidanceStep` et `IPhysicalAvoidanceIntents` ; capture, prévision et certificat final communs. La capture conserve ses étapes privées dans le même propriétaire : préflight worker, admission/copie du graphe et premières commandes sous read-set ; aucun nouveau wrapper public ou état retenu. [Composition et retour ciblé](../test/benchmarks/reports/intent-capture-pipeline-20261022/README.md). Reprise : support du MotionPlan et preview utilisateur emprunté via [ControllerIntentAccess](../modules/rgn-engine/internal/rgn/motion/control/controller_intent_access.h). [Qualification ciblée](../test/benchmarks/reports/ground-intent-continuation-20261015/README.md) |
| Enveloppe corporelle axiale | [contrat de valeur](../modules/rgn-engine/internal/rgn/motion/constraints/axial_body_projection.h), [certificat](../modules/rgn-engine/internal/rgn/motion/avoidance/intents/intent_forecast_collision.h) | Observation par valeur de la forme réelle ; projection exacte par suppression de coordonnée. Le certificat de paire réutilise l’oracle continu commun, conserve sa réserve numérique et charge chaque appel au quota existant. Remplacement terminal et réutilisation doivent préserver toutes les enveloppes. Capacités absentes : preuve sphérique conservée ; aucune rotation hôte prédite. |
| Publication de frame Studio | [runner](../modules/rgn-studio/include/rgn_editor/runner) | `FramePublication` conserve les métadonnées visibles ; `RunnerIntentStep` possède, annule et joint le travail natif avant libération. Son attente de complétion prend une échéance choisie par le propriétaire, garde le ticket et ne publie rien ; `Runner::step` conserve les contrôles finaux. `stepFrame` compose ses phases privées `finishPendingFrame`, `prepareOrdinaryFrame` et `updateArrivalRecovery` ; `FrameReadiness` rapporte seulement le fait local, sans nouveau budget, état retenu ou autorité. Poll GUI et attente explicite partagent le même future, sans prévision recopiée ni pool supplémentaire. [Contrats et coût](../test/benchmarks/reports/studio-intent-completion-20261019/README.md) |
| Monde, terrain et algorithmes de navigation | [world](../modules/rgn-engine/include/rgn/world), [navigation](../modules/rgn-engine/include/rgn/navigation), [planning](../modules/rgn-engine/include/rgn/planning) | Contrats et implémentations restent dans leur domaine propriétaire |

Le certificat initial de cohorte partage son premier témoin sous forme de
`StationaryCohortInitialConflict`, valeur C++/Java sans propriétaire de trajectoire.
Le même scan de `guidance/cohort_certificate` produit le reçu ; `cohort_preparation`
le conserve sur refus, FFI/Java/rapport Studio transportent les indices dans
leurs espaces d'entrée. Aucun consommateur ne refait le prédicat géométrique.
[Contrat](stationary_cohort_preparation.md).

## Adaptateurs et consommateurs

| Besoin | Emplacement |
| --- | --- |
| Binding C et helpers de transport | [Carte FFI](../modules/rgn-engine/src/ffi/readme.md) : souspackages métier et `ffi/framework/{ownership,transport,execution}` |
| C : préfixes de sortie extensibles | [structure_access.h](../modules/rgn-engine/internal/rgn/ffi/framework/transport/structure_access.h) : validation/présence de champs et `writeStructurePrefix`, capacité du buffer conservée et octets futurs intacts ; la feature compose ses groupes optionnels, sans algorithme dans le transport |
| Java : cycle de vie, emprunts, contrôles d'exécution | [runtime](../modules/rgn-java/src/main/java/fr/vriege/rgn/runtime) ; notamment `NativeResource` et `ExecutionControl` |
| Java : allocation et en-têtes ABI | [framework/memory](../modules/rgn-java/src/main/java/fr/vriege/rgn/internal/framework/memory) : `NativeStructures`, sans dépendance aux politiques métier ; garde `java-transport-boundaries` |
| Java : conversions des valeurs métier | Codecs dans `internal/{query,world,ground,surface,engine,motion/{profile,trajectory,control,steering}}` ; géométrie partagée dans `NativeGeometry`. L'ancienne façade `NativeMemory` est supprimée |
| Java : chargement, layouts et ownership des callbacks | [framework](../modules/rgn-java/src/main/java/fr/vriege/rgn/internal/framework) : `loading`, `abi`, `ownership`, `memory`, sans dépendance métier |
| Java : appels FFM | [Carte des 46 familles](../modules/rgn-java/src/main/java/fr/vriege/rgn/internal/calls/README.md) ; bootstrap/statuts/handles partagés dans `calls/runtime/NativeCallContext`, composition typée dans `NativeFunctions` |
| Java : mécanisme d'invocation FFM | [framework/invocation](../modules/rgn-java/src/main/java/fr/vriege/rgn/internal/framework/invocation) : `NativeDowncalls`, signatures et invocation sans dépendance SDK ; erreurs hôtes conservées |
| Java : adaptateurs par fonctionnalité | [internal](../modules/rgn-java/src/main/java/fr/vriege/rgn/internal) : `query`, `planning`, `coordination`, `motion`, `world`, `ground`, `surface`, `engine`, `inspection`, `archive` ; [dépendances autorisées](../modules/rgn-java/internal-packages.json) |
| Studio : écriture atomique JSON | [framework/io](../modules/rgn-studio/include/rgn_editor/framework/io), cible `rgn_editor_io` sans modèle ni SDK natif |
| Studio : verdicts et export des rapports | [reporting](../modules/rgn-studio/include/rgn_editor/reporting) : valeurs liées sans scène/runner, export séparé comme adaptateur ; identités de cause `RunFailureCode`/`RunFailureKind` possédées par les valeurs, noms de rapport stables et extensions inconnues conservées ; classification pure des seules stagnations par prédicat typé, poursuite bornée explicite dans [RunExecution](../modules/rgn-studio/include/rgn_editor/run_execution.h), échecs immuables et état terminal observé distinct du verdict |
| Studio : comparaison des observations de cohorte | [campaign/progress.py](../modules/rgn-studio/campaign/progress.py), contrat pur partagé ; [CLI](../modules/rgn-studio/compare_crowd_progress.py) exige des scènes identiques. La comparaison entre politiques ne certifie pas leurs entrées : relation à prouver séparément, horloges/cohortes et résultats individuels protégés, sûreté et verdicts natifs distincts. [Qualification ciblée](../test/benchmarks/reports/ground-cohort-comparison-20261020/README.md) |
| Studio : noms de champs persistés | [catalogue propriétaire](../modules/rgn-studio/serialization/keys.json), [générateur et contrat](../modules/rgn-studio/serialization/README.md) ; constantes C++ privées par format, rapport Python issu de la même déclaration, 19 macros surveillées et propriétaires de champs dynamiques référencés ; couches à clé stable séparée du libellé ; aucun réglage ou dispatch dans le catalogue |
| Studio : édition et persistance des scènes | [scene](../modules/rgn-studio/include/rgn_editor/scene/README.md), `rgn_editor_scene`, sans Runner/Jolt ; document, édition, historique et codecs sous leur propriétaire ; [codec de formations](../modules/rgn-studio/src/serialization/formation_json.h) à candidat privé et publication finale unique |
| Studio : contrôles de routage de graphe | [incremental_controls.h](../modules/rgn-studio/include/rgn_editor/panels/incremental_controls.h), adaptateur GUI partagé par acteur et guidance ; configuration empruntée, aucune recherche ni substitution de backend. La politique [ArrivalPlacementPolicy](../modules/rgn-studio/include/rgn_editor/coordination/arrival/placement.h) possède le choix optionnel indépendant ; omission = héritage, requête préparée copiée avant callback, codec partagé pour les plafonds entiers. |
| Studio : admission des agents | [préparation](../modules/rgn-studio/src/runner/preparation/README.md) : orchestration Runner ; observations et admission de modèles sous `actors/runtime`, registre natif partagé |
| Studio : propriétés et états des agents | [actors](../modules/rgn-studio/include/rgn_editor/actors) : configuration indépendante de Document ; état sous `runtime` indépendant du Runner |
| Studio : réglages hôtes des actions | [ActorActionSettings](../modules/rgn-studio/include/rgn_editor/actors/actions/settings.h) : défauts du schéma partagé, validation de données indépendante du Runner ; codec acteur et panneau empruntent ce propriétaire. ActionSession consomme délai/budgets/dégagement et la permission de projection ; son helper emprunte INavigationProvider. Le calcul pur ActorActionSettings::permitsAccessProjection applique un rayon utilisateur en cellules, distinct de l’incertitude native ; aucun certificat du corps. ActionTrajectory consomme gravité/échantillonnage. Le contrôleur garde son unique tolérance publique. Le service natif possède le cycle de vie ; aucune nouvelle autorité. |
| Lab : orchestration et témoin composé | `rgn_lab_runner` possède `runLab`/télémétrie, partagé par CLI et test composé ; `rgn_lab_world` reste le propriétaire physique. `tests/support/update_witness` porte le contrat synchrone de capture/faute après vrai update, dans le seul lien des tests. [Preuves et limites](../test/benchmarks/reports/lab-runner-composition-20261029/README.md). |
| Registration Jolt des outils | [bail partagé](../test/runtime/jolt/include/rgn/test_runtime/jolt_runtime.h), [contrat](../test/runtime/jolt/README.md), `rgn_jolt_runtime` | Ressource commune sans SDK/algorithme : acquisition/libération synchronisées, Factory possédée jusqu’au dernier bail ou Factory hôte empruntée. Corps/maillages/jobs détruits avant le bail ; callbacks hôtes complets conservés, configuration partielle refusée. Lab et Studio composent ce propriétaire ; anciennes registrations concurrentes retirées. |
| Lab/Studio : admission numérique du terrain | [Terrain](../test/lab/src/terrain.cpp), [boîtes](../test/lab/src/geometry/box.cpp) | Cellule de lattice et hauteur spectrale sont des propositions pures vérifiées ; sommets finis sous contrat partagé de boîte. Le constructeur admet uniquement les échantillons/triangles finis et stocke un certificat immuable O(1). Lookup invalide→NaN ; World refuse une proposition d’obstacle non représentable avant toute mutation/avance. Aucune nouvelle autorité ou stratégie ; [preuves et limites](../test/benchmarks/reports/terrain-derived-inputs-20261029/README.md). |
| Lab/Studio : terrain et entrées physiques | [Terrain](../test/lab/include/rgn/test_lab/terrain.h), [PhysicsWorld](../test/lab/include/rgn/test_lab/physics_world.h) | Terrain expose une vue de données immuables partagées ; copies O(1), moves standards, références épinglées par le consommateur. World capture Agent/Obstacle et le terrain dans un candidat Jolt privé, puis swap synchrone après succès ; refus conservant l’ancien monde. Aucune lecture de Scenario vivant pendant le pas, aucune nouvelle autorité Native. L’adaptateur porte aussi l’[inverse de masse représentable](../test/benchmarks/reports/lab-mass-admission-20261029/README.md) et le [contrat commun de bornes agent/obstacle](../test/benchmarks/reports/lab-shape-admission-20261029/README.md) : bornes locales/posées, endpoints/centre/taille finis ; cible mobile refusée avant mutation via le même propriétaire pur. Pas de certificat universel du solveur. [Contrat,preuves et limites](../test/benchmarks/reports/lab-owned-inputs-20261029/README.md). |
| Lab : lecture géométrique actuelle du terrain | [physics/terrain_contact.h](../test/lab/include/rgn/test_lab/physics/terrain_contact.h), [JoltPhysicsContext](../test/lab/src/physics/jolt_context.cpp) | Requête à précisions/préférence obligatoires, snapshots des corps/formes réellement retenus, zéro marge de séparation ; collector Jolt local O(1) sans historique de contacts. Lecture possible au sommeil et après remplacement de source, sans Update/réveil ni grant de support. Le diagnostic Ground consomme le même contrat ; [qualification et limites](../test/benchmarks/reports/ground-contact-source-20261030/README.md). Le [diagnostic des deux hôtes](../test/benchmarks/reports/ground-execution-gap-20261030/README.md) distingue réponse physique, intégration exacte et enveloppe baked complète ; aucune de ces lectures ne remplace un modèle de réponse future. |
| Lab : préparation pure d’actuation | [physics/velocity_servo.h](../test/lab/include/rgn/test_lab/physics/velocity_servo.h), [reçu partagé](../test/lab/include/rgn/test_lab/physics/step.h) | `prepareVelocityServo` propose une force finie ou le refus typé historique ; vecteurs/scalaires copiés, aucun corps, Jolt, callback ou état retenu. Calcul O(D)/stockage O(D), D=3 ; aucune autorité de mouvement ni certificat de contact. World compose cette préparation puis applique/observe une seule fois ; `actuationObservation()` capture sous le même propriétaire les paramètres réels du corps et les entrées utilisateur dans `PhysicsActuationObservation` (`physics/step.h`), sans référence retenue ni grant de support/fraîcheur. Le pas consomme cette même lecture ; ancien bloc de lecture retiré. [Qualification et limites du modèle](../test/benchmarks/reports/ground-response-composition-20261029/README.md) ; le scénario possède maintenant gravité, amortissement et plafond de vitesse issus du schéma, et la lecture inclut la force accumulée réelle. Le garde Jolt vérifie le calcul libre et les bornes avant mutation, sans certificat de contact ni application de cette pose prévue. [Configuration/admission qualifiée](../test/benchmarks/reports/lab-actuation-config-20261030/README.md). Autres réglages manuels encore ouverts ; façade réexportant les types existants, ancienne formule retirée du pas. [Qualification et limites](../test/benchmarks/reports/lab-servo-preparation-20261029/README.md) |
| Lab : actionnement de scène possédé | [jolt_scene_step.cpp](../test/lab/src/physics/jolt_scene_step.cpp), `JoltPhysicsContext` ; observations corporelles valeurs via le lecteur Jolt partagé, commandes supplémentaires sous span emprunté pour un appel sérialisé. Même contrat statique `PhysicsSceneStepBackend`, ordre des forces, invalidations, unique Update et reçu final ; aucun registre ou grant retenu. Son adaptateur de pas collectif ne lit/verrouille ni ne stage directement ces corps. IDs dynamiques distincts, génération/scène et admission restent le contrat du producteur ; capacités/capture collective publique non qualifiées. [Dix contrats directs par OS, preuves et limites](../test/benchmarks/reports/jolt-scene-actuation-20261102/README.md). |
| Lab : monde physique partagé | [PhysicsWorld](../test/lab/include/rgn/test_lab/physics_world.h), `rgn_lab_world` ; entrées terrain/réglages possédées et hôte Jolt uniques pour LabRunner et le contrat Engine Ground. Permission de sommeil synchrone explicite, force bornée puis observations réelles ; Native conserve requête, plan/certificats/admission, seul l’hôte avance le corps. Contacts cumulés distincts d’une normale/support. [Sol plat et limites](../test/benchmarks/reports/ground-host-contact-20261028/README.md). Capture partagée après initialisation/tout update terminé, même en erreur ; refus avant backend sans nouvelle capture. [Observation et limites](../test/benchmarks/reports/lab-update-observation-20261029/README.md) ; [PhysicsStepResult](../test/lab/include/rgn/test_lab/physics/step.h) possède phase/cause/observation/durée/masque ; LabRunner consomme le reçu avant échec et publie la dernière frame finie sans retry. La [préparation/application interne](../test/benchmarks/reports/lab-step-preparation-20261030/README.md) passe maintenant par le [contrat de contexte privé](../test/lab/src/physics/context.h) : initialisation atomique et pas unique communs, composition dans `physics_world.cpp`, backend non déplaçable [JoltPhysicsContext](../test/lab/src/physics/jolt_context.h) et opérations dans `physics/jolt_context.cpp`. Même allocation/champs/lease/ordres physiques ; [quatre contrats, cinq catégories et limites](../test/benchmarks/reports/lab-context-owner-20261031/README.md). Le [calcul commun](../test/lab/src/physics/step_preparation.h) reçoit source/observation/temps explicites et le concept privé `PhysicsStepAdmission` ; `JoltStepAdmission` garde les lectures de forme paresseuses. Commande complète privée en valeurs (force/cible/activation/intervalle) ou refus, [quatre contrats et cinq catégories qualifiés](../test/benchmarks/reports/lab-step-context-20261031/README.md), sans mutation entre préparation et consommation sous le même appel sérialisé. Aucune capacité retenue publique ni seconde physique ; servo/sampling non recalculés à l’application. Bool step conserve un adaptateur à exécution unique ; [preuves ciblées](../test/benchmarks/reports/lab-step-receipt-20261029/README.md). Saturation réelle et physique continue restent ouvertes. |
| Lab : configuration de fixture Ground | [construction commune](../test/lab/tests/support/ground_world_fixture.h), [contrat](../test/lab/tests/support/ground_world_fixture_contract.h), [qualification ciblée](../test/benchmarks/reports/ground-fixture-setup-20261101/README.md) | Setup const synchrone sous concept avant Terrain/Engine/World ; même Scenario validé pour forme Native et propriétés physiques, wrapper historique identité, résultat possédé et exceptions sans retry.18 cas/cinq catégories par OS, trois seuls CTests par OS et96 anciens parcours exactement conservés. Aucun mode SDK ni correction des deux refus de la matrice étendue inférée. |
| Lab : capture et rejeu physiques privés | [contrat commun](../test/lab/src/physics/context.h), [JoltPhysicsBranch](../test/lab/src/physics/jolt_branch.h), [recorder et restauration](../test/lab/src/physics/jolt_branch.cpp) ; `PhysicsBranchReplay` orchestre restart/pas sous refus typés, testé par Jolt et adaptateur scripté. Source fermée/observations/temps possédés, worker préparé fourni, source lue seulement. `readObservation`/`clearBodies` restent chez le backend existant. Budget mémoire commun pour métadonnées/payload fixe ; worker/Jolt/géométrie/RSS hors portée. Ledger parent d’opérations sans refund, pas de quota CPU/solveur implicite. [Cinq catégories et limites](../test/benchmarks/reports/lab-branch-state-20261031/README.md). [Driver physique privé](../test/lab/src/physics/motion_driver_rollout.h) derrière `IMotionDriverRollout`, replay indexé commun sans tableau d’horizon ; mapping de contrôles en valeurs et offset centre/ancre choisis explicitement. Le [pas natif partagé](../modules/rgn-engine/internal/rgn/motion/control/preparation/driven_step.h) compose suivi/support et transaction sans recopier les algorithmes. Source linéaire dérivée des propriétés capturées, gravité réelle, refus/reçus conservés. [90 variantes et15 fits par OS](../test/benchmarks/reports/lab-driver-branch-20261031/README.md). Admission/fraîcheur et ressources de tentative sont maintenant composées par WorldAttempt privé décrit ci-dessous ; aucune capacité publique ou autorité transférée. Le [contrat de ressources](../test/lab/include/rgn/test_lab/physics/worker_resources.h) fournit l’admission substituable et les baux octets déclarés/instances/threads ; factory vide dans JoltPhysicsContext, sans recopier le maillage. Même ledger d’opérations avant préparation, aucun refund ; pools/géométrie/piles/RSS exclus. [Qualification ciblée](../test/benchmarks/reports/lab-worker-admission-20261031/README.md). Le [read-set privé](../test/benchmarks/reports/lab-source-readset-20261031/README.md) appartient aux mêmes contexte/branche : écritures backend fermées, identité/version avant mutation, contrôle source/horloge/observations sous crédit parent ; aucun grant ou World retenu par le stamp. La [tentative World](../test/lab/src/physics/world_attempt.h) possède branche par valeur, admission complète de capture et application terminale unique ; revalidation contre World, reçu/exception d’origine, aucun World emprunté retenu. Le bail transféré reste chez la branche ; [qualification ciblée](../test/benchmarks/reports/lab-world-attempt-20261031/README.md). Les [parcours Ground privés](../test/benchmarks/reports/ground-attempt-journeys-20261031/README.md) documentaient le témoin historique avant raccord terminal :35400 applications exactes par OS mais48 allers-retours incomplets. La qualification courante après composition figure ci-dessous. Le [témoin de sélection](../test/benchmarks/reports/driver-candidate-selection-20261031/README.md) enveloppe IMotionDriverRollout sans intégration supplémentaire :66 premières évaluations reproduites,96 CSV identiques ; provenance du but projeté et arrêt réel observés séparément. Le [témoin natif possédé](../test/lab/tests/support/driver_selection_observation.h) conserve désormais le premier minimum strict de violation :128 octets de source/accélération/contrôle/réponse/limites, sans callback supplémentaire ou historique de tous les appels. Il n’est ni sélection, support ni grant. [Douze variantes/cinq catégories et49 configurations ciblées](../test/benchmarks/reports/ground-refusal-contract-20261101/README.md), résultats/CSV/coûts exacts ; getter/rendu ne rappellent pas le provider. La source reste empruntée uniquement pendant l’observation, la copie de faits survit à tous ses producteurs. Le [consommateur terminal](../test/benchmarks/reports/ground-terminal-contract-20261031/README.md) lie l’arrivée au but résolu ;36 cas physiques par OS et témoin négatif original. Prévisions neutres sous ledger parent : repos15/15 mais14/15 hors but par OS, aucune application. La [continuation privée](../test/lab/src/physics/continuation.h) compose le replay avec un contrat statique de vérification par pas/terminal ; [adaptateur Ground](../test/lab/tests/support/ground_continuation.h) séparé, reçus initiaux/finaux et refus conservés, aucune autorité. Les [propriétés terminales](../test/benchmarks/reports/ground-continuation-properties-20261101/README.md) sont composées statiquement : `GroundContinuationSteps` possède les contrôles de pas, `GroundPhysicalContinuation<Rule>` choisit repos seul ou arrivée au but derrière le même port ; le repos ne constitue ni arrivée ni autorisation. Valeurs de règles possédées, emprunts synchrones, aucune duplication de replay ou d’autorité. Le [premier pas refusé possédé](../test/benchmarks/reports/continuation-witness-20261101/README.md) conserve index relatif, état/accélération précédents et reçu exact ; aucune nouvelle prévision/crédit pour expliquer le refus, aucun World retenu. [Qualification ciblée](../test/benchmarks/reports/physical-continuation-20261031/README.md). Le [préparateur terminal privé](../test/lab/tests/support/ground_terminal_candidate.h) réutilise la recherche bornée sous certificat de continuation, paramètres explicites. La [préparation commune typée](../test/benchmarks/reports/ground-sequence-purpose-20261101/README.md) compose `GroundSequencePurpose` avec le même noyau de recherche/replay ; `GroundSequenceCandidate<Sequence,Rule>` distingue arrêt physique et arrivée, et l’exécuteur existant porte la même règle. Aucun grant, destination fictive ou autorité ajoutée ; le [suivi avec arrêt retenu](../test/benchmarks/reports/ground-tracking-stop-20261101/README.md) compose maintenant `GroundTrackingSequence`, `GroundStoppingFamily` et `GroundContinuationJourney`. La fixture sélectionne la fabrique existante ; seul un acquittement exact retient le suffixe, revalidé avant chaque application World. `PhysicsBranchWork::withReserved` protège ses crédits sous un plafond synchrone/LIFO sans refund ; aucune seconde autorité, source ou allocation de World. 15/15 corps et48/48 anciens parcours par OS ; perturbations/dense/ports restent ouverts. La [sélection des échantillons entièrement certifiés](../test/benchmarks/reports/ground-terminal-selection-20261101/README.md) conserve le choix historique quand il est complet ; sinon une commande déjà certifiée est rejouée une fois, capture et crédits inchangés. Aucun certificat ancien ne remplace cette vérification finale. Le [diagnostic des séquences](../test/benchmarks/reports/terminal-feasibility-20261101/README.md) vérifie des premiers pas admissibles mais aucune séquence entière dans trois captures. Le [contrat possédé commun](../test/lab/src/physics/command_sequence.h) sépare maintenant lecture et fabrication statiques : préparation/candidat/exécution sont génériques, les paramètres spécifiques restent aux prototypes. [Substitution opaque/lecture seule, durée de vie, quotas et erreurs](../test/benchmarks/reports/terminal-sequence-contract-20261101/README.md) qualifiés. Le [préparateur ordonné](../test/lab/tests/support/ground_terminal_preparation.h) compose le tuple fourni par AttemptJourney : [constante](../test/lab/tests/support/ground_terminal_sequence.h), [rampe](../test/lab/tests/support/ground_terminal_linear_sequence.h), puis [profil de vitesse raccordé à la source](../test/lab/tests/support/ground_terminal_clamped_sequence.h), même capture/grille/ledger, premier certificat complet ; événements factuels possédés et erreurs fatales avant admission. Le [choix de séquence](../test/lab/src/physics/command_sequence_choice.h) est une valeur en lecture seule, alternatives distinguées par index même si leurs types sont identiques ; aucun World retenu. [Six variantes/cinq catégories et48 parcours par OS](../test/benchmarks/reports/terminal-family-preparation-20261101/README.md) :25/24 allers-retours Windows/Linux, tous les24/22 anciens succès exacts, sans perte ni relance d’exécution. Cela ne qualifie pas les ports physiques publics ou tous les domaines. Aucun code temporaire de diagnostic conservé dans les sources. Le [protocole partagé](../test/lab/tests/support/ground_terminal_execution.h) possède séquence/phase/acquittement derrière `GroundTerminalAttempt` ; World conserve toute application. Le [consommateur de trajet](../test/lab/tests/support/ground_attempt_journey.h) compose ces propriétaires avant échéance et termine aussi sur repos déjà observé, sous feuille immuable/World sérialisé. Le CLI privé `--ground-terminal-journey` exige ses deux horizons ; aucun mode SDK. [9/48 allers-retours et12/48 allers par OS](../test/benchmarks/reports/ground-terminal-journey-20261031/README.md),48 anciens CSV/sorties inchangés ;36 trajectoires sans aller conservées. [Raccord du filtre et porte native partagée](../test/benchmarks/reports/driven-support-selection-20261031/README.md) qualifiés : quatre seuls contrats et12 revues par OS,48 trajectoires identiques après suppression du double calcul. L’[audit des identités](../test/benchmarks/reports/ground-mode-identities-20261101/README.md) précise que les IDs0/7/8 du corpus restent des polylines, malgré les libellés historiques de fixtures. La [campagne terminale courante](../test/benchmarks/reports/ground-terminal-profile-20261101/README.md) qualifie48/48 allers-retours privés par OS, les46 anciennes réussites exactement conservées ; 18 variantes/cinq catégories, un CTest Lab et deux régressions permanentes par OS,16 tests Python par OS et dix revues ciblées, aucune capacité publique nouvelle. Les [validations de cycle de vie](../modules/rgn-engine/src/motion/control/movement_lifecycle.cpp) possèdent maintenant les trois prédicats publics existants ; [reconfiguration et extraction séparées](../test/benchmarks/reports/controller-validation-owner-20261101/README.md) qualifiées. Le profil est une valeur de commande candidate, pas une physique certifiée ; source capturée et limites/continuation/admission partagées restent obligatoires. Les paramètres communs sont construits une fois, [reporter de famille](../test/lab/tests/support/ground_terminal_preparation.h) sans autorité. Perturbations, dense et ports restent ouverts.Le [garde de continuation acquittée](../test/benchmarks/reports/ground-continuation-source-20261101/README.md) déplace le stamp opaque existant vers `physics/context.h` ; WorldAttempt conserve uniquement l’identité/version après application réussie. Arrêt et arrivée comparent la capture suivante à ce fait, puis gardent le contrôle vivant avant application ; changement = refus terminal,sans replay ni grant implicite. Aucun pin du backend,seconde horloge ou nouveau mode. La [préparation d’arrivée](../test/benchmarks/reports/ground-arrival-refusal-20261101/README.md) transporte candidat ou refus brut dans une variante fermée ; le consommateur conserve la cause, sans confondre source périmée et quota indisponible. Le [contrat de recomposition privée](../test/lab/tests/support/ground_recomposition_contract.h) vérifie cinq allers-retours complets après modification hôte et nouvelle autorisation : anciens owners terminaux,même ledger/horloge,un seul World ; aucune capacité publique,dense ou universelle déduite. Le [producteur de capture privé](../test/lab/src/physics/driven_prediction.h) satisfait aussi `IDrivenMovementPreparation` pour le corps ordinaire : même préparation native avec sélecteur nul, admission réservée partagée, source/ledger/worker empruntés et application World distincte. Aucun shim vers le modèle stateless ; alternatives terminales conservées chez leur propriétaire. [Qualification ciblée](../test/benchmarks/reports/physical-preparation-port-20261101/README.md) de trente variantes/cinq catégories et six applications réelles par OS ; Le [parcours privé réservé](../test/benchmarks/reports/reserved-physical-journey-20261101/README.md) qualifie ensuite trois allers-retours individuels et deux invalidations sur corps en mouvement par OS ; cette preuve porte sur les segments sphériques proposés, pas sur une enveloppe physique continue entre observations. |
| Engine : composition privée de mise à jour Service | [service_update.h](../modules/rgn-engine/internal/rgn/engine/session/execution/service_update.h), `ServiceUpdate` et requête `ServiceDrivenPreparation` ; mêmes gardes/étapes que `NavigationService::updateImpl`. Composition publique par adaptateur modèle ; entrée privée par contrat, producteur nul explicitement invalide. La vue de stage nonnull reste créée après admission, aucune dépendance vers Lab ou World, ni rétention/permission physique. [Qualification ciblée](../test/benchmarks/reports/service-preparation-entry-20261101/README.md) ; [Capture Lab sur ce port](../test/benchmarks/reports/lab-service-capture-20261101/README.md) qualifiée pour trente variantes/cinq catégories et six applications réelles par OS. Préparation, réservations, revalidation et acquittement gardent leurs propriétaires ; séquences terminales Service qualifiées dans leur périmètre privé, parcours complet encore ouvert. |
| Lab : source de fixture Ground | [ground_world_fixture.h](../test/lab/tests/support/ground_world_fixture.h), `GroundFixtureSource` ; vue immuable terrain/réglages/bornes appartenant au même owner. `withConfiguredSourceFixture` assemble une fois les mêmes inputs ; l’adaptateur historique conserve les six arguments. Le consommateur Service construit son provider depuis cette vue, sans copier les défauts, partager une autorité World ou conserver les références au-delà du callback. |
| Motion : finalisation de réponse pilotée | [driven_step.h](../modules/rgn-engine/internal/rgn/motion/control/preparation/driven_step.h), `completeDrivenStep` ; réponse corporelle complète déjà certifiée, intention du même contrôleur et transaction externe obligatoires. Validité intrinsèque, dernier segment de support, commande physique et enregistrement partagés avec le corps ordinaire. Aucun fit, backend, parking implicite, admission collective ou application World ; refus sans origine gardant le travail mesuré. [Extraction et cinq catégories](../test/benchmarks/reports/driven-response-owner-20261101/README.md). |
| Lab : préparation terminale pendant le callback Service | [ground_terminal_service.h](../test/lab/tests/support/ground_terminal_service.h), `GroundTerminalServicePreparation` ; construit la policy depuis le contrôleur actif et appelle `prepareInto` sur le même owner, dans un `std::optional<PreparedStep>` vide fourni par la frame. Passkey privé, lease non copiable/non déplaçable ; aucune allocation propre ni vue de policy/contrôleur retenue. Garde de capacité partagé avec le producteur capturé, finalisation/application inchangées ; [qualification et limites](../test/benchmarks/reports/service-owned-terminal-20261101/README.md). |
| Lab : producteur terminal Service | [ground_terminal_driven.h](../test/lab/tests/support/ground_terminal_driven.h), `GroundTerminalDrivenPreparation` ; emprunte une lease préparée, source/accélération/intervalle et carte explicites. Réponse et validation linéaires partagées dans [motion_driver_rollout.h](../test/lab/src/physics/motion_driver_rollout.h), limites et finalisation natives. Aucun fit/capture/intégration ajouté ; une seule revendication avant callbacks, inverse inexact/singulier refusé. Provenance model/advanced conservée au repos, sans autorité de parking. Application et acquittement restent chez la lease ; [66 cas et limites](../test/benchmarks/reports/service-terminal-candidate-20261101/README.md). |
| Lab : arrivée capturée et composition Service | [GroundCapturedArrivalSource](../test/lab/tests/support/ground_arrival_source.h), [producteur et composition](../test/lab/tests/support/ground_arrival_service.h) ; ancien corps de préparation et choix de familles déplacés sans nouvel algorithme, reporter maintenant dans [ground_terminal_preparation.h](../test/lab/tests/support/ground_terminal_preparation.h). Source sans World/application/faux suivi. Composition sous `IDrivenMovementPreparation` : suivi, différé vers arrivée, refus de candidat vers arrêt retenu avant unique admission ; jamais une alternative après refus d’exécution sélectionnée. Facts réinitialisés au claim, propriétaires/slots conservés jusqu’à application/destruction. [36 cas/cinq catégories et1764 pas physiques par OS](../test/benchmarks/reports/service-deferred-arrival-20261102/README.md), six approches/arrivées physiques au but sous région exclusivement réservée ; [Acquittement logique privé](../test/benchmarks/reports/service-observed-completion-20261102/README.md) après vraie application/observation maintenant qualifié dans30 parcours/cinq catégories ; dense et ports restent ouverts. |
| Lab : lecture de l’application acquittée | [PhysicsWorldAttempt](../test/lab/src/physics/world_attempt.h) expose observeAcknowledged : crédit parent puis succès initial, World présent et génération originale courante ; valeur/stamp possédés, aucun backend retenu ni rafraîchissement. [Composition hôte](../test/lab/tests/support/ground_service_completion.h) avant Native, intervalle/contrôle originaux et capacité linéaire ; refus sans appel Native, publication abandonnée à la fin de frame. Le [contexte de parcours](../test/lab/tests/support/service_deferred_arrival_contract.h) conserve World/ledger/grant entre intentions explicites et libère le worker entre jambes. [60 trajets/cinq catégories par OS](../test/benchmarks/reports/ground-observed-source-20261102/README.md),24 refus puis retours autorisés,36 clôtures ; WorldAttempt1424 octets inchangés Clang/Linux. Dense, autres mutations/domaines et ports ouverts. |
| Lab : lecture physique appliquée | [applied_motion_observation.h](../test/lab/src/physics/applied_motion_observation.h) possède entrée physique et résultat `PhysicsAppliedMotionObservation` ; emprunte WorldAttempt/World, charge la lecture puis adapte les seules valeurs linéaires avec le helper de rollout fermé. Identité/version possédées, aucune validité différée ni commande. Le [composite Service](../test/lab/tests/support/ground_service_completion.h) compose lecture puis acquittement ; ancien mapping retiré. [30 paires/cinq catégories par OS](../test/benchmarks/reports/applied-motion-read-20261102/README.md),60 pas Jolt/18 observations/42 refus, anciennes sorties exactes. Publication terminale/rétention puis admission collective encore à séparer ; Worlds indépendants, contacts partagés ouverts. |
| Studio : admission collective après callbacks | [CohortPublicationWorkspace](../modules/rgn-studio/src/coordination/cohorts/publication_workspace.h) possède `admitPublication` et le contrat statique emprunté `CohortPublicationReadSet` ; publications stationnaire/freinée composent sources natives, read-set/parent puis dernier contrôle avant swaps. Aucun champ ajouté ; O(C) contrôles pour C signaux plus coût du read-set, O(1) auxiliaire, sans allocation propre. Ordre des refus conservé, aucune relance ou autorité parallèle. [30 cas/cinq catégories par OS](../test/benchmarks/reports/cohort-publication-gate-20261102/README.md),36 arrivées cinématiques exactes,18 refus typés/6 exceptions ; contacts World/Service denses encore ouverts. |
| Service : admission collective de clôture | [ServiceUpdate::acknowledgeAll](../modules/rgn-engine/internal/rgn/engine/session/execution/service_update.h) et propriétaire synchrone `CompletionBatch` dans [movement_acknowledgement.cpp](../modules/rgn-engine/src/engine/session/execution/movement_acknowledgement.cpp) ; identités/budget/claims, contrôles `admitCompletion`, préparation complète puis swaps sans échec. Résultat typé claimed/cause/index, sorties inchangées sur refus/throw ; toutes les rétentions survivent au commit. O(N log N) temps propre/O(N) metadata sous budget Service existant, aucun algorithme ou nouveau champ d’agent. [30 cohortes/cinq catégories +10 sous-cohortes par OS](../test/benchmarks/reports/service-collective-admission-20261102/README.md), sorties/progrès concordants, références historiques exactes. Cycle de vie natif privé ; observations/contact physique collectif et ports encore ouverts. |
| Observation/admission de cohorte physique privée | `test/lab/tests/support/ground_service_completion.h` lit les applications avant tout claim, puis réutilise le batch Native ; `SessionView` et scopes de session séparent ownership individuel/partagé du parcours commun. | [Trois Worlds indépendants, parcours et limites](../test/benchmarks/reports/physical-cohort-completion-20261102/README.md) |
| Pas de scène privé | `physics/context.h::PhysicsSceneStepBackend`/`applyPhysicsSceneStep` ordonne invalidation, staging, unique avance et résultat possédé ; adaptateur Jolt emprunté, aucun nouveau body/lease. | [Protocole, vrais consommateurs et limites](../test/benchmarks/reports/physics-scene-step-kernel-20261102/README.md) |
| Ressources/source de scène Jolt | `JoltPhysicsContext::Scene` embarque solveur/jobs/arène/filtres, lease/profil et environnement/version ; registration chez le parent, aucun paramètre d’agent dans l’environnement. | [Layout, sources et limites](../test/benchmarks/reports/jolt-scene-owner-20261102/README.md), [séparation corporelle](../test/benchmarks/reports/jolt-body-binding-20261102/README.md) |
| Bindings corporels Jolt privés | `JoltPhysicsContext::BodyBindings` possède réglages de l’agent, IDs des trois rôles legacy et compteurs de contact ; observe/actuation/contact sans posséder le solver. Context compose scène/binding, garde son cache de sortie ; la branche capture une valeur plate possédée. | [Contrats, layout et limites](../test/benchmarks/reports/jolt-body-binding-20261102/README.md) |
| Capture et restauration physiques Jolt communes | `physics/jolt_scene_capture.h/.cpp` possède records, création par ID et flux borné ; `restoreCapturedJoltScene` partage la séquence liaison/solveur/observations sous `JoltSceneReplayBinding`. Le [contexte physique](../test/lab/src/physics/jolt_context.h) possède maintenant capture complète, entrée de restauration, rôles/sidecars et libération des corps/listener. Le producteur collectif privé ne passe plus par TestAccess pour ces opérations ; phase, stockage, crédits et application restent chez leurs propriétaires. Requêtes complètes/uniques et worker compatible préadmis ; sorties partielles non publiables, aucun borrow de corps/grant. [Dix contrats directs par OS,150 captures et limites](../test/benchmarks/reports/jolt-collective-scene-owner-20261102/README.md). |
| Branche physique collective | [jolt_cohort_branch.h](../test/lab/src/physics/jolt_cohort_branch.h) possède factory préadmis, baux/worker/payload, source/read-set, phases et admission/application unique. [jolt_cohort_dynamics.h](../test/lab/src/physics/jolt_cohort_dynamics.h) satisfait le contrat statique de dynamique ; préparation complète avant écritures, une seule intégration Context, observations possédées. Frames/égalité dans `physics/observation/cohort.h`, lecture Context dans `observation/jolt.cpp`. La fixture conserve seulement son historique attendu, aucune seconde branche de calcul. Source linéaire/sous-rejeu individuels restent chez leur propriétaire existant. [Profils à un/trois acteurs, métadonnées inchangées et limites](../test/benchmarks/reports/jolt-cohort-branch-extraction-20261102/README.md). |
| Observations physiques de cohorte | `physics/observation/cohort.h` porte le contrat statique et le noyau lecture/validation ; `capture.h` compose ces substages avec un snapshot privé sous une seule admission de travail. Branche et fixture partagent ce pipeline, sans autorité ajoutée. `physics/application.h` partage ensuite crédit/consommation/permission/validation/application terminale avec WorldAttempt ; la capture de fixture retient bindings et observations inline sous son bail préadmis. Aucun exécuteur supplémentaire ; [qualification et limites](../test/benchmarks/reports/cohort-source-application-20261102/README.md). Le noyau `motion/control/preparation/driven_response.h` partage maintenant l’admission des réponses préparées avec le producteur terminal ; la fixture `tests/support/shared_scene` compose prévision unique, trois transactions natives et publication avant Update. [Qualification native et limites Service](../test/benchmarks/reports/cohort-native-response-20261102/README.md). `jolt.h/.cpp` adapte la scène et partage l’actuation avec Context. `jolt_coordinates.h` possède le changement de base existant. Buffers privés/instant hôte, aucune autorité ou allocation propre. | [Substitution, perturbations et limites](../test/benchmarks/reports/cohort-physical-observation-20261102/README.md), [composition de capture](../test/benchmarks/reports/cohort-capture-composition-20261102/README.md) |
| Interruption Action native | `engine/session/execution/action_completion.cpp` compose le clear préparé Motion et le diagnostic commun avant annulation ; rétention jusqu’après contrôles/sortie, aucune commande physique ajoutée. | [Rouge/vert et limites](../test/benchmarks/reports/action-interruption-publication-20261102/README.md) |
| Service : publication terminale et retraite | [MovementStep::DestinationCompletion](../modules/rgn-engine/internal/rgn/engine/session/execution/movement_step.h), [implémentation partagée](../modules/rgn-engine/src/engine/session/execution/movement_departure.cpp) ; diagnostic préparé best-effort, puis clear/génération/état/message publiés sans allocation ou réclamation. [ControllerPreparationAccess::ClearPublication](../modules/rgn-engine/internal/rgn/motion/control/schedule/controller_preparation_access.h) possède la retraite de géométrie jusqu’après publication, abandon sans effet et deuxième publish refusé ; profil/réglages conservés, aucun champ d’agent. [Deux matrices de30 cas/cinq catégories par OS](../test/benchmarks/reports/service-destination-publication-20261102/README.md),18 refus allocation/24 clears/6 abandons ; cinq seuls CTests, huit revues,12 462 anciennes lignes exactes. La composition collective des admissions reste à faire. |
| Admission du support des intentions physiques | [motion_intent_step.cpp](../modules/rgn-engine/src/motion/avoidance/intents/motion_intent_step.cpp), `IntentStep::needsRecovery` : preview sur toute vitesse proposée, y compris égale à la préférence. Le preview choisit une prévision bornée ; il ne publie rien ni ne garantit l'arrivée. Contrôleur/plan fournissent support et distance utilisateur, le runtime garde observation et publication. [Rouge/vert natif et Studio, limites](../test/benchmarks/reports/native-nominal-support-20261103/README.md). [Corpus public C/Java](../test/benchmarks/reports/nominal-support-public-20261103/README.md) : oracles convexes/route fournis par les fixtures publiques, corps/continuation natifs ;90 cas/cinq catégories et6 060 frames par port/OS,36 parcours au repos. Aucun header privé, algorithme Java ou nouveau propriétaire de production. |
| Service : préparation/publication collective privée | `motion/control/preparation/driven_response.h` possède `DrivenPreparedIntent`, capture restaurée puis admission liée au même contrôleur/plan/observation géométrique/intervalle. `ServiceUpdate::updateAll` prépare toutes les intentions avant `IServiceCohortPreparation`, qui rend un groupe de réponses possédées ; adapter local réutilisant le même noyau, sans second follow ni contrôleur concurrent. Items/vues/réponses sous budget Agent ; ordre O(N log N), métadonnées/commit O(N), queries/backend/callbacks/reclamation séparés. `IServiceCohortAdmission` conserve source, permission et unique Update chez l’hôte ; refus/exception du préparateur ne publient aucun préfixe. Ancien input/producteur individuel de ce batch retiré, update individuel conservé. Profil effectif emprunté au contrôleur dans la vue synchrone, sans copie de configuration ni état retenu. Le backend Lab choisit les contrôles par sa carte technique de préférence bornée, puis la capture et l’admission native vérifient la réponse réelle. [Parcours privés complets](../test/benchmarks/reports/service-joint-journeys-20261102/README.md) : observation/application/acquittement jusqu’au repos et continuation uniquement sur commande hôte explicite, crédits cumulés. Le [provider de fixture est injecté](../test/benchmarks/reports/service-provider-journeys-20261102/README.md) par `test/lab/tests/support/shared_scene/providers.h` sous `INavigationProvider` : Volume conservé, Ground bâti depuis le terrain physique, profil et translation centre/ancre explicites ; même boucle, aucun exécuteur supplémentaire.Le [driver natif raccordé au rollout fermé](../test/benchmarks/reports/service-joint-driver-20261102/README.md) corrige ces six refus dans la fixture :30/30 Ground/60 corps par OS. Le [driver collectif natif Lab](../test/benchmarks/reports/cohort-motion-driver-native-20261102/README.md), `test/lab/src/physics/motion_cohort_driver_rollout.h`, remplace le driver de fixture : `PhysicsCohortMotionDriverRollout<N, Branch>` dépend d’un contrat de branche et des seules valeurs source/gravité/intervalle, derrière `IMotionDriverRollout`. Cache binaire exact local au fit, frame privée lisible seulement après succès courant, travail conservé après échec et saturation refusée. La branche reste propriétaire du solveur/payload et des crédits ; la réponse de tous les membres est réadmise après ajustement. Cinq seuls CTests avant/après par OS,30 nouveaux essais/cinq catégories et10 890 anciennes lignes exactes ; aucune nouvelle autorité ni algorithme. La [tentative native Lab](../test/benchmarks/reports/jolt-service-cohort-owner-20261102/README.md), `test/lab/src/navigation/service/jolt_cohort_attempt.h`, possède maintenant cette composition derrière `IServiceCohortPreparation`/`IServiceCohortAdmission` ; configuration/source explicites, capture `JoltCohortBranch::capture` sans historique attendu, unique publication puis application sous la porte native. Le wrapper de fixture injecte seulement la mutation de source ; l’ancien owner vide à un acteur est retiré. Capture native 2 304 contre 6 912 octets de fixture, worker/payload distincts ; six contrats directs puis cinq consommateurs par OS,30 nouveaux essais et23 285 anciennes lignes exactes. Les [portes de capacité natives](../test/benchmarks/reports/service-cohort-capabilities-20261102/README.md) sont interrogées par les opérations Service réelles avec ce producteur, sans catalogue recopié : continu accepté, observation seule/déviation/annulation refusées, réglage invalide refusé avant capture.30 essais à un membre par OS, six Updates/24 refus précoces, cinq seuls CTests finaux et10 950 anciennes lignes exactes. La fixture `ObservedCohortSource` partage aussi initialisation/registration/libération, sans flag de listener devenu inutile. Les [refus des groupes mixtes](../test/benchmarks/reports/mixed-service-capabilities-20261103/README.md) sont maintenant qualifiés dans30 cohortes de trois par OS : six permutations et deux sens d’inscription, action active/formation de deux réellement admises avant le test, voisins et autorités conservés sans publication ni Update.10 980 anciennes lignes exactes et quatre revues finales ; [progression scalaire commune](../test/benchmarks/reports/formation-progress-contract-20261103/README.md) corrigée dans `moving_formation_detail::Work::progress`, endpoint exact ou refus, sans assemblage de contournement ni garde dupliquée dans les deux consommateurs.30 variantes/cinq catégories et neuf seuls CTests par OS ; physique et publication gardent leurs propriétaires. La [préparation de formation](../test/benchmarks/reports/formation-candidate-phases-20261103/README.md) compose maintenant capture membres/support, layouts, exécution sélectionnée et scellement dans le propriétaire existant ; sélection de largeur sans mutation des layouts, admission/publication séparées. Quatre seuls contrats par OS, anciennes sorties exactes et deux constats cognitifs53/32 résolus. Le [corpus public de progression](../test/benchmarks/reports/formation-progress-public-20261103/README.md) est possédé par `modules/rgn-java/src/test/resources/formation-progress.csv`, lu sans reconstruction de slots par les tests C/Java :30 cas/cinq catégories par port/OS,12 programmes rejoués après fermeture des entrées,18 refus. Il qualifie les opérations de formation déjà publiques, sans exposer le port collectif Service/Lab. [Consommateur Studio](../test/benchmarks/reports/studio-formation-progress-20261103/README.md) qualifié sur15 cas/cinq catégories par OS, un seul CTest ; [publication partagée](../test/benchmarks/reports/studio-formation-publication-20261103/README.md) par `proposedMotion`/`commitActorFrame` et `FramePublication` (capture/préparation/échange sans allocation), compilée dans `rgn_editor_actor_motion` sans copie dans la simulation. Quinze balayages d'allocation et15 compositions terminales par OS ; zéro préfixe, rollback solveur exclu. Cinq CTests passent, stopping reste refusé comme sur les sources antérieures ; [phases de préparation](../test/benchmarks/reports/studio-formation-preparation-20261103/README.md) privées `captureFormationMembers`/`saveFormationTracks` : vues empruntées et callback statique `bool(count, elementBytes)` sur le bail existant ; aucun propriétaire concurrent, maths du quota et publication inchangées. Un CPP strict/cognitif propre, constat35 levé ; deux CTests directs/Recast qualifiés. Autres dettes ARCH-001/LINT-002 ouvertes. Autres capacités/parités encore à qualifier ; agents actifs dans le préfixe physique configuré, sans exécution mixte d’actions/formations autorisée. [Contrat des intentions](../test/benchmarks/reports/service-cohort-intents-20261102/README.md). |
| Service : arrivée physique observée | [ServiceMovementCompletion](../modules/rgn-engine/internal/rgn/engine/session/execution/service_completion.h), [ServiceUpdate](../modules/rgn-engine/internal/rgn/engine/session/execution/service_update.h) et [MovementStep](../modules/rgn-engine/src/engine/session/execution/movement_acknowledgement.cpp) ; reçu privé non copiable empruntant le Service, identité non réutilisable et intervalle publié. Claim unique après application/observation ; mauvaise autorité sans consommation, refus typés, sans commande/temps/parking/renouvellement. Fin logique commune avec le segment existant. Génération admise par sizeof(Agent),+8 octets mesurés Clang/Linux ; route/support/réservations conservent leurs contrats et coûts. [30 parcours/cinq catégories par OS](../test/benchmarks/reports/service-observed-completion-20261102/README.md) ; perturbations composées, dense et ports restent ouverts. |
| Lab : suivi capturé et arrêt sélectionné via Service | [GroundCapturedTrackingSource](../test/lab/tests/support/ground_tracking_source.h), [producteurs Service](../test/lab/tests/support/ground_tracking_service.h) ; vue source/calcul seule sans World ni faux port d’arrivée, partagée avec le témoin de préparation d’arrêt. Le Service fournit ses dynamiques effectives ; observation/grille/contrôle doivent correspondre à la capture et au reçu précédent. Origine calculée par le préparateur natif, un seul appel de producteur. Le suffixe retenu reste sélectionnable explicitement ; `GroundTrackingChoice::stopping` est maintenant composé dans le même callback, avant l’unique admission native, avec slot vide fourni par la frame. Même préparateur d’arrêt, lease et application/acquittement ; cause de choix/travail/origine conservés. [54 cas explicites](../test/benchmarks/reports/service-tracking-stop-20261102/README.md), puis [30 cas/cinq catégories de choix composé et462 pas réels par OS](../test/benchmarks/reports/service-selected-stop-20261102/README.md), tube entier fixe et refus mobiles ; alternative d’arrivée complète et ports restent ouverts. |
| Lab : préparation et application du suivi/arrêt | [ground_tracking_contract.h](../test/lab/tests/support/ground_tracking_contract.h), [GroundTrackingContinuation](../test/lab/tests/support/ground_tracking_continuation.h) ; ports statiques distincts de préparation du suivi, préparation d’arrivée et application hôte, agrégés par le Journey historique. `prepareAdvance` consomme source/accélération/frame/échéance sans World ; `applyAdvance` exige la même lease et tentative avant tout effet ; `rejectAdvance` termine sans application/remboursement. La lease consommée est détruite avant son owner ; mêmes contrôles initiaux, rejeux et acquittements. [42 cas/cinq catégories,486 pas réels par OS](../test/benchmarks/reports/tracking-prepared-stop-20261102/README.md) ; parcours Service complet et arrivée logique restent ouverts. |
| Lab : préparation/application des séquences terminales | [ground_terminal_execution.h](../test/lab/tests/support/ground_terminal_execution.h), `GroundTerminalExecution::PreparedStep` ; objet non copiable/non déplaçable lié à l’owner et à la tentative vivants. `prepareInto` matérialise ce même objet dans un slot vide sans allocation ; stockage occupé non effacé, propriétaire étranger préservé, abandon/exception terminaux sans refund. Source et première commande copiées du même rejeu complet ; aucune permission ou World transmis à la préparation. `step()` compose ce même protocole ; admission avant accès final à la commande, application unique et acquittement conservés. Abandon/double préparation terminaux, pas de refund ; [preuves ciblées](../test/benchmarks/reports/terminal-prepared-step-20261101/README.md). [Raccord privé au Service](../test/benchmarks/reports/service-terminal-candidate-20261101/README.md) qualifié sur six séquences complètes et refus initiaux/mobiles ; suivi composé et arrivée logique avec autorité finale restent ouverts. |
| Lab : admission privée des commandes physiques | [ground_step_admission.h](../test/lab/tests/support/ground_step_admission.h), `IGroundStepAdmission` ; porte de coordination empruntée par le parcours de diagnostic, sans World ni autorité. Suivi et [séquences](../test/lab/tests/support/ground_terminal_execution.h) présentent le même sweep préparé avant leur application unique. Sans porte, les fixtures historiques gardent leur sémantique ; refus distinct de la progression, cause brute chez l’adaptateur, aucune consommation de pas physique. Le [contrat de rejeu réservé](../test/lab/tests/support/reserved_physical_journey_contract.h) utilise le même `NavigationReservations::checkStep` sur un tube fixé à l’avance. |
| Studio : géométrie partagée des corps et objets | [geometry](../modules/rgn-studio/include/rgn_editor/geometry), `rgn_editor_geometry` ; primitives sans Document/Runner/acteurs, génération de boîte partagée avec le laboratoire |
| Studio : pinceaux de terrain | [scene/terrain](../modules/rgn-studio/include/rgn_editor/scene/terrain), `rgn_editor_terrain_brush` ; contrat de stratégie, table exhaustive, déformation partagée, aucun document retenu |
| Studio : codec et identité canonique des acteurs | [actors/serialization](../modules/rgn-studio/include/rgn_editor/actors/serialization) ; partagé entre scènes et continuation, sans dépendance Document/Runner/Jolt |
| Studio : capture de l’historique | [timeline](../modules/rgn-studio/include/rgn_editor/timeline) ; `rgn_editor_timeline` lié sans runner, Jolt ni GUI, ownership des snapshots testé |
| Studio : options de vue et catalogue visuel | [view](../modules/rgn-studio/include/rgn_editor/view) ; cible `rgn_editor_view` sans Engine/physique/backend graphique |
| Studio : configuration des réservations | [scene/reservation_settings.h](../modules/rgn-studio/include/rgn_editor/scene/reservation_settings.h), adaptateur pur Document → réglages natifs partagé par codec, runner, rapport et panneau ; cadence indépendante, aucune expansion de fenêtre, sans dépendance Runner/GUI/physique |
| Studio : adaptateurs de configuration des panneaux | [panels](../modules/rgn-studio/include/rgn_editor/panels) ; adaptateur CBS dans `rgn_editor_interaction`, réglages publics empruntés pendant le dessin, catalogue natif partagé ; hors des valeurs de vue isolées |
| Studio : composition du runtime avoidance | [avoidance](../modules/rgn-studio/include/rgn_editor/avoidance/README.md), contrat `IAvoidanceRuntime` ; seul l’adaptateur possède le solveur concret |
| Studio : construction de navigation | [navigation](../modules/rgn-studio/include/rgn_editor/navigation/README.md) : `INavigationBuilder`, cible sans Document/Runner/Jolt ; Ground, variantes et Volume séparés |
| Studio : caméra | [presentation/camera.h](../modules/rgn-studio/include/rgn_editor/presentation/camera.h) : valeurs orbitales et matrices Z-up, sans fenêtre/backend |
| Studio : commandes de sélection | [PointerInput](../modules/rgn-studio/include/rgn_editor/viewport/selection.h), `rgn_editor_selection` : `ISelectionHost`, contexte emprunté sans Application/Runner/GUI, commandes propriétaires, substitution et garde transitif |
| Studio : contrôles de viewport | [viewport](../modules/rgn-studio/src/viewport/README.md) : étapes UI, contrôles de caméra, gizmo, palette et gestes, sans backend Sokol |
| Studio : backend de viewport | [IViewportRenderer](../modules/rgn-studio/include/rgn_editor/rendering/viewport_renderer.h), implémentation [Sokol](../modules/rgn-studio/src/viewport/sokol) ; textures empruntées, ressources RAII possédées par Application |
| Studio : recettes de rendu | [rendering](../modules/rgn-studio/include/rgn_editor/rendering/README.md) : vues empruntées `ISceneView`, sortie `IRenderSink`, budget/primitives partagés ; sans orchestrateurs ni backend graphique |
| Studio : jobs de préparation | [jobs](../modules/rgn-studio/include/rgn_editor/jobs/README.md) : `IScenePreparer`, candidat propriétaire, erreur globale distincte du rapport d’acteur ; prévision initiale sur succès, continuation entièrement admise, publication dans Application |
| Studio : durée de vie d’une tâche différée | [framework/tasks](../modules/rgn-studio/include/rgn_editor/framework/tasks) : admission unique, signal partagé, résultat consommé une fois et jointure RAII, sans domaine |
| Studio : stratégies de comportement et géométrie | [actors/behavior](../modules/rgn-studio/include/rgn_editor/actors/behavior/README.md), [geometry/primitives](../modules/rgn-studio/src/geometry/primitives) |
| Tests et régressions partagés | [development](../tools/test/DEVELOPMENT.md), [framework de régression](../tools/test/NATIVE_REGRESSION.md) |
| Règles de packages et dépendances CMake | [modules](../modules/rgn-engine/cmake/modules.cmake), [validation](../modules/rgn-engine/cmake/validate_architecture.cmake), [inventaire surveillé partagé](../modules/rgn-engine/cmake/source_inventory.cmake) limité à la configuration |

Étapes privées de session : [execution](../modules/rgn-engine/src/engine/session/execution/readme.md).
Le contexte de frame partagé exprime admission/réception/suivi/départ ; actions, modèles,
contrôleurs et réservations restent les contrats de fonctionnalités existants.
La façade [agents Engine](../modules/rgn-engine/src/engine/navigation_engine_agents.cpp) possède
la consommation des requêtes asynchrones et la décision de destination après
exécution. La projection pure des requêtes partage le convertisseur de trames
dans [navigation_playback](../modules/rgn-engine/src/engine/navigation_playback.cpp), via le
[contrat privé](../modules/rgn-engine/internal/rgn/engine/navigation_engine_frame.h) existant.
Les helpers synchrones s'exécutent sous `operationMutex` ; ils
réutilisent les sorties typées de session et `AgentRuntime`, sans second état
d'autorité. Un refus terminal retire l'intention de récupération précédemment
armée ; seule la politique existante de source périmée/déviation ou de destination
suivante peut la réarmer au traitement de cette sortie.
Le port [ServicePlanning](../modules/rgn-engine/internal/rgn/engine/session/service_planning.h)
partage `requiresExplicitRequest` entre consommation d'exécution et invalidation :
les anciennes routes terminales n'autorisent pas une nouvelle tentative.
`recoverableRouteIntersects` lit état et chemin sous le verrou de requête, sans
copier la route ni les diagnostics. L'invalidation des requêtes déjà acceptées
et non publiées conserve sa voie et ses gardes d'identité existantes.

Publication corporelle Studio : [contrat acteur](../modules/rgn-studio/include/rgn_editor/actors/runtime/motion_publication.h),
cible `rgn_editor_actor_motion` sans Runner/scène/Jolt. Les interfaces natives
portent observation et synchronisation ; la politique de réception reste au Studio.
`selectActorPose` partage l'autorité de position/vitesse entre certification et
publication, sans appel hôte ni rétention : modèle, état proposé complet,
position d'action, état physique ordinaire ou intégration réservée/ordinaire.
Ce sélecteur de valeur ne publie aucune frame et n'ordonnance aucun agent.
`observeActorPose` interroge seulement les observations requises par cette source ;
support, publication et certification corporelle utilisent cette même adaptation.
Les requêtes [BodyAudit](../modules/rgn-studio/src/body_audit.cpp) convertissent la
forme partagée `actorCollisionShape`, propriétaire d'identité/dimensions dans
`actors/body`, en primitifs Jolt. Une identité inconnue est refusée ; géométrie
retenue et balayages relatifs restent distincts d'une réponse dynamique aux
contacts. Les [gardes de requêtes](../test/benchmarks/reports/body-query-inputs-20261028/README.md)
refusent aussi ancres/centres/déplacements et normes non représentables avant
dispatch, sans convertir une donnée invalide en absence de contact. [Contrôles analytiques et refus historique](../test/benchmarks/reports/studio-body-contact-20261028/README.md).
Les façades `runner.h`, `action_trajectory.h` et `ground_motion.h` déclarent
BodyAudit sans sa définition. Les unités de requêtes et `runner_behavior.cpp`,
point de composition de l’emprunt de session, incluent le contrat complet.
Même propriétaire partagé/références et mêmes layouts ; [graphes et objets comparés](../test/benchmarks/reports/collision-header-boundary-20261028/README.md).
`actors/body` possède aussi les dimensions validées, les centres des hémisphères
et les bornes typées par corps. Sélection et collecte de trafic utilisent ces
bornes ; une capsule compacte garde sa sphère conservatrice sous les pieds.
Maillage et bornes enferment les deux ordres de construction binary32, sans
marge ajoutée ; [contrat et preuves](../test/benchmarks/reports/actor-body-representation-20261028/README.md).
`publishActorMotionFrame` possède le contrat de publication physique : staging
emprunté, capacités de trace préadmises, observations stables, synchronisations
avant commit sans allocation/callback. Le Runner fournit le scratch possédé
sur un ledger indépendant du routage ; la scène possède les limites publiques,
le codec et le rapport transportent leurs valeurs. La synchronisation externe
peut être partielle sur refus et exige reset ; comportement/terminaison,
formations mobiles et dispatch de continuation native restent distincts.
Le garde privé `validMetadata` est partagé avec l'entrée individuelle :
accélération/support, repère publié et payload modèle/contrôle satisfont les
contrats natifs avant synchronisation. Un maintien terminal ne répare pas une
donnée invalide. Scope court `actor-publication-contract` ; ce garde ne certifie
ni collision, contact ou limite dynamique. [Correction et preuves](../test/benchmarks/reports/actor-publication-validity-20261028/README.md).
Les [producteurs Runner ciblés](../test/benchmarks/reports/studio-publication-producers-20261028/README.md)
réutilisent ces contrats sur 32 parcours par OS ; scope court
`studio-publication-producers`, sans qualification de contacts physiques déduite.
[Qualification bornée](../test/benchmarks/reports/studio-actor-frame-20261021/README.md).

Continuation réservée Studio : [contrat](../modules/rgn-studio/include/rgn_editor/coordination/reservations/actor_continuation.h),
cible `rgn_editor_actor_continuation` sans Runner/scène/Jolt. L'adaptateur possède
les indices, bindings et buffers de renouvellement admis, puis délègue au
propriétaire natif ; aucune copie du moteur de mouvement. Le Runner choisit cette
composition, applique la publication corporelle partagée et acquitte une fois.
Le diagnostic natif privé est une valeur, pas un transfert de contrôleur ; les
consommateurs utilisent `ActorState::movementProgress`. Le garde Studio suit les
includes transitifs et refuse orchestrateurs et backends concrets. Les contrats
d'état acteur conservent leurs dépendances de valeur existantes (actions,
prévisions, géométrie corporelle et routage retenu).
La capture accepte aussi les membres de staging avant installation dans les
acteurs, derrière le même propriétaire ; table privée et validation/publication
collective restent à composer. Les indices croissants évitent un tableau de
tous les emplacements hôtes.
[Permission, ownership et limites](studio_reserved_execution.md).

## Rangement et travail restant

La projection des résultats de foule appartient à
`modules/rgn-studio/campaign/outcomes.py` : contrat pur sur les lignes natives, partagé
par les campagnes, le garde de continuation et la visualisation. Événements,
observations terminales et verdicts restent indépendants ; les observations
historiques absentes ne sont pas reconstituées. Aucun algorithme natif ne dépend
de ce consommateur Python ; le scope `crowd-outcomes` vérifie sa frontière.

Le framework FFI de transport expose `error_boundary.h` et `structure_access.h`.
Le [codec du reçu piloté](../modules/rgn-engine/src/ffi/agents/native_api_driven_receipt.cpp)
adapte uniquement le contrat natif aux48 octets séparés ABI1.141 ; aucune
inférence par statut/travail ou nouvelle autorité. Les ports pilotés partagent
leur implémentation avec les anciennes entrées. L'[assemblage piloté](../modules/rgn-engine/src/ffi/abi/native_api_driven_dispatch.cpp)
possède ses onze anciens ports et trois nouveaux, derrière `bindDrivenMotion` ;
le dispatch central garde version et copie bornée. [Qualification C/ABI](../test/benchmarks/reports/driven-receipt-abi-20261030/README.md) ;
Le [décodeur Java](../modules/rgn-java/src/main/java/fr/vriege/rgn/internal/motion/execution/NativeDrivenReceipt.java)
partage le même contrat entre `NativeDrivenMotion` et Engine. Les trois ports
FFM sont liés dans `NativeModelCalls`/`NativeEngineModelsCalls` après contrôle
ABI1.141 ; `DrivenStepResult<T>` garde le résultat historique et les faits de
l'appel, sans pointeur natif retenu. Projections privées synchrones, baux existants
et autorité physique conservés. [Qualification Java](../test/benchmarks/reports/java-driven-receipt-20261030/README.md).
Studio possède `DynamicsFrame` dans [actors/dynamics.h](../modules/rgn-studio/include/rgn_editor/actors/dynamics.h) :
payload natif et reçu optionnel restent ensemble, depuis la préparation jusqu'à
`ActorMotionPublication`, `ActorObservation`, la timeline et `dynamicsFrameJson`.
`ActionSession::drive` lit le contrat public du service ; le contrôleur réservé
fournit son origine seule, le fitter direct rapporte son producteur après succès.
Le read-set compare le reçu entier ; aucune capture n'autorise un nouveau pas.
[Qualification Studio](../test/benchmarks/reports/studio-driven-receipt-20261031/README.md), avec coût du payload chargé aux ledgers
existants et capacités physiques encore ouvertes.
La publication Ground C partage son propriétaire de conversion dans
[engine/native_api_engine_regions.cpp](../modules/rgn-engine/src/ffi/engine/native_api_engine_regions.cpp) :
création et remplacement ABI 1.140 appellent les mêmes conversions, puis le
contrat natif Engine. Java partage `NavigationEngine.publishGround` et ses codecs ;
`NativeEngineWorldCalls` ne fait que lier/transporter la commande. Aucune
construction de maillage, invalidation ou décision d'exécution n'est recopiée.
Les helpers d'ownership et de copie ne dépendent plus de handles métier. Son test
`ffi-transport` lie l'implémentation d'erreur sans Engine ni bibliothèque native
agrégée ; CMake refuse les dépendances métier dans ses headers. La traduction des
exceptions propres aux backends reste dans l'adaptateur `.cpp`, hors des templates.

Un helper de géométrie reste avec la géométrie ; un helper FFI reste avec le
transport. Les services partagés exposent un contrat et possèdent une responsabilité
nommée. Aucun répertoire `helpers` ou `framework` universel ne remplace ces propriétaires.

Le module technique sépare maintenant mémoire, dispatch, concurrence, hashing
et registres, ainsi que les identifiants et la file prioritaire. Ses dépendances
sont vérifiées et ses headers publics compatibles. Le contrôle coopératif partage
maintenant son mécanisme d’annulation/échéance ; observateurs et statuts restent
dans planning. Les autres responsabilités d’exécution d’Engine restent en revue.

Le header interne FFI central est supprimé : 24 handles répartis par famille,
conversions déclarées dans leurs contrats propres, version et dispatch isolés
des détails métier. Aucun header de remplacement ne réexporte toutes ces familles.

Les 69 anciennes classes à la racine de `internal` ont des propriétaires explicites.
La garde Java refuse les packages non déclarés, les nouvelles dépendances entre
propriétaires et les cycles du graphe autorisé. Ces packages restent non exportés
par JPMS. Les callbacks de requête dépendent du codec géométrique partagé, plus
d'une implémentation de vue de volume.

Les appels Java sont répartis dans 46 familles sans dépendances mutuelles. La
composition ne possède plus de downcalls ; les signatures et handles appartiennent
à leur fonctionnalité. Les gardes de parité parcourent toutes ces unités.

Les frontières extraites de Studio sont contrôlées par `check_studio_boundaries.py`,
y compris les includes locaux indirects. Ces gardes ciblés ne constituent pas
encore une politique de dépendances de tous les packages Studio.

ARCH-001 reste ouvert pour les fichiers Studio encore
à plat, les responsabilités d’Engine et la revue de couverture du kernel
et des dépendances/complexités. Un fichier déplacé ne compte pas comme une
responsabilité découplée ni comme une interface testée.

## Vérification de publication Gradle

Le sous-package `buildSrc/.../build/publication` porte le contrat
`PublicationRepository` : préparation exclusive, validation et remplacement,
refus typés et visibilité du résultat après erreur. `LocalPublicationRepository`
possède le stockage/verrou/récupération ; son port de renommage atomique permet
la qualification des échecs avant et après mutation. `MavenPublicationLayout`
porte uniquement la lecture du format et la correspondance des cinq artefacts.
`VerificationPublicationService` adapte ce contrat au cycle de vie Gradle ;
`modules/rgn-java/build.gradle.kts` compose l’implémentation pour le seul dépôt
`verification`. Aucun service ni I/O ajouté au SDK de navigation.
[Qualification bornée](../test/benchmarks/reports/java-publication-retention-20261030/README.md).

## Preuves du garde headless

`modules/rgn-studio/tests/retained_attempt.py` porte le cycle de vie
`RetainedAttempt`, un contrat de context manager synchrone qui prête un chemin
privé. La composition du garde sélectionne le port d’archivage existant
`campaign.evidence.archive_reports` ; celui-ci vérifie les octets et ne retire
jamais les sources. Le propriétaire de tentative conserve une seule archive,
exclut les concurrents et ne retire que son scratch après publication vérifiée.
Timeout/interruption et échecs d’I/O gardent la réservation pour inspection, sans
nouvelle allocation au retry. Deux adaptateurs d’archive satisfont la même suite
de cycle de vie. L’orchestration des huit cas headless reste dans `exercise` ;
aucune responsabilité native ou sémantique de campagne transférée.
[Qualification ciblée](../test/benchmarks/reports/headless-retention-20261030/README.md).

## Organisation du support C++

La lecture du `modules/rfui-natives/src/main/cpp/support/` de RFUI montre des
services techniques identifiés : conversions UTF-8, callbacks, chaînes possédées
par le contexte et checkpoint lié à sa frame/fenêtre. Le principe retenu pour RGN
est de partager ces mécanismes en gardant propriétaire, contrat et durée de vie
explicites. Le nom du dossier ne remplace pas cette séparation.

La lecture locale du 2 novembre porte sur les déclarations de `jni_utf8.h`,
`jni_callbacks.h`, `jni_io_strings.h`, `rfui_composition_checkpoint.h` et les
implémentations UTF-8, chaînes et checkpoint. Elle fournit un exemple
d'organisation, pas une qualification de RFUI ni du runtime RGN.

| Exemple RFUI | Principe à reprendre | Propriétaire RGN |
| --- | --- | --- |
| `jni_utf8` | Conversion à une frontière, libération RAII de la ressource empruntée, erreur d'allocation explicite | `internal/rgn/ffi/framework/transport` et son implémentation dans `src/ffi/framework/transport` pour les mécanismes ABI ; conversions métier dans leur famille FFI |
| `jni_callbacks` | Interop partagée sous un contrat d'appel identifié | `internal/rgn/ffi/framework/ownership/retained_host_callback.h` pour la rétention ; signature et sémantique du callback dans sa fonctionnalité |
| `jni_io_strings` | Stockage possédé par le contexte receveur et libéré à sa fermeture ; défaut emprunté préservé | Propriétaire du handle ou de la session ; allocation sous les services de `internal/rgn/framework/memory` |
| `rfui_composition_checkpoint` | Checkpoint valable seulement pour son contexte et son intervalle, avec refus explicite de restauration incompatible | Transaction du contrôleur pour le suivi ; capture/branche du backend Lab pour le solveur physique |

Pour ranger une nouvelle aide C++, partir de son consommateur et de la ressource
qu'elle possède. Un calcul de navigation reste dans le sous-package métier ; un
adaptateur Jolt reste dans Lab ; une conversion de transport reste dans FFI.
Extraire dans le framework transversal seulement un mécanisme indépendant de ces
domaines, réutilisé sous le même contrat de validité, d'échec et de budget. Une
aide propre à une fonctionnalité peut rester privée dans son sous-package ; elle
ne nécessite ni module Gradle ni interface virtuelle supplémentaire.

Les consommateurs incluent directement le contrat nécessaire. Le framework
générique ne dépend ni d'Engine, ni du transport C, ni de Jolt ; le framework FFI
ne dépend pas des handles métier. La composition de chaque fonctionnalité choisit
ses adaptateurs. Conserver ces directions lors d'une extraction et retirer le
chemin remplacé après validation ciblée.

Dans RGN, `modules/rgn-engine/src/ffi/framework` possède le support du transport
(frontière d’erreur et contrôle d’exécution), `internal/rgn/framework` les services
génériques (mémoire, registres, ordonnancement), et chaque fonctionnalité ses aides
de domaine. `test/lab/src/physics/jolt_scene_capture` est ainsi un mécanisme du
backend physique, composé par la branche ; `test/lab/tests/support` reste réservé
aux fixtures. La logique de navigation et l’autorité ne migrent pas dans un
support transversal. Restaurer un worker physique fermé ne restaure pas le monde
vivant : le contrat de l’hôte et son acquittement restent distincts.
