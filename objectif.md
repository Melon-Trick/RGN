# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T28b — Replanifier depuis l'arrêt confirmé

### Contexte et exigences

Le [raccord T28a](docs/kernel.md#guide-recovery) reprend un guide
Ground ou Volume dans sa fenêtre résidente et conserve l'autorité.
Lorsqu'un obstacle ou une jonction imposée empêche le raccord, le
noyau attend le repli physique de l'hôte. La [session à départ mobile](docs/kernel.md#mobile-navigation)
sait réparer depuis un état canonique de sa source. Relier ces
deux mécanismes sur un arrêt confirmé, en distinguant une pose
canonique d'une pose qui demande une nouvelle préparation locale.
La transition entre fenêtres régionales garde une qualification
distincte.

### P01 — Ancrer la nouvelle recherche à la pose qui a réellement arrêté

Exiger le reçu d'arrêt appliqué, la libération du propriétaire et
une observation fraîche du corps. Si la source représente
exactement l'état arrêté, réutiliser la capacité de changement de
départ de la stratégie incrémentale. Si la pose est hors des
états représentés, examiner un raccord physique et borné vers la
source ou un redémarrage explicite depuis une source qui inclut
la pose. L'admission doit toujours commencer à la pose observée.
Le profil, l'objectif et les limites restent explicites.

Un reçu inconnu, un graphe dont les identifiants sont périmés ou
un ancrage sans couverture suspendent l'admission. Le propriétaire
précédent reste responsable jusqu'à la libération confirmée. Une
nouvelle autorité exige une identité distincte et un grant fourni
par l'appelant. Éviter un point projeté considéré comme déjà
atteint, une reconstruction systématique du graphe et une relance
implicite après chaque refus.
[Koenig et Likhachev, départ mobile](https://cdn.aaai.org/AAAI/2002/AAAI02-072.pdf) ·
[Detour, limites des corrections locales](https://recastnav.com/classdtPathCorridor.html) ·
[OMPL, validation de mouvement](https://ompl.kavrakilab.org/stateValidation.html)

### Critères de fin

1. Observer le refus du raccord, le repli et la libération avant
   la nouvelle admission. Couvrir un reçu inconnu et un état périmé.
2. Reprendre depuis un arrêt canonique en réutilisant le départ
   mobile sous son grant. Vérifier l'arrivée et l'identité distincte.
3. Exercer une pose hors graphe, avec un raccord physiquement
   admis ou un refus explicite si la source ou le budget manque.
4. Vérifier ces décisions sur des hôtes Ground et Volume et
   mesurer les coûts de reprise et de préparation.

### Prochaine action

Examiner le contrat de reçu d'interruption et l'API de départ
mobile de NavigationSession. Établir un parcours complet du
refus de raccord jusqu'à une nouvelle arrivée observée, puis
traiter le cas où la pose d'arrêt est absente du graphe.
