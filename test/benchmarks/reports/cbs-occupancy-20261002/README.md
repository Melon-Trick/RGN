# PLAN-001 — alternatives tenant compte des corps de départ et d'arrivée

Les petites exclusions géométriques indépendantes pouvaient toutes ramener les
routes près des mêmes corps en attente. Le catalogue était alors incompatible,
même en proposant davantage de variantes locales. Les refus initiaux et l'oracle
indépendant sont conservés [ici](../catalog-feasibility-20261002/README.md).

Engine et Studio composent maintenant une même politique immutable de coût pour
les alternatives. Les régions autour des départs/buts viennent des positions,
rayons de réservation, décalages corporels et marges publiques du groupe.
L'intégrale de pression unitaire est partagée avec le noyau de congestion : elle
est additive lors du découpage d'un segment. Les filtres et heuristiques de
l'application sont conservés, ainsi que la route originale. **Le coût guide la
recherche ; seule l'admission CBS physique certifie la séparation.**

Le contrat et l'implémentation sont séparés sous `engine/session`. La capture
possède ses régions et identités de providers, avec budgets de préparation et
partagé. Les repères mobiles ne reçoivent pas de régions en coordonnées monde.
Les appels groupés C++/C/Java utilisent cette composition native ; aucun nouvel
enum, champ ABI ou algorithme Java n'est introduit.

## Validation Windows ARM64 Release

- **62 scènes Studio, 236 arrivées** : les 32 combinaisons libres précédentes,
  16 avec mur CPU/Vulkan, 12 variantes de corps/vitesses/largeur/ordre et deux
  catalogues Volume à douze agents. Rotation/translation et retours conservés.
- Les trois retours Volume avec mur auparavant refusés passent ; les deux anciens
  catalogues à douze agents passent à **740 659 / 184 081 expansions**, sous le
  même million autorisé. Marges, délais, capacités et plafonds non relâchés.
- Dix contrats ciblés CBS, 17 CBS/Recast, 34 coordination + Java FFM/Spotless/Javadoc,
  trois suites de formations historiques, dix tests GPU et 21 benchmarks historiques.
- Le nouveau contrat vérifie coût additif, scopes/providers, filtres de l'hôte,
  échelles 0,001/1/1 000, refus primaire/secondaire et libération des deux budgets.
- Clang-tidy propre pour le code propriétaire. Audit AST : 2 123 fichiers,
  10 739 méthodes, aucun nouveau groupe substantiel exact/normalisé. Les 213
  fichiers à parsing limité préexistants restent explicitement signalés.

![Ancien retour Volume refusé, maintenant exécuté](volume-wall.png)

Projection XY des trajectoires natives et vitesses observées ; le terrain n'est
pas dessiné sur ce graphe. Les scènes JSON du rapport sont éditables dans Studio.

## Coût et limites

Huit alternances contrôlées du croisement de référence `955284fc` : traces,
sélections et 12 633 expansions identiques. Médiane de préparation/récupération
**1 075,46 → 1 148,54 ms (+6,8 %)** ; processus complet **1 351,99 → 1 428,89 ms**.
Les gardes historiques de 10 % / 5 ms et les contrôles de référence passent.
Ce changement améliore la faisabilité mesurée ; aucun gain universel de vitesse
n'est revendiqué.

Les deux catalogues Volume à **24 agents restent au plafond de 1 000 000**,
avec 333/183 états admis. Ils sont conservés dans l'archive et dans `remaining.md`.
Neuf blocages locaux Ground, fluidité/modèles mixtes et limites GPU restent ouverts.
Cette campagne finie ne garantit pas tous les mondes ni toutes les foules ; aucun
des quatre chantiers n'est clos par ce commit.

`summary.json` contient les résultats Studio ; `evidence.zip` contient leurs
scènes, rapports, audits, validations et mesures. `manifest.json` conserve les
tailles et SHA-256. Les preuves antérieures restent inchangées.

## Prototype supplémentaire rejeté : fusion des branchements

Fixer les deux identités de route et appliquer immédiatement la contrainte
temporelle évite des états intermédiaires, tout en partitionnant les mêmes choix.
Le prototype passe les dix contrats, mais ne résout aucun des deux catalogues
à 24 agents (250/134 états, toujours un million de contrôles). À douze agents,
l'aller descend à 677 272 contrôles mais le retour monte à 234 725, contre
184 081 dans la version livrée. Cette piste seule n'est donc pas intégrée.

Les deux headers et le binaire ont été restaurés automatiquement, hashes vérifiés,
puis les dix contrats ont été rejoués avec succès. Sources expérimentaux, scènes,
résultats et traces de restauration figurent dans `rejected-fused-branches.zip` ;
son manifeste est séparé. La suite porte sur les bornes et la sélection des
conflits, sans affaiblir la garantie d'optimalité ni augmenter les quotas.
