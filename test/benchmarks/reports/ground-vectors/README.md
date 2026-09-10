# Primitives Ground partagées — 10 septembre 2026

Neuf primitives vectorielles des kernels builder/query utilisent désormais
`ground_vector_math.h` : produit vectoriel, produit scalaire, addition pondérée,
addition, soustraction, copie, distance carrée et bornes min/max par composante.
Les fonctions d'entrée existantes restent des wrappers. Les expressions et
l'ordre des écritures sont conservés, ainsi que la sélection du second opérande
par min/max lorsque les valeurs sont égales ou non ordonnées. Le header reste
interne à Ground et indépendant des règles d'un jeu. La notice d'origine des
primitives est conservée dans le fichier partagé.

Base : `c99b690d`. [Mesures et empreintes](validation.json).

## Comparaison avant/après

Le nouveau test `ground-vectors` consomme directement les deux headers et
compare les bits des résultats builder/query. Il peut aussi écrire chaque
résultat dans un fichier binaire pour une comparaison entre versions.

| Vérification | Résultat |
|---|---:|
| Entrées pseudo-aléatoires sur trois échelles : 0,001 / 1 / 10 000 | 30 000 cas |
| Zéros signés, subnormal, minimum normal, maximum fini, infinis, NaN | 8 cas |
| Composantes comparées entre kernels et entre versions | 1 770 472 |
| Capture avant/après | 7 081 888 octets identiques |
| Partitions sur dungeon / nav_test / undulating de Recast | 54 cas |
| IDs de spans comparés à la capture historique Ground | 3 346 668, aucun écart |

Le produit vectoriel utilise une destination séparée. Les six autres opérations
qui écrivent un vecteur sont vérifiées avec une destination séparée ou identique
à l'un des opérandes. La capture ne donne aucune nouvelle garantie pour un
produit vectoriel en place ni pour des entrées géométriques non finies.
Des résultats connus vérifient indépendamment l'orientation du produit vectoriel,
le produit scalaire et la distance carrée.

La capture initiale précède l'extraction des neuf primitives. Neuf conversions
du header query, étrangères à ces calculs vectoriels, avaient déjà été rendues
explicites pour compiler ce test avec les avertissements stricts. Les captures
de régions proviennent du [lot Ground précédent](../ground-regions/README.md),
et sont de nouveau comparées aux sorties du build final.

## Primitives entières et compilation stricte

Le test direct du header a révélé neuf diagnostics de compilation et 18
diagnostics Clang-tidy jusque-là non exposés par ce périmètre. Les conversions
de représentation des cinq swaps endian deviennent explicites. Les décalages
et masques utilisent des opérandes non signés, les variables sont initialisées
lors de leur première affectation, et sept paramètres de déclaration perdent
un `const` de premier niveau sans effet sur le type de fonction.

Les vérifications couvrent 65 630 entrées pour `Ilog2`, 131 073 valeurs signées
pour l'alignement et la tuile opposée, leurs bornes représentables, les puissances
de deux et cinq swaps endian avec retour à l'état initial. Les additions signées
préexistantes de l'alignement et de la tuile opposée conservent leur domaine :
les cas où `x+3` ou `side+4` déborderait ne constituent pas des entrées admises.

Le balayage final analyse 267 fichiers : 249 passent et 18 échouent sur les
94 diagnostics historiques. Le nouveau test voit les six alertes préexistantes
du header builder, sans diagnostic propre. Le format est vérifié sur 510 fichiers
et les marqueurs explicites de dette sur 794 sources de production.

## Régressions et audit

Les 84 tests natifs, dont six tests de corpus Recast, les 31 intégrations
Minecraft et les 21 benchmarks historiques passent. Les seuils historiques
restent inchangés ; les [168 métriques non temporelles](benchmark-results.json)
sont identiques à celles de `c99b690d`. Les durées finales figurent dans
`validation.json` et ne servent pas à revendiquer un gain de performance.

Quatre images sont régénérées hors des analyses lourdes dans
`build/Windows/ground-vectors-visual-review/` ; la vue obstacle 3D est examinée.
Les tests Minecraft utilisent des observations simulées ; la suite native Linux
n'a pas été rejouée. Les outils d'audit tournent sous WSL.

L'inventaire couvre 918 fichiers et 4 928 corps. Les groupes de corps exacts
C/C++ de production d'au moins 30 tokens passent de **9 à 4**. Les wrappers
courts restent visibles et classés séparément. CPD exact à 100 tokens conserve
22 groupes C/C++ et zéro Java ; jscpd historique reste à zéro. Les
[corps exacts restants](duplication.json), candidats normalisés et 88 fichiers
signalés avec des erreurs de parse empêchent toujours de conclure à zéro global.

## Rejouer

Après configuration du build avec Ground :

```sh
cmake --build build/Windows/native-dev --parallel 6
build/Windows/native-dev/native/tests/beyond-the-stars.ground-vectors.exe build/vector-capture.bin
ctest --test-dir build/Windows/native-dev -E benchmark-contract --output-on-failure --parallel 4
ctest --test-dir build/Windows/native-dev -R benchmark-contract --output-on-failure --parallel 1
```

L'exécutable `ground-regions` accepte un OBJ et un chemin de capture optionnel.
Rejouer les intégrations navigation/replay avec la DLL reconstruite et
`verifyArchitecture`. Les [détecteurs de duplication](../../../../tools/lint/DUPLICATION.md)
gardent leurs versions et seuils. Les captures, logs et rapports bruts de ce
lot se trouvent sous `build/ground-vectors-*`.
