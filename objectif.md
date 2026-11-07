# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T72 — Exposer le choix incrémental et le départ canonique mobile

### Contexte et exigences

U05 et U18 prévoient des stratégies remplaçables dans un noyau
unifié. Le [noyau incrémental](docs/kernel.md#incremental-family)
fournit LPA*, D* Lite et D* avec des contrats distincts. Les
[sessions Ground et Volume](docs/build.md#volume-revisable-session)
exposent aujourd'hui LPA* depuis C et Java. Les autres stratégies
et le départ mobile du noyau restent à porter au transport commun.

### P01 — Auditer la sélection et les identités du départ

Sélectionner les stratégies natives dans le même registre.
Conserver la valeur LPA* des consommateurs existants. Vérifier
les données nécessaires pour désigner un départ canonique avec
les bons identifiants et une nouvelle requête sous grant explicite.
L'admission conserve l'observation physique exacte et l'autorité
déjà engagée. Le rapport distingue un changement accepté d'un
redémarrage requis. Les quotas de recherche et de sortie restent
explicites.

Un alias D* vers D* Lite masquerait la stratégie réellement
exécutée. Une projection d'un départ géométrique sur un ID
pourrait perdre vitesse, support et état hôte. Le transport
doit vérifier les capacités du registre et laisser la résolution
canonique au noyau.
[Koenig et Likhachev, D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf) ·
[Stentz, D*](https://publications.ri.cmu.edu/optimal-and-efficient-path-planning-for-partially-known-environments) ·
[LaValle, état observé et feedback](https://lavalle.pl/planning/ch8.pdf)

### P02 — Transporter les IDs avec la provenance du chemin

Les valeurs de stratégie sélectionnent les trois clés natives.
Les surcharges Java conservent la sélection LPA* historique.
La copie de chemin expose ses IDs, la source, le graphe et la
requête. Elle utilise le grant courant et une limite de mémoire
explicite. Le départ mobile exige ces révisions de base, un ID
canonique et un grant pour la nouvelle requête. L'adoption conserve
le snapshot et l'autorité ; seul le grant de planification change.
Le noyau restitue l'état complet et garde le contrôle de l'admission.

Un index de phase serait ambigu après l'assemblage du chemin.
Le transport copie donc les IDs de recherche sans dériver une
position, un état ou une action. Un résultat partiel ne permet
pas de publier un nouveau départ.
[Koenig et Likhachev, départ mobile D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf) ·
[Stentz, D* original](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/stentz_anthony__tony__1994_1/stentz_anthony__tony__1994_1.pdf) ·
[LaValle, planification avec état et feedback](https://lavalle.pl/planning/ch8.pdf)

### Critères de fin

1. Sélectionner LPA*, D* Lite et D* en C et Java pour les deux
   providers et distinguer les valeurs invalides.
2. Réparer un changement de graphe à départ fixe avec les
   stratégies exposées et vérifier les résultats du noyau.
3. Qualifier le départ canonique mobile avec les stratégies qui
   le permettent, le refus explicite de LPA*, et les limites de
   révision, état et travail.
4. Vérifier la compatibilité des clients existants et les
   régressions directes de session et d'autorité sous Windows et Linux.

### Prochaine action

Auditer les tests natifs de D* Lite/D* et de départ mobile, puis
identifier les champs et appels C à exposer sans calcul Java.
