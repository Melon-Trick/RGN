# Premier parcours Ground composé — 22 octobre 2026

ARCH-001 / PLAN-001. Lot de tests, sans nouvel algorithme, API ou propriétaire
de coordination. Le [mandat transactionnel](../transactional-composition-20261022/README.md)
est appliqué aux propriétaires existants dans un périmètre natif C++ borné.

## Cinq catégories permanentes

Le [consommateur natif](../../../../native/tests/reservation_arrival_engine_tests.cpp)
ajoute deux agents Ground avec destinations distinctes et routes croisées.
Chaque catégorie est exécutée dans les deux directions : dix configurations.

| Catégorie | Résultat attendu et observé sous Windows |
| --- | --- |
| Croisement sans modification | Deux arrivées au repos, 240 pas par direction ; écart continu minimal des sphères environ 0,130335 m. |
| Coupure avec détour possible à 0,25 s | Deux arrivées au repos, 286/284 pas ; séparation minimale environ 0,5695/1,2796 m. Un membre attend encore, l'autre est en mouvement au changement. |
| Coupure déconnectant une destination | `noPath`, aucune installation partielle ; les deux anciennes réservations sont conservées. |
| Annulation avant préparation du remplacement | `cancelled`, aucune nouvelle requête de route ; anciennes réservations conservées. |
| Grant de points insuffisant | `budgetExceeded`, anciennes réservations conservées, aucun remboursement ou retry implicite effectué par le test. |

Le terrain est réellement remplacé par `replaceGround`. Le détour supprime un
rectangle du sol ; la coupure impossible sépare le sol en deux composantes.
Les identités des requêtes restent stables. Chaque mouvement appliqué passe
`checkStep` sur son tube publié ; l'oracle indépendant partagé des sphères
enveloppantes contrôle la séparation continue des deux corps sur chaque pas.
Sur refus, métadonnées de table et lectures à chaque nœud des horaires précédents
sont comparées. Le test ne poursuit pas l'intégration après un refus.

Une variation diagnostique privée déplace la coupure à 1 s : les deux corps sont
alors en mouvement. Le détour termine en 291/287 pas ; les trois refus gardent
leurs statuts et anciennes réservations. Cette variation est retenue dans les
preuves, distincte des dix configurations permanentes à 0,25 s.

## Validation et indépendance du lot natif en cours

`arrival-subregions`, via `tools/test/development.py` : **13 contrats Windows**
passent, puis Gradle API/style/Javadoc, suite FFM et publication locale passent.
Le même nouveau fichier de test est compilé avec les headers **ABI 1.138 figés**
et lié à l'archive native complète de `9dcbaaa3` : il passe avec les mêmes résultats
observables. Aucun remplacement d'objet ni mélange de layouts C++ n'est utilisé.
Cela démontre que ces cas composent déjà les briques livrées ; ils ne nécessitent
pas le lot local de catalogue complet ABI1.139 encore non intégré.

Le rejeu Linux est désormais qualifié dans le
[lot du catalogue commun](../catalog-member-contract-20261022/README.md) :
38 contrats par OS, FFM/publication et sorties intégrales concordantes contre
le SDK figé. Son archive conserve ces preuves Linux ; l’archive de ce premier
témoin conserve sa qualification Windows initiale. Aucune qualification globale
du grant de travail ou de l’autorité hôte n’en découle.

Les sources, sorties, commandes, références et images sont retenues dans
`evidence.zip`, avec inventaire et empreintes dans `qualification.json`.
Vérifier l'archive et le test maintenu avec `python verify.py --current` depuis
ce dossier ; ce contrôle ne relance pas la navigation.
Les traces des figures proviennent d'une copie instrumentée du même consommateur,
liée au SDK figé ; seule la sortie CSV est ajoutée. Les images utilisent
`tools/visualization/render_reservation_execution.py` et ont été inspectées.
Le bleu et l'orange identifient les agents, les étoiles leurs arrivées ; les
vitesses et hauteurs viennent des observations natives. Les axes sont identiques
entre les directions. La géométrie du trou n'est pas dessinée.

## Portée et suite

Ces tests conservent une intégration cinématique exacte par l'hôte de test et des
sphères enveloppantes. Ils ne qualifient ni contacts d'un moteur physique externe,
ni autorité unique à travers toutes les familles avoidance/formations/actions,
ni tolérance à une dérive hôte. Les appels de remplacement sont explicitement
autorisés et possèdent leurs plafonds par opération : **un grant global de travail
cumulé entre ces deux appels n'est pas démontré**. La mémoire transversale et la
matrice exécutable de compositions restent ouvertes.

La suite doit raccorder les contrôles et reçus disponibles sous leurs portées
réelles, puis qualifier les parcours individuel/dense/perturbé avec les transports
exposés. Le témoin ne justifie pas à lui seul un CoordinationEpisode supplémentaire.
Les anciens tests d'arrivée commune et les croisements Volume sont conservés :
leurs garanties diffèrent. Aucune suppression de code de production n'est annoncée.
Les neuf grands refus Ground et les actions générales ARCH-001/PLAN-001 restent ouverts.
