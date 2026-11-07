# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T79 — Reprendre une traversée coordonnée après une édition physique

### Contexte et exigences

U02, U07, U08 et U18 demandent de composer plusieurs corps dans le même
noyau sous des quotas explicites. [T78](docs/kernel.md#regional-resumption-after-world-edit)
qualifie la reprise individuelle sur une nouvelle révision physique.
Le [banc de fermeture coordonnée](docs/studio.md#studio-regional-closure)
compose déjà des arrêts et détours sur des révisions de topologie.
Il faut qualifier la reprise quand les collisions physiques changent
et que les corps ont chacun une observation d'arrêt à vérifier.

### P01 — Valider les raccords avant d'admettre une nouvelle traversée

Auditer la publication de la scène et les reçus du banc régional
Studio. Les protections et autorités existantes subsistent jusqu'au
règlement des effets. Ensuite, chaque corps arrêté est relu sous la
nouvelle révision. Préparer les raccords nécessaires avec le contrat
régional commun, puis composer leur exécution et le maintien des
autres corps dans le calendrier existant. Conserver les destinations,
un grant explicite par autorité et le plafond partagé des fenêtres.
Un raccord peut occuper son propre créneau physique avant une
traversée. La décision dépend de la couverture et des protections
vérifiables par le coordinateur.

Préparer chaque corps sans tenir compte de la trajectoire des pairs
ne garantit pas la séparation. Réutiliser une observation étiquetée
avec l'ancienne scène ne qualifie pas le nouvel espace. Réutiliser
les créneaux et les validations existants, avec un refus explicite
si un raccord ou un maintien manque de couverture.
[Phillips et Likhachev, validité des intervalles en présence de mouvements](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Pivtoraiko, Knepper et Kelly, raccord physique d'états](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[Birrell et Nelson, identité et résultat d'un effet](https://www.cs.cmu.edu/~15712/papers/birrell84.pdf) ·
[Botea, Müller et Schaeffer, raffinement hiérarchique](https://webdocs.cs.ualberta.ca/~mmueller/ps/2004/hpastar.pdf)

### P02 — Publier les collisions après restitution du détail partagé

Le premier lot sépare l'index initial, attaché à l'instantané de la
scène, de la publication d'un index physique révisé. Le cache
régional refuse la publication tant qu'une fenêtre garde un emprunt.
Au dernier retour, il adopte l'index sans charger de détail et rend
périmés les anciens tickets. Le statut d'une région encore différée
est conservé. Ground et Volume reconstruisent ensuite le détail
local depuis le même index, avec les appuis et le repère fixes.

Le test Ground avec un obstacle neuf révèle que le raster peut
échantillonner son sommet. Le fournisseur d'appuis du banc applique
le même contrôle de hauteur aux scènes Ground et mixtes. Les
variantes proviennent ainsi du plan d'appui déclaré, avec la
tolérance de raster existante.

Remplacer seulement l'index laisserait des tuiles de l'ancienne scène
admissibles. Maintenir deux générations de détail augmenterait la
résidence et compliquerait la restitution. Le pilote doit encore
mettre en commun la validation des corps immobiles, la publication
physique et les raccords protégés. Le cache seul ne publie aucun
mouvement.
[Botea, Müller et Schaeffer, rafraîchissement hiérarchique](https://webdocs.cs.ualberta.ca/~mmueller/ps/2004/hpastar.pdf) ·
[WG21, durée de vie des emprunts faibles](https://eel.is/c++draft/util.smartptr.weak.obs) ·
[Birrell et Nelson, identité d'un effet et ordre des reçus](https://www.cs.cmu.edu/~15712/papers/birrell84.pdf)

### P03 — Lier chaque ancrage révisé à son détail physique

Le calendrier demande des ancrages propres à chaque corps au moyen
du même contrat de fournisseur que pour les tuiles ordinaires. Un
numéro de topologie pouvait coïncider avec le numéro d'une nouvelle
tuile. Réserver deux plages de révision dans l'identifiant existant
et mémoriser le ticket du détail lors de la préparation des
ancrages. Une demande périmée est refusée avant de charger une
tuile. Cette séparation garde le format courant et coûte O(1) en
temps et mémoire par fournisseur. Partager un compteur global
imposerait de coordonner les changements de topologie de chaque
corps avec les publications du cache. Conserver plusieurs générations
de tuiles dépasserait le périmètre du cache à deux créneaux.
[Botea, Müller et Schaeffer, distinction de l'abstraction et du détail](https://webdocs.cs.ualberta.ca/~mmueller/ps/2004/hpastar.pdf) ·
[Koenig, Likhachev et Furcy, conditions de réutilisation d'une recherche](https://www.cs.cmu.edu/afs/cs/Web/People/maxim/files/aij04.pdf) ·
[Birrell et Nelson, identifiants pour écarter les requêtes anciennes](https://www.cs.cmu.edu/~15712/papers/birrell84.pdf)

### Critères de fin

1. Après un arrêt coordonné, adopter une nouvelle révision physique et
   qualifier des observations fraîches et les raccords nécessaires.
2. Exécuter la reprise dans le banc à deux corps Ground et Volume,
   vérifier la séparation, les reçus et les destinations d'origine.
3. Vérifier le refus avec un reçu incertain, un état périmé ou un
   raccord incompatible, ainsi que le plafond commun de résidence.
4. Rejouer les contrats régionaux et les régressions coordonnées du
   banc Studio sur Windows et Linux x64.

### Prochaine action

Le [cache révisé est qualifié en Ground et Volume](docs/studio.md#studio-regional-collision-publication).
Raccorder sa publication au pilote après règlement du freinage
commun. Préparer l'index candidat sous le quota existant et valider
les poses immobiles avant de publier les observations ensemble. Un
changement de révision impose actuellement un raccord dans le noyau,
mais le raffinement le refuse si la pose est déjà sur l'ancrage.
Ce cas doit recevoir une qualification physique explicite. Le
calendrier attend deux phases par passage et doit intégrer les
raccords et les maintiens avant de réadmettre la traversée.
