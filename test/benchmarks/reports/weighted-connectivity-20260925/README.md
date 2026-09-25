# Coûts complets de connectivité — 25 septembre 2026

ABI 1.102, 493 fonctions C et 46 configurations : le mode explicite consomme le
coût total fourni par un adaptateur, sans ajouter une deuxième distance géométrique.
Le comportement historique reste le défaut ; CBS conserve ses durées physiques.

- 8/8 contrats natifs passent en 3,79 s : LPA*/D* Lite, mutations, flow fields,
  topologie, transport C et CBS ; corpus externes dungeon/undulating dans les deux
  directions, avec coûts géométriques puis explicites. Les comparaisons emploient
  le Dijkstra complet comme oracle. Les arêtes gratuites ne créent pas de cycle.
- Régression ciblée : un détour de coût 2 doit battre l'arête directe de coût 10,
  même s'il est géométriquement cent fois plus long. L'ancien mode choisit
  volontairement le chemin géométrique court. Les refus ne remplacent pas le graphe.
- Java FFM, cinq contrats ABI/configuration/parité, Spotless, Javadoc et publication
  locale passent ; boucle complète bindings : 30,11 s. Aucune fonction C ajoutée.
- clang-tidy passe après annotation du seul cast volontairement invalide dans le
  test de rejet d'enum ; résultat initial conservé. Une erreur d'initialisation du
  nouveau test C a été corrigée avant son exécution, sans tester de binaire ancien.
- Le benchmark registry-pipeline passe contre la référence 209a4af3, avec contrôle
  référence et seuils du framework inchangés. Ce n'est pas une campagne globale.

La figure est issue du CSV natif D* Lite à coûts explicites sur undulating ;
proportions réelles, graphe de triangles. Elle ne certifie pas un trajet physique
corporel. Les adaptateurs fins Engine/Studio, formations/CBS physiques et GPU
restent à implémenter ; PLAN-001 reste ouvert.

![Champ natif à coûts explicites](weighted-flow.png)
