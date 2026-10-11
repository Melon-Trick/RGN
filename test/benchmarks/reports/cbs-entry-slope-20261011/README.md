# CBS : prédire le temps du premier contact

**11 octobre 2026, PLAN-001 / ARCH-001, référence `044bf2d6`.**
Windows x86_64, GCC13 Release, CPU, Ground/avoidance actifs, Vulkan désactivé,
ABI1.124. Les huit grands cas exacts restent refusés au million : aucun ticket clos.

## Correction et contrat

La sonde mémorise le premier contact d'une paire de segments, mais prédisait
son déplacement avec la dérivée du rapprochement maximal. Pour un contact
intérieur entre deux segments affines, la dérivée implicite de la distance
au rayon donne `dt/dD = dot(separation, va) / dot(separation, va-vb)`.
Elle propose désormais le temps correspondant. Les contacts tronqués au début
du recouvrement, les fins maintenues et les pentes singulières gardent l'ancienne
estimation ; une prédiction non finie réutilise le témoin mémorisé.

Ce calcul reste un indice : toutes les propositions passent par le même CCD
sur de vrais segments. Une absence ne certifie pas une route libre. Le contrat
Probe/Factory et la composition positive commune sont conservés ; aucune
allocation de requête, nouveau mode, ABI, politique CBS ou code Java.
Le helper pur reste dans l'implémentation propriétaire du suivi ; état/callbacks
empruntés synchrones, sondes fixe88/suivi280 octets inchangées. Pas d'exception
de scène, coordonnées, effectif ou ordre dans le comportement livré.

## Cinq catégories retenues

1. **Oracle et régression.** Trois premières sondes puis144 croisements avec
   oracle quadratique indépendant : trois échelles, rotation, inversion des
   identités et de l'oracle initial, deux horloges0/2^40, maintien final et
   trois rapports de vitesse. L'ancien suivi décline un contact local ; le
   correctif le certifie. Les résultats doivent appartenir à l'intervalle
   analytique de contact, sans imposer l'ordre au témoin positif.
2. **Géométrie et ressources.** 36 croisements/2268 bits historiques,36 densités
   asymétriques/2268 bits,5184 cas non uniformes,12 régressions de feuilles
   déjà déclinées et14 interruptions ; absence d'allocation et libération.
   Clang22 NDEBUG ASan/UBSan/leaks passe, états88/280 inchangés.
3. **Architecture et revue.** GCC13 O3 aux flags CMake historiques ; revue
   Clang22 configurée et cognitive≤17 sur l'implémentation et le nouvel oracle.
   Refus de promotion double et simplification booléenne conservés puis réparés.
   Un objet changé sur384,383 identiques ; archive privée/main identique et
   runner identique hors timestamp/checksum PE. Le snapshot effectivement
   compilé reste conservé ; format/import direct et réparation booléenne
   du source final ne changent aucun payload. Observateur séparé sous les
   contrats Domain/Open, sans lecture géométrique ni décision de recherche.
4. **Anciens consommateurs.** development.py bounds21,scale24,coordination40,
   Recast Dungeon/Undulating édités dans les deux sens, C/layout/Java FFM,
   Javadoc et publication locale. Le premier passage20/21 refuse uniquement
   la garde de packages, interdite d'accès à son Temp de sandbox ; la reprise
   hors sandbox passe21/21 sans changement de test.3456 compositions gardent
   tous les champs hors travail optimisé :594 hausses,519 baisses,
   1123260→1124809 contrôles cumulés (+1549,+0,138%). Cet écart est conservé,
   pas transformé en gain universel.
5. **Studio et performance.**18 rapports complets aux caps1M/4096/64MiB,
   1800 pas/120s : dix bornés/216 arrivées, mêmes champs fonctionnels et
   états/PMR hors travail/conflits/durées ; huit exacts refusés, zéro arrivée.
   Les différences de leurs préfixes sont retenues. Benchmark navigation-engine
   avec objet/source/baseline historiques et politique inchangés, huit rounds
   alternés et contrôles référence/référence dans les deux sens passants.
   Médianes51,53485/53,7108ms, limite56,688335ms ; aucun gain CPU annoncé.

## Mesures aux quotas d'origine

