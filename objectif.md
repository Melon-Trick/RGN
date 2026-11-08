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
est qualifié sur observations synthétiques.

Raccorder un pas montant au port Paper sur une dalle réelle.
Capturer le corps et sa hauteur de marche, mesurer les états
avant et après l'effet et régler les reçus par la séquence
échantillonnée existante. Rejouer les appuis d'escalier et
les refus physiques sur la même capture.
