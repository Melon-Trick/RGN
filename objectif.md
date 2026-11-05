# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T18c : Ground physique sur plusieurs niveaux

### Contexte et exigences

U18–U21 demandent que les mondes avec relief et niveaux partagent
la recherche et la préparation physique. [T18b](docs/studio.md#studio-compound-journeys)
qualifie le corps composé en translation dans les parcours Ground
coplanaires et Volume de Studio. Ground expose des repères cardinaux
et une topologie avec hauteur. Les essais de construction et de
connexité existent. Ils ne suffisent pas à qualifier la distinction
des niveaux et leurs transitions physiques sous une autorité unique.

### Travail et critères de fin

1. Auditer GroundFrame, la localisation dans le maillage et les
   états du sampler. Sur deux supports superposés, les positions
   de référence, les identités de support et la topologie doivent
   rester distinctes. Aucune projection implicite ne doit sélectionner
   le mauvais étage. Comparer la couche par état, le plus proche
   voisin en 3D et un adaptateur topologique explicite.
2. Exercer les parcours natifs avec des étages qui se recouvrent en
   projection. Un mouvement sans capacité verticale doit refuser le
   transfert. Un mouvement fourni par l'hôte doit pouvoir proposer
   une liaison avec contacts, vitesses et balayage vérifiés, sous
   le même builder et l'autorité observée existante.
3. Vérifier le relief et le franchissement sous limites de profil.
   Qualifier un repère translaté et un axe vertical distinct, avec
   position, vitesse et gravité converties dans le même repère. Les
   limites du modèle et celles du provider doivent être observables
   séparément.
4. Exercer trois à cinq catégories ciblées, incluant les supports
   superposés, le transfert physique, le relief, le repère et les
   refus ou ressources. Vérifier les régressions Ground directes
   et consigner les limites de la qualification. Garder le noyau
   indépendant du Studio et de la physique Minecraft.

### Sources à confronter

[Recast/Detour](https://github.com/recastnavigation/recastnavigation)
pour la génération Ground et les couches de hauteur,
[OMPL State Validity Checking](https://ompl.kavrakilab.org/stateValidation.html)
pour la séparation entre espace d'états et validité du mouvement,
et [LaValle, §5.3.4](https://lavalle.pl/planning/ch5.pdf) pour la
couverture continue d'une transition. Les preuves locales existantes
sont dans [Ground public](docs/kernel.md#ground-public-t08) et le
[backlog des dimensions](remaining.md).

### Décision P01 — États distincts et transfert vérifié

Le premier corpus retient le repère cardinal existant. Le maillage
conserve les hauteurs et le sampler rattache chaque polygone plat
à son support physique par une plage verticale bornée. Les ancres
portent position, vitesse et support sans projection de requête.
La topologie reste une preuve de connexité des polygones. Une
transition de mouvement dépend en plus du modèle et du balayage.
Ajouter un indice d'étage parallèle aux états du noyau dupliquerait
l'identité du support. Choisir un point en 3D par proximité pourrait
changer l'étage ou la hauteur demandée. Inventer une arête de mesh
pour le transfert effacerait sa preuve physique. La représentation
des couches de [Recast](https://recastnav.com/group__recast.html),
la frontière état/mouvement d'[OMPL](https://ompl.kavrakilab.org/stateValidation.html)
et la validation continue de [LaValle](https://lavalle.pl/planning/ch5.pdf)
motivent ces choix indépendants.

L'hôte d'essai utilise deux supports plats qui se recouvrent et un
palier bas débordant. La translation sur support est plane. Le
transfert déclaré descend par l'extérieur du palier haut. La
composante verticale est balistique sous gravité uniforme, avec
vitesses de décollage et de réception déclarées. La concavité
permet de borner le premier intervalle au-dessus du palier haut.
Une enveloppe de trajectoire sur la seconde moitié prouve que le
corps quitte le palier avant de descendre sous lui. La surface
basse reste sous la trajectoire entière. Cette preuve suffit à
la capacité annoncée par l'hôte d'essai. Elle n'est pas un
validateur de terrains arbitraires ni de corps en rotation.
L'hôte intègre l'accélération horizontale cubique et la gravité
verticale à partir de l'état observé. Le contact final est retrouvé
sur la surface intégrée avant d'appliquer l'impulsion de réception.
Les équations verticales sont celles du
[NASA Glenn Research Center](https://www1.grc.nasa.gov/beginners-guide-to-aeronautics/ballistic-flight-equations/).
La composante horizontale est commandée et suit un modèle
distinct. Voir aussi [Baraff](https://www.cs.cmu.edu/~baraff/sigcourse/notesd1.pdf)
pour la dynamique du corps et [LaValle](https://lavalle.pl/planning/ch13.pdf)
pour la distinction entre état et commande en planification physique.

### Prochaine action

[D77](docs/kernel.md#ground-physical-levels) démontre les paliers
superposés, le transfert descendant et le repère translaté à
verticale −Z sous la même autorité. Neuf tests ciblés passent sur
Windows et Linux, dont quatre également sous ASan/UBSan.

Exercer une rampe de pente connue et une marche sur des scènes
distinctes. Les régressions `ground-parameters` mesurent déjà
l'effet de `maximumSlopeDegrees` et `maximumClimb` sur le maillage.
Conserver cette preuve distincte d'un mouvement préparé. Choisir
une projection de contact hôte avec preuve continue sur la rampe,
puis comparer le profil qui accepte le mouvement et celui qui
le refuse à provider inchangé. Pour la marche, établir ce que
la connexité autorise à proposer et ce que le corps peut exécuter.
Confronter [rcConfig](https://recastnav.com/structrcConfig.html),
[la planification par contact de Tedrake](https://underactuated.mit.edu/contact.html)
et [les contraintes de non-pénétration de Baraff](https://www.cs.cmu.edu/~baraff/sigcourse/notesd2.pdf).
