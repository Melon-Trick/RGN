# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T84 — Lisser les guides mixtes avant l'admission coordonnée

### Contexte et exigences

U18, U19, U21 et U24 demandent des stratégies composables par profil
et un moteur commun aux domaines. Le [lissage T81](docs/studio.md#studio-mixed-smoothing)
préserve les ports d'un guide individuel. Le
[calendrier T80](docs/studio.md#studio-mixed-group-transactions)
admet plusieurs guides physiques et conserve une autorité par corps.
Le lissage n'est actuellement pas disponible sur ce parcours coordonné.

### P01 — Valider le calendrier sur les trajectoires finales

Partager l'identification des ports et les permissions de lissage
entre la préparation individuelle et la préparation du groupe.
Appliquer les chaînes choisies par profil avant de construire le
calendrier. Toute preuve d'espacement, de maintien ou de jonction
doit viser les séquences finales et leurs révisions. Le propriétaire
du calendrier garde les quotas et l'admission atomique. Un refus
de préparation reste observable avant émission des commandes.

Une preuve calculée avant la transformation ne couvre pas un nouveau
balayage entre les mêmes positions. Un lissage dans chaque actionneur
fragmenterait la décision de séparation. Le calendrier peut reporter
des départs ou refuser le lot sous ses limites existantes. Cette
tranche couvre les guides préparés de la scène mixte. La retouche
du suivi pendant un créneau et les groupes régionaux conservent
leurs qualifications propres.
[Ratliff et al., lissage sous contraintes](https://www.cs.cmu.edu/~mzucker/icra09-chomp.pdf) ·
[Hönig et al., calendrier sous contraintes cinématiques](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf) ·
[Čáp et al., coordination de trajectoires](https://arxiv.org/abs/1409.2399)

### P02 — Partager la préparation du guide et vérifier ses durées finales

Les permissions de lissage et le repérage des ports appartiennent
à la préparation Studio commune. Le plan du groupe publie sa révision
lissée avant de transférer la séquence à l'ordonnanceur. Les maintiens
sont préparés sur ses durées réelles. Le rapport expose la transformation,
ses ressources et son refus avant admission. L'alternative d'une
seconde préparation par actionneur dupliquerait le guide et laisserait
le calendrier vérifier l'ancienne géométrie.

Catmull–Rom redistribue les durées dans un tronçon. L'horizon de
population continue de limiter chaque phase finale. Le profil du
banc positif fournit explicitement son horizon, et le banc de refus
conserve l'horizon nominal. L'ordonnanceur ne le prolonge jamais
pendant la transformation. Les sources de P01 distinguent raffinement,
durées et preuves de séparation. Le calendrier mixte Studio couvre
un itinéraire mobile et les compagnons en maintien.

### Critères de fin

1. Un trajet mixte coordonné adapte un tronçon autorisé avant
   le calendrier et conserve ses ports et leur continuité.
2. Le calendrier et les reçus portent les guides admis et
   chaque corps garde une seule autorité.
3. Un conflit ou un refus de transformation empêche les effets
   d'un calendrier invalide, sous les mêmes crédits.
4. Rejouer les catégories de lissage et de coordination mixte
   directement concernées sur Windows et Linux x64.

### Validation

Le détour coordonné remodèle deux segments avant calendrier et
préserve ses deux ports. La preuve et les reçus utilisent le guide
final. Le reçu différé suspend l'avance jusqu'à sa résolution.
Les refus de quota, d'horizon et de séparation précèdent les effets.
Les 46 tests ciblés et le scénario graphique passent sur Windows
et Linux x64. Les quatre cas du lot passent aussi sous ASan et
UBSan Linux. Le contrôle de nommage couvre les unités et les
en-têtes modifiés sans diagnostic.

### Prochaine action

Archiver la qualification, puis passer au calendrier de deux
itinéraires mixtes mobiles.