| Catalogue | Référence | Livré | Nœuds | Pic PMR, octets | Arrivés |
| --- | ---: | ---: | ---: | ---: | ---: |
| catalog-24-volume-False-exact | 1000000 | 1000000 | 651 | 5418004 | 0 |
| catalog-24-volume-False-bounded_arrival | 608826 | 588893 | 226 | 5100928 | 24 |
| catalog-12-volume-False-bounded_arrival | 138962 | 126192 | 67 | 2705012 | 12 |
| catalog-12-volume-True-bounded_arrival | 148004 | 138871 | 69 | 2702984 | 12 |
| catalog-24-volume-True-exact | 1000000 | 1000000 | 579 | 5403252 | 0 |
| catalog-24-volume-False-mixed-bounded_arrival | 317650 | 304907 | 88 | 5588656 | 24 |
| catalog-24-volume-False-mixed-exact | 1000000 | 1000000 | 706 | 5951820 | 0 |
| catalog-24-volume-False-order-bounded_arrival | 398487 | 380107 | 106 | 5053984 | 24 |
| catalog-24-volume-False-order-exact | 1000000 | 1000000 | 644 | 5414956 | 0 |
| catalog-24-volume-False-transform-bounded_arrival | 412305 | 397630 | 113 | 4977408 | 24 |
| catalog-24-volume-False-transform-exact | 1000000 | 1000000 | 649 | 5340084 | 0 |
| catalog-24-volume-True-bounded_arrival | 486671 | 469603 | 147 | 5077264 | 24 |
| catalog-24-volume-True-mixed-bounded_arrival | 401206 | 394000 | 115 | 5602384 | 24 |
| catalog-24-volume-True-mixed-exact | 1000000 | 1000000 | 473 | 5802564 | 0 |
| catalog-24-volume-True-order-bounded_arrival | 564426 | 547194 | 199 | 5107336 | 24 |
| catalog-24-volume-True-order-exact | 1000000 | 1000000 | 571 | 5409196 | 0 |
| catalog-24-volume-True-transform-bounded_arrival | 564892 | 548442 | 199 | 5106184 | 24 |
| catalog-24-volume-True-transform-exact | 1000000 | 1000000 | 577 | 5411548 | 0 |

![Travail et arrivées, même échelle](work.png)

Bleu : arrivée vérifiée ; rouge : refus au quota. Sélection4/18, contrôles
facturés au budget, sans mesure de vitesse dans cette figure.

## Diagnostic de la recherche exacte et suite

Un décorateur privé du domaine et du propriétaire Open copie les valeurs
canoniques, sans retenir les objets natifs ni rejouer la géométrie. Deux
replays exacts et un contrôle borné conservent tous les champs non temporels,
y compris travail/nœuds/PMR. Le contrôle borné n'instancie pas l'observateur exact.
À l'aller :662 préparations,651 clés admises,411 retraits ; dernier nœud
observé18 agents aux routes libres, coût117,833 et borne120,267. Retour :595
préparations,579 clés,376 retraits ;14 agents aux routes libres, coût119,75
et borne122,067. **Zéro doublon déjà admis avant préparation sur ces deux
préfixes** : cela ne justifie pas un nouveau cache ou une préparation évitée.
Les valeurs de coûts du log ont six chiffres significatifs ; ne pas les
présenter comme des certificats numériques supplémentaires. Les valeurs
copiées diagnostiques vivent hors PMR et ne qualifient pas la mémoire processus.

Les résultats publiés de [CCBS+DK](https://ojs.aaai.org/index.php/SOCS/article/view/31553)
motivent l'étude des partitions de conflits ; leurs gains ne se transfèrent
pas à nos catalogues physiques. Prochaine action : comparer la composition
minimale et le domaine relatif sur les grands catalogues aux mêmes caps,
avant de choisir une modification des partitions/bornes. La comparaison
minimale sur3456 petits cas n'établit pas le meilleur domaine à24 agents.

[Résumé](summary.json), [mesures](measurements.json), [préfixes](search-prefixes.json),
[identités](final-inputs.json), [manifestes SHA256](manifest.json),
[rapports/CSV/logs](evidence.zip), [sources/producteurs/patch](producers.zip).
ZIP CRC et chaque empreinte contrôlés. Producteurs dans
`build/cbs-entry-slope-20261011` et `build/cbs-entry-search-profile-20261011` ;
les scripts protègent les snapshots contre l'écrasement, ils ne doivent pas
être relancés aveuglément après changement de référence.

Limites : replays Studio natifs, `physics=not_simulated` ; GUI/physique hôte,
RSS, autres plateformes, audit global et21 benchmarks globaux non requalifiés.
Catalogue/départs finis, budgets d'origine conservés, aucune garantie universelle.
