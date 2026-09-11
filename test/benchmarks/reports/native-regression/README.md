# Garde-fou de régression native — 11 septembre 2026

Le contrôle automatique passe sur WSL ARM64, GCC 13.3, Release. Il compare le
checkout `9b09b57b` au candidat contenant le nouvel outillage. Le code C++ de
production est identique : cette campagne valide le garde-fou, sans revendiquer
un nouveau gain de performance.

| Contrôle réel | Résultat |
| --- | --- |
| Tests fonctionnels avant / après | 86/86 et 86/86, aucun retrait ni test ignoré |
| Corpus Recast et tests visuels | Passent dans les deux suites ; quatre PNG régénérés |
| Contrats historiques de benchmark | 21/21, baselines inchangées |
| Comparaison avant / après | 20 exécutables, huit paires alternées après chauffe |
| Compteurs fonctionnels / ressources | 162 métriques par paire, aucune régression |
| Routes streaming | 29 variantes, 2 199 278 octets identiques |
| Streaming candidat | Médiane 279,9505 ms ; maximum 294,609 ms ; 8/8 sous 320 ms |
| Tests du garde-fou | 11/11 sous Windows et 11/11 sous WSL |

Les comparaisons de durée totale passent pour les 20 exécutables. La règle est
une médiane au plus égale à la référence plus le maximum de 10 % ou 5 ms de bruit
de démarrage. Le streaming possède en plus son propre contrôle de temps de
requête : +10 % au maximum sur la médiane et plafond absolu inchangé de 320 ms.
Les huit paires et les résultats individuels sont conservés, sans sélection.

## Preuves de rejet

- Une copie compilée du vrai benchmark de 250 000 triangles altère le compteur
  de points du résultat : rejet pendant la chauffe, code de sortie 1.
- Une autre ajoute 400 ms dans la série de recherches chronométrée : rejet du
  plafond et de la médiane, code de sortie 1. Ces deux essais sont automatisés en CI.
- Le véritable ancien exécutable `08d3ca24`, conservé pour PERF-001, est aussi
  rejoué face au binaire actuel : les routes restent identiques mais sa médiane
  atteint 352,7925 ms, son maximum 357,29 ms et 0/8 mesures respectent 320 ms.
  Le comparateur échoue bien sur les deux règles de temps, code de sortie 1.
  Ce troisième essai local utilise le binaire historique ; il ne dépend pas d'un
  ralentissement ajouté au code.

Le SHA-256 du binaire historique est
`32f476c1289e97c72e9fcf285f4b3edf3510f88a3d69c544b9cfef89c1bb0c43`,
identique à celui de la [preuve PERF-001](../perf-001/README.md).
Les tests du garde-fou couvrent aussi NaN/infinis, schémas invalides, allocations
en hausse, tests absents/ignorés, rapport de succès périmé et différences de fins
de ligne Windows/Linux sans accepter une modification de seuil.

## Archives et rejeu

- [Synthèse et limites appliquées](validation.json).
- [Rapport intégral compressé](regression.json.gz) : étapes, configurations,
  empreintes, mesures individuelles, compteurs et comparaison de routes.
- [Défauts compilés rejetés](mutations.json), [série ralentie](slow-query.json)
  et [retour au véritable ancien binaire](historical-reversion.json).
- Tests du garde-fou : [Windows](guard-tests-windows.txt), [WSL](guard-tests-wsl.txt).
- [Commandes et fonctionnement du contrôle](../../../../tools/test/NATIVE_REGRESSION.md).

Les journaux complets, JUnit et captures de routes sont dans
`build/native-regression-validation/`. Les quatre images sont dans
`build/Linux/native-performance/visual-evidence/Release/` ; les planches 3D et
de suivi de boucle ont été relues. L'archive CI inclut ces preuves visuelles.

Le workflow GitHub est raccordé, sa syntaxe YAML est vérifiée et ses commandes
natives sont validées localement. Son exécution hébergée et la configuration d'un
contrôle obligatoire avant fusion ne sont pas revendiquées. La comparaison porte
sur les scénarios retenus et les ressources mesurées ; les objectifs de
percentiles, le lint restant et les autres plateformes gardent leurs validations
propres. Aucun seuil historique n'a été assoupli.
