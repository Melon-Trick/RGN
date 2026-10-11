# Services CBS hors production — 11 octobre 2026

PLAN-001 / ARCH-001. Huit services sans consommateur de production quittent
`native/internal/rgn/motion/control/cbs` : énumération de coûts, supports de paire,
compatibilité de groupes et enveloppes de paires/routes. Ils sont uniquement des
références de régression sous `native/tests/include/rgn_test/cbs`. Les chemins
retirés n'ont aucun wrapper. Leurs trois consommateurs de test et la carte des
frameworks sont migrés. Le package vivant n'est pas vide ; aucun dossier vivant
n'est supprimé. Ce déplacement ne retire pas les tests utiles ni leurs helpers.

Après le retrait distinct de la façade de cache, les headers CBS de production
passent de175 à166. Ce sont des fichiers retirés du graphe natif, pas une réduction
équivalente de l'algorithme livré : 166 headers restent encore utilisés.

Quatre catégories de validation :

| Catégorie | Preuve |
| --- | --- |
| Équivalence | Huit contenus identiques après normalisation des seuls chemins d'inclusion ; empreintes et migration conservées |
| Consommateurs | GCC13 Release strict, `cbs-bounds` 21/21 via le runner de développement ; supports/enveloppes conservés dans les contrats de domaine |
| Frontières | Anciennes inclusions absentes de production/outillage, garde de packages passant, `rgn_test` absent des sources/headers de production |
| Isolation | Archive native et runner Studio de production identiques à la référence454c3d2b ; aucune API/ABI ou métrique de production modifiée |

Les24 tests du corpus/Recast appartiennent au [retrait précédent](../cbs-cache-alias-retirement-20261011/README.md).
Ils ne sont pas réannoncés comme un nouveau rejeu après ce déplacement de fixtures.
Les résultats des dix grands bornés et huit refus exacts restent antérieurs,
aucune résolution de grand cas exact ni conformité globale nouvelle.

[Migration](migration.json), [résultats](summary.json), [logs](evidence.zip), [empreintes](manifest.json).
