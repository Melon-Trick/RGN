# PLAN-001 — modèles physiques dans Engine et Studio

Windows ARM64 Release, LLVM MinGW 20260826. Base : `a2021530` ; référence des
benchmarks : `209a4af3`. ABI 1.94, 477 fonctions C et 46 configurations contrôlées.
[Contrat et exemples](../../../../docs/driven_motion.md).

Les agents Engine pilotent les modèles avec leur cycle de vie habituel et leurs
observations physiques complètes. Prévision, reprise, objectifs, formations et
arbitrage utilisent les mêmes états et le même pilote C++/C/Java. Studio accepte
également les modèles dans les affectations et les comparaisons de trafic.

| Validation | Résultat |
| --- | --- |
| Fonctionnels complets, hors benchmarks | 201/201, 305,96 s |
| Profil minimal | 143/143, 118,97 s |
| Dernier raccordement Studio | 4/4, dont corpus externe de trafic |
| Benchmarks contrôlés | 21/21, huit paires alternées et contrôles référence, seuils inchangés |
| Java | Suite FFM/layouts, build, Javadoc et publication |
| clang-tidy | 22 unités ; dernier diagnostic résolu dans les journaux finaux Studio |
| Parité | 477 entrées / 46 configurations et tests du garde |
| Duplication | Trois clones d’imports Java, 0,03 % ; seuil zéro jscpd refusé |

Les suites complètes précèdent le dernier raccordement du trafic physique Studio ;
les quatre consommateurs concernés passent après celui-ci. La campagne complète
inclut le corpus Recast et les mondes édités. Les benchmarks ont tourné sans build
ni autre campagne lourde concurrente. Le champ `diagnostic_passed` vaut vrai ;
`passed` reste faux car ce script appelle les mesures, pas l’orchestrateur complet.
Les métriques fonctionnelles sont strictes et les seuils sont inchangés.

Quatre scènes de formation véhicule/vol, dans les deux sens, étaient refusées
avant l’adaptation Studio et aboutissent ensuite. Le binaire avant correction
contient déjà les changements Engine de ce lot : son hash est conservé, il
n’est pas présenté comme une compilation exacte de la base Git. Les scénarios
headless rendent le code 3 lorsque la navigation réussit sans certification
physique globale ; leurs rapports distinguent bien les deux résultats.

Les contrats supplémentaires comparent prévision et exécution pas à pas,
replannent des groupes mixtes depuis un état mobile, conservent les réservations
sur refus et testent l’occupation finale des buts. Les formations Studio rejouent
freinage, trafic et reconstruction. Les tests de trafic individuel exercent
véhicule et vol pendant leur mouvement. Les premiers échecs de cette nouvelle
fixture (intervalle initial trop long) et leurs corrections sont conservés.
Les scènes de formation à un agent ne démontrent pas la coordination de grands groupes.

L’archive contient journaux, commandes, rapports, JUnit et mesures brutes.
Le catalogue est généré depuis les sorties natives et inspecté ; ses durées sont
celles du rejeu, pas des mesures statistiques. L’audit AST signale 167 fichiers
partiellement parsés. Aucun zéro code mort, zéro duplication ou contrôle GUI
CLion global n’est revendiqué.

```powershell
ctest --test-dir build/Windows/native-dev -R 'engine-driven|editor-(dynamics|traffic)' --output-on-failure
ctest --test-dir build/Windows/native-dev -j 4 -LE benchmark --output-on-failure
python tools/test/check_java_api_parity.py
```

Actions réservées, adaptateurs fins incrémentaux/flow fields, formations mobiles,
CBS physique et GPU restent ouverts. Aucune nouvelle preuve Linux/macOS.
