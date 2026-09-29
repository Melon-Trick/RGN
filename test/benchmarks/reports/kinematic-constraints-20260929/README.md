# Fondation de contraintes cinématiques — PLAN-001 / ARCH-001

Primitives privées communes : boules de vitesse/accélération/jerk, demi-espaces,
certification numérique stricte et recherche bornée de candidats float.
Les stratégies Dykstra et projections par paires satisfont le même contrat de
fonction et utilisent le catalogue statique vérifié ; validation, budgets et
refus d'identités inconnues restent dans l'orchestrateur partagé.

`velocity-envelope` passe : les deux stratégies certifient les mêmes contraintes,
conservent une préférence admissible et refusent un budget nul. Quatre observations
réelles Recast/Slalom/reprise sont rejouées avec mesures indépendantes de vitesse,
accélération et jerk, sans tolérance ajoutée. Le voisinage métrique de réparation
ne dépasse pas 729 candidats et rejette ses entrées invalides.

Le checkpoint Windows ARM64 Release passe **2/2**, avec le consommateur physique
d'avoidance en cours d'intégration. Les logs/JUnit sont joints. Les sept tests
Studio/controller voisins ont passé le checkpoint précédent ; ils ne constituent
pas une certification de tous les comportements ou corps.

Ce commit livre les primitives et leur contrat autonome. Le raccordement des
consommateurs, les modes publics C/Java et les refus Studio encore ouverts sont
suivis séparément. Aucun gain de performance n'est revendiqué.
