# CBS : référence scalaire déplacée vers les tests

ARCH-001 / PLAN-001, 8 octobre 2026, parent `4b628c53`.
L'ancien adressage par premier scalaire était utilisé uniquement par trois
fixtures. Il appartient désormais à `native/tests`, dans son namespace de
référence, avec le même contrat et le même kernel de hash. La composition
de production continue à sélectionner le masque complet, sans changement.

Quatre catégories sont vérifiées :

1. Découverte des références dans les sources détenues, CMake, CI, scripts,
   documentation et tests ; aucun ancien lien actif. Les trois consommateurs
   sont conservés. Aucun dossier ne devient vide. Les rapports historiques
   et dépendances vendoriées sont exclus de la recherche de liens actifs.
2. Graphe d'inclusions :81 headers CBS,78 accessibles depuis des sources de
   production,3 enveloppes accessibles par les tests seulement, conservées
   avec leurs régressions et leur statut hors moteur. Aucun header sans
   référence dans ce périmètre. Ce graphe ne mesure ni fréquence d'exécution,
   ni utilité globale, ni duplication sémantique.
3. Build et scope `cbs-bounds` sur GCC13 Windows et GCC13 Linux Release :
   **16/16 tests sur chaque plateforme**, dont domaine/cache/paid estimates,
   oracles d'optimalité fixes et catalogues, facteurs1/1,25/2 et consommateurs
   Studio historiques. Les premiers échecs Windows (PATH du compilateur) et
   Linux (build.ninja absent, puis callbacks historiques refusés) restent dans l'archive. PATH corrigé pour
   la session ; arbre Linux existant régénéré avant le rejeu. Seuils inchangés.
4. Source exacte du déplacement, ancien header, commandes, catalogues/JUnit,
   rapports, producteurs et empreintes SHA conservés ; CRC/SHA de l'archive.

Ce déplacement de référence ne change aucun comportement natif, C ou Java.
Recast, Java, GUI interactive, timings et campagne globale ne sont pas rejoués
pour cette réorganisation des tests. Aucun gain CPU ni ticket clos.
Les huit grands refus CBS exacts restent ouverts. Le prochain essai compare
les sélections par dépendances payées propres aux nœuds, sous contrat distinct,
avec les principes de CBS/CCBS et les refus antérieurs comme garde-fous.
