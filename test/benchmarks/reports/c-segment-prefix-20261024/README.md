# Préfixes ABI de la fixture de segments

Qualification ciblée du **24 octobre 2026**, référence `102d8f33`, LINT-002.
La fixture de segments réimplémentait `malloc(prefix)` puis `memcpy` alors que
`c_api_test_buffer.h` porte déjà le contrat commun d'allocation courte contrôlée.
Elle appelle maintenant `rgn_test_copy_prefix(&callbacks, sizeof(callbacks), prefix)`.
L'allocation et la copie locales ont disparu ; les deux préfixes historiques,
les refus des queues partielles, les vérifications de sortie inchangée, le
nettoyage et l'équilibre retain/release sont conservés.

## Quatre catégories vérifiées

1. **Propriétaire partagé.** Le helper existant vérifie source non nulle et
   `0 < prefix <= source_size`, alloue exactement `prefix` octets puis copie la
   représentation. Les deux longueurs restent dérivées par `offsetof` du type
   source complet. Un refus d'allocation produit toujours l'échec de la fixture.
   Aucun nouveau wrapper, owner, algorithme ou suppression locale n'est ajouté.
   Le contrat mémoire déjà annoté du helper est conservé sans modification.
2. **Revue stricte et format.** Clang22 avec la configuration complète du dépôt
   signale un appel `memcpy` dans cette fixture avant, puis zéro diagnostic après.
   Le format final passe. Le premier brouillon échouait sur l'ordre des inclusions
   et le retour à la ligne de l'appel ; corrigé avant les validations finales.
3. **Consommateurs historiques.** Quatre contrats avant/après par OS, soit16
   exécutions : segments natifs, segments C, politique de mouvement C et corridor C.
   `tools/test/development.py` réutilise les arbres configurés. Aucune assertion,
   identité de fixture ou configuration de test n'est affaiblie. La vérification
   de sources reconstruit exactement le changement limité à l'inclusion du helper
   et au remplacement allocation/copie.
4. **Mémoire et non-régression.** Avant/après Linux, Memcheck vérifie le processus
   complet ; ASan/UBSan instrumente la fixture et les helpers inline, liés au SDK
   Release ordinaire. Tous passent, sans erreur/fuite. Les archives natives et
   bibliothèques C sont identiques par OS. Les objets/exécutables de la fixture
   changent : aucune identité binaire du test ni amélioration CPU revendiquée.
   L'allocation reste réellement courte ; elle n'est pas remplacée par un objet
   complet qui masquerait les accès à une queue omise.

Les sources, objets de fixture, inventaires SHA256, commandes et journaux sont
retenus dans `evidence.zip`. Vérification autonome :

```sh
python test/benchmarks/reports/c-segment-prefix-20261024/verify.py --check-source
```

Aucun comportement SDK, contrat ABI1.139, défaut ni baseline164 modifié. Aucun
nouveau parcours Java FFM, Studio GUI, Recast ou campagne CPU nécessaire pour
cette suppression de duplication dans une fixture. Les autres copies C11 et
les autres constats LINT-002 restent ouverts ; pas de nouveau scan global.
