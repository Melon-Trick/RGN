# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T25a — Suivre le prédécesseur d'une file locale

### Contexte et exigences

U02, U03, U04, U06, U07 et U19 demandent une file
qui avance sous les mêmes limites physiques que les
autres mouvements. QUEUE suit un ordre local connu.
Le noyau dispose du voisinage daté, des affectations
révisées, du suivi de cibles mobiles et des reçus
de mouvement. Le banc Paper attend toujours
l'acceptation de l'EULA.

### P01 — Auditer l'ordre et l'écart de suivi

Comparer le prédécesseur donné par l'ordre de la
file, le voisin géométriquement le plus proche et
un guidage par créneaux. Définir la source du sens
de circulation, le traitement de la tête et
l'écart mesuré entre gabarits. Examiner l'arrêt
du prédécesseur, le changement de rang, le voisin
hors file et les observations périmées. L'ordre
de la file ne change aucune autorité active.

Reynolds déplace une cible derrière le leader et
amortit l'approche. Treiber et al. séparent la
vitesse libre de l'interaction longitudinale avec
le prédécesseur. Seyfried et al. mesurent la
relation entre espace et vitesse en file piétonne.
Ces mécanismes motivent l'audit de la préférence.
Le freinage et l'évitement physique gardent leurs
preuves propres.
[Reynolds, Leader Following](https://www.red3d.com/cwr/steer/LeaderFollow.html) ·
[Treiber et al., états de circulation](https://arxiv.org/abs/cond-mat/0002177) ·
[Seyfried et al., déplacement en file](https://arxiv.org/abs/physics/0506170)

### P02 — Suivre le lien immédiat et borner la consigne

L'hôte publie un ordre immuable de la tête à la fin,
avec des indices uniques dans un snapshot daté et
une révision distincte. Le résolveur vérifie le rang
et l'observation courante exacte, puis lit le lien
immédiat. La tête rend la main au guidage hôte. Un
voisin plus proche hors file reste dans l'évitement.

Sur un axe orienté fourni par l'hôte, l'écart est la
distance signée entre les projections des enveloppes,
avec calcul conservatif. L'écart préféré ajoute à la
distance minimale le produit du temps de suivi par
la vitesse avant du suiveur. La vitesse avant du
prédécesseur et la correction d'écart produisent
la consigne, sans recul demandé. La borne terminale
utilise la distance disponible et la décélération
déclarée du suiveur, avec le modèle de freinage
uniforme. Le builder garde les contrôles du profil,
de la phase, du corps, du repli et des autres agents.
La preuve de mouvement continu appartient à ces
contrôles et l'ordre reste une décision de l'hôte.

La sélection par ordre évite de suivre un acteur
hors file. Un créneau réservé exigerait un propriétaire
de coordination. La correction amortie, l'interaction
avec le prédécesseur et le temps de suivi s'inspirent
des trois références P01. La loi retenue combine
une correction linéaire et une borne de freinage.
Elle exige deux vitesses observées et un axe local
applicable au tronçon.
Le résolveur consomme un crédit en tête et deux
pour un suiveur, en O(1) travail et mémoire locale.
L'hôte garde l'ordre partagé et vérifie son unicité.

### Critères de fin

1. Définir ordre, sens, distance et révisions avec
   quotas publics et limites explicites.
2. Qualifier tête, arrêt, reprise, changement de
   prédécesseur et refus sans observation cohérente.
3. Observer les déplacements en Ground et Volume
   via l'évitement et les reçus existants.
4. Documenter les mesures et actualiser le catalogue.

### Validation

Les 28 tests ciblés passent sous Windows et Linux.
Les quatre nouveaux scénarios passent sous ASan/UBSan.
Les deux parcours mesurent six crédits pour les trois
décisions et quatorze pas physiques. Ils confirment le
freinage, l'attente, la reprise et le refus avant effet.
Le [contrat et ses limites](docs/kernel.md#local-queue)
sont documentés et le catalogue est actualisé.

### Prochaine action

Commiter le suivi de file qualifié et passer à la
cession de passage.
