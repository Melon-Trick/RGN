# CBS : responsabilités du priming par masque

PLAN-001 / ARCH-001, **5 octobre 2026**, référence `48287e51`.
La campagne historique distingue maintenant la construction du domaine fini,
son coût indépendant, les adaptateurs de cache ordinaire/primé et les audits
de lectures. Les deux adaptateurs satisfont les contrats d'oracle existants ;
publication scalaire et orchestration restent partagées. Aucun algorithme natif
ni mode, quota ou seuil ne change.

## Quatre catégories

1. **Trace avant/après exacte** : 69 336 opérations, 34 664 lectures et 34 672
   écritures. Les flux de 8 107 200 octets ont le même SHA256 : toutes les clés,
   types, slots/caps, présences, exactitude et bits IEEE des résultats.
   Chaque couple politique/stockage conserve 2 560 cas : **10 240 cas** et
   **8 préfixes** au total, premiers routes30/63, sens inverse, capacités1/7/16/
   2 048, valeurs et noPath, collisions et minima indépendants par masque.
   Le coût fini est énuméré directement sur les routes admissibles ; il ne
   dépend pas du kernel de minimum testé. Le flux est hashé progressivement,
   sans conserver un dump binaire ; sources et producteurs archivés.
2. **Consommateurs natifs** : CBS **11/11** après intégration. Bibliothèque
   native et Studio conservent leurs SHA : preuves Recast18/coordination35/
   Java, dix Studio et timings du [cache compact](../cbs-cache-keys-20261005/README.md)
   conservées, pas de nouvelle campagne de navigation/performance annoncée.
3. **Windows** : quatre couples politique/stockage et huit préfixes passent
   GCC13 x86_64 O2 strict. Pas de qualification desktop globale, ARM64/macOS,
   mémoire totale ou modes numériques extrêmes.
4. **Architecture et conventions** : Clang-tidy strict avant/après passe.
   `verifyPolicy` **174→11**, `verifyPrefixReuse` **40→3** ; oracle exhaustif13,
   callbacks de cache1, audit initial/reuse2, scénario de préfixe8.
   Les fixtures des slots sont déjà séparées avec leur trace exacte dans le
   [lot précédent](../cbs-slot-fixture-srp-20261005/README.md). Les contrats
   explicites empruntent contexte, stockage et coût synchrones sans rétention ;
   les callbacks ne possèdent pas le cache ni le domaine. Imports Java,
   identité RGN, IDE et diff passent ; aucun package devenu vide.

## Limites et suite

Seul `cbs_full_mask_probe_fixture.h` change. Le test conserve la même couverture
finie et les mêmes assertions ; une trace égale ne démontre pas toute entrée
possible. Le rangement de ces deux fixtures ne ferme pas ARCH-001. Les huit24
Studio refusés au quota et les autres limitations PLAN-001 restent ouverts.
Reprendre le renforcement CBS sur la référence propre : preuve admissible et
contrats séparés, puis quatre gardes originaux avant variantes et comparatifs.
Les groupes entiers rejetés restent exclus ; aucune compensation par le cache
compact ou exception de scène. Logs, sources avant/après, receipts et producteurs
dans `evidence.zip`, CRC et SHA de chaque entrée vérifiés. Utiliser le driver tracé
et `tools/test/development.py --scope cbs-bounds` pour reproduire.
