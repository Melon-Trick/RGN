# Sémantique commune — 21 septembre 2026

Base `96476fed`, ABI 1.59. [Contrat](../../../../docs/semantic_areas.md).
`evidence.zip` contient les journaux, XML, audits, coûts diagnostiques et manifeste SHA-256.

- Windows ARM64 Release : **163/163** ; minimal **102/102**.
- Linux ARM64 Release GCC 13.3 et headless : **139/139**.
- Java 25 complet Windows/Linux et minimal Windows : succès ; Spotless/Javadoc passent.
- Six unités clang-tidy propres ; includes directs manquants corrigés sans suppression.
- **328 fonctions C et 20 familles** contrôlées ; identités sémantiques et layouts
  vérifiés. Baseline numérique **72** : un initialiseur ABI ajouté, avec le masque
  et booléen natifs préexistants ; aucun seuil changé.

Le contrat commun est absent de l'ancien header et présent dans le nouveau :
le probe de compilation conservé échoue avant et passe après. Le C++ historique
continue à observer les modifications entre requêtes ; les captures communes
restent figées. La réparation des flux Java précédemment validée reste rejouée.

Les tests vérifient les requêtes C/C++ sur Ground/Surface/Volume dans les deux sens,
les points et coûts exacts, le multiplicateur, les générations isolées, l'ownership
après fermeture, les annotations/actions/données 64 bits, refus et buffers sans
écriture partielle. Le test sémantique historique compare aussi tous les points
et coûts du détour entre adaptateur ancien et commun, aller/retour.
Les campagnes complètes incluent les corpus Recast édités et anciens tests éditeur.

Essais initiaux conservés : déclaration CMake mal citée, descriptions Javadoc
manquantes, taille de table Java encore à 2544 au lieu de 2656, garde de parité qui
lisait au-delà d'un struct sans méthode de validation, puis comparaison de coûts
entre modes différents. Les assertions finales utilisent une politique vide
comme référence, à l'image du contrat historique des modificateurs. Diagnostic :
Volume sans politique **5.83095**, politique vide **8**, pondérée **24** ; Surface
**4.47214 / 3.77124 / 11.3137** ; Ground **4.47214 / 4.47214 / 13.4164**.
Ces coûts natifs ne sont pas tous des longueurs physiques. Le multiplicateur ×3
est vérifié à mode identique ; aucune tolérance n'a été élargie. Les assertions
renforcées et le CMake final sont rejoués séparément sur les trois configurations.

AST : 1158 fichiers, 6670 méthodes, 132 erreurs de parsing de fichiers ; aucun
clone exact substantiel de production/support. Candidats normalisés C++44/Java50.
Les nouveaux rapprochements sont des adaptateurs de store (retirer/vider/révision),
des getters scalaires et transferts d'ownership déjà délégués au helper commun ;
les identifiants et règles de composition sont distincts. PMD conserve 13 groupes
exacts C++ historiques, zéro Java/support. jscpd conserve deux clones d'imports
Java et son refus au seuil zéro. L'audit ne prouve pas zéro code mort global.

Aucun solveur historique ni workload benchmark modifié ; pas de nouvelle affirmation
comparative de performance. Les 21 contrats benchmark existants sont rejoués,
mais le comparatif historique **20/21** reste ouvert. L'énumération sémantique
extensible reste SEM-001. Les autres ports/consommateurs ARCH-001 restent recensés
dans l'inventaire courant ; les TODO déjà livrés en ont été retirés.
