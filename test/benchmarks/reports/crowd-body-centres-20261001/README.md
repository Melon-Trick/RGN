# PLAN-001 — audit des centres physiques

Les traces Studio stockent les pieds. L'oracle de distances balayées utilisait
ces positions comme centres des sphères. La correction ajoute la demi-hauteur
individuelle avant de calculer le minimum continu entre deux observations.
Elle corrige à la fois des faux chevauchements et des chevauchements masqués
lorsque les tailles diffèrent. Aucun seuil de sécurité n'est modifié.

Le test négatif échoue sur l'oracle précédent ; les cinq méthodes de contrat
passent après correction. Elles couvrent les deux erreurs avec des hauteurs
différentes, les collisions entre frames, les positions initiales, les données
absentes/non finies et la stabilité des neuf scènes.

Le réaudit des **27 rapports historiques conserve 27 audits de sécurité positifs**,
mais toujours seulement **15 succès de navigation**. Les anciens rapports ne sont
pas réécrits. `validation.zip` contient les contrôles avant/après et le réaudit.

```sh
python tools/editor/tests/crowd_matrix_contracts.py
```

Cet oracle reste limité aux capsules sphériques (hauteur = diamètre), et refuse
explicitement d'attester d'autres formes. Il ne remplace pas une simulation physique.
