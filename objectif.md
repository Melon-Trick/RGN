# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T83 — Reprendre un trajet mixte après une déviation observée

### Contexte et exigences

Le [suivi mixte T82](docs/studio.md#studio-mixed-following) préserve les
ports et peut arrêter le corps sur refus. La
[reprise aérienne](docs/studio.md#studio-mixed-resume) sait repartir
sur demande d'une observation après arrêt. Le
[raccord natif](docs/kernel.md#guide-recovery) et la
[reprise Studio](docs/studio.md#studio-deviation-recovery) existent
sur les trajets homogènes. U18, U19, U21 et U24 imposent leur
composition dans le même moteur. L'utilisateur demande le retour
automatique après une déviation rattrapable et une réponse sûre
si le raccord ne suffit plus.

### P01 — Décider sur les observations et les preuves disponibles

Essayer le raccord borné aux jonctions éligibles du tronçon courant,
sous le même propriétaire et les mêmes crédits. Vérifier qu'il
respecte le prochain port, le mode, le contact et la couverture
physique. Si aucun raccord valide n'est disponible, commander un
arrêt réel puis repartir, lorsque le profil le permet, du reçu
d'arrêt observé vers la destination initiale. La recherche jointe
doit alors reconstruire et vérifier ses raccords depuis le bon
domaine, en gardant les crédits cumulés de l'intention. Distinguer
cette continuation de la demande explicite qui ouvre un nouveau
grant. Une observation ou une géométrie périmée impose une nouvelle
preuve. Une annulation ou un crédit épuisé interrompt la reprise.

Une correction systématique vers le point du guide le plus proche
pourrait sauter un contact imposé. Relancer la recherche à chaque
écart gaspillerait le travail et déstabiliserait l'exécution.
Le raccord local et l'arrêt suivi d'un nouveau plan répondent
à des conditions observables. Cette tranche concerne le trajet
individuel du simulateur. Les calendriers coordonnés et les
parcours régionaux gardent leurs propres propriétaires.
[Brock et Khatib, modification locale sous contraintes](https://ai.stanford.edu/manips/publications/pdfs/Brock_1999_ISER.pdf) ·
[Fox, Burgard et Thrun, trajectoires compatibles avec l'arrêt](https://publications.ri.cmu.edu/the-dynamic-window-approach-to-collision-avoidance) ·
[Koenig et Likhachev, replanification depuis l'état courant](https://publications.ri.cmu.edu/d-lite)

### P02 — Conserver les crédits et distinguer les reçus

Le trajet mixte utilise la politique de raccord existante et ses
permissions de port. Le raccord conserve l'identité d'exécution.
La relance attend un reçu d'arrêt et la même observation du corps
dans la scène. Elle conserve les crédits de navigation et de
physique. Une demande explicite depuis le vol conserve son crédit
de maintien pendant la recherche et ouvre son crédit d'exécution
à l'admission. Réutiliser la règle d'une demande explicite pour
la relance prolongerait implicitement l'intention au-delà de son
plafond. Les trois sources de P01 distinguent réparation locale,
arrêt réalisable et nouveau départ.

### P03 — Vérifier le départ de la descente restante

L'actuateur peut poursuivre une descente validée jusqu'à l'appui
si sa position, sa vitesse et son état observés correspondent à
la trajectoire physique en cours. Après un écart, il prépare le
freinage depuis l'observation et vérifie ce balayage. Poursuivre
l'ancienne intégration après une impulsion effacerait l'écart.
Imposer un freinage à chaque interruption de descente écarterait
une réception déjà prouvée. Ce choix réutilise les contraintes
d'arrêt de P01 et la validation sur toute la trajectoire.
[LaValle, validation de segments](https://lavalle.pl/planning/ch5.pdf)

### Critères de fin

1. Une déviation raccordable rejoint le tronçon courant sous la même
   autorité, avec observation des transferts imposés.
2. Une déviation qui dépasse les raccords autorisés entraîne un arrêt
   reçu, puis une recherche depuis l'état observé jusqu'au but initial.
3. Annulation, manque de couverture ou crédit épuisé ne déclenchent
   ni mouvement supplémentaire implicite ni renouvellement de crédit.
4. Les catégories de suivi et de reprise mixtes concernées passent
   sous Windows et Linux x64.

### Validation

Le raccord aérien confirme la réception sous le propriétaire initial.
Le freinage depuis le vol ou la descente perturbée confirme un arrêt
observé puis l'arrivée sous le nouveau propriétaire, avec les crédits
cumulés. Annulation, manque de couverture et épuisement de navigation
restent distincts. Les 36 tests Studio passent sous Windows et Linux
x64, et les cinq nouvelles catégories passent sous ASan et UBSan Linux.
Le scénario graphique rejoue l'arrivée sur appui après arrêt.

### Prochaine action

Archiver la qualification puis passer au lissage avant admission
coordonnée.
