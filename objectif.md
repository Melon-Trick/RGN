# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T122 — Préparer et exécuter une phase locale de steering en C et Java

### Contexte et exigences

[T120](docs/build.md#java-steering-extended) et
[T121](docs/build.md#java-steering-targets) fournissent des préférences
et des cibles aux hôtes. La [phase native orientée](docs/kernel.md#steering-oriented-execution)
sait résoudre le mouvement avec le monde courant et l'admettre sous
l'autorité observée. Raccorder cette phase à l'ABI et à Java pour U03,
U04, U06, U07 et U19. La coordination multi-agent et les transitions
de guide gardent leurs propriétaires et leurs preuves propres.

### P01 — Réutiliser le builder, le modèle et l'autorité

Le binding traduit le corps, le modèle et les observations hôtes
pour le builder natif. Le monde hôte résout l'extrémité et valide le
balayage continu du corps pour la phase réalisée. Il vérifie aussi
l'orientation lorsqu'une vitesse angulaire est demandée. La réussite
installe un seul MovementExecution et conserve le modèle, le monde
et les informations requises jusqu'au règlement de ses reçus.

Une application directe de la vitesse court-circuiterait les limites
du corps et les obstacles. Un propriétaire de mouvement dédié au
steering doublerait les règles de commande et de règlement. Réutiliser
le chemin d'admission native garde l'échantillonnage et les reçus
dans le protocole d'exécution existant. Les modèles et capacités
restent fournis par l'hôte.
[Reynolds, séparation steering et locomotion](https://www.red3d.com/cwr/papers/1999/gdc99steer.html) ·
[Redon et al., collision entre poses échantillonnées](https://gamma-web.iacs.umd.edu/ARTICULATE/) ·
[OpenJDK, génération et durées de vie FFM](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

### P02 — Lier le grant et les durées de vie à la phase admise

Raccorder les observations synchrones, la résolution et la vérification
physique à un grant explicite. Les callbacks empruntent la demande le
temps de leur appel. Le transport C et les stubs Java conservés par
l'autorité ont des durées de vie explicites. Une révision qui change
avant le départ invalide l'admission. Un refus physique ou une limite
de ressources rend les diagnostics et laisse l'hôte sans nouvelle
autorité.

Conserver un pointeur de l'appel de préparation créerait un emprunt
hors durée de vie. Réévaluer automatiquement après changement de
source modifierait le grant et l'observation. Le propriétaire
existant garde les règles de fraîcheur, d'issue incertaine et
d'interruption. Voir les trois sources de P01.

### P03 — Emprunter la trajectoire et conserver le modèle

L'hôte décrit un modèle cubique ou une trace échantillonnée existante.
Le cubique garde un état hôte constant. La trace porte un état de pose
par pas et ses enveloppes, ce qui permet de préparer des changements
d'orientation sous le même propriétaire. La conversion de N pas est
linéaire et le plafond couvre la copie temporaire native et le modèle
retenu. La préparation utilise le même grant que l'exécution.

Le validateur peut lire les échantillons et enveloppes au travers d'un
emprunt borné à son appel. Le monde conserve sa source, son repère et
sa gravité. Les callbacks de préparation sont rendus à l'hôte après
l'appel. Le modèle, le budget et le monde restent détenus jusqu'au
dernier reçu. Le corps et la pose intermédiaire restent validés par
l'hôte. Une preuve d'extrémités seule est refusée. Partager directement
un pointeur de trajectoire empêcherait de contrôler sa durée de vie.
Voir les trois sources de P01.

### Critères de fin

1. Préparer une phase à partir d'une composition et d'un mouvement
   fournis par l'hôte, sous limites explicites et avec preuve de corps.
2. Exercer en C et Java un déplacement sur support et un en volume,
   avec un cap demandé, un reçu observé et une fin sans autorité restante.
3. Vérifier le refus d'une collision intermédiaire, d'un corps ou
   repère incompatible, d'une révision périmée et d'un grant insuffisant.
4. Exercer le règlement ou l'interruption et la durée de vie des
   callbacks. Rejouer les contrats directs, les régressions natives
   ciblées et le paquet applicable, puis documenter la portée.

### Prochaine action

Les bancs Windows et Linux et le paquet Windows ont validé la phase
et ses refus. Publier le lot après le contrôle final.
[Bilan de réalisation](docs/build.md#java-steering-phase).
