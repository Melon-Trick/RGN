# CBS autonome — 22 septembre 2026

Implémentation : `f5f711ef`, base Git `6c1a67e4`, Windows ARM64 Release, LLVM MinGW 22. Le manifeste dans
`evidence.zip` identifie les sources candidates par SHA-256. Contrat public :
[CBS C++/C/Java](../../../../docs/multi_agent_planning.md).

## Résultat

- Windows : **167/167** tests fonctionnels existants et nouveaux, dont l’éditeur,
  les corpus Ground/Volume et les services de coordination/incrémental.
- **21/21** contrats de benchmark historiques, exécutés séparément avec les
  plafonds inchangés. Aucun gain de performance CBS n’est revendiqué ; ces contrats
  ne comparent pas encore son coût à un autre solveur multi-agents.
- **63** comparaisons avec une recherche Dijkstra indépendante en espace joint :
  même somme des arrivées finales. Six variantes de croisements 3D/2D, rayons et
  vitesses différents, échelles 0,125 / 1 / 128 ; séparation et vitesses vérifiées.
- Budgets, horizon, deadline, annulation avant et pendant une recherche, ownership,
  copie ABI partielle et identité des portails validés. Les quatre contrats CBS
  passent aussi dans le profil minimal, sans Ground ni avoidance.
- Suite Java complète et minimale : passage, y compris le décodage partagé avec
  les réservations. Parité : **433 fonctions C, 35 configurations**, ABI 1.73.
- Six unités clang-tidy : aucun diagnostic appartenant au projet. Schéma commun,
  baseline des valeurs numériques et mappings IDE vérifiés.

Les 167 tests précèdent l’ajout du cas d’annulation concurrente et du verrouillage
des cas externes réussis ; les quatre contrats CBS sont ensuite rejoués. Ces
derniers changements concernent uniquement les tests, pas le solveur.

## Corpus externe et refus conservés

Graphes construits depuis les triangles Recast v1.6.0, avec adjacence par arêtes
exactes, testés avant et après suppression des connexions directes. Chaque paire
d’agents traverse la même liaison en sens opposés. Deux échantillons dégénérés
par carte sont exclus avant calcul ; **20 cas par carte** sont exécutés.

| Terrain | Horaires sans conflit | Plafond atteint | Aucun horaire dans l’horizon |
| --- | ---: | ---: | ---: |
| dungeon | 13 | 7 | 0 |
| undulating | 12 | 6 | 2 |

Chaque horaire réussi est admis par les réservations continues natives et ses
indices de portails sont vérifiés contre la génération publiée. Les 25 cas réussis
sont retenus comme obligations de régression. Les 13 dépassements de plafond
ne sont pas des preuves d’impossibilité. Le lot ne corrige pas non plus les
16 refus high-level sous congestion conservés dans le rapport précédent.

Les premières tentatives ont révélé des erreurs de compilation/includes, de
constructeurs Java et un test comparant les indices à l’ordre d’entrée au lieu
de l’ordre publié des portails ; les journaux rouges sont conservés.
Le test de mutation supprime la détection des conflits dans une copie du solveur :
le contrat échoue sur `crossing must be coordinated`. Le premier lancement de
cette copie manquait les DLL du compilateur ; le rejeu avec son PATH est retenu.

## Duplication et limites

Audit AST comparé à toutes les sources possédées, avec revue des 18 fichiers du
lot : aucun groupe substantiel exactement identique ; trois ressemblances
normalisées revues. Le comparateur lexicographique porte sur des clés différentes,
les constructeurs initialisent deux services distincts et les deux wrappers C
appellent déjà le même `copyRouteRange` avec des layouts différents. La collision
continue, la topologie des corpus et le décodage Java temporel sont partagés.
Le parseur syntaxique signale deux fichiers avec syntaxe C++/macros d’ABI ; ils
sont compilés et analysés par clang-tidy sans erreur. Ce scan n’est pas une preuve
d’absence de toute duplication sémantique ni de code mort dans le dépôt.

Le modèle reste un graphe grossier, avec trajectoires linéaires par morceaux et
corps sphériques. Les quotas bornent des comptes, pas la mémoire physique globale.
Capacités individuelles de portail, géométrie fine, mouvement physique,
adaptateurs Engine/Studio, formations et profilage GPU restent ouverts. WSL
étant bloqué, aucune validation Linux de ce lot n’est annoncée.

## Rejeu

```powershell
ctest --test-dir build/Windows/native-dev -R 'beyond-the-stars.mapf' -V
ctest --test-dir build/Windows/native-dev -LE benchmark -j 2 --output-on-failure
ctest --test-dir build/Windows/native-dev -L benchmark --output-on-failure
bindings/java/run_tests.ps1 -SkipNativeBuild -OutputRoot build/Windows/mapf-java `
  -NativeLibrary build/Windows/native-dev/native/libbeyond_the_stars_c.dll `
  -AbiLayoutTool build/Windows/native-dev/native/tests/beyond-the-stars.java-abi-layout.exe
python tools/visualization/render_mapf.py build/Windows/native-dev/mapf-undulating.csv `
  build/mapf-edited.png --phase 1 --case 0
```

Les images représentent les horaires natifs du cas 0 avant/après édition,
avec la même échelle physique sur les trois axes. Elles ne représentent pas
un navmesh corporel ou un rendu de l’éditeur.

![Avant édition](undulating-before.png)
![Après édition](undulating-edited.png)
