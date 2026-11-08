# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T126 — Raccorder les permis de phase et les reçus des pairs en C et Java

### Contexte et exigences

[T125](docs/build.md#java-shared-avoidance) partage la population
observée et traite les voisins indépendants. Les
[permis natifs de phase](docs/kernel.md#coordination-permits) permettent
de s'appuyer sur l'engagement physique d'un pair sous une preuve
datée. Pour U03, U04, U06, U07 et U19, exposer cette capacité
dans les bindings et conserver l'autorité et l'application physique
chez leurs propriétaires. Un mob sans engagement reste traité
comme voisin indépendant. Le calcul de fenêtres globales et
les contingences de groupe gardent leurs propres lots.

### P01 — Résoudre les engagements depuis les reçus des propriétaires

Emprunter la population partagée et des références aux exécutions
des pairs pour la seule proposition. Résoudre les engagements
via les propriétaires natifs. Vérifier ordre, index, version,
séquence, durée et bornes de suivi sous des quotas explicites.
La population reste immuable. Une preuve manquante ou périmée
est refusée avant la publication d'une commande qui en dépend.
Les copies temporaires d'engagements ne survivent pas à l'appel.

Déclarer un voisin coopératif sur la seule base de sa vitesse
ou de son identifiant ne prouverait aucune trajectoire future.
Construire des trajectoires de pairs en Java dupliquerait le
modèle et la durée de vie des reçus. Le noyau conserve la preuve
de phase et la séparation continue. La sûreté reste bornée
par les observations, le programme appliqué et son horizon.
[Van den Berg et al., conditions de réciprocité](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf) ·
[Phillips et Likhachev, occupations et intervalles sûrs](https://publications.ri.cmu.edu/sipp-safe-interval-path-planning-for-dynamic-environments) ·
[Redon et al., preuve continue entre poses](https://gamma-web.iacs.umd.edu/ARTICULATE/) ·
[OpenJDK, durées de vie FFM](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

### P02 — Porter l'identité du permis jusqu'au reçu

Exposer l'identité de coordination sur la commande et le reçu
par des entrées additives. Réutiliser l'admission native et
ses règles sur l'écho du permis. L'hôte valide et protège
l'engagement dans la même transaction que son premier effet.
La preuve de coordination conserve son identité distincte
du permis régional. Un écho manquant ou divergent garde
l'effet en réconciliation. La protection d'un pair ne se
libère qu'après une fin physique ou un arrêt vérifié par
l'hôte selon le protocole natif.

Réutiliser le champ régional ferait perdre l'identité de
l'une des deux preuves. Accepter un écho par défaut fabriquerait
la confirmation de l'hôte. Le raccord suit le cycle natif sans
introduire de deuxième propriétaire du mouvement. Voir P01
pour les sources et les limites du modèle.

### P03 — Partager le transport des effets et borner la conversion

Une proposition détaillée retourne l'effet et son permis dans
un même appel. Les avances et arrêts d'une exécution coordonnée
utilisent cette entrée même lorsque le noyau rejoue une phase
déjà préparée. Les structures C existantes gardent leur disposition.
Les propriétaires Java réutilisent leurs tampons fixes. Un reçu
appliqué transporte le permis confirmé par l'hôte.

Pour P pairs, la conversion contrôle l'ordre et copie les engagements
natifs dans trois tableaux temporaires sous quotas explicites.
Le coût est O(P) en temps et en octets de conversion, hors vérification
native et balayage. Le travail de phase relève du grant de l'exécution.
Une erreur de transport peut être corrigée avant de reproposer.
La décision de phase du noyau garde ses propres règles d'arrêt.
Une lecture séparée du permis ajouterait une traversée de la frontière
FFM par commande et une seconde opération à synchroniser avec l'effet.
[Van den Berg et al., hypothèses des preuves de pairs](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf) ·
[Phillips et Likhachev, bornes temporelles de l'occupation](https://publications.ri.cmu.edu/sipp-safe-interval-path-planning-for-dynamic-environments) ·
[OpenJDK, structures et appels FFM](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

### Critères de fin

1. Raccorder un permis ordonné et des engagements de pairs
   obtenus de reçus sous limites de travail et de mémoire.
   Exercer la révision, le pair et le reçu périmés.
2. Exercer Ground et Volume avec un pair engagé et un voisin
   indépendant. Vérifier le cap, le balayage et l'identité
   portée par les commandes et les reçus.
3. Exercer le reçu absent ou divergent et la réconciliation,
   puis la fin physique ou l'arrêt observé sous la même
   autorité. Vérifier qu'une tentative refusée n'émet aucun effet.
4. Rejouer les contrats C et Java et les régressions ciblées
   sous Windows et Linux. Rejouer le paquet Windows et
   documenter les hypothèses et limites.

### Prochaine action

Les cinq contrats C, le banc Java et les 52 régressions natives
passent sous Windows et Linux. Le paquet Windows rejoue le banc.
Publier le [lot qualifié](docs/build.md#java-phase-permit) puis
ouvrir le raccordement de la protection du permis chez l'hôte.
