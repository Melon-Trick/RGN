# ARCH-001 — catalogues et implémentations d’algorithmes

Implémentation : `eba128ddec2fbb6bac67387cec175d5479ad56af`, sur `main`.
Windows ARM64, LLVM/MinGW, Release. Refactoring de l’arbre `ec32d241` ;
les empreintes des sources et les révisions de comparaison sont conservées dans
[provenance.json](provenance.json).

Le steering, les courbes, les optimiseurs de points et la sélection des recherches
Volume utilisent des catalogues internes immuables à clés explicites. Les
implémentations sont séparées ; validation, prédiction, objectifs, certification
et budgets restent partagés. Dijkstra adapte toujours le moteur A* commun.
Les IDs publics et l’ABI 1.79 ne changent pas.

[Guide d’extension et audit transversal](../../../../docs/algorithm_strategies.md).
L’audit textuel couvre 1 059 fichiers propriétaires et 122 sélections candidates,
puis distingue manuellement les familles algorithmiques des conversions et
machines à états. Il conserve les sources dérivées de Recast séparément.
Les extractions formations, partitions Ground, générateurs Studio et unités des
modèles physiques restent ouvertes dans `remaining.md`.

## Validation

| Contrôle | Résultat |
| --- | --- |
| Contrats fonctionnels candidat / référence `441c3faa` | **176/176**, **144/144** |
| Contrats de benchmark | **21/21** |
| Suite Java avec appels FFM et layouts | Passe |
| Build minimal, contrats ciblés | **5/5** |
| Clang-tidy des unités modifiées | **22/22** |
| Clang-format et Spotless | Passent |
| Parité C++/C/Java et tests de mutations | **452 entrées, 40 configurations**, passe |
| Comparaison temporelle globale | **Inconclusive** sur `snapshot-cow` après six comparatifs acceptés |
| Complément ciblé Volume / trajectoire / retarget / suivi | **4/4**, même protocole et seuils |

Une comparaison native compile les anciens calculs sous un namespace distinct
et les confronte au nouveau code : **6 144 cas exactement égaux**, sans tolérance
numérique — 2 048 intentions, 1 024 jeux de tangentes, 3 072 optimisations de points.
Les sources de référence viennent de `ec32d241`. La validation commune est celle
du SDK candidat ; cette sonde compare les calculs, pas deux SDK entiers.
Elle complète les contrats et le corpus Recast, sans les remplacer.

Les mutations du garde vérifient neuf dérives de catalogues ou d’identifiants,
en plus des mutations existantes de champs et setters. Le garde couvre les quatre
familles de ce lot ; il ne prouve pas automatiquement la disponibilité de toutes
les fonctionnalités du SDK. Les appels FFM réels sont vérifiés séparément.

![Trajectoires des intentions natives](steering.png)

[Mesures natives](steering.csv), produites par le contrat de steering existant
pour huit intentions et deux solveurs. Les couleurs distinguent ORCA et
ContextSteering ; chaque panneau conserve les mêmes échelles spatiales et affiche
la vitesse maximale mesurée. Cette figure ne certifie pas toutes les interactions
multi-agents ou tous les environnements.

## Temps et duplication

La [campagne complète](regression.json) s’arrête au contrôle du même binaire
référence de `snapshot-cow` : médiane initiale **93,73045 ms**, médiane contrôle
**103,69210 ms**, au-delà de la limite **103,10349 ms**. La médiane candidat
**94,33110 ms** respecte sa limite ; ce constat ne rend pas la campagne verte.
Les six premiers comparatifs passent. Les seuils restent inchangés, sans relance
du comparatif inconclusif. REG-002 reste ouvert.

Les familles modifiées non atteintes par la campagne ont ensuite un seul
[complément borné](affected-timings.json) : `volume-query`, `trajectory`,
`trajectory-retarget`, `path-following`. Les quatre passent, avec huit rounds
alternés et contrôles du même binaire référence. Ce complément ne remplace pas
le verdict global et ne rejoue pas `snapshot-cow` jusqu’à obtenir un succès.

Tree-sitter parcourt **1 370 fichiers / 7 967 méthodes** ; **154 fichiers** ont
des erreurs de parsing conservées dans le rapport. Aucun groupe exact substantiel
de production n’est trouvé. jscpd ne détecte aucun clone C++ ; son contrôle global
reste rouge sur les **quatre blocs d’imports Java préexistants**. Ces analyses
syntaxiques ne démontrent pas l’absence universelle de duplication ou de code mort.

## Reproduction

[Journaux, sondes et rapports bruts](validation.zip). Aucun exécutable ni objet
compilé n’est archivé. Les premiers diagnostics Clang-tidy et leur correction
sont conservés ; les seuils et workloads historiques ne sont pas modifiés.

```powershell
python tools/test/check_java_api_parity.py
python -m unittest discover -s tools/test -p test_java_api_parity.py -v
python tools/visualization/render_steering_evidence.py `
    build/algorithm-strategies/steering.csv build/algorithm-strategies/steering.png
python tools/test/run_native_regression.py `
    --policy tools/test/regression/profiles/native-common.json `
    --reference-build build/Windows/congestion-reference `
    --candidate-build build/Windows/native-dev `
    --output build/algorithm-strategies/regression `
    --cmake build/toolchains/editor-build-tools/cmake/data/bin/cmake.exe `
    --ctest build/toolchains/editor-build-tools/cmake/data/bin/ctest.exe --jobs 4
```

Cette campagne concerne Windows. Elle ne clôture ni l’exécution Linux globale,
ni les limites REG-002 conservées dans les rapports précédents, ni les intégrations
PLAN-001 en cours.
