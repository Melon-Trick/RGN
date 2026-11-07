# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T91 — Raccorder l'admission de groupe aux bindings C et Java

### Contexte et exigences

Le [backlog](remaining.md) demande la coordination sous une autorité par
corps, avec observations cohérentes, budgets et effets contrôlés. Le
[contrat natif D64](docs/kernel.md#coordination-group) vérifie le départ
et les pas synchronisés. [D65](docs/kernel.md#coordination-group-lifecycle)
décrit le règlement des effets et l'arrêt aux frontières observées.
Le [binding mixte](docs/build.md#mixed-navigation-binding) vient de qualifier
la conservation du handle et du protocole de reçus pour un corps.

### P01 — Une preuve commune et des reçus individuels

Inventorier les ports natifs capables de prouver un lot de phases sur une
horloge commune et les opérations d'exécution qui empruntent une autorité
existante. Séparer la vérification avant publication, la publication
atomique sous responsabilité de l'hôte et le règlement des reçus.
Une publication séquentielle par handle pourrait laisser une partie du
groupe engagée si une précondition change. Une seconde autorité de groupe
ferait concurrence aux propriétaires individuels. Examiner comment garder
une preuve de lot bornée sans copier les graphes ou les modèles et comment
régler un reçu inconnu avec sa clé d'effet d'origine.

Commencer par des phases de durée commune sur un hôte sérialisé capable
d'appliquer effectivement le lot en une fois. La garantie ne s'étend pas
à des hôtes distribués ni à l'ordonnancement de trajets de durée différente.
La linéarisabilité fournit le critère d'effet observable. Les travaux sur
le commit explicitent la différence entre décision et connaissance d'un
résultat. Les définitions MAPF permettent de préciser l'horloge et les
conflits couverts. FFM fixe les durées de vie du transport.
[Herlihy et Wing](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf) ·
[Gray et Lamport](https://www.microsoft.com/en-us/research/publication/consensus-on-transaction-commit/) ·
[Stern et al.](https://arxiv.org/abs/1906.08291) ·
[Java 25 Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)

### Critères de fin

1. Préparer des phases physiques pour au moins deux corps et vérifier leur
   séparation continue dans le contrat C et son binding Java généré.
2. Publier le départ et les pas groupés sous la même horloge hôte et
   confirmer chaque arrivée avec son observation et son autorité natives.
3. Refuser un conflit, un snapshot périmé et un quota épuisé avant effet.
4. Réconcilier un reçu inconnu sans rejouer l'effet ni libérer prématurément
   le corps. Vérifier l'abandon avant effet ou l'arrêt qualifié au repos.
5. Rejouer les contrats ciblés de groupe et d'autorité sur Windows et Linux
   x64, avec les régressions directes des bindings individuels.

### Prochaine action

Tracer le cycle D64/D65 de la vérification aux reçus. Définir les emprunts,
les clés, les états et les limites du port C avant d'étendre le transport.
