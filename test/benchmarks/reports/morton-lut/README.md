# LUT Morton : conversions portables — 11 septembre 2026

Référence : `8fc09bb3`. Les conversions explicites précèdent les décalages des
coordonnées et des octets de tables ; les littéraux de décalage sont non signés.
Les tables, formats de codes, signatures et baselines ne changent pas.
Les campagnes précèdent le commit du correctif : les deux métadonnées Git
indiquent cette base, tandis que les empreintes des sources modifiées et des
binaires identifient le candidat effectivement compilé dans `validation.json`.

## Défaut reproduit

Le nouveau contrat échoue sur le code précédent sous GCC 13.3 / WSL ARM64 :
pour le code 2D `18446744073709551614`, les coordonnées attendues sont
`4294967294` et `4294967295`, mais le décodeur retourne
`18446744073709551614` et `18446744073709551615`.

Un octet de LUT est promu en `int` avant le décalage. Quand son bit de poids fort
atteint le bit 31, le résultat signé est ensuite étendu lors de son accumulation
dans le mot de 64 bits. Sous Linux ARM64, `uint_fast32_t` est un type de 64 bits :
la conversion finale ne retire donc pas ces bits supplémentaires. Convertir
l'octet au type Morton **avant** le décalage évite cette extension.

Le même contrat passe avant et après sous Windows ARM64 / Clang 23.1.0, où la
coordonnée rapide de 32 bits retire les bits supplémentaires. UBSan ne signale
pas ce mauvais résultat sous C++20 : c'est l'oracle de coordonnées qui le détecte.
Le consommateur `spatialEncode` / `spatialDecode` du monde utilise la variante
3D ; aucun défaut de navigation 3D n'est déduit de cette reproduction 2D.

## Contrat ajouté

`beyond-the-stars.morton-lut` compare encodage et décodage avec un oracle
arithmétique indépendant, en bases 4 et 8, sans utiliser les tables du kernel.
Il couvre les variantes 2D/3D, mots fixes de 32/64 bits et quatre façades utilisant
les types rapides de la plateforme : **315 728 entrées × 8 = 2 525 824 cas**.

Les entrées comprennent les 65 536 premiers codes, chaque bit isolé, son
complément et le préfixe inférieur, puis 250 000 tirages déterministes. Le domaine
commun des LUT 3D conserve des triplets XYZ complets ; les bits de triplets
incomplets restent couverts par le test historique `morton-decode`, inchangé.

Le nouveau contrat passe sous Windows et sous WSL avec UBSan. Il est enregistré
dans CTest et rejoint automatiquement les profils complet et core du framework.
Les tests historiques et les scénarios externes Recast restent exécutés.

Le scan Clang-tidy porte sur 270 unités, puis les trois consommateurs des headers
Morton sont revérifiés après les dernières conversions : **254 unités propres,
16 en échec, 21 diagnostics restants**, contre 33 auparavant. Les 12 diagnostics
Morton disparaissent sans suppression Clang-tidy. Les variantes de test à mots
fixes obligent aussi à convertir explicitement les valeurs de tables dont le
type rapide est plus large sous GCC.

L'audit de duplication conserve **963 décisions**, sans ajout ni renouvellement :
Tree-sitter, supplément compilateur sur 88 fichiers, douze passes CPD et jscpd
historique. Ce dernier trouve zéro clone dans son périmètre. Les seuils et les
limites de l'audit précédent restent inchangés.

## Validation de la campagne complète

| Contrôle | Résultat |
| --- | --- |
| Windows ARM64 Release | 87/87 tests fonctionnels, 21/21 contrats de benchmark |
| WSL ARM64 Release avant / après | 86/86 puis 87/87 tests, aucun retrait ni test ignoré |
| Profil core WSL avant / après | 65/65 puis 66/66 tests ; 17/17 contrats et 17 benchmarks en huit paires conformes |
| Benchmarks comparés | 21 entrées, huit paires alternées après chauffe, seuils conservés |
| Compteurs hors temps | 168 métriques par paire en complet, 136 en core, identiques avant/après |
| Streaming | 29 variantes, 2 199 278 octets de routes identiques |
| Durée streaming après | Médiane 281,0815 ms ; maximum 284,937 ms ; 8/8 sous 320 ms |
| Catalogues avoidance | 4 scénarios smoke et 16 stress, huit paires ; contrats natifs et comparaison conformes |
| Visuels | Quatre PNG régénérés par CTest sur chaque plateforme |

## Écart de chronométrage conservé

La première campagne complète s'arrête sur `world-state` : médiane de
**42,3013 ms avant / 48,0161 ms après**, limite **47,3013 ms**. Les deux
exécutables sont pourtant identiques octet par octet (SHA-256
`a53fb0a8722783f0c3cf6b1b1d1a99a0b658637b1cefdddf4c29acc42fbebbbb`).

Un contrôle indépendant de huit paires rejoue ce même binaire depuis les deux
chemins Windows, deux fois depuis un seul chemin, puis depuis deux copies sur
le disque Linux. Les trois contrôles passent : médianes respectives
34,887/34,837 ms, 34,706/34,900 ms et 30,583/30,503 ms. L'écart initial ne se
reproduit pas ; sa cause système précise reste non établie. Il n'est pas attribué
au seul disque ni à une différence de code.

Une seule campagne complète de confirmation est lancée pour ce lot, avec
les mêmes huit paires et seuils : elle passe. `world-state` y mesure
35,3846 / 36,5339 ms, pour une limite de 40,3846 ms.
La [campagne initiale refusée](initial-timing-failure.json.gz)
et le [contrôle à binaire identique](identical-binary-probe.json.gz) restent
archivés. Les seuils par machine et la fiabilité des mesures restent un point
ouvert ; ce contrôle ne constitue pas une garantie absolue contre le bruit système.

## Preuves et rejeu

- [Résultats, mesures et empreintes](validation.json).
- [Campagne complète avant/après](regression.json.gz).
- [Campagne core avant/après](core-regression.json.gz).
- [Reproduction avant correction](before-wsl.txt) et [contrat corrigé sous UBSan](after-wsl.txt).
- [Contrat Windows avant](before-windows.txt) et [après](after-windows.txt).
- [Fonctionnement et commandes du framework](../../../../tools/test/NATIVE_REGRESSION.md).

Après configuration des deux builds Release sous WSL :

```sh
python3 tools/test/run_native_regression.py \
  --reference-build build/native-regression-reference-build \
  --candidate-build build/Linux/native-performance \
  --output build/morton-lut-regression --jobs 2
```

Pour rejouer uniquement l'oracle avec UBSan :

```sh
g++ -std=c++20 -O2 -g -fsanitize=undefined -fno-sanitize-recover=all \
  -Inative/internal native/tests/morton_lut_tests.cpp -o build/morton-lut-ubsan
build/morton-lut-ubsan
```

Remplacer l'include par `-Ibuild/native-regression-reference/native/internal`
compile ce même test contre les headers de référence. Sous WSL ARM64, ce binaire
doit échouer avec les coordonnées affichées plus haut ; le candidat doit passer.

Les journaux de ce lot sont sous `build/morton-lut-*`. Les durées sont celles de
la machine locale ; aucun gain CPU ni exécution de la CI hébergée n'est revendiqué.
