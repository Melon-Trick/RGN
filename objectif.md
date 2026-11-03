# Objectif RGN

Conduire la refonte définie dans le [cahier des charges](cahier_des_charges.md),
avec un petit noyau, des sous-projets Gradle et une première tranche verticale
dont le contenu et les critères seront définis avec l’utilisateur.
L’objectif Codex pointe vers ce fichier ; il ne contient pas une seconde roadmap.

## Tâche courante — T02 : proposer l’organisation C++ et Gradle pour revue

### Contexte

L’ancien moteur est retiré. Le pilotage est documenté dans
[docs/developpement.md](docs/developpement.md). L’utilisateur préfère les
sous-projets Gradle et demande une comparaison C++/Rust, puis une proposition
d’organisation qu’il doit revoir avant toute réalisation. Il exclut les
dépendances de production à des projets GitHub ; l’intégration de code revu
reste possible sous sa licence. Le dépôt distant est privé.

### Exigences et limite d’autorisation

- **Exigences utilisateur :** petit socle, sous-projets Gradle, support et
  bindings cohérents, trois sources solides par choix, pas de récupération de
  projet GitHub nécessaire au build/runtime de production.
- **Décision de méthode :** produire une proposition concrète, pas créer les
  dossiers et les contrats en attendant une approbation présumée.
- **Statut :** conception en cours. Aucun choix d’organisation C++ approuvé,
  aucun nouveau kernel, binding ou build implémenté.

### Livrable et prochaine action

Présenter ici une arborescence courte, les responsabilités et dépendances,
le support, la frontière Java, les alternatives et les sources. Recommander
un langage et un rôle Gradle/CMake sans les présenter comme déjà validés.

### Critères de sortie

- Proposition sourcée et relue par l’utilisateur.
- Corrections demandées intégrées, points ouverts identifiés.
- Approbation utilisateur avant tâche d’implémentation ; résultat approuvé
  documenté dans `docs/` avant remplacement de cette tâche.
