# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T19d : choix des ports et raffinement à la demande

### Contexte et exigences

U08 demande des destinations lointaines avec des données détaillées
bornées par agent. Le [relais T19c](docs/kernel.md#native-moving-regional-handoff)
libère les anciennes régions après un raccord observé, au repos ou en
mouvement. La suite de ports vient encore de l'hôte. Le noyau doit pouvoir
choisir un itinéraire abstrait et raffiner ses étapes avec les mêmes
fournisseurs Ground et Volume, sous les contrats de mouvement U19–U21.

### Travail et critères de fin

1. Auditer `SearchSpace`, les chemins du registre statique et
   `RegionalMovementWindow`. Définir comment l'hôte fournit une topologie
   légère, dirigée et versionnée, avec identités stables, ancres complètes,
   coût abstrait et disponibilité explicite. Deux ports d'une même région
   peuvent mener à des mouvements et à des issues différents.
2. Chercher une suite de ports sous crédits et plafonds explicites.
   Distinguer coût abstrait et coût de la trajectoire validée. Séparer
   couverture partielle, clôture, limite de recherche et résultat périmé.
   Une destination située dans la région finale doit faire l'objet d'un
   raffinement jusqu'à son ancre, y compris quand le trajet est entièrement
   dans la région de départ.
3. Raffiner par le builder physique existant et transmettre au plus une
   fenêtre suivante au propriétaire actif. En cas de fermeture d'un port
   ou de révision, vérifier une alternative disponible ou rendre un motif
   explicite et respecter le repli déjà admis. Une préparation refusée
   faute de crédits ou de données ne démontre pas qu'un passage est fermé.
4. Qualifier trois à cinq catégories ciblées sous Windows, Linux et
   ASan/UBSan. Couvrir deux ports alternatifs, détour et arrivée observée,
   fermeture ou révision, et mesurer séparément la mémoire des résumés
   et celle des détails lorsque la distance augmente.

### Sources à confronter

- Les transitions entre clusters permettent de choisir des sous-problèmes
  puis de détailler leurs mouvements à la demande. La qualité dépend du
  choix et de la représentation des entrées. Les résultats de HPA* sur
  grilles ne prouvent pas un coût global physique pour RGN.
  [Botea, Müller et Schaeffer, HPA*](https://www.researchgate.net/profile/Adi-Botea/publication/228785110_Near_optimal_hierarchical_path-finding_HPA/links/09e41508fc2fed9a72000000/Near_optimal_hierarchical_path-finding_HPA.pdf).
- Les liens intertuiles et les références locales sont un précédent pour
  séparer les identités des régions et des passages. Le versionnement et
  la cohérence des états physiques restent propres au contrat RGN.
  [Detour, DetourNavMesh.h](https://recastnav.com/DetourNavMesh_8h_source.html).
- L'évaluation différée sépare la recherche des contrôles d'arêtes coûteux.
  Les garanties de coût de LazySP supposent une sémantique précise des
  estimations et des arêtes évaluées. Les résumés hôtes ne fournissent pas
  cette garantie par défaut.
  [Dellin et Srinivasa, LazySP](https://personalrobotics.cs.washington.edu/publications/dellin2016lazysp.pdf).
- La réparation sur graphe dynamique réutilise l'information quand les
  modifications sont explicites. Elle motive l'audit du registre
  incrémental existant. Son coût et sa pertinence face à un petit graphe
  régional doivent être mesurés.
  [Likhachev et al., AD*](https://www.cs.cmu.edu/~ggordon/likhachev-etal.anytime-dstar.pdf).

### Prochaine action

Inventorier ce que le chemin statique retient déjà et les garanties de
résolution d'un arc sous une révision. Comparer la réutilisation directe du
registre avec un adaptateur limité aux ports et le chargement préalable
de la géométrie. Trancher la représentation du dernier raffinement local
et la classification des refus avant l'implémentation.
