# Distance Volume par pages — 12 octobre 2026

Référence livrée : `bd105709`. Compiler/paramètres Release identiques entre les
archives avant/après. Le service de distance interroge désormais les rangées des
pages existantes, au lieu d'encoder puis rechercher chaque voxel vide. Aucun
stockage, cache, choix de route, quota ou défaut public ajouté/modifié.

Le parcours garde la borne y/z arrondie et l'ordre croissant des x occupés.
Les deux pages terminales sont limitées au même intervalle que le parcours
initial. Les compteurs dynamiques restent propriétaires de leur multiplicité ;
la vue réunit leurs bits avec le statique sous le même snapshot emprunté.

## Cinq catégories vérifiées

1. **Calcul exact / régression rouge-verte** : 38 400 comparaisons bit à bit
   contre l'oracle de boîtes par build, huit échelles dont sous/surdébordement
   des carrés, translations, densités, faces/ties/nextafter et ordre inversé.
   La référence passe les résultats mais échoue le nouveau garde de travail :
   6 737 consultations de cellules. Le candidat utilise zéro consultation de
   cellule et 1 000 lectures de rangées de page. MinGW/GCC Release et Clang 22
   ASan/UBSan stricts passent ; la référence rouge reste conservée.
2. **Stockage / ownership** : 6 000 mutations et 59 109 comparaisons de rangées
   aléatoires par build face à huit lectures indépendantes ; union statique et
   dynamique, deux propriétaires par compteur, frontières de pages, suppression
   des derniers propriétaires et snapshots COW. Les lectures ne retiennent pas
   de pointeurs ni de verdict après mutation ; aucun membre de stockage ajouté.
3. **Consommateurs historiques** : Volume 10/10, mouvement/Recast/Studio 12/12,
   CBS/Recast/catalogues finis 24/24, avec éditions et deux directions des corpus.
   Toute la suite Java FFM/Gradle passe après une reprise limitée à Java ;
   le refus initial d'accès au cache wrapper est conservé. Le garde de scope
   d'outillage passe six tests. Clang-tidy 22 qualifie l'unité clearance et ses
   headers propriétaires, avec les six exclusions préexistantes, sans scan global.
4. **Temps / ressources contrôlés** : benchmarks clearance et volume-query
   historiques, plus 1 024 points à trois échelles (0,125 / 1 / 8), chacun avec
   une chauffe et huit triplets selon la politique du framework de régression.
   Phases statique/dynamique/snapshot/restaurée : temps internes réduits de
   70.8–79.3 %. Hashes float, sommes et autres
   métriques fonctionnelles restent identiques ; gardes ressources inchangés.
5. **Grands catalogues natifs** : quatre couples d'entrées originales, dont
   exacts standard/mixte/transformé et retour borné avec ordre inversé. Tous
   les champs hors durée restent identiques, y compris les refus exacts et les
   547 194 contrôles du cas borné. Le mixte exact est ensuite rejoué en trois
   triplets alternés : médiane de préparation **54.092 → 42.671 s
   (−21.1 %)**, contrôle de référence stable, verdict `passed`.
   Ce périmètre coûteux de trois triplets ne remplace pas huit triplets de tous
   les benchmarks ni une qualification globale.

## Architecture et limites

Contrat privé statique `ReadonlyVoxelOccupancy` : vide/cellule/rangée,
coordonnées positives ou nulles, x aligné sur la page, snapshot stable,
synchronisme et noexcept.
`VoxelPageLayout::RowMask` découle du format existant 8³, avec assertion d'un
octet par rangée ; ce sont des invariants structurels, aucun réglage métier.
Les stockages produisent leurs masques, `VolumeOccupancyView` les réunit et le
kernel de clearance consomme ce contrat. La matérialisation/certification CBS,
les caches du field, les verrous et les publications restent propriétaires de
leurs responsabilités. L'ancien balayage x par cellule est retiré.

Les quatre couples natifs et les triplets exécutent **zéro pas simulé**. Ils
qualifient préparation/identité du catalogue, pas de nouvelles arrivées ni la
physique hôte. Caps originaux conservés : 1M travail, 4 096 états, 64 Mio ;
facteurs exact 1 ou borné 1,25 selon l'entrée. Les huit grands exacts restent
ouverts. Aucune sélection du noyau privé, hausse de budget ou nouvelle ABI.
Le baseline numérique reste inchangé ; aucun forfait non configurable ajouté.

RGN possède déjà des hiérarchies Volume, des snapshots et des jobs asynchrones.
[Mercuna documente](https://mercuna.com/3d-navigation/features/) octree compact,
A* hiérarchique/asynchrone et ORCA pour les obstacles mobiles. Ce rapprochement
fonctionnel guide la réduction des consultations ; il ne prouve aucune parité
de débit, mémoire ou taille maximale. Aucun benchmark exécutable Mercuna ni
chiffre officiel « 1M » comparable n'est disponible dans ce lot.

Prochaine action : reprofiler la préparation avec ce parcours par pages avant
une extension de la hiérarchie ; traiter séparément les refus de recherche
exacte et les unités des quotas, sans remplacer les verdicts originaux.

![Temps des requêtes ponctuelles](point-pages.png)

![Préparation du grand mixte](mixed-pages.png)

Figures issues des sorties natives via `tools/visualization/render_catalog_timing.py` :
orange = code avant, bleu = pages, violet = contrôle avec le même code avant ;
axe commun en millisecondes par figure, limite de régression inchangée en pointillé.
Les JSON de vue ne changent ni les mesures originales ni leurs verdicts.

`evidence.zip` conserve sources avant/après, producteurs, entrées originales,
sorties brutes, commandes, refus d'infrastructure et reçus. `manifest.json`
vérifie chaque entrée et chaque fichier ; binaires locaux préservés sous `build/`.
Pour reproduire, extraire les producteurs sous `build/volume-clearance-pages-20261012`,
préserver un build Release de la référence avec `prepare.py`, appliquer le diff
du commit, puis utiliser les scopes du développement avant `measure.py`,
`native_replays.py` et `control_mixed.py`. Les entrées natives sont dans l'archive.
Les mesures sont Windows x86_64 GCC 13 ; les kernels isolés sont aussi Linux
GCC/Clang. Aucun nouveau verdict macOS/ARM64, EECBS ou architecture globale.
