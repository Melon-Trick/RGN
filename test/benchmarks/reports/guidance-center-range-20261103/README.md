# Portée du centre physique : norme et carré

3 novembre 2026, ARCH-001/KIN-001/REG-002. Le test de guidage stationnaire
confondait le débordement d'un carré binary32 avec celui de la norme. Une seule
composante à `FLT_MAX` conserve une norme représentable ; `Vec3::length()` possède
déjà le calcul élargi pour ce cas. Le SDK actuel accepte ce centre, conformément
à ce contrat. Le refus hérité du test était donc erroné.

Le test conserve ce même input comme contrôle positif, puis vérifie le refus
d'une norme réellement hors portée avec deux composantes à `FLT_MAX`. Aucune
condition de production, tolérance, budget, borne ou ABI n'est modifiée.

Trente variations permanentes couvrent cinq catégories, chacune permutée sur
trois axes et les deux signes :

- une grande composante, norme représentable malgré le carré hors portée ;
- deux demi-grandes composantes, norme encore représentable ;
- deux grandes composantes, norme hors portée ;
- trois grandes composantes, norme hors portée ;
- coordonnées individuelles finies mais addition ancre/offset hors portée.

Le provider permissif est une fixture du contrat géométrique ; il ne prouve pas
l'exécution physique d'une route extrême dans un monde réel. Les cas admis gardent
deux endpoints exacts, un seul contrôle terrain et zéro allocation de graphe sous
budget nul. Les refus gardent la sortie sentinelle, sans callback terrain,
publication ou travail de paires. Les anciens contrôles utiles restent présents.

Un seul CTest `stationary-ground-guidance` passe par OS, via `development.py`
et une sélection privée ciblée. Les JUnit contiennent bien
`physical-center range variants=30`. Les deux fonctions modifiées passent les
revues stricte et cognitive au seuil25 inchangé ; aucune qualification des autres
fonctions par cette revue filtrée. La base de parsing Clang conserve le contexte
MinGW, sans changer les flags des vrais builds.

Le rouge d'origine est conservé. Les huit objets SDK dépendants du contrat
d'arrondi sont reconstruits et identiques sur chaque OS lors de la clarification
parallèle : ce refus hérité ne vient pas d'un changement de la formule numérique.
Le nouvel objet de test contient volontairement les assertions supplémentaires.

`python verify.py --current` vérifie l'archive, le seul CTest par OS, les trente
variations enregistrées et les revues ciblées. La preuve de source avant/après
reste retenue. Le scratch commun est retiré après clôture du diagnostic qui le
possède ; aucun SDK copié ni ticket global clos. Compteur128/222 inchangé.
