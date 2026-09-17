# ARCH-001 — Topologie C/Java, 17 septembre 2026

Windows ARM64, LLVM MinGW Release, Microsoft OpenJDK 25.0.3.
Lot commencé sur `95420d92`, lanceur javac corrigé séparément dans `f9f4b0ea`.
[Contrat](../../../../docs/coarse_routing.md).

L’ABI 1.51 expose le graphe natif complet et les routes des descripteurs
streaming : 242 fonctions, table 1 968 octets, neuf configurations contrôlées.
Les portails partagent leurs conversions avec Path ; les copies de plages
emploient le même contrat que les corridors. Les algorithmes restent natifs.

## Résultats

- Neuf contrats natifs passent : `topology`, `incremental-topology`,
  `connectivity-api`, `path-data`, `archive-api`, `corridor-view`, `c-api`,
  `c-api-corridor`, `c-api-volume-corridor`.
- Suite Java complète passée, layouts natifs comparés, `-Xlint:all -Werror`.
  Spotless et Javadoc passent.
- Cinq unités passent clang-tidy : connectivité FFI et native, Path data,
  corridors, streaming. Les diagnostics initiaux d’inclusions sont conservés.

Les régressions comparent les routes C au graphe C++ dans les deux sens,
par ID et position, puis vérifient les portails dirigés, le payload uint64
complet, les refus après retrait du pont et la conservation des générations
précédentes. Les routes retournées survivent aux mutations et destructions.
Les loaders ne sont jamais invoqués par la recherche grossière.

Les anciens lecteurs C de corridors repassent après extraction du contrôle
de plage. Un buffer invalide reste intact, y compris avec un indice UINT64_MAX.
Les archives et les Path complets repassent avec les conversions partagées.

Le lancement Java initial dépassait la limite de commande Windows. Le correctif
par fichier d’arguments, testé avec un chemin contenant un espace, est documenté
[séparément](../java-source-list-20260917/README.md). Aucun seuil de test n’a changé.

## Rejeu et limites

```powershell
ctest --test-dir build/Windows/native-dev -C Release -R '^beyond-the-stars\.(topology|incremental-topology|connectivity-api|path-data|archive-api|corridor-view|c-api|c-api-corridor|c-api-volume-corridor)$' --output-on-failure
bindings/java/run_tests.ps1 -SkipNativeBuild -OutputRoot 'build/Windows/coarse java' -NativeLibrary build/Windows/native-dev/native/libbeyond_the_stars_c.dll -AbiLayoutTool build/Windows/native-dev/native/tests/beyond-the-stars.java-abi-layout.exe
python tools/test/check_java_api_parity.py --output build/coarse-parity.json
```

Recompiler les cibles citées et `beyond-the-stars.java-abi-layout` avant le
rejeu. `evidence.zip` conserve les journaux et leur manifeste SHA-256 vérifié.
Ce lot ne revendique pas une amélioration temporelle, une nouvelle campagne
Linux ni une trajectoire physiquement validée par le graphe grossier.
Le runner doit encore consommer les modèles physiques natifs.
