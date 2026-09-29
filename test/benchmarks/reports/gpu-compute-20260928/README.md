# Backend compute — 28 septembre 2026

Le backend Vulkan exécute réellement la construction CSR et les relaxations
Bellman-Ford sur l’Adreno X1-45. Le profilage isolé ne démontre aucun gain sur ces
charges : le CPU reste le défaut. Le profil chronométré porte sur le noyau en
staging ; les contrats natifs et les routes physiques intégrés ont ensuite passé
les replays ci-dessous. La validation Java et des consommateurs Studio reste
suivie par l’orchestrateur.

## Contrats intégrés

Le passage `next-integrated/20260928-152224-cf1ad8c9` réussit les contrats compute
CPU et Vulkan, puis les quatre replays externes Dungeon/Undulating × CPU/Vulkan.
Chaque replay couvre Volume et Ground, les deux objectifs opposés, la géométrie
originale et modifiée, avec 32 origines : **256 demandes par replay**, soit
1 024 comparaisons de routes avec LPA, dont 512 sur le backend matériel.
Les coûts binary64, les portails, les statuts et les points matérialisés
correspondent exactement. Les quatre CSV de champs GPU conservés sont également
identiques octet par octet à leurs homologues CPU.

Volume vérifie chaque segment avec `permitsSegment` et le rayon du corps. Ground
vérifie le support de chaque point par les triangles détaillés, avec le helper
historique `unsupportedPathPoints` ; ce dernier ne constitue pas une preuve
indépendante du corps balayé entre les points. Les tests compute couvrent aussi
11 030 additions arithmétiques par backend, les égalités de coût/nombre de pas,
les cycles à coût nul, les continuations sous quota, le refus d’allocation à un
octet sans mutation des coûts, les libérations du ledger et le refus Vulkan
lorsque l’arrondi hôte n’est pas au plus proche.

`integrated-tests.log` conserve le passage entier, y compris les deux échecs
Studio causés par leur quota BF insuffisant ; les tests compute et leurs quatre
corpus passent. Ces durées de validation ne sont pas une campagne temporelle
isolée. `integrated-provenance.json` conserve les empreintes des sorties et images.

Les figures sont rendues depuis les CSV natifs avec
`tools/visualization/render_flow_field.py`, puis inspectées. Les alias de fichiers
utilisés pour raccourcir les titres contiennent exactement les mêmes données.
Couleur : coût restant ; flèches : prochain passage ; orange : succession native
des cellules ; gris : cellules sans accès à cet objectif. Les axes conservent les
proportions du monde.

![Champ Vulkan Dungeon Volume](dungeon-volume.png)

![Champ Vulkan Undulating Ground](undulating-ground.png)

## Charge et résultats

Les deux fichiers Recast 1.6.0 `dungeon.obj` et `undulating.obj` sont construits en
Volume avec un voxel égal à la plus grande dimension divisée par 20, un rayon de
0,15 voxel et une connectivité 26. Une modification retire les triangles à moins
de trois unités du barycentre du triangle central. Les deux objectifs aux quarts
opposés gardent leurs positions originales après modification. Chaque champ est
recalculé trois fois sur CPU et GPU : **48 champs**, avec comparaison de chaque
coût binary64 et de chaque indice de portail contre LPA CPU. Aucun écart.

| Corpus | Médiane Bellman-Ford CPU | Médiane Vulkan totale | Capture CPU initiale | Préparation initiale |
| --- | ---: | ---: | ---: | ---: |
| Dungeon | 3,186 ms | 30,901 ms | 40,535 ms | 6,425 ms |
| Undulating | 1,671 ms | 30,676 ms | 17,774 ms | 2,748 ms |

Le temps total Vulkan inclut allocation du buffer si nécessaire, upload,
construction CSR, relaxations, soumissions/attentes et readback. L’initialisation
du dispositif/pipeline est séparée dans `setup_ms` : 164,205 ms pour le premier
Dungeon, 51,983 ms pour le premier Undulating. Les timestamps du kernel ne sont
pas un temps applicatif : Dungeon effectue environ 11,7 ms de calcul GPU, contre
29–31 ms hôte au premier objectif. Le batch GPU poursuit jusqu’à 64 tours avant
de lire la convergence ; CPU s’arrête dès le premier tour stable. Les quotas
comptent les tours réellement exécutés, chacun coûtant tous les nœuds.

Ce créneau était isolé des builds, autres tests, rendus et compressions, confirmé
par l’orchestrateur. Les CSV conservent chaque répétition, les deux générations,
les deux objectifs, les transferts, le kernel et l’initialisation. Les médianes
ci-dessus portent sur les douze champs par backend et corpus, sans le setup ni
la capture. Les seuils des anciens benchmarks n’ont pas été modifiés.

## Exactitude et disponibilité

Le dispositif annonce `shaderInt64=true` et `shaderFloat64=false`. Le noyau
additionne les coûts positifs binary64 avec des entiers 64 bits, arrondi au plus
proche avec égalités au pair. La sonde arithmétique initiale a comparé **202 036**
additions bit à bit avec le CPU, sans écart : subnormaux, normalisation, égalités
d’arrondi, infini et débordement compris. Son log est retenu comme preuve
fonctionnelle ; ses temps ne sont **pas isolés** et ne sont pas utilisés ici.

La sélection directe du manifeste Qualcomm utilise des antislashs Windows.
Le premier essai avec des slashs a échoué au chargement de la DLL relative :
`loader-failure.log` conserve ce refus. Les variables sont propres au processus :

```powershell
$env:VK_DRIVER_FILES='C:\Windows\System32\DriverStore\FileRepository\qcdx8380.inf_arm64_8053adc44985505a\qcvk_icd_arm64x.json'
$env:VK_LOADER_LAYERS_DISABLE='*'
```

Le test négatif `before-feature.log` utilise l’ancienne bibliothèque CPU du
checkpoint : l’algorithme public 2 y est refusé. Les sources exactes du probe
profilé sont conservées en fichiers `.txt` ; `provenance.json` fournit leurs
empreintes et celles des résultats. Les versions/hashes de glslang et des headers
Vulkan sont aussi conservés dans `native/shaders/compute_routes.json`.

## Périmètre

La construction GPU concerne l’index CSR des arêtes déjà publiées. La
voxelisation, les coûts des providers, la capture fine, la projection et la
certification des corps restent CPU. Bellman-Ford recalcule le champ après une
édition ; il ne remplace pas une réparation incrémentale LPA* ou D* Lite. La
réutilisation d’un champ terminé évite toute nouvelle soumission. Les buffers
Vulkan sont admis au budget partagé selon leur allocation réelle ; les
allocations opaques du pilote ne constituent pas une mesure du RSS.

L’exécution matérielle mesurée ici concerne Windows ARM64. La compilation et les
refus sur les autres plateformes demandent leurs propres preuves ; aucune
exécution Linux/macOS n’est déduite de celle-ci.
