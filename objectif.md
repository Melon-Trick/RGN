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

### P01 — Recherche de créneaux sérialisés dans le registre existant

Le goulet D63 fournit, pour chaque corps, des étapes physiques
ordonnées et un maintien préparé par créneau. La première recherche
représente l'avancement de chaque corps et l'indice temporel. Un arc
avance un corps ou demande le maintien de tous. Le fournisseur hôte
vérifie le mouvement et tous les maintiens dans le créneau complet,
avec les engagements, branches de repli et acteurs externes applicables.
Il ne publie aucun effet. Les phases retenues repassent par l'admission
réelle, avec observation, permis et reçus frais.

La recherche utilise A* ou Dijkstra via `SearchSpace`, des états encodés
en base mixte et la mémoire commune du solveur. Le nombre d'étapes
restantes donne une borne admissible de créneaux. L'ordre d'émission
suit celui des corps puis l'attente. `noPath` concerne ce modèle sous
l'horizon déclaré. Les données manquantes, les révisions et les limites
de travail, d'états et de mémoire conservent leurs statuts. L'horloge et
les identifiants non représentables sont refusés. Le coût est le nombre
de créneaux. Le choix des programmes et leur coût physique restent à l'hôte.

Les intervalles sûrs réduiraient les états temporels si l'attente était
prouvée sur des intervalles continus. Ici chaque maintien demande une
preuve physique. Un ordonnancement de dépendances convient mieux quand
l'ordre des événements est déjà connu. Enumérer toutes les combinaisons
de mouvements simultanés augmenterait le branchement. Le choix sérialisé
isole le goulet et garde l'admission simultanée existante disponible.
Les résultats ne couvrent que les étapes, attentes et créneaux déclarés.
[Silver](https://ojs.aaai.org/index.php/AIIDE/article/view/18726),
[Phillips et Likhachev](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf),
[Hönig et al.](https://ojs.aaai.org/index.php/ICAPS/article/view/13796).

### Validation de P01

[D97](docs/kernel.md#coordination-slot-search) sélectionne et exécute
cinq créneaux au sol et en volume pour les deux rôles de refuge.
Le goulet fermé et l'acteur externe borné refusent l'échange. L'oracle
de trois corps choisit le créneau d'attente déclaré, distingue le
plafond et la couverture, et invalide un chemin avant sa copie.
Les 16 tests ciblés et les SDK passent sur Windows et Linux. Les
quatre nouvelles catégories passent sous ASan/UBSan.

### Prochaine action

Raccorder la lecture d'un créneau copié aux observations et à l'horloge
de publication. Qualifier une révision après copie, le refus avant
effet et la réconciliation d'un reçu inconnu sans avancer le calendrier
tant que les propriétaires physiques n'ont pas confirmé la frontière.
