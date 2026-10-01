# PLAN-001 — stockage des graphes fins

Windows ARM64, Release Clang, référence `6a4d2de3`. La capture 96³ échouait
sous le budget partagé de 512 Mio : la croissance géométrique du tableau
d'arêtes conservait simultanément l'ancien et le nouveau buffer. Le contrôle
négatif est conservé dans `before.json` et `validation.zip`.

La capture conserve maintenant les directions acceptées et leurs coûts dans des
buffers compacts soumis au même budget, puis réserve exactement les portails.
Les politiques de l'hôte ne sont pas rejouées. La certification des diagonales
conserve ses appels de filtre historiques. Le graphe reste privé jusqu'au succès.

- 96³ : **884 736 nœuds, 5 253 120 portails**, 327 729 152 octets retenus.
- Après édition : **866 496 nœuds, 5 125 820 portails**, 320 600 352 octets.
- 8/24/64/96, avant/après édition : tous les voisins et leur ordre vérifiés.
- Filtres dirigés et coûts variables : connectivités 6/18/26, nombre exact
  d'appels, quota de portails, refus mémoire atomique et restitution du budget.
- Profil `incremental` : contrats natifs, ABI et Java passent ; `incremental-scale`
  passe ses cinq tests, dont les lots Recast Dungeon/Undulating avant/après édition.
- Trois unités clang-tidy passent les règles du dépôt. Les premiers essais du
  nouveau test de filtre, corrigés pour la recherche et les sondes diagonales,
  ne sont pas des régressions du produit.

Huit alternances avec contrôle de référence du framework natif, seuils inchangés,
sur les six charges historiques : topologie et travail conservés, mémoire réduite,
aucune régression temporelle. Médianes 64³ : **214,64 → 182,07 ms**, et après
édition **211,17 → 176,14 ms**. Stockage retenu 64³ : **125 829 120 → 95 092 736
octets**. Le probe historique et la référence sont conservés ; seule la capture
diffère entre les deux exécutables liés à la même bibliothèque.

Rejeu : `python tools/test/development.py --scope incremental-scale`.
`validation.zip` contient les journaux, sources du comparatif et commandes ;
`summary.json` contient les empreintes des sources et les distributions.
Le budget comptabilise les buffers de capture, pas tout le RSS. Ces tests ne
résolvent pas les neuf cas de foule locale différés et ne ferment pas PLAN-001.
