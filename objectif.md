# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T105 — Qualifier les appuis partiels Ground sur Paper

### Contexte et exigences

U03, U07, U18 et U19–U23 demandent un trajet validé avec la
géométrie et les capacités déclarées du corps. La
[capture T104](docs/build.md#minecraft-partial-volume)
conserve les composantes d'une dalle et d'un escalier en Volume.
Le banc Ground actuel identifie ses appuis sur les faces
supérieures de blocs pleins à des hauteurs entières.

### P01 — Séparer l'appui proposé de la marche réellement admissible

Réutiliser les boîtes Paper capturées et étudier la génération
de surfaces candidates depuis leurs faces supérieures exposées.
Conserver le chemin compact pour les appuis pleins. Pour les
formes partielles, résoudre une hauteur et un appui canoniques
depuis l'empreinte observée et la révision de capture. Déclarer
les contacts ambigus ou inconnus et contrôler le dégagement du
corps et le pas autorisé avant admission. La hauteur de marche
appartient au profil ou au modèle mesuré de l'hôte.

Une approximation par la hauteur entière de la colonne
effacerait les demi-marches et les volumes libres. La présence
d'un polygone navigable ne certifie pas le pas réel. Le corpus
initial vise une dalle sèche puis un escalier avec des appuis
et des dégagements contrôlés. Garder les budgets de capture,
d'assemblage et de validation distincts.
[Paper, VoxelShape](https://jd.papermc.io/paper/26.1.2/org/bukkit/util/VoxelShape.html) ·
[Recast, hauteur de marche et dégagement](https://recastnav.com/structrcConfig.html) ·
[PhysX, marche et contacts du contrôleur](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/CharacterControllers.html)

### P02 — Appui partiel et pas déclaré

Les identifiants des composantes partielles suivent les labels
des cellules pleines et restent stables pour une capture. Le
résolveur vérifie la hauteur exacte de la face et le recouvrement
de l'empreinte. Deux composantes coplanaires indépendantes
donnent un refus explicite. Le sampler de sol plat ne projette
pas cette géométrie sur une hauteur entière.

Le validateur du premier pas déclaré vérifie le dégagement
pendant la levée, puis le déplacement horizontal et l'appui
terminal. Les balayages bornent chaque composante et utilisent
le grant restant. La montée maximale est un paramètre.
Le bytecode épinglé confirme que `LivingEntity.maxUpStep` lit
`STEP_HEIGHT` pour un joueur à pied, et que le jeu considère
des hauteurs candidates des formes de collision. La valeur
par défaut de l'attribut est 0,6. Le banc réel devra lire
l'attribut du corps et mesurer le résultat du mouvement.
Les sources de P01 s'appliquent.

### P03 — Impulsion unique et arrêt sur le nouvel appui

L'ordre Ground existant sait envoyer une impulsion suivie de
ticks neutres. Réutiliser la preuve échantillonnée existante pour
les balayages et les appuis de chaque tick. La spécialisation
vérifie la hauteur de la première montée, l'appui constant de
la phase neutre et la vitesse terminale nulle. Terminer au
premier contact laisserait une vitesse horizontale résiduelle.
Le contrat reste limité à une direction d'axe et à un appui
terminal continu de frottement uniforme. Les références de P01
restent applicables à la validation des contacts et du dégagement.
[Paper, attribut STEP_HEIGHT](https://jd.papermc.io/paper/26.1.2/org/bukkit/attribute/Attribute.html#STEP_HEIGHT).

Le banc partage l'admission et les reçus de la séquence
échantillonnée avec le saut. Son adaptateur lit les attributs
du joueur et la forme capturée. Le modèle prédit la décélération
avec les coefficients du client épinglé. Les observations Paper
indépendantes doivent corroborer la position et l'appui à chaque
tick, et le rapport natif doit enregistrer la position observée
après la libération de l'entrée et le repos.

### P04 — Rapprocher les poses Paper du freinage

Le premier essai connecté observe la montée de 0,5 bloc puis
reçoit au troisième diagnostic la pose du deuxième tick.
Le [banc de vol](docs/build.md#minecraft-connected-native-flight)
utilise déjà une fenêtre monotone bornée. Retenir deux ticks de
retard configurés pour ce rejeu. Seules les poses déjà appliquées
du nouvel appui peuvent correspondre. Les diagnostics client
restent comparés au tick exact. Attendre la pose finale et la
confirmation de libération avant le reçu de fin.
[Paper, marqueur de tick client](https://jd.papermc.io/paper/26.1.2/io/papermc/paper/event/packet/ClientTickEndEvent.html) ·
[Fabric, événements du client](https://github.com/FabricMC/fabric-docs/blob/main/versions/26.1.2/develop/events.md) ·
[IETF, ordre du flux TCP](https://www.rfc-editor.org/rfc/rfc9293.html).

### P05 — Composante basse et refus avant ordre

La même transition échantillonnée vise le dessus de la
composante basse d'un escalier droit. Déduire la hauteur des
boîtes Paper et soumettre toute la trajectoire au validateur.
Le banc contrôle séparément le plafond qui laisse le départ
libre et le profil dont l'attribut STEP_HEIGHT est réduit.
Ces deux refus doivent précéder l'ordre de début et préserver
l'appui et les entrées neutres du joueur connecté. Une forme
réduite à sa boîte englobante ne permettrait pas cette preuve.
[Paper, formes d'escalier](https://jd.papermc.io/paper/26.1.2/org/bukkit/block/data/type/Stairs.html) ·
[Recast, hauteur et dégagement](https://recastnav.com/structrcConfig.html) ·
[PhysX, marche du contrôleur](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/CharacterControllers.html).

### Critères de fin

1. Résoudre l'appui et la hauteur sur les composantes réelles
   d'une dalle ou d'un escalier en conservant la voie pleine.
2. Vérifier une transition sur appui et ses observations
   sous le corps et les capacités du profil.
3. Refuser un corps sans dégagement, un pas hors capacité
   et une capture manquante ou périmée.
4. Rejouer les contrats ciblés Ground, Volume et les cas
   Paper directement concernés.

### Prochaine action

Les contrats hors serveur passent sur Windows et Linux x64.
Le serveur Windows rejoue les six scénarios Ground sur blocs
pleins. Le [contrat du pas déclaré](docs/build.md#minecraft-partial-ground)
est qualifié sur observations synthétiques. Le contrat ciblé
Windows vérifie aussi l'admission de la phase neutre et le refus
d'une vitesse terminale non nulle ou d'un changement d'appui.

Le joueur connecté monte de 0,5 bloc sur une dalle réelle.
Les 24 applications sont corroborées avec une pose différée.
La libération puis 24 ticks Paper au repos précèdent le
reçu d'arrivée, pour 480 crédits natifs.
Le rejeu du saut natif valide l'autorité partagée sur
48 applications avec des résidus de position et de vitesse nuls.

Les quatre scénarios connectés passent. L'escalier confirme
la marche basse en 551 crédits natifs. Les deux refus
conservent l'appui de départ et les entrées neutres pendant
24 ticks client et serveur. Après les derniers rejeux ciblés,
archiver les preuves dans docs et préparer le changement de
mode du joueur sous la même autorité.
