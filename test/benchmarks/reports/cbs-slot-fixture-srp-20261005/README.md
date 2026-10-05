# CBS : responsabilités du contrat des slots

PLAN-001 / ARCH-001, **5 octobre 2026**, référence `102b301f`.
Le contrat de test historique des slots sépare maintenant la construction
d'identité, la vérification des certificats, la réutilisation scalaire et les
collisions/copies après éviction. Les deux stockages partagent le même scénario.
Les compteurs, valeurs et ordre des opérations sont conservés.

## Quatre catégories

1. **Trace avant/après exacte** : 6 883 840 opérations, dont 4 916 736 lectures
   et 1 967 104 écritures, sérialisées en mots unsigned little-endian : toutes
   les clés, types, slots/caps, présences, exactitude et payloads IEEE observés.
   Les deux flux de 890 589 976 octets ont le même SHA256. Le flux est hashé
   progressivement sans fichier de 890 Mo conservé ; ses producteurs, deux
   sources et receipts sont archivés. Chaque stockage conserve les 491 520
   identités / 2 457 600 lectures historiques, plus les 256 cas de payload.
   Masques64, ticks entiers, noPath, partial/exact, NaN, signed zero, collisions
   et copies indépendantes des évictions gardent leurs anciennes assertions.
2. **Consommateurs natifs** : CBS **11/11** après intégration. Bibliothèque
   native et Studio restent identiques par SHA à `102b301f` ; le lot conserve
   les preuves Recast18/coordination35/Java, dix Studio et timings du
   [cache compact](../cbs-cache-keys-20261005/README.md). Aucune nouvelle
   campagne de comportement/performance/Java n'est annoncée pour ce test.
3. **Windows** : GCC13 x86_64 O2 avec warnings stricts, les deux stockages et
   toutes les anciennes identités passent. Ce contrat isolé ne constitue
   pas un rebuild desktop complet ni une qualification ARM64/macOS.
4. **Architecture et conventions** : Clang-tidy strict passe avant/après,
   inventaire cognitif sur les mêmes driver/options. `verify` **93→11**,
   `storedValueBits` **25→11**, nouveaux helpers≤5 et maximum de la fixture11.
   Modèle d'identité pur, assertions de résultats séparées et orchestration
   partagée ; pas de copie du cache ou des algorithmes dans les tests.
   Refus initial d'include direct du driver conservé puis réparé ; imports
   Java, identité RGN, IDE et diff passent. Aucun package devenu vide.

## Limites et suite

Seul `cbs_pair_slot_fixture.h` change. Les campagnes de priming restent sous
ARCH-001/PLAN-001 : `verifyPolicy`174 et `verifyPrefixReuse`40. Prochain lot :
séparer leur coût indépendant, callbacks de cache et audits des lectures sans
changer les 2 560 cas par politique/stockage ni les préfixes par masque.
Les huit catalogues à24 restent refusés au quota ; ce rangement ne les résout
pas. Les groupes entiers rejetés restent exclus, quotas/clés inchangés.

Les logs, sources avant/après, producteurs, rapports et SHA sont dans
`evidence.zip` ; CRC et chaque SHA d'entrée vérifiés. Utiliser la source de
référence et le driver tracé pour reproduire, puis le scope `cbs-bounds` de
`tools/test/DEVELOPMENT.md`. Aucune conformité globale n'est déclarée.
