# PERF-001 clôturé — 11 septembre 2026

La correction déjà intégrée satisfait le plafond historique **320 ms pour 32
requêtes**, sous **WSL Ubuntu ARM64, GCC 13.3, Release `-O3 -DNDEBUG`**.
Les seuils, le benchmark et le code C++ restent inchangés dans ce lot de validation.

| 8 paires alternées | Référence `08d3ca24` | Actuel `339dfdc1` |
|---|---:|---:|
| Médiane du lot de 32 requêtes | 353,536 ms | **282,0985 ms** |
| Minimum | 349,326 ms | 276,881 ms |
| Maximum | 387,041 ms | **301,158 ms** |
| Mesures sous 320 ms | 0/8 | **8/8** |

La baisse médiane mesurée est de **20,2 %**. Chaque exécutable est chauffé une
fois, puis l'ordre avant/après alterne à chaque paire. Aucune compilation ni
autre benchmark ne tourne simultanément. Toutes les mesures sont conservées
dans [comparison.json](comparison.json), y compris les chauffes.

![Temps des huit paires de requêtes](streaming-timings.png)

## Fonctionnalités et contrôles historiques

- **21/21 contrats Release WSL passent**, sans modification des baselines.
  Le passage `ground-streaming` de cette suite mesure 279,942 ms, soit
  8,7482 ms par requête. [Journal](release-contracts.txt) et
  [toutes les métriques](benchmark-results.json).
- Les 250 000 triangles, 128 tuiles, zéro reconstruction à chaud, une tuile
  reconstruite après édition, 1 140 points et checksum 38 496 sont conservés
  à chaque passage chronométré.
- Les **29 variantes natives** produisent **2 199 278 octets identiques** entre
  versions : routes complètes/partielles, budget d'un seul nœud, plusieurs sens
  et coutures, destinations hors navmesh, deadline expirée. Les floats sont
  comparés par leur représentation hexadécimale. L'empreinte est aussi identique
  à celle de la campagne initiale du 10 septembre.
- **Memcheck : zéro erreur, zéro suppression, zéro fuite** sur les deux probes.
  Référence : 1 172 376 allocations/libérations ; actuel : 1 022 348.
  Les routes avant/après sous Memcheck sont également identiques entre elles.
  Les captures natives et instrumentées ont des empreintes distinctes ; chaque
  comparaison reste dans son mode d'exécution.
- Les **86 tests natifs Windows et WSL**, les 78 tests Java common et les
  31 intégrations natives du [lot précédent](../packed-masks/README.md) portent
  sur ce même code C++/Java. Ils ne sont pas relancés pour cette clôture documentaire.

Les binaires et bibliothèques de référence ont les empreintes archivées le
10 septembre. Le diff des headers publics a été vérifié : aucun changement
de disposition des types du probe. Le benchmark source est strictement identique.
[Validation, empreintes et limites](validation.json) ·
[Memcheck avant](memcheck-before.txt) · [Memcheck après](memcheck-after.txt).

## Rejouer

```sh
cmake --preset native-performance
cmake --build --preset native-performance --parallel 6
# Attendre la fin des builds et autres benchmarks avant les mesures.
python3 tools/test/compare_ground_streaming.py \
  --before build/streaming-query-before-binaries/ground-streaming \
  --after build/Linux/native-performance/native/benchmarks/beyond-the-stars.ground-streaming-benchmark \
  --before-library build/streaming-query-before-binaries/libnative.a \
  --after-library build/Linux/native-performance/native/libbeyond_the_stars_native.a \
  --output build/perf-001-comparison --rounds 8
ctest --preset native-performance --output-on-failure --parallel 1
python3 tools/visualization/render_streaming_comparison.py \
  build/perf-001-comparison/comparison.json build/perf-001-comparison/streaming-timings.png \
  --context 'Release · WSL ARM64 · GCC 13'
```

Le rendu utilise les dépendances existantes de `tools/visualization/requirements.txt`
et lit le plafond dans la baseline. Les captures détaillées restent dans
`build/perf-001-comparison/` ; le rapport et l'image ci-dessus sont versionnés.

Cette clôture concerne ce scénario et cette configuration. Huit paires ne
constituent pas une garantie universelle ni une mesure p95/p99. Le dépassement
Debug est conservé dans le rapport précédent. L'objectif du pipeline complet
250 000 triangles en moins de 20 ms reste distinct et ouvert.
