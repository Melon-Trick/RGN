# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T20a : choisir les créneaux de coordination à la demande

### Contexte et exigences

U02, U07 et U19 demandent une coordination sobre et composée à partir
des trajectoires réalisables de chaque corps. Les lots D59–D65
préparent les phases, contrôlent leur séparation continue, lient
les permis aux reçus et préservent une autorité par corps. Le
[goulet D63](docs/kernel.md#coordination-corridor) exécute un échange
avec un refuge quand les créneaux sont prescrits. Il manque un choix
borné de ces créneaux, avec une réponse explicite quand aucune
combinaison du modèle déclaré ne peut être admise.

### Travail et critères de fin

1. Auditer les préparations du goulet, les branches de freinage et
   l'admission des groupes. Distinguer phases exécutables, fenêtres
   de départ possibles, obligations des acteurs externes et
   permis de publication. Fixer le rôle de l'hôte et le propriétaire
   de la sélection sans ajouter un deuxième moteur physique.
2. Choisir et implémenter une sélection déterministe sous horizon,
   crédits et mémoire explicites. Vérifier chaque phase et attente
   contre le corps, les mouvements déjà engagés et les bornes des
   acteurs non coopératifs. Distinguer l'épuisement des créneaux
   déclarés, une couverture incomplète et un plafond atteint.
3. Rejouer le goulet avec refuge et au moins un ordre ou horaire
   alternatif. Couvrir le passage impossible, l'acteur externe,
   la révision avant publication et la réconciliation d'un reçu.
   L'admission garde ses propriétaires et son protocole existants.
4. Qualifier trois à cinq catégories ciblées sous Windows, Linux et
   ASan/UBSan. Mesurer travail, mémoire et résultat sur des tailles
   de groupe et des horizons explicites. Ne pas assimiler ce modèle
   borné à une preuve générale d'arrivée multi-agent.

### Sources à confronter

- Cooperative A* et WHCA* séparent les recherches et bornent la
  portée temporelle. La priorité et la discrétisation affectent les
  solutions. [Silver](https://ojs.aaai.org/index.php/AIIDE/article/view/18726).
- SIPP regroupe les temps par intervalles sûrs. Ses garanties
  dépendent du modèle de mouvement et de l'attente autorisée.
  [Phillips et Likhachev](https://publications.ri.cmu.edu/sipp-safe-interval-path-planning-for-dynamic-environments).
- MAPF-POST sépare l'ordre des événements du calendrier réalisable
  sous limites cinématiques. Ses hypothèses sur le plan d'entrée
  et le suivi sont à confronter aux observations et permis de RGN.
  [Hönig et al.](https://ojs.aaai.org/index.php/ICAPS/article/view/13796).

### Prochaine action

Relire le goulet D63 et ses contrôles D62/D64. Recenser les attentes
déjà physiquement déclarées et comparer une sélection par créneaux
explicites, des intervalles sûrs et un ordonnancement de dépendances
avant de fixer le contrat de la première tranche.
