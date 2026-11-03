# Limites actives de la refonte

Le [cahier des charges](cahier_des_charges.md) remplace le backlog antérieur.
Supprimer un produit ne corrige pas ses bugs ; les anciennes investigations
restent dans Git. Aucun nouveau kernel, SDK, binding ou Studio raccordé n’est livré.

## ARCH-001

Architecture et règles à définir avec l’utilisateur. Support, transports,
générateurs, concurrence et organisation de build restent ouverts. Aucun des
anciens propriétaires ou des cinq contrats n’est reconduit automatiquement.
Les sources Studio conservées dépendent de types retirés : ce sont des matériaux
de reprise, pas des dépendances possibles du nouveau kernel.

## PLAN-001

Les plafonds mémoire/CPU, la très longue distance, l’échelle multi-agent, la qualité
du mouvement et la tranche initiale ne sont pas quantifiés. Les propositions
sourcées ne constituent pas des critères déjà validés. Le document steering
contient un catalogue d’intentions à classer, pas 126 modes implémentés.
Prochaine étape : questions d’architecture et arbitrages avec l’utilisateur,
avant de coder un nouveau framework ou de reprendre les anciens correctifs.
