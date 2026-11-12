# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif demeure actif jusqu'à sa réalisation complète ; terminer une unité
ne ferme aucune obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P43e — Import de géométries hôtes

#### Contexte et résultat requis

U09/U19/U25 : précision, ressources légères communes et bindings fidèles au C++.
Les [ressources natives](docs/build.md#geometry-resource-transport), leurs
[façades Java](docs/build.md#java-geometry-resources) et le [partage simple/mixte](docs/build.md#shared-composition-geometry)
sont qualifiés dans leurs scopes. Les décisions/limites sont archivées dans
[architecture](docs/architecture.md#shared-composition-geometry) et
[kernel](docs/kernel.md#shared-composition-geometry). ABI actuelle **14**.
Le backlog reste **17/22** ; l'[audit de parité](docs/kernel.md#geometry-source-parity)
garde ouverts l'import GroundMesh/Volume et d'autres opérations unitaires.
Ne pas fermer U25 ou l'objectif sur une sous-tranche.

Résultat requis : rendre utilisables les géométries fournies par l'hôte à travers
les contrats natifs, leur transport C et les façades Java, puis les mêmes
contextes simples/mixtes. Ne pas imposer une reconstruction Recast/SparseVolume
à une représentation hôte déjà disponible. Conserver données double locales,
révisions, erreurs, quotas et validation physique. Une entrée DTO ou un handle
sans consommation ne prouve pas cette parité. Aucune implémentation de navigation
copiée en Java ou contournement du builder/capture/executor existants.

#### Faits et audit à poursuivre avant choix d'API

- GroundMesh est une interface native immuable : spans vertices/polygons/corners,
  frame/settings effectifs et SourceRevision. Les corners portent vertex et voisin
  optionnel ; polygons portent span de corners et centre. L'adjacency ne certifie
  jamais le mouvement continu d'un corps. L'import doit préserver cela, borner les
  indices/comptes et lire les invariants des consommateurs avant de valider un format.
- Volume est substituable : revision/bounds/origin/settings/fullyKnown/statistics,
  locate/cell/visit/classify avec WorkContext et scratch explicite. fullyKnown ne
  veut pas dire Free ; un visitor interrompu n'est pas READY. Une révision différente
  n'autorise pas une réutilisation ordinale. Lire les contrats et consommateurs
  entièrement : ne pas réduire le Volume externe à un Classifier reconstruit.
- Les handles C actuels partagent std::shared_ptr<const ...> ; contexts/agents
  capturent ces valeurs. Les backends intégrés ne retiennent aucun callback de build.
  Des callbacks externes persistants demandent une vraie propriété/lease ; fermer
  une arena encore appelée par le natif est interdit. Lire les mécanismes existants
  (HostMovementModel, registries/borrow/retirement) plutôt qu'ajouter un owner parallèle.
- Le noyau C++ reste la source du produit : importer des données Ground par un
  service natif commun si une représentation possédée manque ; le transport ne doit
  pas devenir le seul propriétaire d'une validation ou d'une opération géométrique.
  Distinguer contrôle structurel de topologie, validation physique hôte et garanties
  de mémoire/concurrence. Ni certifier un corps depuis son ID ni inventer la physique.

#### Décisions à documenter puis implémenter

1. Inventorier contrats, invariants et usages ; choisir une copie possédée bornée
   ou un contrat hôte réellement partagé pour la topologie. Comparer les coûts,
   précision, validation et lifetime ; pas de liste/arbre complet recopié par agent.
2. Définir l'adaptation du Volume externe avec toutes ses opérations pertinentes,
   statut/presence/révision/work/scratch/interruption. Examiner propriétaire de
   callbacks, fermeture refusée ou lease réelle, retirement et causes isolées.
   Aucun stub, pointeur non possédé ou champ ignoré pour annoncer la substitution.
3. Conserver les owners/capture et surfaces publiques de rôle ; chaque différence
   de garantie doit être explicite et justifiée, pas un relâchement silencieux.
   Séparer payload natif, stockage externe, contrôle, wire VM/hôte et RSS.
   Ne pas transformer les compteurs déclarés par l'hôte en mémoire native mesurée.
4. Fixer DTO/ABI/probes/consommateurs ensemble si nécessaire. FFM actuel : 62487
   octets d'arguments par OS sous 65536 ; cap inchangé, pas d'APIs retirées pour faire
   rentrer une extension. Réutiliser codecs et opérations existants.
5. Reconsulter au moins trois sources primaires indépendantes pertinentes avant
   implémentation, puis consigner ici raisonnement, alternatives et limites.
   Points de départ : [Core Guidelines F.27](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rf-shared_ptr),
   [Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html),
   [Recast rcPolyMesh](https://recastnav.com/structrcPolyMesh.html).
   Ajouter les sources propres aux choix nouveaux. Continuer sans revue d'architecture
   supplémentaire ; demander seulement une intention produit réellement manquante.

#### Validation, stockage et prochaine action

Avant tests, scope exact dans tools/test/DEVELOPMENT.md, trois à cinq catégories
significatives : données/précision et invariants, refus/quotas, ownership/retirement,
queries/interruptions/révisions, consommation physique simple et mixte. Exercices
hôtes avec mêmes données et sorties du vrai noyau, plusieurs corps, profils,
registres, plans/sessions et reçus après capture. Un test de codec seul ne prouve
ni une implémentation alternative ni la sécurité physique. Régresser seulement
les composants modifiés. Probes ABI/FFM si modifiés ; formatter/nommage C++ ciblé
avec non parsés explicites et Java formaté/imports propres.

Arbres/objets/bibliothèques/outils existants, cibles explicites, pas de campagne
Kernel/Studio/Paper ou nouveau SDK/arbre/archive brute. Relinker seulement les
exécutables nécessaires (quatre C géométrie/contextes inactifs ont été retirés,
leurs objets restent disponibles). Nettoyer les sorties inactives. Préserver
steering.txt, foxglove, sources, références, licences et FlameGraph.

Prochaine action : lire les invariants et propriétaires existants, fixer le
contrat d'import sourcé ici, implémenter depuis le noyau commun et raccorder les
façades/consommateurs réels. Archiver chaque unité achevée et son contexte dans
docs/, commit/push, remplacer tout ce bloc par la suite. La parité globale reste
à auditer après les imports ; ne pas supprimer ses autres obligations.
