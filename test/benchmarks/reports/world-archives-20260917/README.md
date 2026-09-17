# ARCH-001 — Archives natives et frontières, 17 septembre 2026

Windows ARM64, LLVM MinGW Release, Java Microsoft OpenJDK 25.0.3.
Base du lot : `8b67d730`. [Contrat](../../../../docs/world_archives.md).

- C/Java : codecs binaires existants, lecture buffer/stream, écriture bornée,
  limites, deltas, frontières et adjacences, préparation/reconstruction et loaders.
- ABI 1.50 : 228 fonctions C, table 1 856 octets, layouts comparés avec Java.
  Neuf configurations contrôlées ; builders de préparation C++/Java comparés.
- Cinq contrats natifs passent : `archive-api`, `archive-fuzz`, `streaming-api`,
  `world-state`, `incremental-topology`.
- Suite Java complète, compilation `-Xlint:all -Werror`, Spotless et Javadoc passent.
- Quatre unités FFI passent clang-tidy ; génération des configurations à jour.

Les tests vérifient la compatibilité binaire exacte avec le codec C++ existant,
les lectures de trois octets, checksum et troncature, limites, reprise après
erreur d’écriture, refus réentrant, conservation des générations après refus
et survie des payloads après fermeture de leurs propriétaires initiaux.

Le premier test Java a crashé lors de l’entrée dans un callback d’écriture,
avec un tampon natif de 64 Kio sur la pile. Le même test passe avec ce tampon
sur le tas ; la trace initiale et les journaux de reprise sont conservés.
Aucun réglage JVM ni seuil n’a été modifié. Cela établit la correction de
ce cas, sans attribuer une cause générale à tous les runtimes JVM.

## Duplication et limites

L’audit syntaxique inventorie 1 059 fichiers, 6 015 méthodes et 119 fichiers
avec erreurs de parsing signalées. Aucun groupe substantiel exact en production.
Les groupes normalisés restent des candidats à examiner, pas des équivalences
sémantiques. Le nouveau rapprochement `ChunkBuildConfig.defaults` /
`PostProcessPolicy.defaults` correspond à des constructions de configurations
distinctes après effacement des noms et valeurs.

Le contrôle jscpd brut, seuil inchangé 12 lignes/100 tokens et 0 %, **échoue**
sur deux blocs d’imports Java : Chunk/WorldArchive et Events/Corridor.
Ces deux correspondances ne contiennent pas de méthodes. Le résultat brut
est conservé ; aucun réarrangement artificiel d’imports ni exclusion n’a
été ajouté pour obtenir un résultat vert.

Ce lot n’est pas une nouvelle campagne globale de performances, Linux ou
éditeur. Le routage grossier C/Java et le consommateur de modèles physiques
du runner restent ouverts dans ARCH-001.

## Rejeu

```powershell
cmake --build build/Windows/native-dev --target beyond-the-stars.archive-api beyond-the-stars.archive-fuzz beyond-the-stars.streaming-api beyond-the-stars.world-state beyond-the-stars.incremental-topology -j 4
ctest --test-dir build/Windows/native-dev -C Release -R '^beyond-the-stars\.(archive-api|archive-fuzz|streaming-api|world-state|incremental-topology)$' --output-on-failure
bindings/java/run_tests.ps1 -SkipNativeBuild -OutputRoot build/Windows/archive-java -NativeLibrary build/Windows/native-dev/native/libbeyond_the_stars_c.dll -AbiLayoutTool build/Windows/native-dev/native/tests/beyond-the-stars.java-abi-layout.exe
python tools/test/check_java_api_parity.py --output build/archive-parity.json
python tools/config/generate_navigation_config.py --check
```

Les commandes utilisent les toolchains locales décrites dans les scripts du
dépôt. `evidence.zip` conserve les journaux, les refus initiaux, les rapports
de duplication et un manifeste SHA-256 vérifié après écriture.
