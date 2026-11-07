# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T71 — Partager la session révisable avec Volume

### Contexte et exigences

U05, U18 et U21 demandent une composition unifiée pour les
providers Ground et Volume. Les [sessions Ground C et Java](docs/build.md#java-ground-session)
qualifient la réparation et l'autorité observée. Le [binding Volume](docs/build.md#java-volume-execution)
qualifie déjà la préparation et l'exécution statiques. Il reste
à transmettre la session révisable du provider Volume au même
propriétaire de transport.

### P01 — Vérifier la réutilisation du transport et de la source

Auditer la construction native Volume et ses identités de cellules
et variantes avant de fixer l'entrée de session. Préserver les
ancres locales exactes, les révisions indépendantes et les quotas.
Une modification physique de passages sur un arbre fixe doit
pouvoir produire un lot de changements. Un nouvel arbre sans
correspondance demande un redémarrage explicite.
Réutiliser la réparation, la publication du monde courant et
l'autorité détenue par NavigationSession. Étudier la composition
des façades Java pour partager le handle et les durées de vie.

Une session indépendante par provider dupliquerait les règles
de reçus et de remplacement des snapshots. Traiter un changement
d'arbre comme un lot ordinaire pourrait réutiliser des IDs pour
d'autres états. Le périmètre de cette tranche est la source Volume
canonique fixe et la stratégie LPA* déjà transportée par Ground.
[Museth, volumes hiérarchiques clairsemés](https://ken.museth.org/OpenVDB_files/Museth_TOG13.pdf) ·
[Koenig et al., changements LPA*](https://idm-lab.org/bib/abstracts/papers/aij04.pdf) ·
[Oracle, arènes confinées](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)

### P02 — Séparer l'ouverture du provider du cycle de session

Le classificateur Volume est emprunté pendant la construction.
L'arbre, ses variantes et ses ancres locales sont fixés pour la
session. Les réparations transmettent les IDs affectés et changent
le validateur de snapshot. Le validateur courant reste séparé
pour l'assemblage et les effets. L'identité de source permet de
refuser le réemploi des IDs après remplacement de l'arbre.
Ground et Volume partagent le propriétaire C, le grant adopté,
la publication du monde et la réparation. Les symboles Ground
existants délèguent aux mêmes opérations pour leurs consommateurs.
[Museth, topologie des volumes clairsemés](https://ken.museth.org/OpenVDB_files/Museth_TOG13.pdf) ·
[Koenig et al., réparation de coûts](https://idm-lab.org/bib/abstracts/papers/aij04.pdf) ·
[Oracle, durées de vie des callbacks](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)

### P03 — Une session Java commune et deux ouvertures

Le type NavigationSession partage l'arène du snapshot, le handle
et les appels d'exécution. GroundSession spécialise seulement
l'ouverture et conserve les types de résultats déjà utilisés
par ses consommateurs. VolumePlanner fournit le classificateur
de construction et ses deux validateurs. Le classificateur est
libéré après l'ouverture ; la durée du snapshot et celle du
validateur courant suivent le même contrat que Ground.
[Oracle, arènes confinées](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) ·
[OpenJDK, upcalls et layouts générés](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md) ·
[Koenig et al., réparation à source stable](https://idm-lab.org/bib/abstracts/papers/aij04.pdf)

### Critères de fin

1. Ouvrir la session Volume depuis C et Java avec le noyau commun.
   Vérifier les états et phases dans le repère local.
2. Réparer le blocage et la réouverture sur la source fixe, et
   distinguer les refus de quota, révision ou remplacement de source.
3. Conserver l'autorité et les callbacks lors d'une réparation
   avec reçu en attente. Vérifier l'arrêt et la destruction.
4. Rejouer les contrats ciblés et les régressions Ground sur
   Windows et Linux x64.

### Prochaine action

Lire les fixtures de session Volume native et identifier les
données spécifiques d'ouverture et les mécanismes de transport
Ground qui peuvent devenir communs.
