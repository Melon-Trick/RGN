# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T127 — Exposer la protection du permis chez l'hôte en C et Java

### Contexte et exigences

[T126](docs/build.md#java-phase-permit) transporte un permis
lié aux engagements appliqués et vérifie son écho dans les
reçus. La [registration native](docs/kernel.md#coordination-permits)
distingue l'offre, le premier effet engagé, le retrait et la
libération physique. Pour U03, U04, U06, U07 et U19, donner
aux hôtes C et Java accès à ce cycle pour protéger la trajectoire
d'un pair qui sert à préparer une phase dépendante. Les
planificateurs de créneaux, contingences et preuves de groupe
restent chez leurs propriétaires.

### P01 — Posséder une seule protection par registration hôte

Raccorder `CoordinationPermitRegistration` avec identité
explicite et usage sur le thread propriétaire. L'hôte offre
la version du permis et l'observation du corps dépendant.
La vérification du premier effet emprunte la commande encore
en attente dans le Plan ou la Session et compare l'observation
à appliquer. Le résultat n'exécute aucun mouvement. L'hôte
vérifie également les pairs et applique l'effet dans la même
transaction physique après ses contrôles. Le rapport expose
l'état de la protection et sa borne temporelle.

Une machine d'état recodée en Java dupliquerait la validation
du premier effet. Un registre global mêlerait les autorités
des différents mondes. Une registration par propriétaire de
permis reprend le coût fixe de la primitive native et conserve
la responsabilité des effets chez l'hôte.
[Gray et Cheriton, droits et limites temporelles](https://web.stanford.edu/class/archive/cs/cs240/cs240.1056/readings/89-leases.pdf) ·
[Phillips et Likhachev, occupation dans le temps](https://publications.ri.cmu.edu/sipp-safe-interval-path-planning-for-dynamic-environments) ·
[Redon et al., vérification du mouvement physique](https://gamma-web.iacs.umd.edu/ARTICULATE/) ·
[OpenJDK, durées de vie FFM](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

### P02 — Retirer une offre et libérer une protection avec preuve

Une révocation empêche d'appliquer une offre inutilisée.
Une phase engagée garde sa protection en retrait jusqu'à une
fin physique vérifiée. L'hôte peut terminer à la frontière
nominale ou après un arrêt dont il a vérifié le repli et le reçu.
La clôture du handle respecte cette distinction et refuse
l'abandon d'une protection active. La commande et le reçu
conservent l'identité du permis selon T126.

Libérer à la seule échéance de l'horloge pourrait exposer un
pair alors que le mouvement dépendant n'a pas atteint sa
frontière. Libérer à la réception d'une intention d'arrêt
pourrait exposer le corps pendant son freinage. La borne
temporelle reste une hypothèse de la preuve, avec observation
de la fin ou repli validé pour libérer. Voir P01 pour les sources.

### P03 — Rattacher la preuve au dernier effet en attente

L'identité d'exécution et la séquence sélectionnent la commande
native dans le Plan ou la Session. Une copie de commande de l'hôte
ne sert pas de preuve. La fin nominale exige l'avance terminale et
une version d'observation plus récente que celle de cette avance.
L'arrêt vérifié utilise le même décodage du reçu que l'exécution.
La registration contrôle aussi les échos associés et le statut de
mouvement, afin qu'un reçu incohérent ne libère pas le pair.

L'emprunt et le rapport utilisent O(1) travail et espace de transport.
Le propriétaire natif a un plafond d'octets explicite et la
protection du premier effet consomme le crédit prévu par le noyau.
Le propriétaire Java réutilise ses tampons fixes. La destruction
exige l'état libre, après révocation explicite d'une offre inutilisée
ou libération physique d'une protection. Conserver une copie de
l'effet prolongerait artificiellement sa durée de vie et permettrait
de présenter une ancienne preuve. Voir P01 pour les sources.

### Critères de fin

1. Exposer offre, révocation et protection du premier effet
   en C et Java, sous la même autorité de navigation. Exercer
   la version, le corps, la commande et la séquence invalides.
2. Sur Ground et Volume, conserver la protection d'un pair
   quand le permis est retiré après application. Vérifier
   la clôture après la fin nominale réellement observée.
3. Exercer un arrêt avec repli validé par l'hôte et reçu
   exact. Un reçu inconnu ou une échéance seule garde la
   protection. Vérifier les quotas et la durée de vie.
4. Rejouer les contrats C et Java et les régressions ciblées
   sur Windows et Linux. Rejouer le paquet Windows et
   documenter la transaction requise chez l'hôte.

### Prochaine action

Les cinq contrats C, le banc Java et les 60 régressions natives
passent sous Windows et Linux. Le paquet Windows rejoue le banc.
Publier le [lot qualifié](docs/build.md#java-permit-protection)
puis ouvrir le raccordement des preuves de groupe aux Sessions.
