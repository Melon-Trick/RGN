# Objectif RGN

Conduire la refonte définie dans le [cahier des charges](cahier_des_charges.md),
selon [l'organisation approuvée](docs/architecture.md), avec un petit noyau,
des sous-projets Gradle et une première tranche verticale qualifiée.

## Tâche courante — T05 : définir les contrats de la première tranche navigable

### Contexte et périmètre

Le [build](docs/build.md) et le [shell Studio](docs/studio.md) sont réalisés
dans leurs périmètres documentés. Le kernel ne possède encore aucun graphe,
mouvement ou solveur ; Studio n'affiche pas de scène 3D. L'organisation approuvée
ne suffit pas à choisir les contrats publics. Définir une petite tranche concrète
avec l'utilisateur avant d'implémenter les propriétaires métier ou bindings.

### Contraintes et décisions autorisées

- Kernel générique ; Minecraft est un premier hôte, pas son modèle interne
  imposé. Mouvements fournis par l'hôte, avec validation géométrique/physique
  explicitée. L'hôte garde l'exécution physique.
- Séparer description, prédiction/validation, choix d'un parcours et application
  observée. Une suite d'endpoints ne garantit pas la validité entre ceux-ci.
  Fondements : S01/S02/S03.
- Registres par famille et configuration commune/profil/requête demandés ;
  ownership, précision, révisions et quotas à proposer sans restaurer l'ancienne
  ABI ni imposer l'ancien framework.
- Studio consomme ces contrats, sans solveur alternatif. Garder son propriétaire
  de fenêtre et sa frontière de vue. Fondements : S18/S21/S03.
- Démonstration complète et mesurée avant multiplication des modes. Multi-agent
  et très longue distance restent des exigences globales, sans imposer leur
  réalisation complète à ce premier incrément.

### Choix à proposer, pas encore implémentés

1. Géométrie/révisions : comparer snapshot immuable borné et vue empruntée à
   l'hôte, sans copie complète obligatoire par requête. Sources S03/S12/S18.
2. Mouvement extensible : état requis, possibilités, coût/durée, validation du
   trajet continu, refus typés et travail limité. Examiner S01/S02/S03 ; ne pas
   confondre liens statiques et simulateur universel.
3. Résultats inspectables : parcours, refus, métriques et provenance sans format
   disque imposé au runtime. Précision longue distance à discuter. S03/S07/S18.
4. Premier scénario : mouvements, édition géométrique, changement du monde,
   ressources et réponse aux limites. Ne pas inventer d'objectifs approuvés.

Les sources sont dans [le catalogue](docs/research/refoundation_sources.md).
Relire les travaux pertinents et alternatives avant de figer une proposition.
Expliquer chaque nouveau choix ici et obtenir la revue demandée.

### Prochaine action

Préparer une proposition courte Studio → kernel → résultat → inspection,
avec les données possédées/empruntées à chaque frontière. Examiner les matériaux
de rendu/édition pour reprendre les calculs utiles et retirer les chemins
remplacés, sans reconnecter les anciens runners. Faire revoir les contrats,
puis implémenter la tranche approuvée.

### Critères de fin de conception

1. Contrats et responsabilités compris et revus avec l'utilisateur.
2. Parcours concret, hypothèses physiques et refus définis.
3. Ownership, révisions, unités, quotas et callbacks explicités.
4. Trois à cinq catégories de validation ciblée et mesures choisies.
5. Aucun nouveau framework, binding ou algorithme créé avant cet arbitrage.

Documenter la décision retenue dans `docs/`, puis remplacer cette tâche par
sa réalisation. Le backlog global reste dans [remaining.md](remaining.md).
