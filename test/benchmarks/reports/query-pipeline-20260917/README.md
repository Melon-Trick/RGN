# Pipelines compilés — Windows ARM64, 17 septembre 2026

Les contrats `registry-pipeline` et `query-pipeline-api`, la suite Java FFM,
183 fonctions de parité sur 7 configurations, Spotless/Javadoc et clang-tidy des
trois unités modifiées passent. Les tests vérifient les cinq recherches comparées
à l'appel direct, les deux sens, les callbacks retenus après fermeture du registre,
du planner et de l'observer, la politique invalide et les endpoints non finis.

Journaux et JUnit dans `evidence.zip`, manifeste SHA-256 vérifié. Les diagnostics
initiaux sont conservés. Le premier filtre CTest a aussi sélectionné le benchmark
registry-pipeline pendant d'autres contrôles : son résultat ne constitue pas une
preuve temporelle isolée. Le dernier rejeu cible uniquement les deux contrats.
Campagne globale et Linux non revendiqués pour ce lot ciblé.
