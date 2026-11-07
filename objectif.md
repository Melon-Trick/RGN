# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T92 — Raccorder le freinage de groupe aux bindings C et Java

### Contexte et exigences

Le [départ groupé T91](docs/build.md#group-start-binding) prouve des
références communes et laisse à l'hôte leur publication synchrone. La
preuve nominale ne couvre pas le changement de mouvement d'un membre.
Le [freinage natif D99](docs/kernel.md#coordination-group-braking) lie les
trajectoires de remplacement à leurs engagements, les vérifie jusqu'à
une échéance commune et règle les reçus des autorités existantes. Le
[backlog](remaining.md) demande des changements de programme sûrs pour
les corps mobiles, avec limites de ressources et provenance observée.

### P01 — Lier le freinage hôte à la dernière frontière réglée

Inventorier les engagements et commandes d'interruption disponibles
derrière les handles C. Réutiliser le snapshot de groupe, ses limites et
le vérificateur natif de continuations. Définir un emprunt borné de traces
hôtes avec états d'extrémité et bornes continues. La preuve doit comparer
la dernière observation réglée, la révision du monde et les clés du lot.
L'hôte valide la géométrie, les contacts et les forces des traces réelles,
puis compare à nouveau la frontière et publie le lot dans sa transaction.

Un arrêt instantané supposerait une capacité physique que l'hôte peut ne
pas avoir. Arrêter les membres séquentiellement introduirait des branches
de mouvement qui n'ont pas été prouvées ensemble. Le premier contrat vise
un hôte sérialisé capable d'atteindre et de maintenir le repos à une
échéance commune avant les fins nominales. Les branches asynchrones
demandent des preuves distinctes. Le contrôle des bornes et des révisions
s'appuie sur les travaux de planification kinodynamique et de trajectoires
communiquées. L'effet atomique reste une responsabilité de l'hôte.
[Ali et Yakovlev](https://arxiv.org/abs/2302.00776) ·
[Kondo et al.](https://arxiv.org/abs/2303.06222) ·
[Herlihy et Wing](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf)

### P02 — Prouver avant de demander l'interruption

`MovementExecution::engagement()` expose une frontière réglée seulement
avant la demande d'arrêt. Le transport emprunte cette frontière et lie
chaque trace à son corps, sa révision d'autorité et sa dernière séquence
appliquée. La preuve réutilise le snapshot et le grant de T91. L'hôte
fournit la pose finale au repos et les bornes fermées sur demande. Le
départ provient de l'observation native. L'hôte reste responsable des
forces, contacts et obstacles de la trace qu'il sait appliquer.

Après la preuve, l'hôte demande les interruptions. Avant publication,
il compare chaque commande au même état et à la séquence suivante. Il
compare aussi le snapshot et l'échéance commune. Une avance intercalée
invalide cette preuve. Retenir une copie d'engagement après une demande
d'arrêt étendrait sa durée de validité au-delà de son contrat natif.
Échantillonner à fréquence fixe laisserait des intervalles sans preuve.
Les sources de P01 gouvernent la frontière et le contrôle continu.

### Critères de fin

1. En C et Java, prouver les traces de freinage d'au moins deux autorités
   engagées depuis la même frontière observée, jusqu'au repos commun.
2. Publier ces traces ensemble dans l'hôte du banc, puis confirmer les
   arrêts et la libération par les reçus individuels.
3. Refuser avant effet une observation périmée, une trace incompatible,
   un conflit continu, une couverture manquante ou un quota épuisé.
4. Conserver l'autorité pendant un reçu inconnu et le régler sans rejouer
   l'effet. Qualifier séparément un membre déjà au repos qui doit attendre.
5. Vérifier Windows et Linux x64, le transport généré et les régressions
   directes du départ et de l'arrêt natifs.

### Prochaine action

Les contrats ciblés sont qualifiés sur Windows et Linux x64.
[Résultats](docs/build.md#group-stop-binding). Clore T92 puis ouvrir
la qualification des parcours 2D et 2,5D dans les bindings.
