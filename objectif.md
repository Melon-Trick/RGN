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

### Prochaine action

[D75](docs/studio.md#studio-body-boxes) qualifie le stockage des formes,
le balayage commun à la préparation et à l'intégration, ainsi que le
refus de couverture et d'allocation. Les 25 tests ciblés passent par OS.
Quatre cas Studio passent sous ASan/UBSan.

Raccorder la forme canonique à PreviewDefinition puis à PreviewScene
et SceneJourney. Les catalogues existants `preview` et `volume`
construisent aujourd'hui leur `bodyHalf` via CMake. Le rendu, la
pose initiale, les cibles de scénario, le plan de contact Ground
et l'admission d'une édition utilisent aussi cette valeur. Réutiliser
le contrôle du corps au moment de publier une édition. Vérifier la
cohérence des anciennes scènes et du repère avant de qualifier un
parcours composé Ground et un parcours Volume.
