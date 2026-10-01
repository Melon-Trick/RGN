# PLAN-001 — raccord visible après évitement

Le raffinement du suivi pouvait épuiser ses requêtes sans jamais essayer le point
exact projeté sur la route. Au voisinage d'un angle, ce raccord peut être visible
alors que chaque corde vers l'avant est refusée. La dernière requête autorisée
vérifie maintenant ce point, y compris lorsque les milieux fusionnent en float.
Même oracle géométrique, même budget, aucune allocation ni exception par scène.
Le helper est partagé par le suivi discret et celui des courbes.

## Validation — Windows ARM64, Release

- Contrat négatif reproduit sur le helper précédent, puis positif : trois axes,
  deux sens, trois échelles et quatre budgets ; origine accessible ou bloquée.
- Profil `motion-tracking` : **10/10**, Java FFM, Spotless et Javadoc passent.
  Corpus Recast Ground, mouvement Volume et replays de terrains édités inclus.
- Trois consommateurs contrôlés par clang-tidy : aucune erreur propre au projet.
- Benchmarks historiques avoidance, path-following et trajectory : **3/3**,
  huit alternances par benchmark et contrôles temporels, seuils inchangés,
  référence conservée `209a4af3`. Aucun gain de performance revendiqué.
- Neuf scènes × trois ordres : **15/27 restent réussies**. Les cinq dispositions
  déjà positives restent positives. Aucun chevauchement balayé détecté.
  Les passages initial/mélangé n'émettent plus `invalid_command`, mais atteignent
  ensuite `stalled` : le blocage de foule reste un échec, pas une réussite partielle.

![Traces natives après correction](matrix.png)

PLAN-001 reste ouvert. Les configurations, délais et budgets de foule n'ont pas
changé. La sécurité des arrêts ne démontre pas la progression collective.
Les propositions directionnelles expérimentales n'ont pas été intégrées.

## Reproduction

```sh
python tools/test/development.py --scope motion-tracking
python tools/editor/tests/crowd_matrix.py build/Windows/native-dev/tools/editor/beyond-the-stars.editor-report.exe build/visibility-replay
# Refaire avec --order reverse puis --order shuffle-19, sorties distinctes.
```

`validation.zip` contient le contrôle négatif, la suite ciblée, les comparatifs,
les 27 résumés et les trois rapports complets du passage modifié. Les autres
traces historiques restent dans `../crowd-matrix-20261001/validation.zip`.
L'audit utilise les centres des corps déduits des pieds et de leur hauteur ;
sa correction et ses contrôles négatifs sont conservés séparément.
`physics=not_simulated` reste explicite : aucune simulation externe revendiquée.
