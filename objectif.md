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

### P04 — Publier la collision et les observations au même arrêt

Dans le banc de développement à deux corps, le pilote accepte
une liste de solides pour la révision physique attendue. Il en
conserve une copie et un index sous le quota partagé, puis demande
le freinage par l'autorité déjà engagée. Un reçu incertain laisse
l'ancienne révision et les fenêtres en place. Le vérificateur
physique existant examine les deux poses immobiles contre l'index
candidat. Le repère, les corps et les appuis restent fixes. Le
changement de révision et la publication des observations ont lieu
sur le même fil, après la dernière vérification susceptible d'échouer.
Une collision avec un seul corps conserve l'ancienne scène pour les
deux. Publier corps par corps exposerait une révision incohérente
aux autorités. Reconstruire toutes les régions à la publication
dépasserait le contrat de chargement borné. Le banc conserve les
reçus et s'arrête à cette frontière pendant l'intégration du calendrier.
[Birrell et Nelson, règlement explicite d'un résultat incertain](https://www.cs.cmu.edu/~15712/papers/birrell84.pdf) ·
[PostgreSQL, visibilité cohérente des versions d'un instantané](https://www.postgresql.org/docs/16/mvcc-intro.html) ·
[Phillips et Likhachev, sécurité des états et intervalles d'attente](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf)

### P05 — Réadmettre le raccord dans le créneau de traversée

L'ancien reçu d'arrêt justifie le départ. Une observation de même
pose et de version plus récente, publiée dans la scène éditée, sert
à préparer la nouvelle séquence. Le raccord vise l'ancrage d'entrée
déclaré. Un raccord explicite de pose identique est un maintien de
durée positive, préparé avec le même contrôle physique et sous les
mêmes quotas. Cela permet de synchroniser le corps déjà à son
ancrage avec celui qui doit s'y rendre.

Pour la paire interne du banc, le calendrier contrôle un créneau
commun de trois phases après édition. Il vérifie les mouvements
préparés, y compris le raccord, puis le groupe vérifie chaque
départ réel. Le raccord et l'approche partagent une fenêtre et
une autorité. Seul le passage à la fenêtre suivante consomme le
permis interrégional. Préparer tous les départs avant leurs
successeurs permet d'arrêter un raccord refusé avant de charger
le détail suivant. Un raccord refusé ou un créneau commun
introuvable arrête la reprise avant tout engagement. Un enchaînement
sériel pourrait déplacer une observation avant le départ de son
corps. Le banc refuse ce cas, qui demande son propre maintien
certifié et une nouvelle observation avant admission. Repartir
directement sur la trajectoire d'avant l'édition perdrait la preuve
physique et les vérifications du calendrier.
[Phillips et Likhachev, maintien et transition dans les intervalles sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Pivtoraiko, Knepper et Kelly, raccord des états et primitives réalisables](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[LaValle, validation des trajectoires et des configurations](https://lavalle.pl/planning/ch5.pdf)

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

Le [pilote publie la collision et les observations ensemble](docs/studio.md#studio-regional-collision-publication).
Utiliser ces observations et les reçus conservés pour préparer
les raccords. Un changement de révision impose actuellement un
raccord dans le noyau, mais le raffinement le refuse si la pose
est déjà sur l'ancrage. Ce cas doit recevoir une qualification
physique explicite. Le calendrier attend deux phases par passage
et doit intégrer les raccords et les maintiens avant de réadmettre
la traversée. Le raffinement expose le raccord dans la séquence
préparée. Utiliser cette séquence pour prévoir les phases communes
et distinguer une transition dans la même fenêtre du transfert
protégé vers la fenêtre suivante.
