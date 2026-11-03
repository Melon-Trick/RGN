# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats approuvés](docs/navigation.md),
avec un petit noyau unifié, des sous-projets Gradle et une première tranche
verticale qualifiée. [Backlog global](remaining.md).

## Tâche courante — T07 : ressources et recherche A* communes

### Contexte et périmètre

La [géométrie double commune](docs/kernel.md) est réalisée et qualifiée comme
ensemble de valeurs, pas comme moteur de collision. L'accord T05 autorise A*
partagé entre Ground et Volume. Le prochain composant doit effectivement
chercher sur des transitions substituables, sous quotas, sans introduire deux
moteurs ou remettre un ancien framework en place.

### Décisions de réalisation

- **D01 — Recherche sur états, pas sur coordonnées.** Un contrat de source
  décrit identité/révision du problème, état-but, heuristique et transitions
  (état d'arrivée, action, coût, priorité). Les clés identifient les états
  sémantiques du domaine, jamais seulement leur position ; leur propriétaire
  garantit leur validité pendant la révision. Les sources de test seront
  substituées sans changer A*. Fondements : S02/S03/S40 ; opérations S39.
- **D02 — Un moteur derrière son contrat.** Implémentation A* séparée du contrat
  de requête et de la sélection par registre. Les consommateurs ne branchent
  pas par domaine ou algorithme. Coûts finis/non négatifs ; heuristique déclarée
  admissible, borne nulle explicitement possible. États rouverts si nécessaire,
  entrées de file périmées reconnues. Aucun optimal physique universel annoncé.
  Sources : S07/S36/S40 ; droits et provenance avant toute reprise de code.
- **D03 — Quotas réels et explicites.** Limites publiques obligatoires à cette
  étape, sans défaut numérique copié. Borner états, file, mémoire allouée et
  travail cumulé. Compter appels de source/transitions et travail interne déclaré,
  pas seulement expansions. Réutiliser les mécanismes standard ; pas d'allocateur
  général maison. Les surcoûts du système et allocations hôtes non déclarées ne
  deviennent pas magiquement mesurables : documenter le périmètre exact.
  Libérer de la mémoire ne rembourse pas de travail. S18/S07/S06.
- **D04 — Cycle et échecs.** Fractionner une recherche statique avec un nombre
  explicite d'expansions par appel, en conservant la même enveloppe de travail.
  Cela n'est pas une réparation incrémentale D* Lite. Aucun callback imbriqué
  inattendu ni thread caché ; un callback doit coopérer aux limites.
  Révision changée, données absentes, annulation, exception hôte ou quota atteint
  sont des résultats explicites. Pas de relance silencieuse. S18/S12/S03.
- **D05 — Résultat borné.** Le chemin de recherche expose états/actions et
  provenance, sans géométrie copiée par agent. Prévoir copie vers un stockage
  possédé par le consommateur, valide après destruction de la requête. Ce chemin
  n'est pas encore la route physique matérialisée par navigation/movement.
  Ne jamais annoncer complet un buffer tronqué. La source reste propriétaire
  de la signification des identités référencées. S18/S07/S03.

Les sources et leurs limites figurent dans [le catalogue](docs/research/refoundation_sources.md).
L'unité demandée ne signifie pas un état géant ou une physique unique imposée
aux deux domaines. Leurs builders et mouvements arrivent après ce composant.

### Précisions du composant réalisé

Le budget est emprunté à l'appelant : recherche, callbacks et copie de sortie
partagent le même grant, sans nouvelle enveloppe implicite. Les conteneurs PMR
passent par un adaptateur de ressource standard (S45), sans allocateur général
maison. La limite couvre leurs octets demandés vivants et le scratch prêté aux
callbacks ; contrôle fixe, catalogue, géométrie/source et métadonnées système
sont explicitement hors de cette limite. Leurs propriétaires gardent leurs quotas.
Sources d'ensemble : S18/S07/S06 ; S45 précise le mécanisme standard.

La priorité départage les entrées de frontière à f égal ; elle ne garantit pas
un optimum global de priorité. Les arrivées à coût égal au même état gardent
leur premier parent. Une préférence obligatoire appartient au modèle de coût
ou à l'état. La borne heuristique reste une obligation du provider, impossible
à prouver généralement par le seul registre (S07/S36/S40).

L'énumération est collectée avant évaluation des successeurs pour éviter les
callbacks de source imbriquées. Ce scratch est borné par mémoire/travail, sans
cap caché. La copie du chemin réserve tous ses crédits avant écriture ; un
résultat de recherche trouvé n'est pas encore une publication physique.
Sources : S18/S03/S07. Aucun nouveau défaut de navigation ou retry automatique.

### Prochaine action

Le composant est réalisé : cinq catégories A* et le package passent sous Windows
et Linux, ainsi que les consommateurs installés. Deux sources substituées,
32 graphes comparés à Bellman-Ford et ordre inversé ; mémoire/credits mesurés.
[Preuves et limites](docs/kernel.md#recherche-et-ressources-communes-t07).
Commiter/pousser le lot qualifié puis remplacer cette tâche par son premier
consommateur Ground, sans confondre ces graphes avec les parcours physiques.

### Cinq catégories ciblées

1. Chemins/coûts : sources substituées, cycles, coûts nuls, meilleur parent,
   réouverture, état-but initial et véritable absence de chemin.
2. Identités/action : même position avec états différents, provenance, priorités
   de départage, chemin complet et stockage de sortie insuffisant.
3. Ressources : limites zéro/bord/excédées, mémoire et file, travail cumulé
   entre appels, refus de génération incomplet, absence de remboursement.
4. Invalidation : révision modifiée avant/pendant une requête, besoin de données,
   exception, non-finis/coûts négatifs et annulation, sans publication trompeuse.
5. Propriété/intégration : cycle de vie des sources/queries/résultats, allocations
   comptées, consommateurs CMake directs ; Windows/Linux sur les caches existants.

Ne pas qualifier par ces graphes les scénarios physiques Studio, Ground/SVO,
le multi-agent ou la très longue distance. Mesurer avant toute revendication
de performance ; commenter les optimisations et leurs coûts exclus à l'implémentation.
