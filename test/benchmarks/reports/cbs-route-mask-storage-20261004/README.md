# CBS : stockage certifié des masques de routes

PLAN-001 / ARCH-001, **4 octobre 2026**, référence `a1c8343c`.
Les masques de route des états utilisaient huit octets même pour un catalogue
de quatre alternatives. La composition choisit maintenant un octet jusqu’à
huit routes, sinon le mot uint64 complet. La cardinalité est capturée dans
la boucle existante des propriétaires ; pas de nouvelle allocation ni charge.
Les calculs, identités et mutations de sous-ensembles restent uint64, le domaine
possède ses vecteurs PMR, ordre/matrices/algorithmes/contrôles sont partagés.
À24 agents, contenu du vecteur **192 →24 octets (−87,5 %)** ; cela n’est pas
une réduction de87,5 % du scratch total ou de la mémoire de l’application.

## Cinq catégories

1. **Valeurs/ordre/capacités** : **510 masques /9 840 sous-ensembles /
   65 536 ordres lexicographiques**, tous les bits de l’octet et **64 identités**
   du fallback, dont31/32/63. Neuf dispatchs0/1/4/8/9/16/32/64/65 ; choix
   typé central, capacités privées0/65 explicitement non supportées. Largeur
   choisie d’après cardinalité admise, pas les valeurs courantes ou fixtures.
2. **Domaine/contrôles/mémoire** : **323 cas /156 préfixes** budget/annulation,
   initialisation et partitions wide/byte exactement identiques jusqu’au refus.
   Catalogues1/4/8 et fallback9/16/32/64 ; byte9 refusé `invalidRequest` avant
   génération de bits. **24 normalisations**, six captures de cardinalité,
   parent immuable, PMR libéré. Cinq plafonds1/2/8/24/64 octets : nouveau
   vecteur passe, ancien uint64 refuse, aucun lease après la tentative.
3. **Anciens lots et parité** : cinq consommateurs CBS recompilés contre les
   nouvelles interfaces. Main **CBS11/11, Recast18/18** (mondes édités/deux sens),
   **coordination35/35** et Gradle nativeTest/Javadoc/publication locale passent.
   Régressions anciennes conservées ; aucun algorithme copié en Java, mode ou
   identité ABI ajoutés. Le fallback général des capacités publiques est inchangé.
4. **Studio et comparatifs** : dix replays12/24, deux directions, corps/ordre/
   repère. Tous les champs hors timing/scratch exacts, **dix pics plus bas**
   de4 480 à93 968 octets ; même quota, même travail et même nombre d’états.
   Huit catalogues natifs,8 rounds contrôlés : **409,215 →399,999 ms**,
   référence de contrôle407,229 ms, garde10 %/5 ms inchangé, PASS ; aucun gain
   CPU revendiqué. Vingt benchmarks : seul navigation-engine change, contrat
   absolu et comparatif contrôlé passent.19 autres binaires identiques héritent
   leurs preuves, **20/21** avec streaming toujours en échec/inconclusif, sans retry.
5. **Architecture et conventions** : `ReservationRouteMaskStorage`, politiques
   propriétaires byte/full word, kernel unsigned commun, choix central typé ;
   capture de metadata distincte des algorithmes et publication. Normalisation/
   partition réutilisent la mutation commune ; disposition insuffisante refusée,
   pas de troncature silencieuse ou cast répété dans la recherche. Complexités
   dispatch1/kernel1/capture6, préparation9/split13/initialisation12 ; helpers de
   tests séparés, maximum12. Lint strict main3/trial2 passe après réparation
   des includes/liaisons et séparation des tests, sans suppression de diagnostic.
   Imports Java/RGN/IDE/diff passent ; carte des frameworks actualisée, figure
   inspectée. Aucune source retirée ni dossier/package devenu vide dans ce lot.

| Scène | Scratch référence (octets) | Scratch actuel | Delta |
| --- | ---: | ---: | ---: |
| catalog-12-volume-False | 3319424 | 3243208 | -76216 |
| catalog-12-volume-True | 2816944 | 2812464 | -4480 |
| catalog-24-volume-False | 5463944 | 5401392 | -62552 |
| catalog-24-volume-True | 5301776 | 5268288 | -33488 |
| catalog-24-volume-False-mixed | 6133328 | 6039360 | -93968 |
| catalog-24-volume-False-order | 5453632 | 5391584 | -62048 |
| catalog-24-volume-False-transform | 5369576 | 5308704 | -60872 |
| catalog-24-volume-True-mixed | 6038032 | 5964560 | -73472 |
| catalog-24-volume-True-order | 5323960 | 5287784 | -36176 |
| catalog-24-volume-True-transform | 5340616 | 5301248 | -39368 |

![Différences mesurées du pic scratch natif](resources.png)

Vert : pic plus bas ; même axe en octets pour les dix scènes. Les barres sont
issues des rapports natifs, avec mêmes scènes, routes, corps et quotas.
Le supplément de cardinalité dans la valeur de capture est du stack : le pic
qualifié reste le **scratch PMR natif**, pas la mémoire globale/Java/Studio.

Les deux12 arrivent. Les huit24 restent refusés au million, zéro arrivée,
hôte `not_simulated` ; leurs états originaux371/198 restent identiques.
La fermeture sans diagonales reste [rejetée](../cbs-off-diagonal-closure-rejected-20261004/README.md)
sur sa hausse mémoire ; elle n’est pas incluse dans ce lot. La diminution du
stockage n’autorise pas à relâcher un garde futur. Prochaine action : mesurer
les cellules utiles de fermeture/propagation et les réutilisations de matrices,
puis retenir seulement une variante sans hausse du scratch courant.
PLAN-001/ARCH-001/REG-002 restent ouverts, aucun progrès universel annoncé.

Linux x86_64 Clang22.1.8 Release/libstdc++13, CMake3.28.3/Ninja1.11.1,
JDK25 ; Studio/Ground/avoidance/Jolt ON, Vulkan/LAB/profiling OFF.
WSL HEAD c738208ce6e18a2b83eb3d1b52e892d73479ad5f vérifié ; référence a1c8343c
gelée depuis un Windows propre, .a/runner finaux bit-identiques à l’essai.
Les producteurs conservent leurs diagnostics initiaux ; un état Git vide a été
écrit explicitement avant le freeze, aucun timing répété pour cet incident.
JUnit tronque les sorties passées à1 024 octets : seul le contrat de domaine
déjà construit a été rejoué pour retenir son stdout complet, aucune campagne
large répétée pour cette collecte.

`evidence.zip` : **291 entrées**, **1368241 octets**,
SHA-256 `ca84f65a1c8cbd775eb471926b221a48a2c6aabb93a71fb2d8d91feb0f89e027`. CRC, tailles, hashes et contenu relus.
