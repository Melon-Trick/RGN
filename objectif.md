# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T30 — Admettre deux trajets régionaux à un passage commun

### Contexte et exigences

Le [banc T29](docs/kernel.md#shared-regional-residence) mesure deux
trajets intercalés sur le même atlas. L'ordre de ce banc maintient
déjà les corps séparés. Il reste à faire décider l'ordre de passage
par une admission physique dans un goulet commun. U02, U07 et U08
demandent une composition multi-agent qui conserve les quotas
régionaux, les mouvements fournis par l'hôte et une autorité par
corps.

Le curseur régional vérifie son permis de transfert. Le registre
coordonné règle séparément une preuve et ses effets physiques.
La proposition de renouvellement régional refuse une coordination
encore active. Le raccord doit donc spécifier l'ordre de règlement
et les preuves à conserver à la frontière.

### P01 — Raccorder la preuve de passage au mouvement observé

Réutiliser la [preuve de coordination](docs/kernel.md#coordination-slot-search)
et les permis d'exécution pour comparer les programmes préparés.
Borner l'admission au prochain passage partagé et à ses branches
de maintien ou de freinage. Le plan régional fournit le prochain
guide et l'identité de son port. L'autorité et l'hôte confirment
les effets et la libération. Un reçu inconnu garde le passage
occupé jusqu'au règlement. Le travail de planning et de physique
reste débité des grants existants.

Une réservation sur la seule géométrie ne couvre pas un corps
en mouvement ni son repli. Résoudre tout le trajet en espace-temps
augmenterait l'état et la résidence sans être nécessaire pour ce
premier passage partagé. Un agent local peut proposer une vitesse,
mais celle-ci ne suffit pas à admettre le mouvement dans le
goulet. La première preuve vise deux agents, avec un modèle
d'arrêt ou d'attente réellement fourni. Les cycles sur plusieurs
passages et l'échelle de production restent au backlog.
[Phillips et Likhachev, intervalles sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Hönig et al., exécution à partir d'effets observés](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[Fraichard et Asama, possibilité de repli](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf)

### Critères de fin

1. Deux corps demandent le même passage. L'admission vérifie
   l'ordre à partir des trajectoires et confirme les deux arrivées.
2. Un changement de révision ou un retrait après préparation
   empêche un transfert périmé. Le freinage observé règle le
   propriétaire concerné.
3. Une confirmation inconnue conserve les preuves et les baux
   nécessaires, sans engager un passage incompatible.
4. Mesurer séparément les crédits de preuve, la résidence des
   fenêtres et la mémoire de la coordination sur le banc ciblé.

### Prochaine action

Auditer le point d'admission régional et le permis coordonné.
Identifier les preuves qu'ils partagent et la durée de vie des
observations avant de modifier la publication. Construire un
goulet qui impose un ordre, avec une issue physique de maintien
déclarée par l'hôte.
