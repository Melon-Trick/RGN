# Retrait de l’intégration et maintien du SDK Java — 15 septembre 2026

Base : `4a2111a6`. Retrait demandé de Minecraft, sans modification des sources
du moteur natif ni du SDK Java. Le ticket MC-001 quitte le périmètre maintenu ;
ses anciens critères de validation en jeu ne sont pas déclarés accomplis.

## Périmètre

- Suppression des modules Fabric/common, outils, caches locaux et workflow dédié.
- Nettoyage de la CI, des outils de format/lint, de Qodana et du suivi actif.
- Retrait du lecteur `.btscase`, de son générateur Java et de miniz, son unique
  consommateur. Les dépendances ont été vérifiées dans CMake, scripts et sources.
- Avant retrait, le lecteur natif convertit la fixture en `imported-plane.json`.
  Géométrie, profil, coordonnées, orientation et limites sont conservés ; seul
  le nom change. La relecture/export JSON natif produit exactement la même scène.
- Les bindings Java, runners ABI/FFM, contrats, Javadoc, publication et jobs CI
  indépendants restent présents. Le wrapper Gradle est fixé en LF pour WSL.
- Les régressions natives et métriques historiques restent intactes, même si
  leur nom rappelle l’application qui avait révélé le défaut. Les anciens
  rapports restent des preuves datées ; aucun scénario natif n’est supprimé.

## Validation retenue

Windows ARM64 LLVM-MinGW Release et WSL Ubuntu ARM64 GCC Release : compilation
de l’éditeur sans la plateforme ni miniz. Import et capture réels sous Windows.

Java 25 sous WSL : compilation stricte `-Xlint:all -Werror`, suite FFM contre la
bibliothèque native finale et son outil de layout ABI : **réussite**.
`check verifyPublication` : **réussite**, avec contrats, Spotless, architecture,
Javadoc et publication Maven locale. L’essai hors ligne refusé pour dépendance
manquante est conservé ; le téléchargement utilise les versions déjà épinglées.

Audit : 10 tests des outils, couverture compilateur **96/96**, inventaire de
**797 sources**, douze passes CPD inchangées, **876 décisions** vérifiées.
110 entrées obsolètes retirées, 14 groupes revus : corps vides, accès/délégations
typés et stubs de tests indépendants. jscpd : **587 fichiers, zéro clone** au seuil
du dépôt. Cela ne constitue pas une preuve générale d’absence de duplication.

Clang-tidy : quatre unités modifiées propres. `file_dialog.cpp` conserve le
diagnostic préexistant de fuite potentielle dans portable-file-dialogs ; aucune
suppression de diagnostic ni modification du fournisseur n’est ajoutée.

## Échecs conservés

Les suites éditeur sont **2/5 vertes sur les deux plateformes ARM64** :
chevauchement boîte/capsule, admission de deux agents aux sauts différents et
commande native du mur au pas 1865 échouent. Les sources de ces comportements
sont inchangées par ce retrait. Le test éditeur original de `4a2111a6`, recompilé
avec son importeur contre le modèle inchangé, reproduit le chevauchement.
Les preuves x64 du lot précédent ne couvrent pas ARM64. Les trois cas restent
ouverts dans EDIT-001 et `remaining.md`, avec les assertions intactes.

Le helper de corpus existant est exécuté séparément pour que ces échecs ne
masquent pas ses résultats : **32 cas Recast**, originaux/édités et deux sens,
28 plans exécutables. Six arrivées, dix-sept parcours incomplets sans défaut
observé et neuf échecs conservés ; aucune certification physique globale.
Ce rejeu séparé ne transforme pas les suites complètes rouges en succès.

[summary.json](summary.json) conserve les verdicts et empreintes ;
[evidence.zip](evidence.zip) conserve les builds, JUnit, journaux Java/lint,
inventaires de duplication, décisions et reproduction originale.
Aucune mesure ou garantie de performance n’est revendiquée.

![Scène conservée en JSON et ouverte dans l’éditeur](imported-plane.png)
