# ARCH-001 — Stratégies hôtes de points de lissage

17 septembre 2026, Windows ARM64, Release, LLVM MinGW et JDK 25.
Référence préservée : `0cabe92e46c7033b975d4667d7f6518f470b52c1`.
Implémentation : runners `50268e02`, natif `664f1f81`, Java `0a511e31`.

Le [contrat commun](../../../../docs/smoothing_strategies.md) accepte une proposition
hôte bornée, puis conserve le fitter et la certification natifs. C++, ABI 1.38
et Java exposent la stratégie, les builders, la rétention et les diagnostics.
Une scène refuse la sauvegarde d'une fonction hôte plutôt que de la perdre.

## Résultats

| Vérification | Résultat retenu |
| --- | --- |
| CTest complet, série sans compilation concurrente | **140/140**, 162,28 s |
| CTest minimal | **80/80**, 12,28 s |
| Java FFM, complet et minimal | Deux suites réussies, avec les anciens contrats de callbacks asynchrones |
| Parité ABI / Java | **146 entrées**, layouts et appels réels ; ce comptage ne prouve pas toute la parité C++ |
| Spotless / Javadoc strict | Réussis |
| clang-tidy | **12 unités vérifiées**, aucun diagnostic final ; pas un scan global CLion |
| Campagne éditeur | **24/24 cartes** ; variantes historiques fluidité et comfort dans CTest |
| Corpus externe | Recast, modifications de monde et sens inverses rejoués par CTest |
| Benchmarks historiques | **20 concluants**, un contrôle indéterminé puis un rejeu isolé concluant |

La régression dédiée couvre trois identités de domaine, trois échelles, deux
sens et les trois modes de lissage. Elle vérifie la proposition réellement
appelée, les endpoints exacts, l'enveloppe, les segments, le changement de révision,
les valeurs non finies, les exceptions et le retarget transactionnel. Les contrats
C/Java vérifient la conservation du callback après destruction du handle créateur,
les trajectoires, contrôleurs et agents, ainsi que les structures ABI historiques.
Les trois identités utilisent un oracle synthétique commun ; elles ne constituent
pas une preuve de physique corporelle Surface. Les cas externes restent complémentaires.

La mutation qui désactive l'appel hôte échoue au test `smoothing-strategy`
(code CTest 8). Le code correct est restauré avant toutes les validations finales.

## Comparaison temporelle

Politique `tools/test/regression/profiles/native-common.json` inchangée :
huit mesures alternées référence/candidat/contrôle, seuil 10 % et marge 5 ms.
Les métriques fonctionnelles et de ressources des 21 workloads sont conservées.

La campagne entière reste **indéterminée** pour `multi-domain` : les médianes de
référence et de contrôle valent 38,95 et 32,02 ms, malgré le même binaire.
Le candidat est à 30,83 ms, dans le seuil. Le rejeu isolé des mêmes binaires et
de la même politique passe : référence **31,58 ms**, candidat **31,63 ms**,
contrôle **32,53 ms**. Les empreintes binaires concordent. Ce résultat séparé
ne remplace pas le rapport indéterminé et ne démontre pas un gain de performance.

Un passage CTest parallèle antérieur conserve l'échec temporel Ground streaming
(379,903 ms pour une limite de 320 ms), pendant une compilation concurrente.
Le passage final en série et le comparatif référence/candidat sont distincts ;
aucun seuil ni test historique n'a été supprimé pour obtenir un passage.

## Duplication et limites

L'audit AST couvre 932 fichiers et 5 195 méthodes, avec 105 fichiers présentant
des erreurs de parsing (103 sur la référence). Les deux nouveaux cas impliquent
les macros C ABI ; compilation et clang-tidy les vérifient séparément.
Aucun nouveau corps substantiel exact de production n'est détecté. Un groupe
normalisé rapproche les constructeurs `OrcaAgentSetup` et `SmoothingSetup` :
ils copient chacun sept champs de configurations distinctes ; aucune logique
d'algorithme à mutualiser. CPD ne trouve aucun groupe exact de production touchant
les fichiers modifiés. jscpd : 702 fichiers, zéro clone au seuil existant
de 100 tokens / 12 lignes. Cela ne prouve pas zéro duplication sémantique globale.

Les callbacks hôtes sont coopératifs : leur durée et leurs allocations privées
ne peuvent pas être interrompues par les budgets natifs. Le port ne change ni
le nombre de points, ni les actions, ni l'oracle. Aucun chargement de code depuis
l'interface éditeur n'est ajouté. Linux/macOS et les autres ports hôtes restent
ouverts dans ARCH-001 ; PUB-001, SEM-001 et SURF-001 restent distincts.

## Incidents conservés

Un mauvais `OutputRoot` passé au runner Java a supprimé le build natif généré.
Les sources et les 109 binaires de référence sont restés intacts ; le candidat
a été reconstruit avec sa configuration préservée. Le runner refuse désormais
un dossier contenant des fichiers étrangers avant toute suppression, avec deux
régressions de préservation. Les fixtures CMake héritent du générateur et de
l'outil de build parent et repartent d'un cache neuf.

L'archive conserve également les échecs intermédiaires de compilation, l'ancien
test d'enum Java, le lancement Java sur le mauvais layout minimal, les erreurs
de permissions de test, les premiers diagnostics statiques et le démarrage du
comparatif sans manifeste. Ce dernier n'avait effectué aucune mesure ; le
manifeste a été restauré depuis les commandes de benchmarks inchangées, avec
une nouvelle vérification des empreintes de référence.

## Preuves et rejeu

[Archive](evidence.zip) : **789 artefacts**, 5 747 009 octets, CRC et manifestes
SHA-256 vérifiés. Elle contient les sorties brutes de benchmarks, journaux,
diff d'implémentation, configurations, hashes des sources, test rouge, audits,
captures natives et rapports éditeur. Les grandes inspections géométriques
des rapports compacts sont omises avec leur hash source ; les rapports slalom
et spirale de vol sont conservés intégralement.

SHA-256 : `8ded6b985f4551e1990cdb329ce38e4ace67b8b97de3fadc2730f9a2ac51a3c1`.

```powershell
ctest --test-dir build/Windows/native-dev -C Release --output-on-failure -j 1
ctest --test-dir build/Windows/native-minimal -C Release --output-on-failure -j 1
bindings/java/run_tests.ps1 -SkipNativeBuild -OutputRoot build/Windows/smoothing-java-replay -NativeLibrary build/Windows/native-dev/native/libbeyond_the_stars_c.dll -AbiLayoutTool build/Windows/native-dev/native/tests/beyond-the-stars.java-abi-layout.exe
python tools/test/check_java_api_parity.py
python test/benchmarks/reports/jump-range-20260916/compare.py build/Windows/smoothing-reference-0cabe92e build/Windows/native-dev build/smoothing-benchmark-replay
python tools/visualization/render_trajectory_comparison.py --input build/Windows/native-dev/smoothing-strategy.csv --output build/smoothing-replay.png --configuration 'Windows ARM64 · Release'
```

Les courbes ci-dessous proviennent du test natif et sont seulement dessinées par
Python. L'image a été inspectée, avec échelle physique identique sur les axes.
L'exemple en espace libre mesure 6,12 m et 4,95 m ; il illustre une proposition
hôte acceptée, sans démontrer sa supériorité générale.

![Courbes natives et endpoints fixes](smoothing.png)
