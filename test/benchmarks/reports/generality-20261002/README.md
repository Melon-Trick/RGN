# PLAN-001 — Vérification des blocages et variantes de généralité

Windows ARM64, Release, base `c94360d641aa16f2751b4b7a2688a386300587db`.
Aucun algorithme de production changé. Deux familles de variations ajoutées,
avec les mêmes budgets, limites cinématiques et critères d'arrivée.

## Résultats

| Campagne | Réussites | Ce qu'elle établit |
| --- | ---: | --- |
| Foules historiques, 9 scènes × 3 ordres | 18/27 | Neuf blocages Ground reproduits |
| Mêmes foules, rotation 90° + translation (48, −24, 0) | 18/27 | Six dispositions réussies conservées ; mêmes trois dispositions bloquées |
| Formations inédites 20/28, Ground/Volume, aller/retour | 7/8, deux exécutions | Refus du retour Volume 28 reproduit au même repère/budget |
| Formations historiques 8/16 et ancienne capture grossière | 9/9 | Exécution physique et restauration de grille conservées |
| Formations historiques 24/32 | 8/8 | Ground via CTest ; Volume revérifié dans un dossier neuf |
| Garde CTest `editor-crowd-generality` | 8/8 | Trois ellipses transformées, quatre ordres historiques, oracle |

Les contrôles indépendants des paires balayées et les contrôles rapportés des
corps/cinématiques passent pour **54/54 foules**. Leur physique reste déclarée
`not_simulated` : ce constat ne remplace pas une simulation hôte externe.
Les formations sont exécutées, avec contrôles des corps, séparation continue,
égalité des états prévus/exécutés, limites physiques et grille finale restaurée.

### Blocages Ground

| Disposition | Repère original : initial / inverse / mélange 19 | Repère transformé : initial / inverse / mélange 19 |
| --- | --- | --- |
| Passage, 64 agents | 23 / 24 / 25 arrivées | 0 / 22 / 0 arrivées |
| Contournement du vide, 64 | 0 / 0 / 0 | 0 / 0 / 0 |
| Flux opposés, 64 | 0 / 0 / 0 | 0 / 0 / 0 |

Les échecs restent `stalled`, sans collision signalée par l'oracle. La sensibilité
du passage aux coordonnées et à l'ordre montre que la progression collective
n'est pas suffisamment générale. La discrétisation et les départages peuvent
changer les routes ; ces mesures ne prouvent pas à elles seules un défaut de
rotation dans un algorithme précis. Trafic et réservations restent désactivés
dans ces fixtures : elles isolent l'évitement local.

### Nouveau refus de formation

28 agents, Volume, retour, même pièce Dungeon Recast avec ouverture éditée de
1,60 m, capture 0,15 m, grille quatre colonnes. Refus `budgetExceeded`, raison
`interrupted`, repère 10, **1 000 000 contrôles**, 12 754 pas. La préparation
échoue avant l'exécution ; elle ne démontre donc ni collision ni absence de route.
Les deux exécutions donnent ce même résultat. La scène exacte refusée et le
rapport sont conservés. Aucun budget augmenté et aucun échec transformé en succès.

Le mode `--diverse` reste une sonde diagnostique retournant 1. Il complète les
anciens tests sans les remplacer. L'ellipse transformée, qui réussit dans les
trois ordres, rejoint CTest et le profil `editor-crowd-generality`, avec les quatre
ordres historiques de 128 agents et l'oracle.

## Reproduction

Depuis la racine, en utilisant des dossiers de sortie neufs :

```powershell
python tools/test/development.py --scope editor-crowd-generality --jobs 2
python tools/editor/tests/crowd_matrix.py build/Windows/native-dev/tools/editor/beyond-the-stars.editor-report.exe build/crowd-check --unique-run --order forward
python tools/editor/tests/crowd_matrix.py build/Windows/native-dev/tools/editor/beyond-the-stars.editor-report.exe build/crowd-check-rotated --unique-run --order forward --transform quarter-turn
& build/Windows/native-dev/tools/editor/beyond-the-stars.editor-moving-deformation-corpus-tests.exe test/fixtures/recast-v1.6.0/dungeon.obj build/formation-check --diverse
```

Pour les foules, répéter avec `reverse` puis `shuffle-19`. Chaque campagne
diagnostique complète doit actuellement rendre **1**. La transformation porte
sur terrain, bornes, positions, destinations et directions ; dimensions des
corps, budgets et paramètres temporels sont conservés. Le test de transformation
vérifie sa composition inverse et les distances initiales.

## Preuves et limites

`summary.json` donne les résultats détaillés ; `manifest.json` donne tailles et
SHA-256 des entrées de `validation.zip`. L'archive conserve les scènes,
observations et traces des nouvelles variantes, leurs refus et les journaux,
y compris le premier passage perturbé. Les anciens cas conservent ici leurs
résumés/journaux pour éviter de dupliquer leurs archives précédentes : les
trajectoires des 27 foules sont exactement identiques à celles de
`crowd-maneuvers-20261001` (comparaison dans `summary.json`). Deux tests de
`formation-scale` ont d'abord rencontré un remplacement de fichier refusé et un
timeout de 240 s. Les mêmes scénarios ont ensuite réussi séquentiellement dans
des dossiers neufs, sous la même échéance : 86 s pour le corpus 8/16 + grossier,
110 s pour les quatre grands cas Volume. Ces essais ne sont pas un benchmark
comparatif ; aucun gain de performance n'est revendiqué.

Les contrôles du sélecteur de tests, l'oracle Python, clang-tidy sur le test C++,
la syntaxe Python, les mappings VCS et `git diff --check` sont également vérifiés.
Le premier refus de nettoyage des temporaires dans le bac à sable a été suivi
d'un passage autorisé des six contrats du sélecteur.

![Foules transformées](rotated.png)

![Formation Volume 20, exécution mesurée](20-volume.png)

Les images viennent des sorties natives et ont été inspectées. Elles montrent
aussi les arrêts et ralentissements réels ; arrivée ne signifie pas fluidité.
Prochain travail : efficacité de la certification pour le retour Volume 28 et
coordination persistante pour les trois dispositions Ground. Les quatre lots
PLAN-001 restent ouverts.
