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

### Prochaine action

Cartographier les consommateurs de `bodyHalf` et les contrôles du corps
avant et après l'intégration. Définir la représentation bornée du corps
et le partage des contrôles avec la scène à une boîte existante.
