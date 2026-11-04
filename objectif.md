# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats approuvés](docs/navigation.md),
avec un petit noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).

## Tâche courante — T14 : Dijkstra sélectionnable, recherche statique commune

### Contexte et résultat attendu

U05/U19–U22 demandent des services natifs sélectionnables par les builders et
registries, dont Dijkstra, A*, LPA*, D* Lite et D*. A* est actuellement le seul
algorithme livré. Les [profils résolus et leur consommation Studio](docs/studio.md#movement-profiles)
sont qualifiés ; réutiliser cette composition plutôt qu'ajouter un moteur par
provider. La suite porte sur la première stratégie statique manquante. La
réparation incrémentale garde son besoin distinct de mises à jour/état conservé.

Livrer Dijkstra explicitement sélectionnable par le SearchRegistry existant,
avec SearchQuery/SearchSpace, résultats, quotas et erreurs communs. Le coût
trouvé doit être vérifié sur graphes puis par le builder existant. L'existence
d'une heuristique nulle chez un consommateur ne suffit pas à livrer ce service.
Ne pas modifier la physique, les budgets par défaut ou les scènes pour le faire
passer. Le périmètre multi-agent, les autres recherches et les bindings restent
celui du backlog ; aucun de ces services ne devient factice pour clore une case.

### Autorité et décisions de travail

- **D01 — Besoin acquis.** Dijkstra et le registre de stratégies sont explicitement
  demandés par U05. Ajouter cette stratégie dans les propriétaires existants,
  sans module Gradle, nouvelle architecture ou dépendance distante. Les noms des
  algorithmes appartiennent au catalogue de stratégies, pas à un enum universel.
- **D02 — Petit moteur partagé.** Auditer a_star.cpp, builtins.h, SearchRegistry
  et leurs vrais consommateurs. Préférer une politique interne de classement
  distance cumulée contre distance + borne, en conservant les contrôles communs
  et la vie de la source. Ne pas copier le solveur ou un graphe de providers.
  S65 décrit la relaxation par distances ; S40 distingue UCS et A* ; S75 expose
  la séparation graphe/distances/parents. S18 motive cohésion/ownership.
  Ces sources motivent notre synthèse, elles ne prescrivent pas un nom de fichier.
- **D03 — Hypothèses explicites.** Coûts finis/non négatifs, identité sémantique
  des états, source stable/versionnée et énumération complète. La distance seule
  classe Dijkstra ; une heuristique fournie ne doit pas orienter son classement.
  Auditer le contrat actuel de validation de cette métadonnée avant implémentation ;
  ne pas élargir silencieusement les sources acceptées ni ignorer leurs refus.
  Départage à coût égal, sortie complète, données manquantes, stale, annulation
  et dépassement numérique doivent garder leur signification. S65/S40/S75,
  contrôles typés S18 ; aucune garantie sur un graphe continu ou une physique
  universelle n'est déduite de l'optimalité dans le modèle discret.
- **D04 — Ressources et comparaison.** Garder WorkBudget et quotas PMR par requête,
  sans remboursement, retries ou croissance cachée. Documenter les vrais coûts
  du tas lazy, entrées périmées, hachage et callbacks ; ne pas reprendre la
  complexité d'une implémentation différente. S65/S75 pour états/frontière,
  S18 pour ressources, S40 pour modèle de recherche. Conserver des mesures
  comparables seulement si un gain est annoncé ; FlameGraph reste opté pour
  un workload utile, pas une campagne ou un objectif d'optimisation nouveau.

### Alternatives et limites sourcées

1. **Dupliquer Dijkstra** rend son code localement indépendant mais duplique
   invalidation, quotas, parents et erreurs. Le noyau statique partagé est préféré
   pour cette frontière déjà commune ; substituabilité à qualifier (S65/S40/S75/S18).
2. **Demander h=0 à chaque hôte** ne fournit pas une stratégie indépendante de sa
   borne. Classer par coût dans la stratégie donne un vrai choix public. A* reste
   utile avec une borne admissible ; Dijkstra peut explorer davantage, sans borne
   universelle de mémoire ou de temps (S65/S40/S75).
3. **Passer tout de suite à une réparation incrémentale** réclame d'autres
   observations des modifications, prédécesseurs et mémoire inter-requêtes.
   Ne pas présenter des appels advance fractionnés comme LPA*/D* Lite/D*.
   S66/S08/S67 exposent ces différences ; ces travaux ne constituent pas trois
   expériences indépendantes de performance RGN. Cette tâche ne les implémente pas.

Références et limites : [catalogue sourcé](docs/research/refoundation_sources.md).
S65, S40, S75 et S18 relus pour ce lot : quatre travaux indépendants. Aucune
source Boost n'est intégrée au produit. Le papier A* Stanford n'a pas pu être
récupéré lors de cette relecture ; il ne compte pas comme source consultée.

### Cinq catégories de validation prévues

1. **Chemins et coût** : graphe pondéré orienté, coût nul/cycles, départ-but,
   impossible, distance/parents et comparaison à un oracle indépendant ;
   ordre d'expansion indépendant de la borne pour Dijkstra.
2. **Identités et protocole** : états distincts au même endroit, départages,
   fractionnement advance, résultats/copieurs et annulation, sans faux incrémental.
3. **Ressources** : limites états/frontière/octets/travail, allocations refusées,
   nettoyage, intercalage de requêtes sans grant partagé implicitement.
4. **Validité** : source révisée/incomplète, callbacks refusés, coût négatif ou
   non fini, dépassements numériques ; noPath seulement si la source le permet.
5. **Composition** : sélection par SearchRegistry et configuration/builder existants,
   Ground/Volume directement touchés, consommateur du package installé ; aucun
   choix inconnu remplacé silencieusement par A*.

Avant code, préciser les scopes dans tools/test/DEVELOPMENT.md. Réutiliser les
cinq catégories recherche existantes et leurs versions instrumentées, package
et intégration de sélection réellement touchée. Ne pas relancer les campagnes
providers, mouvements, Studio ou rendu inchangés. Réutiliser arbres et deux SDK,
preuves bornées sans binaire/SDK supplémentaire. Ne pas modifier le steering
utilisateur, Foxglove ou les licences.

### Prochaine action

**Audit et choix précis.** a_star.cpp possède déjà relaxation, tas lazy, table
d'états, scratch, gardes et copie de résultat ; aucune dépendance publique à son
nom de fichier. Le renommer best_first.cpp et garder une seule classe privée
avec une politique fermée de classement (distance / estimation totale), fixée
par les deux factories du registre. Pas d'interface auxiliaire par helper.
SearchSpace conserve les gardes numériques (heuristique finie/non négative,
zéro au but) et tous les refus ; seule l'admissibilité est une condition de la
stratégie A*, pas de Dijkstra. Le score Dijkstra ne calcule pas g+h, évitant un
dépassement sans rapport avec sa distance. S65/S40/S75, cohésion S18 ; le code
actuel rend ce choix local plutôt qu'une refonte du graphe.

Réutiliser les cinq catégories du même pilote pour les deux stratégies, avec
oracle Bellman-Ford indépendant, traces d'expansion et borne variée, injections
des allocations et de chaque préfixe de travail. Ajouter le choix Dijkstra aux
parcours natifs Ground/Volume et au package, sans changer leurs capacités.
Scopes : dix tests recherche, sélection/parcours du builder et package (treize)
par OS ; mêmes dix catégories recherche et deux builder instrumentées Linux.
Compilation Studio seulement, pas de campagne de ses parcours/rendu inchangés.
SDK et arbres réutilisés. Aucun gain de performance revendiqué par ce partage.

Auditer le petit moteur statique actuel, ses validations/coûts réels et les tests
réutilisables ; inscrire les choix précis de factorisation et scopes, puis
implémenter Dijkstra dans ce mécanisme partagé. Pas d'autre famille en parallèle.
À qualification complète, conserver résultats/contexte dans docs/kernel.md,
commit et push, puis remplacer entièrement ce bloc par la tâche suivante.
