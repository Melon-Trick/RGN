# ARCH-001 — Régions natives et inspection bornée

16 septembre 2026, Windows ARM64, LLVM-MinGW Release, référence `9a6fe9f3`.

Les régions Ground, Surface et Volume utilisent le même contrat d'inspection :
triangles Recast, composantes connexes de patches actifs et boîtes libres de la
hiérarchie volumique. Les identités restent locales à leur source et génération.
Les boîtes libres ne certifient pas le passage d'un corps.

Travail, sortie et scratch ont des quotas distincts. Ground parcourt directement
ses données natives ; Surface admet ses tableaux de composantes avant allocation ;
Volume visite sa hiérarchie creuse. Le streaming distribue le travail restant et
les repères mobiles comptent chaque point transformé. Ces quotas locaux ne ferment
pas le budget transversal de publication PUB-001.

L'ABI 1.35 ajoute deux limites et un compteur, avec compatibilité des préfixes C
historiques et des anciens constructeurs Java. L'éditeur conserve les limites dans
la scène, sa copie pour le build en arrière-plan et le runner headless. Son ancien
cache de triangles de région Ground et les deux fichiers remplacés sont supprimés.

## Validation

| Contrôle | Résultat |
| --- | --- |
| Suite complète finale | 137/137 : corpus Recast, éditions, trajets inversés, contrats, 24 cartes et tests éditeur |
| Configuration minimale finale | 77/77 |
| Java FFM | Complet et minimal ; nouvelles limites et refus, régions, anciens constructeurs, layout C/Java |
| Volume creux | Cube de 16 384³ cellules : une région vide en deux unités de travail ; édition ponctuelle, volume libre exact et moins de 4 096 unités |
| Limites | Sortie, travail 0/1/7, scratch refusé, génération, repère et tampon exactement plein |
| Surface | Composantes séparées après désactivation du pont ; aucun étiquetage partiel publié après refus mémoire |
| Régression rouge | Nouveau contrat C refusé par l'ancienne DLL 1.34, puis accepté par la nouvelle |
| Qualité | 18 unités clang-tidy sans diagnostic ; Spotless, Javadoc et contrôle de configuration passent |
| Comparatif final | 21/21 : huit paires alternées par benchmark, contrôles de référence et seuils inchangés |

Les deux changements de macros INIT dans la baseline numérique correspondent aux
nouveaux champs ABI ; les 92 entrées restent présentes. Le refus initial et la
correction du format des fichiers générés sont conservés. Aucun seuil de benchmark
n'est modifié. Le premier essai du grand volume demandait un budget inférieur à
sa grille cubique native ; le test final explicite la grille et son budget réels.

L'audit couvre 904 fichiers et 5 031 méthodes. Aucun nouveau groupe exact ou
normalisé substantiel de production par rapport à la référence ; aucun clone PMD
exact de production ne touche les fichiers modifiés. jscpd trouve zéro clone sur
679 fichiers avec la configuration existante. Les 100 fichiers à erreurs de parse
Tree-sitter sont signalés ; ce contrôle ne prouve pas zéro duplication sémantique
ou zéro code mort dans tout le dépôt. CLion n'est pas installé ; clang-tidy est
l'analyseur effectivement exécuté. WSL/Linux et macOS ne sont pas validés ici.

## Images

![Régions Ground et Flight](catalog.png)

Images calculées depuis les exports natifs du runner, pas depuis une scène dessinée
à la main. Le filtre affiché conserve les boîtes d'arête minimale 8 m pour rendre
la hiérarchie lisible ; les exports conservent aussi toutes les petites cellules.
Les axes restent proportionnels. Les temps de construction/recherche et vitesses
des images individuelles sont mesurés ; la durée sous le titre est simulée.

## Rejeu

```powershell
ctest --test-dir build/Windows/native-dev --output-on-failure
ctest --test-dir build/Windows/native-minimal --output-on-failure
./bindings/java/run_tests.ps1 -SkipNativeBuild -OutputRoot build/regions-java-replay
python tools/visualization/render_editor_campaign.py build/unification-visual-input build/regions-images --view regions --minimum-region-edge 8
python test/benchmarks/reports/jump-range-20260916/compare.py build/Windows/unification-reference-9a6fe9f3 build/Windows/native-dev "$env:TEMP/bts-regions-replay"
```

`evidence.zip` conserve logs, JUnit, échecs initiaux, audits, JSON des images et
empreintes. Les exécutables de référence restent sous `build/Windows/` ; ils ne
sont pas ajoutés à Git. La matrice des options de recherche et la revue sémantique
transversale restent ouvertes dans ARCH-001.
