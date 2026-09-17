# Coûts de traversée — Windows ARM64, 17 septembre 2026

Contrats ciblés reconstruits : 5/5. Suite Java FFM, parité 188 fonctions /
7 configurations, Spotless/Javadoc et trois unités clang-tidy passent.
Les journaux et layouts sont conservés dans `evidence.zip` avec manifeste SHA-256.

La première invocation CTest a refusé `c-api`, dont l'exécutable vérifiait encore
l'ancienne version ABI. Une reconstruction complète a remis les consommateurs
à jour ; les cinq contrats passent ensuite. Aucun seuil n'a été changé.
Ce lot ne revendique ni mesure comparative de performance ni validation Linux.

Rejeu : `JavaTraversalCostsTest` dans la suite Java et CTest
`query-observer|query-pipeline-api|events-api|registry-pipeline|c-api` (noms exacts).
[Contrat](../../../../docs/traversal_costs.md).
