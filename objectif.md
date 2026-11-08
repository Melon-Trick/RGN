# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T128 — Partager les preuves de groupe entre Plan et Session en C et Java

### Contexte et exigences

[T91](docs/build.md#group-start-binding) et [T92](docs/build.md#group-stop-binding)
qualifient le départ et le freinage synchrones de Plans statiques.
[T126](docs/build.md#java-phase-permit) et [T127](docs/build.md#java-permit-protection)
empruntent désormais la commande ou l'engagement d'un Plan ou d'une
Session. Pour U03, U04, U06, U07 et U19, étendre les preuves de groupe
aux deux propriétaires. Le périmètre conserve le départ d'une phase
de même durée sous les conditions de T91 et la preuve de freinage
à l'horizon commun sous les conditions de T92.

### P01 — Lire les preuves dans l'autorité qui les possède

Utiliser la commande en attente pour le départ et l'engagement issu
du reçu pour le freinage. Prélever la révision du monde d'exécution.
Pour une Session, le monde de planning peut avoir une révision
distincte. Comparer le corps, l'identité d'exécution, la séquence,
l'horloge et les observations avant de construire la preuve.
Le même instantané et le même vérificateur traitent un groupe
homogène ou mixte. Les objets empruntés restent sur le thread
propriétaire pour la durée de l'appel.

Dupliquer le vérificateur pour les Sessions dissocierait les
hypothèses de sécurité. Utiliser la révision du planning pourrait
certifier une commande d'un monde physique déjà révisé. L'accès
commun prolonge les contrats C et Java existants et garde leurs
quotas ainsi que les règles d'autorité.
[Herlihy et Wing, point de validation d'une opération](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf) ·
[Phillips et Likhachev, occupation dans le temps](https://publications.ri.cmu.edu/sipp-safe-interval-path-planning-for-dynamic-environments) ·
[Redon et al., preuve continue](https://gamma-web.iacs.umd.edu/ARTICULATE/).

### P02 — Garder la publication et les reçus dans la transaction hôte

Le départ exige les commandes initiales éligibles et leurs
références physiques. Le freinage emprunte les engagements
réglés avant toute commande d'arrêt et les bornes de freinage
fournies par l'hôte. Chaque effet est publié dans le lot hôte
après comparaison des observations exactes. Chaque reçu va
à son autorité. Un reçu inconnu conserve la clé de publication
jusqu'au règlement. Le traitement des permis et de leurs retraits
reste celui de T126 et T127.

Publier membre par membre depuis le binding pourrait laisser
un lot partiel après un refus. Une preuve par échantillons
discrets laisserait les intervalles de freinage sans contrôle.
Les preuves synchrones restent séparées du calcul des créneaux,
du repli asynchrone et des autorisations d'actuation.
[Herlihy et Wing, observations et effets atomiques](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf) ·
[Fox, Burgard et Thrun, trajectoires permettant l'arrêt](https://publications.ri.cmu.edu/the-dynamic-window-approach-to-collision-avoidance) ·
[Redon et al., séparation continue](https://gamma-web.iacs.umd.edu/ARTICULATE/).

### P03 — Réutiliser les accès du transport d'exécution

Le départ lit la commande en attente et l'état d'autorité. Le
freinage emprunte l'engagement réglé, avec le dernier reçu comme
clé. Les deux lisent la révision du monde physique par l'accès
commun également utilisé pour échantillonner une commande.
La lecture coûte O(1) par membre. La preuve conserve le scratch
et le coût de balayage existants, sans copie de trajectoire.

Les signatures C et Java restent les mêmes. La preuve de départ
reste limitée aux trajets en une phase sans impulsion ni permis
attaché. Remplacer ces filtres par un choix
selon le type de propriétaire ferait diverger les preuves.
La Session et le Plan suivent les mêmes conditions physiques.
Le banc du paquet installé rejoue désormais le contrat de groupe.
Voir P01 et P02 pour les sources.

### Critères de fin

1. Prouver un départ synchrone C et Java avec au moins une
   Session Ground ou Volume et un Plan dans le même lot.
   Vérifier le passage jusqu'aux reçus observés sous leurs autorités.
2. Prouver un freinage avec une Session et un autre propriétaire.
   Exercer la vérification physique par l'hôte et les reçus
   d'arrêt du lot sous la même horloge.
3. Exercer les refus de commande et de reçu périmés, de monde
   d'exécution révisé, de couverture et de quota. Vérifier que
   les refus préservent les autorités et les séquences.
4. Rejouer les contrats C et Java directs et les régressions
   ciblées de groupe sous Windows et Linux. Rejouer le paquet
   Windows et documenter les bornes de parité.

### Prochaine action

Les cinq contrats C, le banc Java et les 32 régressions natives ciblées
passent sous Windows et Linux. Le paquet installé Windows rejoue le banc
mixte. Le formatage passe et l'audit de nommage couvre 345 fichiers.
Publier [la qualification](docs/build.md#java-session-group-proof) puis
ouvrir la réutilisation de l'instantané de voisinage pour les preuves de groupe.
