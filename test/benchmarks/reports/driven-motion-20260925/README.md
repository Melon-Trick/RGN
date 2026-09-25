# PLAN-001 — modèles physiques et réservations

Windows ARM64 Release, LLVM MinGW 20260826. Base : `693f1106` ; référence
des benchmarks : `209a4af3`. `source-sha256.json` identifie les sources validées.

Le contrôleur C++/C/Java et Studio prévoient et exécutent les mêmes actuateurs,
avec état physique complet, parking explicite et admission atomique des groupes.
Une reconstruction refusée préserve le runner ; une reprise acceptée conserve
vitesses, orientation, rapports et commandes. [Contrat](../../../../docs/driven_motion.md).

| Validation | Résultat |
| --- | --- |
| Tests fonctionnels complets, hors benchmarks | 200/200 ; 325,90 s, quatre processus |
| Profil minimal | 142/142 ; 119,30 s |
| Capture finale / contrat C | 2/2 |
| Benchmarks contrôlés | 21/21 ; huit paires alternées et contrôles référence, seuils inchangés |
| Java | Suite FFM et layouts ABI, build, documentation, publication |
| Garde déclaratif | 470 fonctions / 46 configurations, tests du garde validés |
| clang-tidy | 18 unités modifiées, aucun diagnostic final |
| Duplication | Trois clones d’imports Java, 0,03 % ; seuil zéro jscpd toujours refusé |

Les cinq scènes réservées échouent avec l’ancien exécutable sur
`reservation_executor_unsupported`. Après correction : cinq scènes réussies,
six arrivées. Véhicule et vol sont exercés dans les deux sens, avec freinage,
arbitrage de trafic, reconstruction depuis un état mobile et rejet d’un obstacle
superposé. Deux véhicules se croisent avec départ différé et tenue de pose.
Les fixtures complètent la suite existante, dont Recast externe et mondes édités ;
elles ne prouvent pas les contacts de tous les modèles sur tous les terrains.

Les contrats comparent chaque pas de prévision/rejeu, refusent une attente si le
corps bouge, contrôlent les quotas sans sortie partielle, les callbacks qui lèvent
une exception et la restauration du contrôleur. Java protège aussi les ressources
empruntées contre une fermeture réentrante. Les cinq anciennes fixtures dynamiques
restent dans la suite. Les échecs intermédiaires de compilation, de documentation
et de fixtures sont conservés avec leurs corrections ; aucun seuil n’est changé.

L’audit AST signale 166 fichiers partiellement parsés. Aucun résultat global de
zéro duplication, de zéro code mort ou d’inspection GUI CLion n’est revendiqué.
Les benchmarks sont exécutés après les compilations/tests concurrents. Leur
`diagnostic_passed` est vrai ; le champ général `passed` reste faux car ce script
ne lance pas l’orchestrateur complet du framework. Les tests sont documentés
séparément ci-dessus. Les métriques fonctionnelles des 21 benchmarks sont strictes.

`evidence.tar.xz` contient les scènes et rapports natifs, les résultats avant/après,
JUnit, commandes, analyses et mesures brutes. Les deux images ont été inspectées.
Les temps affichés sur les images sont ceux du rejeu, pas un benchmark statistique.

```powershell
ctest --test-dir build/Windows/native-dev -R 'driven-motion|editor-dynamics' --output-on-failure
ctest --test-dir build/Windows/native-dev -j 4 -LE benchmark --output-on-failure
python tools/test/check_java_api_parity.py
```

L’orchestration des modèles dans les agents Engine, les actions réservées,
les adaptateurs fins incrémentaux/flow fields, formations mobiles, CBS physique
et GPU restent ouverts. Aucune nouvelle validation Linux/macOS n’est annoncée.
