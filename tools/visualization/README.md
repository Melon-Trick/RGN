# Visualisation des données conservées

Outils hors runtime : `render_ground_evidence.py` lit une capture géométrique,
`render_stall_observation.py` montre des observations de refus et
`render_metric_table.py` présente un CSV mesuré. Dépendances dans `requirements.txt`.
Utiliser leur `--help` ; les entrées et sorties sont explicites.

Les renderers propres aux anciennes variantes CBS/coordination ont été retirés.
Les sources d’un rendu restent la preuve, pas l’image seule. Ces outils ne
simulent pas la navigation du futur produit et ne la qualifient pas.
Voir [le cahier des charges](../../cahier_des_charges.md).
