# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T18h : reprise du trajet mixte depuis une observation en vol

### Contexte et exigences

[D82](docs/studio.md#mixed-force-host) qualifie le maintien après un freinage
aérien. [D83](docs/studio.md#studio-mixed-journey) qualifie le trajet natif
Ground–Volume–Ground et la publication après réception. Le plan mixte actuel
part sur support. Un arrêt au milieu du vol laisse un état libre connu.
L'arrêt immédiat après le décollage peut aussi laisser un état physique
admis dans le monde mais sous le Volume de recherche déclaré. Dans les
deux cas, la reprise doit partir de la pose et de la vitesse observées.

### Travail et critères de fin

1. Auditer les ancres du provider Volume, la couverture de la scène et la
   conservation des observations dans `SceneJourney`. Comparer une ancre
   exacte dans le Volume, un raccord de récupération déclaré depuis le
   monde connu et l'élargissement du Volume. Documenter les critères
   d'admission, les limites, les coûts et l'identité des sources.
2. Interrompre une recherche exécutée, observer le freinage, puis demander
   explicitement une reprise vers un support. La recherche et la première
   commande reprennent la pose, la vitesse, le corps, la scène et l'horloge
   réels. La nouvelle autorité n'est obtenue qu'après la libération observée
   de la précédente. Une reprise depuis une zone connue hors du graphe
   réclame une transition physique déclarée ou un refus typé, sans projection.
3. Vérifier le vol repris et la réception, le maintien lors d'un refus de
   géométrie ou de ressources, et le comportement de la scène en cas de
   publication demandée pendant la reprise. Les essais distinguent une
   absence de données d'un obstacle confirmé et du dépassement de budget.
4. Qualifier trois à cinq catégories ciblées sur Windows/Linux, avec les cas
   physiques sous ASan/UBSan et un scénario par l'entrée Windows de Studio.
   Documenter la couverture avant de remplacer la tâche courante.

### Sources à confronter

[LaValle, planification sous contraintes différentielles](https://lavalle.pl/planning/ch14.pdf),
[OMPL, propagation d'un état de contrôle](https://ompl.kavrakilab.org/classompl_1_1control_1_1StatePropagator.html),
[Detour, connexions explicites](https://recastnav.com/structdtOffMeshConnection.html).

### P01 — Reprendre depuis l'état exact dans le monde connu

La scène D83 arrête le corps après un décollage à Y monde 16,026 environ.
Le Volume commence à Y monde 18,5. `VolumeMovementSource` résout ses deux
ancres locales à travers des feuilles libres, avec des refus distincts
pour les données indisponibles et les feuilles mixtes. Le monde Studio
connaît néanmoins les solides et le balayage du corps dans toute la scène.

Une observation aérienne reçoit d'abord une preuve géométrique de sa pose dans
le monde actuel. Hors de l'enveloppe physique connue, le statut est
`missingData`. Une collision confirmée ou un budget épuisé conserve le
statut du contrôle concerné. Dans le Volume, le départ est l'ancre exacte
du provider, avec contrôle d'aller-retour de la position. Hors de ses
bornes mais dans le monde connu, une vue de requête ajoute un état sans
adjacence native à côté de Ground. Les deux liens dirigés vers les ports
aériens utilisent le transfert déclaré et la validation commune. L'un
peut rejoindre directement la sortie si le modèle et la physique le
permettent. Les données inconnues dans le Volume restent un refus de ce
provider. La reprise ne change ni la grille, ni la pose, ni la vitesse.

L'élargissement du Volume augmenterait les cellules et ne couvrirait pas
toutes les scènes hôtes existantes. La projection vers une feuille libre
supprimerait l'état observé et sa preuve de continuité. L'ancre exacte
suffit lorsqu'elle est représentable. Le raccord explicite est le seul
ajout hors bornes. Il retient O(1) données et au plus deux liens d'entrée,
hors générations natives et contrôles du corps. L'admission utilise le
crédit de navigation de cette demande. Un refus laisse le crédit physique
précédent au maintien et conserve la scène. Le crédit de l'exécution
suivante est ouvert après préparation complète, sans renouvellement par
image. LaValle et OMPL motivent la conservation de l'état de phase et de
la dynamique. Detour motive les liens hôtes explicites. Voir les trois
sources ci-dessus.

### Prochaine action

Les deux entrées, les refus et l'édition passent dans seize cas ciblés sur
Windows et Linux, dont cinq sous instrumentation. Le scénario Windows
observe la reprise près du sol et l'arrivée sous une nouvelle autorité.
[D84](docs/studio.md#studio-mixed-resume) documente la qualification.
Après ce commit, ouvrir la référence de très longue distance sous quotas.
