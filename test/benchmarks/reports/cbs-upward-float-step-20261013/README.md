# Seuils CBS — voisins flottants partagés — 13 octobre 2026

**Recherche CBS : 23.0908 → 20.9149 ms,
−9.42 %**, huit triplets avec contrôle stable. Port vers +∞ ajouté au
kernel mathématique existant, désormais `NormalFloatNeighbor` ; l'ancien header
vers zéro est retiré après découverte CMake/CI/scripts/docs/consommateurs.
Aucune duplication du décodage, allocation, politique utilisateur ni changement ABI.

Le kernel fournit deux calculs purs : voisin vers +0 ou +∞. Le chemin binary64
normal intérieur déplace le mot encodé d'une unité ; vers +∞, le signe détermine
le sens. Les zéros, subnormales, transitions normal/subnormal et débordement,
infinis/NaN, formats différents et macro fast-math utilisent `std::nextafter`.
Valeurs binaires, flags FENV et errno suivent la bibliothèque ; le mode d'arrondi
est conservé. Les frontières exigent ce repli car `nextafter` signale les sorties
du domaine normal. [Contrat GNU libc](https://www.gnu.org/software/libc/manual/html_node/FP-Bit-Twiddling.html).

Le consommateur `ReservationSpatialBounds` conserve formules, ordre, paramètres,
projections binary32, feuilles exactes, charges et payload de 72 octets. Seuls les
arrondis dynamiques des seuils binary64 utilisent le nouveau port. Le helper est
un contrat de calcul pur selon CODE_REVIEW §1, hors famille de stratégie publique ;
la composition de l'index et du CBS ne change pas. Revue étendue aux références
du kernel/index, au transport C/Java et aux consommateurs Studio ; ARCH-001 reste
ouvert pour les autres périmètres. Baseline numérique inchangée : 164 entrées.

Cinq catégories validées :

1. **Contrat numérique** : 800 432 voisins bits/flags/errno et 200 112 écarts sous
   quatre modes FENV par compilateur GCC/Clang UBSan ; 150 000 modèles indépendants
   de segments, 35 937 identités/contacts, 18 variantes et 12 extrêmes conservés.
2. **Fautes et replis** : huit fautes rouges (deux pas, subnormales accélérées,
   mauvais signe et débordement accéléré), deux contrôles de coût rouges avant,
   12 contrôles positifs coût/représentations/layout/macro fast-math. Le pas normal
   vers +∞ effectue un appel bibliothèque avant, zéro après ; 240 cas float,
   long double et double par contrôle de représentation, errno initial EDOM.
3. **Préservation** : trois cartes/counter-runners entièrement identiques hors
   champs de temps ; huit grands exacts originaux gardent status 4, travail 1 M,
   routes et ressources. Le palier configuré 1 s/64 Mio, borné 1,25 est rejoué :
   8/8 catalogues, 192/192 arrivées, oracle balayé/configuration/pics PMR passants.
4. **Consommateurs** : CBS/bornes, corpus Recast et mondes édités dans les deux
   directions, coordination C++/C/Java, Gradle FFM/check/javadoc/publication,
   72 anciens retours, huit généralisations et cinq contrats de budget passent.
5. **Performance** : mesures sans profiler, chauffe puis huit triplets sur CPU0,
   référence immutable et contrôles ; vrais profils 199 Hz / DWARF 32 K séparés,
   sorties et SHA vérifiés, traces brutes et manifeste relus entièrement.

| Carte originale | nextafter référence | nextafter candidat | Réduction |
|---|---:|---:|---:|
| catalog-24-volume-False-mixed-exact | 1,650,371 | 1,070,752 | 35.12 % |
| catalog-24-volume-True-order-bounded_arrival | 1,888,274 | 1,091,926 | 42.17 % |
| catalog-12-volume-False-bounded_arrival | 723,877 | 438,138 | 39.47 % |

Ces compteurs instrumentent les appels du kernel, y compris des expressions
constantes ; ils ne sont pas une mesure CPU. Les arguments nuls conservent leurs
comptes 191 196 / 249 482 / 60 840 et les mêmes traitements bibliothèque.

Mesure temporelle : retour/ordre Volume à 24 agents, catalogue borné facteur 1,25,
caps originaux **1 M travail / 4 096 nœuds / 64 Mio**, zéro pas simulé.
256 previews avec caches recréés, routes préparées une fois ; médiane du contrôle
23.2071 ms, stabilité validée dans les deux sens.
Tous les champs hors temps sont identiques ; médianes et observations complètes
figurent dans [summary.json](summary.json). Les captures perf servent à attribuer
le coût et ne remplacent pas cette mesure temporelle.

Commandes privées conservées dans [evidence.zip](evidence.zip) : `probes.py`,
`fallback.py`, `build_linux.py`, `timing.py`, `campaigns.py`, `validate.py`,
`retain.py`, `publish.py`. Les campagnes lourdes ont été exécutées séquentiellement. Le reçu Windows
`20261013-145752-68ddec6f` est une compilation interrompue avant résultat, conservée
et exclue de la qualification ; le processus absent a été vérifié avant reprise.
Référence `b9bd491d`, noyau équivalent à `6255f704` ; bibliothèque/build configurés
réutilisés, overlay CBS isolé, provenance/SHA/commandes dans `runners.json` et les
receipts. Les sources de l'arbre configuré Linux sont une archive sans `.git`,
aucun worktree détaché n'a été créé ou déplacé. HEAD WSL du checkout vérifié.

Receipts Windows conservés :

- `cbs-bounds` : `20261013-154834-468ea6a2`, contrats passants.
- `cbs-scale` : `20261013-155023-41883f17`, contrats passants.
- `coordination` : `20261013-155057-16eb10c7`, contrats passants.
- `cbs-arrivals` : `20261013-155202-17d8a3d9`, contrats passants.
- `cbs-generalization` : `20261013-155309-8321a1bf`, contrats passants.
- `cbs-budget` : `20261013-155550-b4813d6a`, contrats passants.

## Vérification des anciens benchmarks hors CBS

**21/21 contrats historiques et 21/21 comparaisons contrôlées passent** :
clearance, registry/pipeline, pathfinding, scalabilité/runtime, états/snapshots,
Volume/Surface/Ground, streaming, avoidance, multi-domain, trajectoires, retarget,
suivi de chemin et publication de liens. Workloads/baselines protégés identiques ;
champs hors temps comparés exactement, ressources sans hausse, mêmes seuils
`native-common`, huit triplets avec chauffe et contrôles dans les deux sens.
Archives référence/candidat sans timer ni compteur ; mêmes harnesses/options de
compilation. Archives natives de la lignée validée réutilisées ; seuls les objets
CBS sont remplacés par les deux versions de production sans instrumentation.
Les commandes, binaires SHA, baselines SHA et mesures sont conservés dans le ZIP.
Cette campagne exécute les 21 benchmarks, pas les stages fonctionnels complets ni
les checks additionnels streaming/catalogues du profil `native-all`.

| Benchmark | Référence médiane ms | Candidat médiane ms | Verdict |
|---|---:|---:|---|
| clearance | 33.903 | 33.564 | passed |
| registry-pipeline | 647.931 | 657.394 | passed |
| navigation-pipeline | 469.339 | 484.620 | passed |
| kinematic-pathfinding | 1257.141 | 1284.928 | passed |
| runtime-scalability | 1647.948 | 1647.751 | passed |
| world-state | 35.285 | 32.182 | passed |
| snapshot-cow | 109.749 | 108.798 | passed |
| production-runtime | 197.056 | 194.504 | passed |
| volume-query | 47.861 | 48.300 | passed |
| surface-navigation | 41.024 | 42.041 | passed |
| navigation-engine | 36.005 | 35.645 | passed |
| ground-navigation | 233.957 | 236.564 | passed |
| ground-streaming | 532.364 | 532.636 | passed |
| ground-scenarios | 19.733 | 20.249 | passed |
| avoidance | 77.034 | 78.485 | passed |
| multi-domain | 18.337 | 19.159 | passed |
| trajectory | 89.684 | 89.510 | passed |
| trajectory-retarget | 41.703 | 42.006 | passed |
| path-following | 106.959 | 107.210 | passed |
| advanced-runtime | 82.673 | 84.681 | passed |
| link-publication | 7.920 | 7.971 | passed |

Audit des piles natives complètes : zéro frame inconnu, en dehors du sous-arbre
CBS les feuilles chaudes incluent `OccupancyPressure::evaluate`, les distances
voxel/rows, `sampleSpanAtDistance` et `VolumeQueryPolicy::allow`. Les parts de
capture hors CBS (69,9 % / 75,0 %) concernent une construction/préparation et
256 previews CBS ; elles ne prouvent ni gain ni régression d'une phase générale.
Revue des ports `VolumeQueryPolicy` et `QueryPolicyInvocation` : filtres/coûts/
heuristiques hôtes, état d'échec, annulation et validation du chemin sont partagés.
Une optimisation ne doit supprimer ni appels hôtes requis ni contrôle final.
Prochaine investigation de recherche générale : instrumenter coûts et répétitions
des filtres, clearance/pression et sampling sur les trois catalogues et sur les
benchmarks Volume/Ground, puis mesurer les phases sans profiler avant de changer
le kernel. Aucun correctif de recherche générale sans cause commune démontrée.

Limites : gain qualifié sur cette recherche CBS achevée, **pas sur la préparation
ni le temps total Studio**. Le palier d'arrivées utilise une échéance coopérative
de recherche, pas une garantie temps réel ni 64 Mio pour tout le processus.
Exécution native/oracle balayé validés ; moteur physique externe non simulé et
lancement interactif Studio non qualifié par ce lot. Les huit optimums exacts,
PLAN-001 et ARCH-001 restent ouverts ; aucune garantie universelle de progrès.
L'essai antérieur de suppression conditionnelle des pas nuls reste rejeté.
Prochaine action : instrumenter les visites, réductions et rejets de
`ReservationTrajectoryIndex::compare` sous `matchingBound` sur ces catalogues,
puis supprimer uniquement le travail répété démontré sous les mêmes contrats.

![Mesure avec contrôle](timing.png)
![Appels instrumentés](calls.png)
![Profil référence](reference-flamegraph.png)
![Profil candidat](candidate-flamegraph.png)

Flamegraphs : largeur = CPU échantillonné, pile de bas en haut, couleurs par hash
de symbole ; noms décodés/abrégés uniquement pour l'affichage, poids conservés.
[Référence interactive](reference-flamegraph.svg), [candidat interactif](candidate-flamegraph.svg),
[capture référence](perf-reference.zip), [capture candidat](perf-candidate.zip),
[manifeste et SHA](manifest.json). Les inconnus parents/feuilles du CBS figurent
dans le résumé de profil ; aucune qualification globale des boucles.
