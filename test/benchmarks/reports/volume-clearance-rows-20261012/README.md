# Volume : rejet conservateur des rangées de clearance

**12 octobre 2026 · PLAN-001 / ARCH-001 · GCC MinGW 13.1, Windows, Release `-O3`.**
Suite au [profilage CBS](../cbs-budget-calibration-20261012/README.md), le fallback
commun écarte les rangées dont la distance minimale ne peut améliorer le résultat.
Même géométrie, ordre des feuilles utiles et valeurs flottantes ; aucun quota,
mode public, allocation de requête ou exception propre à une scène ajouté.

## Résultat mesuré

Sur le grand cas natif mixte exact, trois couples avec contrôles de référence
donnent **68,106 → 54,313 s**, soit **−20,3 %** pour la planification initiale.
Les références de contrôle ont une médiane de 68,761 s (écart de 0,96 %).
Le verdict du framework est `passed`, avec les seuils historiques **10 % / 5 ms**.
Tous les champs non temporels des neuf rapports sont identiques.

Le premier passage mixte avait augmenté de 51,214 à 59,064 s. Il reste conservé,
avec les trois autres couples initiaux ; cette observation unique n’est pas un
gain qualifié. Le contrôle borné à trois répétitions a été lancé pour examiner
ce changement, sans supprimer la mesure initiale ni détendre les seuils.

Pour 1 024 requêtes ponctuelles aux échelles 0,125 / 1 / 8, huit couples et
contrôles par échelle donnent **39–55 %** de gain sur les phases mesurées.
Les empreintes des bits de chaque résultat et les sommes restent identiques.
Les benchmarks historiques `clearance` et `volume-query`, non modifiés, passent
également huit couples contrôlés ; aucun gain n’est annoncé pour leur parcours
propagé/caché. Les compteurs de ressources comparés restent dans leurs références.

![Temps et travail mesurés](clearance-rows.png)

Gris : référence ; vert : candidat. À gauche, médianes de huit passages à
l’échelle 1 ; moustaches : minimum/maximum observés, sans intervalle de confiance.
À droite, consultations exactes d’une requête de régression : **19 683 → 6 737**,
soit −65,8 %, sans dépendre de la vitesse de la machine.

## Cinq catégories de validation

1. Oracle indépendant par liste de boîtes occupées : **38 400 comparaisons bit à bit**
   par build, origines, centres/bords/fractions, densités, horizons, ordre, distances
   au carré sous-normales ou débordantes. GCC Linux, MinGW et Clang ASan/UBSan passent.
   Le balayage exhaustif original est réinjecté en test : oracle vert, garde de
   travail rouge à 19 683 consultations ; candidat vert à 6 737.
2. Scopes natifs : **Volume 9/9**, **motion-tracking 12/12** (corpus Recast, mondes
   édités et consommateurs Studio), **CBS 21/21**. Les refus d’environnement sont
   conservés : cache Gradle interdit puis FFM vert avec accès au cache ; dossier
   temporaire du garde de packages inaccessible puis scope CBS vert avec TMP local.
3. Framework de régression : cinq groupes de benchmarks, huit couples contrôlés
   par groupe, mêmes seuils, métriques fonctionnelles et ressources vérifiées.
4. Quatre scènes natives originales aller/retour, profils mixtes, ordre et repère :
   tous les rapports non temporels identiques, plus neuf rapports contrôlés du cas
   mixte. Les scènes gardent 1M / 4096 / 64 Mio. **Zéro pas simulé** dans ces diagnostics :
   aucune nouvelle arrivée ou certification de physique hôte annoncée.
5. Revue du contrat, figure inspectée, sources, inputs, commandes, SHA et CRC des
   preuves conservés dans `evidence.zip` et `manifest.json`.

## Architecture et limites

Le kernel stateless est sous `world/clearance/voxel_obstacle_distance.h`, derrière
`ReadonlyVoxelOccupancy` (emprunt synchrone, bool exact, snapshot stable, noexcept).
`VolumeClearanceField` garde caches, propagation, verrouillage et invalidation ;
ses deux consommateurs point/centre composent le même kernel. La vue statique et
dynamique existante satisfait ce contrat. L’ancien helper local est retiré.

La borne de rangée utilise le **même calcul de distance arrondi** que les feuilles,
avec déplacement x nul et projections y/z identiques. Elle ne rejette qu’à
`borne >= résultat`. Les deltas bruts d’axe ne remplacent pas la distance, notamment
quand les carrés sous-débordent. Aucun état, index hôte ou mode CBS supplémentaire.

La référence binaire configurée est conservée sous `build/volume-clearance-rows-20261012/reference`
avec ses SHA. Son archive est celle du checkpoint `454c3d2b` ; aucun source `.cpp`
natif n’a changé jusqu’à `a80f37bb` (retrait de références de test inutilisées).
Les snapshots candidat et original retenus permettent de reconstruire le périmètre.

Reproduction : extraire `producers/` dans `build/volume-clearance-rows-20261012`,
restaurer les inputs aux chemins de commandes et les sources à la racine.
`prepare.py` conserve les contrôles avant tout rebuild ; utiliser `development.py`
pour les scopes, puis `measure.py`, `kernel_controls.py`, `native_replays.py` et
`control_mixed.py`. Le script contrôlé mesure trois répétitions natives lentes,
distinctes des huit répétitions des benchmarks courts. `render_rows.py` produit
la figure ; `retain_rows.py` vérifie l’archive. Aucun fichier binaire exécuté n’est
substitué à une preuve de source.

Cette campagne qualifie le périmètre observé, pas la performance universelle ni
le gate natif complet. Les **huit grands exacts CBS restent ouverts** : leurs refus
et caps sont inchangés. Prochaine action : recherche exacte et dimensionnement
séparé du temps, des états et de la mémoire ; l’accélération de préparation ne
prouve pas leur résolution.
