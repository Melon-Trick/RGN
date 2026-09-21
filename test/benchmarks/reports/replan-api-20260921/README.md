# Réparation native et ownership Java — 21 septembre 2026

Base `d7ed2392`, ABI 1.58. [Contrat](../../../../docs/route_repair.md).
`evidence.zip` conserve les journaux, XML, audits, export CSV et manifeste SHA-256.

- Windows ARM64 Release : campagne complète **161/162**, puis **2/2** sur les
  contrôles affectés. Les **162 contrats distincts** sont validés.
- Minimal Windows : **101/101**.
- Linux ARM64 Release GCC 13.3, headless : campagne **137/138**, puis **2/2**
  sur les contrôles affectés. Les **138 contrats distincts** sont validés.
- Java 25 : complet Windows/Linux, minimal Windows, Spotless et Javadoc passent.
- Clang-tidy : quatre unités propres après correction de trois includes de test.
- Parité : **314 fonctions, 18 familles de configuration**, niveaux/statuts et
  layouts vérifiés. Générateur et baseline numérique passent (**71 candidats**).

Les deux campagnes initiales échouent uniquement sur une ligne de baseline devenue
obsolète après clang-format : le macro d'initialisation ABI est passé sur plusieurs
lignes. Les deux anciens budgets codés en dur sont remplacés par le schéma partagé,
avec les mêmes valeurs **64 et 16**. Aucun seuil ni comportement de recherche changé.
Le répertoire Linux `/tmp` a disparu après l'arrêt automatique de WSL ; le rejeu
utilise désormais un build persistant et conserve ses rapports temporaires sous `/tmp`.

Le test C compare tous les compteurs, niveaux, statuts, messages et points au service
C++ : réutilisation, réparation partielle, recherche complète, deux directions,
obstruction complète, budgets invalides et refus d'une frontière d'action.
Chaque segment réparé est contrôlé par le raycaster natif. Java rejoue la réparation
après occlusion, emprunte l'oracle natif, et vérifie le résultat après fermeture des
sources. Les campagnes incluent les contrats historiques et le corpus Recast édité.

La régression Java démontre une fuite de propriétaire lorsqu'un callback échoue mais
que le natif renvoie un résultat diagnostique. Le journal `before-confirmed` échoue
sur « owned result leaked after policy exception » ; la même suite passe après le
correctif dans `NativeQueries`. Deux essais initiaux de cette fixture sont conservés :
le callback C renvoie NaN, et l'exception Java enveloppe la cause hôte.
Le premier test de réparation attendait à tort une topologie du provider Volume ;
le refus est maintenant vérifié avec une discontinuité d'action réelle.

AST : 1146 fichiers, 6565 méthodes, 131 fichiers avec erreurs de parsing ; zéro
clone exact substantiel de production/support. Candidats normalisés : C++41, Java47.
PMD conserve 13 groupes C++ historiques, aucun exact Java/support. jscpd conserve
ses deux clones d'imports Java et son refus au seuil zéro. Ces analyses ne prouvent
pas l'absence universelle de duplication ou de code mort.

![Routes natives](routes.png)

Export du test `beyond-the-stars.replan-api`, rendu par
`tools/visualization/render_repair.py`. Axes isotropes ; obstacle de la fixture.
Les temps sont ceux de ces appels, après l'appel comparatif C++ ; ils ne sont pas
un benchmark comparatif ni une preuve de gain. Aucun solveur modifié et aucune
nouvelle campagne temporelle : le refus historique **20/21** reste ouvert.
ARCH-001 reste actif pour les services et consommateurs encore recensés.
