# Travail restant — refonte depuis zéro

État du 3 novembre 2026. Référence : [cahier des charges](cahier_des_charges.md).
Les anciens compteurs 128/222 et 95 actions ne décrivent plus le périmètre.
Aucune ancienne anomalie n’est déclarée résolue par cette remise à zéro.

- [x] Retirer l’ancien moteur, les bindings et les automatismes obsolètes ;
  vérifier la préservation du steering utilisateur, des fixtures et du profilage.
  [Preuve ciblée](test/benchmarks/reports/refoundation-20261103/README.md) :
  cinq contrôles Windows/Linux, six tests bootstrap Linux et rendu SVG FlameGraph.
- [ ] Définir ensemble les règles et l’architecture minimales : responsabilités,
  ownership, support et extensions ; trois sources pertinentes par choix.
  Organisation des produits et propriétaires C++ [approuvée](docs/architecture.md) ;
  build en cours, contrats d’exécution et d’extensions encore à qualifier.
- [ ] Choisir ensemble le contrat et la génération des bindings, leurs coûts,
  durées de vie, callbacks et garanties de parité.
- [ ] Arbitrer configuration commune/profils/requêtes et mouvements hôtes.
- [ ] Classer les 126 entrées steering et définir les compositions compatibles.
- [ ] Fixer les objectifs mesurables : mémoire, CPU, échelle multi-agent,
  très longue distance, précision et domaine de la première tranche.
- [ ] Implémenter seulement ensuite la tranche verticale choisie ensemble,
  avec trois à cinq catégories ciblées et mesures CPU/mémoire pertinentes.
- [ ] Reprendre les bases du Studio de test existant sur ce nouveau socle,
  qualifier ses nouveaux parcours puis l’intégration Minecraft.

Les actions de conception sont des portes de décision, pas huit fonctionnalités
équivalentes. Aucun pourcentage de maturité n’est déduit de cette liste.
Ce fichier porte le backlog global. [objectif.md](objectif.md) décrit uniquement
la tâche en cours ; les [réalisations](docs/developpement.md) sont documentées
dans `docs/`. Les anciennes pages de tickets, dettes, stratégie et passation
ne sont pas recréées.
