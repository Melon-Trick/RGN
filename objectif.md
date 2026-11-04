# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats approuvés](docs/navigation.md),
avec un petit noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).

## Tâche courante — T13 : catalogue commun de mouvements et profils

### Contexte et résultat attendu

Les [deux parcours Studio](docs/studio.md#volume-studio) consomment désormais les
mouvements déclaratifs, le builder commun et une autorité de séquence. Le
[résolveur existant](docs/kernel.md#navigation-composition) couvre les sections
navigation commun → profil → requête autorisée, avec provenance et révisions.
Les déclarations/capacités de mouvement restent assemblées séparément par le
consommateur : leur catalogue partagé, les différences entre profils et la
politique de publication/modification n'ont pas encore de contrat qualifié.

U03/U04/U19/U20 demandent que l'hôte décrive corps, mouvements et requêtes, puis
que RGN compose les services. Définir ce catalogue pour les mêmes services
Ground/Volume et leurs extensions, sans imposer les noms ni les champs de la
scène de démonstration au kernel. Permettre des données communes et des profils
particuliers sans partage d'état mutable entre agents. Le catalogue ne remplace
pas les requêtes physiques, la validation obligatoire ou le registre d'algorithmes.

Le résultat attendu est un contrat public revu avec l'utilisateur, puis une
implémentation qualifiée et consommée par les builders existants. Avant cette
revue, préparer une proposition concrète et ses exemples ; ne pas coder les
nouveaux choix publics encore indécis. Le travail global reste celui du backlog,
y compris les autres recherches, le motion, le multi-agent et les futurs bindings.

### Autorité et décisions de travail

- **D01 — Ordre et sécurité déjà approuvés.** Conserver D05 des contrats : commun
  → profil → surcharges de requête autorisées, valeurs effectives/provenance et
  révisions observables. Une requête ne confère pas une capacité absente. Ne pas
  redemander ces exigences ; distinguer leur réalisation des choix de fusion et
  de mise à jour du nouveau catalogue, qui restent à arbitrer.
- **D02 — Données et contrats existants.** Auditer MovementBuilder, MovementRegistry,
  MovementChoice, NavigationConfiguration et les consommateurs réels. Les données
  simples passent par l'interpréteur ; les extensions avancées gardent leur contrat
  de prédiction/validation. Aucun enum universel de comportements, factory nommée,
  property bag, second moteur ou option vers un service absent.
- **D03 — Revue avant nouveau contrat.** Comparer remplacement de collections,
  surcharges explicites par entrée et héritage avec sélection/exclusions. Exposer
  clairement effets sur les capacités, identités/révisions, profils partagés,
  mémoire, erreurs, durées de vie et calculs/exécutions déjà en cours. Aucune de
  ces politiques n'est approuvée par sa présence ici. Les publications ne doivent
  pas muter un modèle actif ni transformer un coût en permission physique.
- **D04 — Sources avant choix.** Relire les fondements indépendants S69 (Spring
  configuration), S70 (ROS 2 paramètres) et S18 (C++ ownership/contrats), puis S03
  pour la frontière de validité hôte. Comparer leurs apports et limites pour les
  décisions proposées ; trois pages d'un même projet ne comptent pas trois fois.
  Ajouter une source primaire pertinente si une décision dépasse ces références.
  Catalogue : [sources et limites](docs/research/refoundation_sources.md).
- **D05 — Migration et preuves bornées.** Identifier les assemblages remplacés et
  retirer leurs copies/enregistrements avec les consommateurs. Tester seulement
  le nouveau composant et ses régressions directes selon
  [les scopes](tools/test/DEVELOPMENT.md). Réutiliser les arbres/SDK ; mesurer
  avant toute promesse de gain et garder FlameGraph pour les workloads pertinents.
  Ne pas toucher au steering utilisateur, à Foxglove ou aux licences.

### Cinq catégories de validation à préciser avec le contrat

1. **Résolution** : commun/profil/requête, absence/zéro explicite, provenance,
   entrées inconnues, remplacements et exclusions définis sans fallback caché.
2. **Capacités** : même déclaration sur les services existants, corps/requêtes
   hôtes, refus physiques et surcharges incapables d'ajouter une permission.
3. **Révisions et vies** : partage immuable, édition, calcul/exécution actifs,
   invalidation et destruction dans l'ordre des propriétaires.
4. **Ressources** : quotas explicites, allocations refusées, stockage commun et
   par profil/agent, travail cumulé et absence de renouvellement implicite.
5. **Consommateurs** : builders/Studio migrés, chemins remplacés supprimés,
   package et régressions réellement touchés ; aucun algorithme absent annoncé.

### Prochaine action

Lire les API et leurs usages, puis préparer ici une proposition sourcée et
reviewable avec deux exemples C++ : données communes et profils différents,
puis modification pendant une exécution. Présenter les arbitrages publics restants
à l'utilisateur avant leur implémentation, en conservant les exigences du brainstorm.
Après qualification de cette tâche, documenter son résultat dans docs/ et remplacer
entièrement ce bloc par la suivante ; aucun journal de tâches terminées ici.
