# Port et campagne de l'éditeur — 15 septembre 2026

Référence : `5681d2439f05085fe3a49c348f18768c5b85acf0`. Windows ARM64 Release
LLVM-MinGW et Ubuntu WSL ARM64 Release GCC. Les rapports distinguent navigation,
balayages corporels Jolt et dynamique physique non simulée.
Correctif natif : `2aeeed1e` ; runner, scènes et interface : `73d61e3d`.
Les archives regroupent les rapports et journaux ; `artifacts.json` conserve leurs
empreintes et celles des images. Les binaires, sorties intermédiaires et captures
PPM complètes restent sous `build/port-fix-20260915`.

## Deux rapports utilisateur

Les entrées originales sont conservées dans `user-inputs.zip`. Le premier rapport
montrait une arrivée lente ; le deuxième échouait avant le premier pas.

| Défaut reproduit | Correction / résultat |
| --- | --- |
| Vitesse de requête restée à 1 m/s pour un acteur réglé à 3,5 m/s | Transmettre vitesse et accélération latérale à la préparation de trajectoire. Rejeu local comparable : 152,18 → 44,05 secondes simulées ; pic 1,00 → 3,50 m/s. |
| Route du second port exigeant 518 points pour un budget de 512 | Conserver le refus `budgetExceeded`, afficher `route_budget_exceeded` et exposer le budget dans l'interface. La scène corrigée utilise explicitement 2 048 points. |
| Après augmentation du budget, commande invalide au pas 2 856 | Une interpolation float plaçait un échantillon hors de son triangle détaillé. Réparer seulement les coordonnées XY représentables voisines, en conservant la hauteur, le polygone et l'oracle strict. Aucun élargissement géométrique. |

Le contrat `editor-port` rejoue deux scènes, chacune dans les deux sens et après
une vraie édition : **8 variantes**, avec le contrôleur natif indépendant puis le
runner éditeur (**16 parcours**). Tous arrivent avant 90 secondes simulées, avec
contrôle des points, du support de chaque pas et des balayages corporels. Le second
port arrive en 60,38 s dans le sens original et 52,85 s en retour. Le test conserve
aussi le refus intentionnel à 512 points. Compilé contre les bibliothèques Linux
antérieures, le nouveau contrat échoue sur `every port point must lie on its exact
detailed corridor`.

## Exécution partagée et 24 cartes

`examples/campaign/manifest.json` identifie 24 scènes distinctes, leurs hashes et
leurs budgets. `headless.py` invoque le véritable `editor-report`, sans Python pour
la physique ou le suivi. `RunExecution` partage le pas fixe et les conditions
d'arrêt entre lancement graphique et sans interface. Une collision ne doit pas
apparaître comme une simple exécution incomplète.

La comparaison des deux exécutables Windows passe sur **24/24 cartes**, avec égalité
exacte des rapports hors temps de calcul, y compris les traces et corridors.
`gui-parity/summary.json` conserve les hashes des deux binaires et des scènes.
Les captures natives de parkour et du puits ont été inspectées. Cette comparaison
ouvre des fenêtres ; elle est indépendante de la campagne headless habituelle.

Le build `editor-headless` Linux est compilé et exécuté sans bibliothèque graphique.
`ldd` n'affiche que libc, libm, libstdc++, libgcc et le chargeur. La campagne produit
les mêmes **19 réussites et 5 échecs** que Windows. Une parité d'échec est une preuve
de reproduction, pas une arrivée réussie.

Un build Windows ARM64 `editor-headless` entièrement neuf passe aussi les contrats
du lanceur et des jobs, sans ajout du compilateur au PATH. Les DLL MinGW sont
déployées pour chaque exécutable ; aucune dépendance Direct3D/ImGui/Sokol n'est
liée au reporter. Ces deux contrats passent également sur le build Linux final.

| Carte encore refusée | Diagnostic retenu |
| --- | --- |
| `stair-terrace` | Balayage du corps contre une contremarche ; l'hôte ne possède pas encore une résolution physique de marche. |
| `ramp-catwalk` | Collision au raccord entre rampe et passerelle. |
| `avoidance-patrols` | Commande invalide près d'un virage ; reproduite aussi avec l'acteur isolé. |
| `flight-swarm` | Progression bloquée d'un drone près de son objectif. |
| `flight-reactor-spiral` | Commande invalide pendant la patrouille volumique. |

Sauts, parkours, chutes, échelles et escalades du catalogue passent après transmission
de l'accélération observée avant action et remise à zéro de l'état aérien à la fin
d'un atterrissage cinématique. Une destination plus basse peut exiger une impulsion
de saut pour respecter la vitesse horizontale ; cette impulsion exige le droit de
saut et respecte sa hauteur. Tous les arcs restent balayés avec le corps réel.
Le contact dynamique et son impulsion ne sont pas simulés.

