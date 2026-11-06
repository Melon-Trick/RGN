# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24a — Orbite avec cible de regard indépendante

### Contexte et exigences

U04–U06 et U19 demandent un steering configurable et composable. L'entrée
`ORBIT_WHILE_FACING` du [catalogue](docs/steering_coverage.csv) spécifie
une cible de translation distincte de celle du regard. Le registre reçoit
déjà une cible angulaire indépendante. Le [suivi orienté du builder](docs/kernel.md#owner-oriented-following)
lui transmet toujours la cible commune. CIRCLE_STRAFE utilise ce cas
commun. L'essai [Minecraft sur serveur](docs/build.md#minecraft-ground-pending)
reste ouvert dans le backlog, en attente de l'acceptation de l'EULA.

### P01 — Prolonger la composition par profil et observation

Exposer le choix explicite de la source de la cible de regard dans le
suivi orienté existant. Le mode commun conserve la cible de translation.
Le mode indépendant exige un point distinct fourni par le même snapshot
hôte, avec les métadonnées cinématiques optionnelles déjà contrôlées par
le registre. Une observation manquante, périmée ou dans un autre repère
doit refuser avant résolution physique. Le registre réutilise
`maintain-range`, `strafe` et `face-target`. L'admission et l'autorité
existantes contrôlent l'ensemble du mouvement et du corps.

Une autre stratégie du registre dupliquerait les calculs des axes.
Deux lectures hôtes indépendantes pourraient mélanger les versions.
Un repli automatique vers le centre de l'orbite changerait l'intention
lorsque la seconde cible disparaît. Le choix conserve une demande
synchrone et ne suppose ni que le corps puisse tourner et translater
simultanément, ni que le chemin soit valide dans tous les hôtes.
[Reynolds, composition et locomotion](https://www.red3d.com/cwr/papers/1999/gdc99steer.pdf) ·
[Khatib, description de la tâche en position et orientation](https://khatib.stanford.edu/publications/pdfs/Khatib_1987_RA.pdf) ·
[LaValle, espace des configurations et validation des segments](https://lavalle.pl/planning/ch5.pdf)

### Critères de fin

1. Profils et builder sélectionnent la source commune ou indépendante.
2. Une cible angulaire distincte modifie le regard sans déplacer le centre
   de l'orbite, sous les mêmes limites configurées.
3. Les cibles absentes, périmées et hors repère échouent avant la commande,
   sans repli ni changement d'autorité.
4. Qualifier la réalisation et les refus du corps entier sur les parcours
   natifs Ground et Volume via Plan et Session. Conserver la régression
   CIRCLE_STRAFE en cible commune.
5. Contrôler les budgets existants, documenter la preuve et la limite de
   l'intention, puis actualiser son entrée dans le catalogue.

### Prochaine action

Raccorder la cible angulaire à `PathSteeringAxes` et
`PathSteeringObservation` dans le suivi orienté existant. Étendre ses
contrats natifs ciblés avant de compter l'intention comme couverte.
