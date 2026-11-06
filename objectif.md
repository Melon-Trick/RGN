# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24i — Enchaîner les phases locales sous la même autorité

### Contexte et exigences

U02, U04, U06 et U19 demandent une composition de steering et
d'évitement utilisable pour des agents qui réagissent au monde.
L'[approche directe](docs/kernel.md#direct-steering-avoidance)
prépare une seule phase et libère le mouvement à sa fin. Le
[suivi guidé orienté](docs/kernel.md#oriented-following-avoidance)
en prépare plusieurs sous la même autorité, avec observation et
validation à chaque frontière. L'[enveloppe atteignable](docs/kernel.md#reachable-avoidance)
borne la variation de vitesse d'une phase. Elle n'établit pas ce
que l'hôte peut faire quand la phase finit sans successeur.
Le [banc Paper](docs/build.md#minecraft-ground-pending) attend
toujours l'acceptation de l'EULA.

### P01 — Observer avant la prochaine admission

Auditer les transitions et reçus de `MovementExecution` pour
réutiliser le même propriétaire et la préparation d'une phase
locale, sans construire un guide fictif. La prochaine cible,
le voisinage et le permis doivent correspondre à l'état
physique confirmé à la frontière. Borner la préparation,
la résidence et le temps de validité de la continuation.
Distinguer la fin voulue, le refus de la nouvelle phase et
un reçu encore inconnu.

Libérer puis réclamer le corps à chaque phase expose une
frontière d'autorité. Continuer avec une observation prédite
ou réutiliser le dernier permis peut prolonger une trajectoire
au-delà de sa couverture. Vérifier comment intégrer un maintien
ou un arrêt explicitement réalisé et vérifié par l'hôte si la
prochaine phase est refusée. Un état mobile ne devient pas un
arrêt par simple changement d'état logiciel. Les garanties
du contrôle à horizon glissant dépendent des hypothèses
terminales et du modèle physique.
[Fox, Burgard et Thrun, commandes à horizon borné](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf) ·
[Mayne et al., contrôle à horizon glissant et faisabilité](https://experts.illinois.edu/en/publications/constrained-model-predictive-control-stability-and-optimality/) ·
[LaValle, planification sous contraintes différentielles](https://lavalle.pl/planning/ch14.pdf)

### Critères de fin

1. Préparer les phases locales successives depuis l'observation
   confirmée, avec un budget cumulé et une seule autorité.
2. Borner la transition et son règlement par reçus. Un snapshot,
   un permis ou une observation périmée ne publient aucun effet.
3. Observer au moins deux phases successives au sol et en volume,
   dont un changement de cible ou de voisinage.
4. Vérifier le comportement à la frontière en cas de refus, perte
   d'observation, interruption et reçu inconnu, sans arrêt fictif.
5. Documenter les garanties, la portée de l'hôte et les régressions
   de la phase locale isolée et du suivi guidé.

### Prochaine action

Comparer la fin de la phase locale, la transition guidée et le
relais régional. Identifier le point où réutiliser la préparation
locale et l'admission à partir de la frontière observée.