Sur la même carte du puits, choisir **A*** avec raccourcissement réduit une requête
de 54,67 s en Lazy Theta* à environ 0,25 s. Cette politique est explicite et modifie
le choix du chemin ; ce n'est pas une accélération annoncée du même algorithme.
Les premières campagnes et leurs échecs/timeouts sont conservés. Une expérience
supplémentaire sur le filtrage des courbes n'a pas résolu tous les blocages et n'est
pas intégrée.

Les rapports exposent jerk, accélération, distance, arrivée et ralentissements
sous 20 % de la vitesse choisie, hors approche et pause. Ils ne transforment pas
ces mesures en garantie universelle de confort. Les pics d'action incluent le
modèle d'impulsion/atterrissage cinématique.

## Construction et qualité

Une mesure détaillée du port donne 6 453 ms : monde 3 135 ms, maillages spécifiques
3 209 ms, debug 0,48 ms, collision 4,57 ms, planification 103,53 ms. Le maillage
détaillé représente 3 097 ms du premier build. L'import et la reconstruction sont
déportés dans `SceneJob`, avec publication atomique et contrôle de révision ; la
réduction du coût total, la copie des grandes scènes et l'annulation restent ouvertes.

Les 85 contrats natifs passent sous Windows et Linux, dont le corpus Recast et ses
variantes éditées/aller-retour. Java FFM/ABI passe également : les 112 entrées de
la table C ont une référence Java dans l'audit statique. Cela ne prouve pas une
couverture sémantique de toutes les classes C++. La documentation obsolète sur les
segments Ground est corrigée d'après `JavaMotionPlanTest`.

Les contrats éditeur du port, des jobs et du mur passent sur les deux hôtes.
Deux échecs historiques subsistent : enveloppes boîte/capsule et admission du
deuxième agent de saut. Pour ce dernier, la projection du lien sélectionné donne
environ 4,17 m pour une limite d'agent de 4 m ; la génération Ground tolère encore
une cellule supplémentaire. Les limites n'ont pas été augmentées pour masquer le refus.

Clang-tidy : les 18 unités modifiées passent après correction des inclusions et
des conversions d'indices. Le lint des cinq scripts Python passe. L'audit de
duplication valide 894 groupes revus (tree-sitter, libclang et CPD), avec couverture
compilateur de 96/96 unités. Le prédicat d'orientation XY réellement dupliqué est
consolidé ; les nouveaux groupes de constructeurs vides sont revus explicitement.
Cela ne constitue pas une affirmation de zéro duplication dans toutes les dépendances.

La génération sérialise les valeurs de scène en float32, comme l'API native. Les
24 hashes sont identiques sous Windows et Linux. `canonical-equivalence.json`
vérifie que cette normalisation ne change aucun résultat natif hors temps de calcul.

La campagne historique `native-all` contre `5681d243` conserve **89/89 contrats
fonctionnels par version** (les 85 natifs et quatre contrôles supplémentaires),
mais seulement **20/21 contrats de benchmark** : streaming atteint 341,228 ms pour
un plafond inchangé de 320 ms. Le contrôle exact des 29 routes détecte aussi des
changements de coordonnées représentables et de leurs métriques dérivées après
réparation du support. Ces refus sont conservés : la campagne globale n'est pas verte.
Le diagnostic `route-delta.json` dénombre 59 positions modifiées, au plus une ULP
par coordonnée XY (déplacement maximal 0,00003412 m), avec hauteurs inchangées.
Les traces complètes, y compris les métriques dérivées, sont retenues dans
`regression.zip` ; aucun epsilon n'est ajouté au comparateur historique.

Le diagnostic complémentaire applique les mesures du même framework aux 21
benchmarks, avec huit paires et contrôles de référence. Les métriques fonctionnelles
et ressources passent, ainsi que les 21 comparaisons de temps de processus. Le
timer interne streaming reste refusé : médianes 290,323 → 297,939 ms, trois pics
candidat au-dessus de 320 ms (maximum 359,790) et un pic de contrôle de l'ancienne
version à 380,626 ms. Ce contrôle montre que les pics ne sont pas propres au nouveau
binaire ; il ne dédouane pas le candidat ni ne valide la campagne officielle.
Les deux catalogues historiques d'évitement passent ensuite leur comparaison
indépendante : 20 scénarios, égalité fonctionnelle, huit paires de mesures et
contrôles de référence. Leurs rapports complets restent dans `regression.zip`.

## Rejouer

```sh
python tools/editor/headless.py --all
ctest --test-dir build/Windows/native-dev/tools/editor -R 'editor-port|editor-jobs|editor-wall' --output-on-failure
python tools/editor/tests/gui_parity.py --build-directory build/Windows/native-dev --output build/new-parity
python tools/visualization/render_editor_campaign.py build/editor-campaign/RUN build/editor-images
```

Les images sont des captures natives ou des tracés des sorties natives ; aucune
géométrie ni trace n'est inventée. Les cas Recast et les benchmarks historiques
restent complémentaires du catalogue éditable.
