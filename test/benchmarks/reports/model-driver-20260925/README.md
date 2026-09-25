# PLAN-001 — pilotage physique commun

Windows ARM64, Release, LLVM MinGW 20260826. Base du lot : `65adc372`.
Code : `0dda0348`, `8c402c77`, `29b8975f`. Référence des benchmarks : `209a4af3`.
Les sources validées sont identifiées dans `source-sha256.json`.

Le solveur d'actionneurs auparavant propre à Studio est désormais dans le noyau
natif. C++/C/Java partagent configuration, modèles intégrés/personnalisés, erreurs
et comptage des évaluations (ABI 1.92). Studio appelle directement ce calcul et
persiste les deux poids de pilotage supplémentaires. L'ancien solveur et son
adaptateur ont été supprimés. [Contrat et exemples](../../../../docs/motion_driver.md).

| Validation | Résultat |
| --- | --- |
| Suite complète | 219/219, 779,12 s en exécution séquentielle |
| Consommateurs après nettoyage final | 32/32 tests éditeur/modèles, 59,22 s en parallèle |
| Profil minimal | 140/140, 118,17 s |
| Benchmarks contrôlés | 21/21, huit paires alternées et contrôles de référence ; seuils inchangés |
| Java | FFM, layouts ABI, callbacks, durée de vie, Gradle build/publication |
| Parité déclarative | 466 fonctions, 45 configurations ; tests du garde validés |
| clang-tidy | Neuf unités distinctes validées, dont quatre consommateurs vérifiés après nettoyage |
| Duplication | Quatre clones d'imports Java préexistants, 0,05 % ; aucun nouveau clone jscpd |
| Valeurs numériques / IDE | Registre inchangé ; une seule racine VCS |

Les tests C comparent chaque sortie au modèle réellement intégré avec les
actionneurs choisis. Les réglages chaînés sont exercés et les erreurs des callbacks
préservent la sortie. Java couvre aussi les modèles retenus après désinscription.
La persistance Studio conserve tous les paramètres sans sérialiser de callback.

Les cinq anciens rapports dynamiques ont été sauvegardés avant recompilation.
Le véhicule dans les deux sens, le vol vertical dans les deux sens et le refus
de sortie du support conservent exactement leurs routes, traces, états physiques,
vitesses, durées simulées et résultats. Le refus attendu reste un refus.
Ces cinq fixtures complètent la suite existante, dont le corpus externe Recast
avec terrains édités et routes inverses ; elles ne constituent pas une campagne
de modèles physiques sur tous les terrains Recast.

Les temps globaux des suites parallèles et séquentielles ne se comparent pas.
`benchmarks.csv` résume les mesures contrôlées, dont les observations brutes et la
politique sont archivées. Aucun seuil n'a été relâché. Les premiers échecs de
compilation et d'inclusions ont été corrigés ; leurs journaux restent conservés.

L'analyse AST conserve 163 fichiers partiellement parsés. Les groupes normalisés
sont des candidats à examiner, pas une preuve de duplication. jscpd refuse toujours
son seuil zéro sur les quatre blocs d'import : aucune conclusion de zéro duplication
globale, d'absence universelle de code mort ou d'inspection GUI CLion n'est annoncée.

```powershell
ctest --test-dir build/Windows/native-dev -R 'motion-model-api|editor-dynamics' --output-on-failure
ctest --test-dir build/Windows/native-minimal -j 4 --output-on-failure
python tools/test/check_java_api_parity.py
python tools/visualization/render_editor_campaign.py build/Windows/native-dev/tools/editor/dynamics-contracts build/model-driver/visuals
```

`evidence.tar.xz` conserve les tests, rapports natifs avant/après, preuves de
parité, analyses, commandes et mesures brutes. Les deux images proviennent des
rapports natifs et ont été inspectées. Leurs temps de construction/recherche sont
ceux de ces exécutions, sans comparaison isolée entre les deux modèles.

Ce lot ne livre pas encore les prévisions et reprises réservées des modèles ou
actions. PLAN-001 reste ouvert pour ce raccordement, les adaptateurs incrémentaux
et flow fields, les formations mobiles, CBS physique et GPU. Aucune nouvelle
validation Linux/macOS n'est revendiquée.

Les captures de debug sont bornées à 2 048 primitives et signalent les couches
tronquées. Les rapports véhicule passent de 108 Mo à 2,2 Mo ; routes et traces
physiques restent complètes et identiques. Ce réglage de diagnostic ne change
aucun seuil d'acceptation de navigation. Le test ciblé et clang-tidy repassent
après cet ajustement (`capture-tests.log`, `tidy-capture.log`).
