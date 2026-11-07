# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T80 — Coordonner un trajet sol–vol–sol dans Studio

### Contexte et exigences

U02, U16, U18, U19 et U21 demandent une coordination commune aux
domaines, avec des mouvements fournis par l'hôte. Le [trajet mixte
natif](docs/kernel.md#ground-volume-transitions) et le [banc mixte
Studio](docs/studio.md#studio-mixed-journey) qualifient déjà le passage
sol–vol–sol d'un corps. `CoordinatedJourney` qualifie le groupe sur
Ground ou Volume et limite son entrée à une seule famille de
mouvements. Il faut qualifier une paire dont un membre franchit
les domaines sous le même contrôle de groupe qu'un autre corps.

### P01 — Composer les phases physiques et vérifier le créneau commun

Reprendre les offres du trajet mixte pour préparer les phases avec
leurs appuis, leur poussée et leurs endpoints déclarés. Déterminer
le support à partir des contacts et du modèle de chaque phase.
Utiliser les mêmes observations horodatées, preuves de séparation,
grants et reçus que pour les autres parcours du groupe. Une phase
sur appui ou en espace libre conserve sa propre preuve physique.
Un maintien ou une transition sans couverture bloque l'admission.

Lancer un pilote par domaine ferait perdre l'horloge commune et la
preuve de séparation au moment du franchissement. Déduire le type
de contact de la seule géométrie du point ignorerait le mouvement
et les capacités de l'hôte. Vérifier d'abord les limites de
l'actuation existante avant d'élargir ses combinaisons de contacts.
[Phillips et Likhachev, mouvements et maintiens dans les intervalles sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Pivtoraiko, Knepper et Kelly, états, primitives et raccords physiques](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[LaValle, vérification de trajectoire et espace des configurations](https://lavalle.pl/planning/ch5.pdf)

### P02 — Partager l'assemblage et conserver les autorités aux jonctions

Déplacer l'assemblage des sources Ground et Volume et des ports
déclarés dans un composant de planification commun. Le plan possède
le graphe joint et ses enfants par l'API de source possédée du
noyau. Les pilotes conservent la propriété du monde et des budgets.
Dupliquer les graphes par type de pilote risquerait de produire des
ports et des diagnostics différents pour une même scène.

Admettre un changement local de phase nominale lorsque tous les
membres présentent leur commande de transition sous la même horloge.
Le groupe refait la preuve de séparation sur les traces réelles
préparées avant de publier les copies des hôtes. Les modèles et
durées peuvent changer à la jonction commune. La phase nominale
conserve les autorités ou les libère ensemble. L'arrêt anticipé
garde les capacités existantes. Relâcher les autorités entre les
phases laisserait les états à vitesse non nulle hors du suivi du
groupe. Une seule preuve au départ du trajet ne couvrirait pas les
nouveaux contacts et observations aux jonctions suivantes.
[Phillips et Likhachev, couverture des transitions et maintiens](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Pivtoraiko, Knepper et Kelly, continuité des états et primitives](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[LaValle, preuves de couverture le long des chemins](https://lavalle.pl/planning/ch5.pdf)

### P03 — Planifier une séquence de contacts dans un créneau indivisible

Le calendrier existant considère le trajet mixte comme un créneau
de la durée totale préparée. À l'intérieur, il vérifie chaque
intervalle avec sa durée, son modèle et ses observations prévus.
Les compagnons immobiles ont un maintien physique de même durée,
sur appui ou en vol selon leur état. L'admission réelle utilise
les nouvelles observations à chaque jonction. Le pilote conserve
les reçus et les autorités jusqu'à l'arrivée confirmée.

Découper en créneaux indépendants introduirait une frontière
de libération à une vitesse non nulle. Uniformiser les durées
changerait les primitives déclarées et la preuve de contact.
Cette tranche autorise un trajet mixte et ses maintiens. Elle
diffère l'arrêt demandé jusqu'à la frontière finale du trajet,
où le modèle confirme une pose au repos. Une interruption en
vol demanderait une branche de freinage coordonnée propre à ce
modèle de contacts. Le calendrier roulant et le déplacement
indépendant du compagnon demandent aussi un autre contrat.
[Phillips et Likhachev, maintien et transitions dans les intervalles sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Pivtoraiko, Knepper et Kelly, continuité des primitives physiques](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[LaValle, validation de trajectoire et états aux jonctions](https://lavalle.pl/planning/ch5.pdf)

### Critères de fin

1. Exécuter dans Studio un trajet sol–vol–sol pendant qu'un second
   corps se déplace ou se maintient sous la même horloge.
2. Observer les contacts, la séparation, les reçus et les arrivées,
   avec une seule autorité engagée par corps.
3. Vérifier un conflit de trajectoires, un défaut de support ou de
   couverture et un refus sous quota sans publication partielle.
4. Rejouer les parcours mixtes et coordonnés directement concernés
   sur Windows et Linux x64.

### Prochaine action

Raccorder l'[assemblage mixte et les jonctions physiques du groupe](docs/studio.md#studio-mixed-group-transactions)
à `CoordinatedJourney`. Le calendrier courant compte des créneaux
à durée uniforme et le pilote choisit un seul modèle pour toutes
les phases. Prévoir le créneau commun à partir des phases préparées
et de leurs durées déclarées. Conserver les autorités et les reçus
de ces phases dans le pilote et vérifier les maintiens avant de
publier le premier départ.
