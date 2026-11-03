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

### Prochaine action

Implémenter le contrat, les ressources de requête et A*, puis les exercer avec
deux sources de transitions natives distinctes. Comparer aux coûts attendus
sur petits graphes et varier source/révision/quotas ; aucun nom de scène dans
le code de production. Conserver l'évidence ciblée, documenter dans `docs/kernel.md`,
commiter/pousser le lot validé et remplacer cette tâche par son prochain consommateur.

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
