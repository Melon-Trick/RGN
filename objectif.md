# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T18b : formes composées dans les parcours natifs et Studio

### Contexte et exigences

U18–U21 demandent un corps hôte explicite, une validation physique commune
et des domaines sans moteur dupliqué. [D73](docs/kernel.md#compound-body-search)
et [D74](docs/kernel.md#compound-body-rotation) ont démontré le changement de
route et l'admission avec des formes locales dans un graphe contrôlé.
Ground et Volume transmettent déjà la même identité de corps. Studio
construit, dessine et valide encore une seule boîte centrée. Le test
analytique de rotation garde sa portée propre.

### Travail et critères de fin

1. Auditer les propriétaires de la forme dans PreviewScene, SceneJourney,
   SceneWorld, BoxBodyWorld et le rendu. Définir le repère des formes
   locales, le lien entre origine de mouvement et support, les quotas
   de stockage/travail et le traitement des anciennes scènes à une
   boîte. Comparer la fusion, le balayage par forme et la délégation
   complète au moteur physique hôte. Justifier le choix avant de coder.
2. Qualifier des corps composés à orientation fixe dans les parcours
   Studio qui génèrent réellement leurs propositions par Ground et Volume.
   Un changement de dimensions ou de décalage doit pouvoir modifier le
   chemin préparé sans mutation de l'identité du corps ni nouvelle stratégie.
   Vérifier l'admission puis le mouvement réellement observé. Si un corps
   sur support dépasse les hypothèses de la démo, le refus doit être explicite.
3. Partager la validation géométrique entre trajectoire proposée et
   trajectoire intégrée. Vérifier les marges continues, les révisions,
   l'édition et le refus sous quotas, y compris quand la géométrie est
   incertaine. Ne jamais certifier une collision à partir d'une seule
   enveloppe chevauchante, ni accepter une forme non examinée.
4. Exercer trois à cinq catégories ciblées sur la représentation et le
   repère, le parcours Ground, le parcours Volume, l'admission/édition
   et les ressources. Réutiliser les arbres de build configurés. Montrer
   dans Studio les formes qui participent à la validation si le rendu est
   modifié, avec une capture bornée dans l'arbre de validation.

### Sources à confronter

[PhysX, Rigid Body Collision](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/RigidBodyCollision.html)
pour les formes portées par un acteur,
[Box2D, Simulation](https://box2d.org/documentation/md_simulation.html)
pour le modèle de propriété des formes et
[LaValle, §5.3.4](https://lavalle.pl/planning/ch5.pdf) pour la couverture
du mouvement et l'intérêt des bornes adaptatives. Examiner les preuves
existantes de [domaine Studio](docs/studio.md#couverture-physique-du-domaine--t16b)
et les règles de révision d'un parcours avant de choisir les mécanismes.

### Décision P01 — Géométrie locale immuable et balayage partagé

Garder les boîtes locales sous un seul corps. Le stockage d'une boîte
reste en ligne. Au-delà, la liste est copiée sous un plafond fourni
par l'hôte et partagée en lecture entre les propriétaires. L'enveloppe
fusionnée suffit au contrôle d'inclusion dans le domaine rectangulaire
connu. Face aux obstacles, elle boucherait les vides entre formes.
Réutiliser la subdivision par intervalles avec une boîte par forme.
L'autre option serait un moteur de collision externe, adapté à d'autres
formes et rotations, mais inutile pour les translations de Studio et
contraire à son modèle physique de développement indépendant. Les trois
sources ci-dessus motivent la séparation forme, corps et trajectoire.

La même validation traite la demande et la trajectoire intégrée. À
chaque intervalle, les bornes extérieures prouvent la séparation.
Une borne intérieure au temps médian prouve le contact seulement si
elle chevauche l'obstacle. Sinon, subdiviser sous les quotas existants.
S126 motive les vérifications entre poses. S52 décrit les arrondis
vers l'extérieur pour les inclusions, et S114 la séparation des
filtres par intervalles et des tests fins. Voir le
[catalogue des sources](docs/research/refoundation_sources.md).
Un échantillon arrondi pris comme position exacte peut mal classer un
contact à une ULP. Un chevauchement de la seule borne extérieure ne
prouve rien. Une marge qui demeure indécidable produit un refus de
couverture. Chaque forme et chaque paire testée ont un débit de travail.
Ce premier lot garde la translation des boîtes alignées, sans rotation.

### Décision P02 — Une forme de scène et une édition sous révision

`PreviewDefinition` porte directement la liste immuable. Le catalogue
décode soit `bodyHalf` vers une boîte centrée, soit `bodyParts` vers des
boîtes locales, avec exactement une représentation renseignée.
La scène compte le stockage des boîtes dans son quota existant.
Le rendu utilise la position observée et les parties du corps. Il
vérifie la quantité de sommets avant la soumission.

Ground conserve son support ponctuel et ses surfaces coplanaires.
Le bas du corps fixe la distance du point de référence au sol. Une
partie à ce niveau doit couvrir le point de référence horizontal.
Les capacités du navmesh restent des paramètres du provider et la
validation hôte juge chaque transition. Volume conserve le même repère
local que son provider. Aucun décalage de forme n'est traité comme un
nouvel agent. Voir [PhysX PxShape](https://nvidia-omniverse.github.io/PhysX/physx/5.4.0/_api_build/class_px_shape.html)
pour la pose relative au corps, [Box2D Simulation](https://box2d.org/documentation/md_simulation.html)
pour les formes et l'état de l'acteur, et S125
[Baraff](https://www.cs.cmu.edu/~baraff/sigcourse/notesd1.pdf) pour le
lien entre repère du corps et géométrie. La démo ne recalcule ni centre
de masse ni inertie à partir des boîtes.

Une édition peut remplacer la géométrie sous le même identifiant
après libération de l'autorité et validation de la pose courante
par le balayage à durée nulle. Elle utilise un budget propre à
l'action d'édition, plafonné par la configuration physique candidate.
Le support Ground refuse un changement du plan du point de référence.
S126 motive le contrôle à la frontière d'admission. Garder toute forme
figée simplifierait l'édition mais empêcherait la replanification avec
la nouvelle hitbox. Publier une forme en mouvement exigerait un modèle
de transition et de contact que la démo ne fournit pas.

### Décision P03 — Conserver l'incertitude jusqu'à la fin du balayage

Le parcours Ground composé a isolé un bord indécidable à la
profondeur maximale, juste avant un autre intervalle encore à visiter.
Abandonner au premier bord peut masquer une collision démontrable.
Conserver ce défaut de couverture, poursuivre sous le même quota et
refuser pour collision dès qu'une borne intérieure la prouve. Un
balayage sans témoin reste indécidable si un intervalle l'est.
La borne ponctuelle du centre permet de s'arrêter sans subdivision
pour une pose fixe. S126 motive le raisonnement sur tout le chemin,
S52 borne l'incertitude numérique et S114 sépare l'enveloppe du
témoin de collision. Transformer l'incertitude en collision ou en
séparation modifierait les garanties de recherche et d'admission.

### Décision P04 — Préserver les additions exactes des bornes

Ground a aussi proposé un trajet de cote constante `-1000.5`.
Le bord de la forme à `+0.125` touche exactement l'obstacle à
`-1000.375`. Rétrécir systématiquement la borne intérieure d'une
ULP perd ce contact. Pour la somme d'une coordonnée et d'un décalage,
conserver le résultat exact lorsque le résidu FastTwoSum vaut zéro.
Sinon, décaler uniquement la borne requise par le signe du résidu.
Le calcul est à précision binaire arrondie au plus proche, sans
réassociation et avec sous-flux graduel. Un résultat non fini reste
invalide. Voir
[Ogita, Rump et Oishi](https://doi.org/10.1137/030601818),
[Shewchuk](https://people.eecs.berkeley.edu/~jrs/papers/robustr.pdf)
et [Kahan](https://people.eecs.berkeley.edu/~wkahan/Mindless.pdf)
pour la transformation exacte et l'inclusion par arrondis dirigés.
Une tolérance géométrique ou un changement de la carte masquerait
le contact. La preuve conserve aussi le refus quand la séparation
est inférieure à une ULP et que les intervalles ne la tranchent pas.

### Qualification et suite

[D75](docs/studio.md#studio-body-boxes) qualifie le stockage, le
balayage commun et les refus de couverture et d'allocation.
[D76](docs/studio.md#studio-compound-journeys) raccorde la forme
unique de scène au contrôle et au rendu. Les parcours natifs
Ground et Volume changent de route sous la même identité du corps,
puis atteignent la cible. La publication refuse la collision sur la
forme ajoutée et le quota nul. La capture Volume vérifie les deux
formes visibles. Vingt-cinq tests Studio, cinq régressions du noyau
sur Windows/Linux et cinq cas sous ASan/UBSan passent.

Passer à la qualification de Ground avec relief et niveaux, au-delà
du support coplanaire de la démonstration. Garder les limites de ce
corpus dans le backlog et le contrat hôte générique dans le noyau.
