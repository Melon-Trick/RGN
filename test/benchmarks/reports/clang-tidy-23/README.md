# Conversions et masques sous Clang-tidy 23 — 10 septembre 2026

Ce lot traite les huit diagnostics de headers identifiés dans WIN-001 et étend
l'analyse à tous les fichiers first-party présents dans le build Windows Release.
Il ne modifie ni les seuils des benchmarks ni la configuration des règles du lint.

## Contrats conservés

Les conversions des allocateurs restent implicites, déclarées avec
`explicit(false)` : les conteneurs peuvent toujours recevoir directement une
ressource, et le rebind conserve le propriétaire de la mémoire. Les conversions
publiques d'un snapshot en filtre et de bornes en région conservent aussi leurs
réglages par défaut. Cinq assertions de compilation protègent ces conversions.
Il s'agit d'un choix de compatibilité ; les exigences standard de rebind ne sont
pas invoquées comme imposant toutes les conversions implicites.

Le constructeur privé de `MultiDomainGraph` devient `explicit` : convertir une
liste de providers en snapshot alloué doit rester une construction volontaire.
Ses consommateurs existants construisent déjà le graphe explicitement.

Le masque d'occupation et la clé région/volume utilisent désormais des opérandes
non signés avant les décalages. Les valeurs représentables et leur encodage ne
changent pas. `math-svo` vérifie les 256 masques avec les 256 indices possibles,
puis conserve simultanément les 65 536 paires région/volume pour détecter toute
collision. Il vérifie aussi les masques relus, l'ordre des volumes décodés et
l'effacement d'une région sans altérer les autres.

## Périmètre du lint

L'analyse utilise Clang-tidy 23.1.0 de LLVM MinGW `20260826`, avec la configuration
`.clang-tidy` inchangée et la base `build/Windows/native-dev/compile_commands.json`.
La sélection reprend le runner PowerShell existant : sources, tests, benchmarks
et outils first-party ; exclusion des kernels importés Ground build/query et
avoidance reciprocal. Toutes les commandes d'un même fichier dans cette base
sont traitées par clang-tidy ; les noms de fichiers sont dédupliqués pour lancer
une seule invocation par fichier.

Une invocation se reproduit avec :

```powershell
& build/toolchains/llvm-mingw-20260826-ucrt-aarch64/bin/clang-tidy.exe `
  native/tests/math_svo_tests.cpp -p build/Windows/native-dev --quiet
```

L'analyse globale termine en 219,3 s. Le premier passage compte 54 fichiers en
échec ; une conversion de taille signalée dans le nouveau test exhaustif est
ensuite corrigée et ce fichier est réanalysé avec succès. Aucun autre fichier
source n'a changé après le balayage. Le résultat final est **212 fichiers propres
et 53 en échec**, avec **261 diagnostics uniques**. Les fichiers et codes de
sortie, puis les diagnostics dédupliqués, figurent dans
[lint-inventory.json](lint-inventory.json). Aucune erreur de compilation du
driver n'est masquée par ce décompte.

Les alertes restantes se répartissent en 209 bitwise, 28 includes, huit opérations
mémoire de fixtures et 16 autres. Elles touchent aussi des headers de kernels
importés inclus par les tests first-party. Les familles à traiter sont suivies
dans LINT-002 : API C et plugins, hiérarchie spatiale/Ground, dépendances directes
et fixtures de panne. Les noms réservés des paramètres libc++ et les prototypes
C exigent une analyse spécifique ; le lint seul ne démontre pas un défaut à
l'exécution. Aucune nouvelle suppression ou exclusion n'a été ajoutée.

## Validation

- **80/80 tests natifs**, dont trois corpus Recast externes et la génération de
  quatre images ; 17,18 s avec le lint encore actif. `math-svo` repasse ensuite
  après sa dernière correction de type (0,08 s pour CTest).
- **21/21 contrats historiques**, en série après la fin des builds et du lint,
  en 10,77 s. Baselines inchangées. Streaming : 250 000 triangles, 128 tuiles,
  32 recherches en **227,375 ms**, 1 140 points, checksum 38 496, zéro tuile
  reconstruite à chaud et une seule après édition. Le précédent lot mesurait
  229,754 ms ; ces deux passages isolés ne démontrent aucun gain de performance.
- **31/31 intégrations Minecraft** sur la DLL reconstruite : 17 navigation,
  14 replay, zéro échec, erreur ou test ignoré. Architecture Gradle validée.
- Les vues `obstacle-3d.png` et `motion-loop.png` ont été inspectées ; maillage,
  corridors, légendes et axes restent lisibles. Les quatre images et leurs
  métriques sont générées automatiquement dans
  `build/Windows/native-dev/visual-evidence/Release`. Leurs temps capturés pendant
  la suite fonctionnelle ne servent pas de comparaison de performance.
- Format des 504 fichiers et scan de dette des 790 sources validés.

Les compteurs, métriques et empreintes SHA-256 sont dans
[validation.json](validation.json). Journaux locaux : `build/lint23-*`.
La clôture des huit alertes ne signifie pas que le lint global est vert.
Aucun résultat WSL ni validation physique Minecraft n'est revendiqué par ce lot.

Suite : le [lot des includes](includes.md) retire les 28 diagnostics de
dépendances directes ; son nouveau balayage compte 222 fichiers propres sur 265.
Les chiffres et l'inventaire ci-dessus restent ceux du premier lot.

Suite suivante : [API C et plugins](api.md), 44 diagnostics traités avec
comparaison des constantes et des exports ; 243 fichiers propres sur 265.
