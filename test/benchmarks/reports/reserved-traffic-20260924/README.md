# PLAN-001 — arbitrage collectif des réservations

Windows ARM64, Release, LLVM MinGW 20260826. Base et référence : `209a4af3`.
Les empreintes des sources validées sont dans `source-sha256.json`.

## Livraison

La comparaison conserve les mêmes observations, réservations tierces et capture
de trafic pour les deux alternatives. Elle compte le temps d'attente au départ,
impose les quotas, puis Engine admet atomiquement les horaires et contrôleurs.
Les gains minimaux, intervalle et délai entre changements limitent les bascules.
C++/C/Java exposent cette opération et la copie isolée du contrôleur (ABI 1.91).

Studio partage le calcul entre GUI et headless. Le worker conserve ses providers
et observations ; le temps simulé attend son résultat tandis que le rendu continue.
Une scène modifiée invalide le résultat. Les attentes ne consomment plus les pas
d'une exécution GUI bornée. Les options et diagnostics sont persistés et exportés.

## Validation

| Contrôle | Résultat |
| --- | --- |
| Tests fonctionnels | 198/198 |
| Profil minimal sans Ground/avoidance | 140/140 |
| Benchmarks contrôlés | 21/21, huit paires alternées et contrôles de référence ; seuils inchangés |
| Groupes Studio | 8/8 : deux agents, sol/vol, deux directions, terrain initial/édité |
| GUI/headless | 330 pas identiques, chaque point des deux trajectoires identique, sol et vol |
| Corpus Recast Dungeon | 32/32 résultats et trajectoires identiques au mode réservé précédent ; 26 arrivées, six refus préexistants |
| C++/C | Admission, attente de départ, réservations tierces, annulation, quotas, buffers et conservation atomique après refus |
| Java | FFM, layouts, progression/durée de vie des copies, groupes dans les deux sens ; Gradle build/publication |
| Parité déclarative | 465 entrées C, 44 configurations ; tests du garde validés |
| clang-tidy | 28/28 unités ; aucune inspection graphique CLion revendiquée |
| IDE | Une seule racine VCS |

Le nouveau test GUI échoue avec l'ancien compteur de pas, puis passe après
correction (`gui-step-before-test.log`, `gui-step-restored-tests.log`).
Le premier contrôle des valeurs numériques a refusé la nouvelle initialisation
vide du descripteur de buffers : son ajout explicite au registre explique le
216/217 initial conservé. Aucun seuil comportemental ou temporel n'a été réduit.

Les groupes Studio utilisent un gain minimal volontairement inaccessible pour
vérifier la conservation et la parité des trajectoires. Les tests Engine vérifient
aussi une substitution effective suivie de l'arrivée physique des deux agents.
Le corpus externe teste une route par scène ; il ne prouve pas une grande foule.

## Audits et limites

jscpd conserve quatre clones d'imports Java (0,05 %) et refuse donc son seuil zéro.
L'analyse AST signale 163 fichiers non complètement parsés, contre 160 auparavant :
deux arguments de référence avec valeur par défaut et la macro d'appel C ajoutés
dans ce lot. Ces unités passent le compilateur et clang-tidy. Les groupes
normalisés sont des candidats à examiner, pas une preuve de méthodes dupliquées.
Ce lot ne prétend pas établir zéro duplication globale.

Les prévisions portent sur les contrôleurs cinématiques continus. Actions,
modèles dynamiques, observation seule, publication depuis des poses plus récentes
et grandes charges restent ouverts. Le temps simulé Studio est figé pendant le
worker. Les six refus Recast restent des refus ; ni Linux ni macOS ne sont validés
par cette campagne. PLAN-001 reste ouvert, notamment pour incrémental/flow fields,
CBS physique, maintien des formations et GPU.

## Reproduction et preuves

```powershell
ctest --test-dir build/Windows/native-dev -R 'reserved-traffic|editor-reserved-traffic' --output-on-failure
ctest --test-dir build/Windows/native-dev -LE benchmark --output-on-failure
ctest --test-dir build/Windows/native-minimal --output-on-failure
```

`evidence.tar.xz` conserve les rapports natifs, scènes, logs, résultats XML,
comparaisons, échecs initiaux et scripts de validation. `benchmarks.csv` résume
les médianes ; les observations brutes et contrôles sont dans l'archive.
`ground.png` et `flight.png` sont générées depuis les sorties natives avec
`tools/visualization/render_editor_campaign.py`. `studio-ground.png` et
`studio-flight.png` sont des captures réelles de l'exécutable GUI. Les images
ont été inspectées ; les temps affichés décrivent leur exécution propre.
