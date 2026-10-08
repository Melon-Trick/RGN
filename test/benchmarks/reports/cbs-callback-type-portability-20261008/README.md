# CBS : types de callbacks des fixtures portables

LINT-002 / PLAN-001,8 octobre 2026,parent `e31e4431`.
GCC13 Linux refusait quatre fixtures historiques :les membres du contexte
réutilisaient les noms de callbacks locaux dans leur propre `decltype`.
Douze déclarations changent ainsi le sens du nom. Les types sont désormais
résolus par des alias locaux avant la déclaration du contexte. Callbacks,
contrats,ordre,ownership et comportements restent identiques.

Quatre catégories vérifiées :

1. Régression isolée en compilation syntaxique des contrats de domaine :
   GCC13 Linux refuse les12 déclarations originales, puis passe les mêmes
   sources corrigées ;Clang22 passe avant et après. `NDEBUG` et warnings
   stricts conservés ;aucune suppression ou option relâchée.
2. Revue clang-tidy des quatre fixtures dans leur consommateur réel :
   configuration du dépôt inchangée,aucun nouveau diagnostic.
3. Rebuild et scope `cbs-bounds` :16/16 Windows GCC13 et16/16 Linux GCC13
   Release,avec oracles fixes/catalogues,contrats de domaine/cache/estimations,
   facteurs1/1,25/2 et consommateurs Studio historiques. Ce build commun
   contient aussi le déplacement de référence scalaire en cours ;le témoin
   syntaxique ci-dessus isole la cause de compilation dans les quatre fixtures.
4. Sources avant/après,refus du build réel,commandes/logs/catalogues/JUnit,
   producteurs et SHA conservés dans l'archive,vérifiée par CRC/SHA.

Aucune source de production modifiée,aucun ticket clos ni scan global actuel.
La campagne Recast/Java/GUI/timing n'est pas répétée pour ce correctif de types
dans les tests. Les limitations CBS exactes et les diagnostics globaux LINT-002
restent ouverts.
