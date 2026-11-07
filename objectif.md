# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T70 — Générer et qualifier la session Ground depuis Java

### Contexte et exigences

U05, U18 et U21 demandent une composition commune et des bindings
vérifiables. La [session Ground C](docs/build.md#c-ground-incremental-planning)
répare avec LPA* sous des révisions et budgets explicites et
conserve son autorité observée. Le [transport Java existant](docs/build.md#java-ground-execution)
possède déjà le handle et les callbacks du plan statique.

### P01 — Auditer les durées de vie du binding

Générer depuis l'en-tête C les records, dispositions et appels
de session. Étudier le raccord au propriétaire Java existant
pour conserver la garde de thread et le protocole de reçus.
Identifier les callbacks initiaux, ceux du monde courant et le
snapshot de chaque épisode. Le passage des IDs et du grant doit
respecter les quotas. La durée de vie du nouveau snapshot suit
l'adoption, y compris si le résultat est terminal. La fermeture
d'une autorité incertaine doit rester refusée.

Un planner Java parallèle dupliquerait LPA* et les contrôles
physiques. Une arène pour tous les snapshots retiendrait les
anciennes révisions pendant toute la session. Le transport
doit permettre de libérer un snapshot après remplacement
confirmé, en gardant valides le handle et le monde courant.
[Koenig et al., réparation LPA*](https://idm-lab.org/bib/abstracts/papers/aij04.pdf) ·
[Oracle, arènes confinées](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) ·
[Microsoft, ABI x64](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention)

### Critères de fin

1. Ouvrir, avancer, inspecter et réparer une session Ground
   depuis le JAR Java, avec les mêmes révisions et statuts qu'en C.
2. Vérifier les ancres après blocage et réouverture, les refus
   de quota, le redémarrage exigé et les erreurs de callback.
3. Vérifier la durée de vie lors d'une adoption, d'un refus et
   d'une erreur terminale, avec l'autorité et son reçu en attente.
4. Qualifier le thread, l'interruption et la fermeture, puis
   rejouer les régressions Ground et Volume sur Windows et Linux x64.

### Prochaine action

Auditer le générateur Gradle et le propriétaire Java. Cartographier
les arènes des callbacks initiaux, courants et de réparation,
puis raccorder l'ouverture et les rapports de session.
