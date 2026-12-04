# Monde, corps et mouvements

## Définir les conventions de l'hôte

Utilisez les mêmes unités pour coordonnées doubles, vitesses, accélérations, durées et gravité. RGN conserve les unités fournies. Fixez le centre de référence du corps et la convention de transformation de chaque source. `Vec3`, `Aabb` et `Triangle` décrivent la géométrie. `MovementState` associe position, vitesse, support facultatif et état opaque de l'hôte. Deux positions identiques peuvent correspondre à des états de recherche différents.

Une `SourceRevision` associe identité et révision. La révision couvre la géométrie et les règles qui affectent la requête concernée. Conservez les snapshots immuables pendant leur usage. Un changement de corps, de sémantique d'état ou de discrétisation peut exiger une nouvelle identité de source. En particulier, un numéro de polygone d'un maillage reconstruit ne prouve aucune correspondance avec l'ancien.

## Choisir une représentation spatiale

| Source | Données d'entrée | Exemple d'usage |
| --- | --- | --- |
| Ground construit | Triangles orientés dans le monde, enveloppe locale, `GroundFrame`, `GroundSettings` et limites | Personnages au sol, étages, ouvertures et obstacles |
| Ground importé | Sommets locaux doubles, polygones, arêtes et adjacences | Navmesh produit par votre moteur ou importé par tuile |
| Volume sparse | `VolumeGeometry::classify` sur des boîtes locales, domaine et profondeur | Robot aérien, espace libre ou monde à obstacles |
| Source déclarée | États et transitions avec un modèle et une durée admissibles | Portes, ascenseurs, sauts conçus et liaisons particulières |
| Composition | Sources Ground et Volume, ports et transitions déclarés, transformation vers un cadre commun | Décollage et atterrissage, changement d'espace de mouvement |

### Ground

`RecastGroundBuilder::build` prépare un maillage à partir de triangles. La normale issue de l'ordre des sommets doit correspondre à la surface attendue. Le repère utilise l'un des six axes cardinaux pour le haut et conserve un origine locale. Choisissez des bornes qui contiennent l'entrée et une résolution adaptée à la plus petite ouverture utile. `cellSize` et `cellHeight` règlent la discrétisation. La hauteur et le rayon du corps, la pente maximale, le franchissement et les seuils de contours/régions déterminent la surface générée. Recast peut arrondir les mesures sur sa grille. Validez toujours un passage à la limite du gabarit dans le modèle de collision réel.

`importGroundMesh` vérifie et copie la topologie. Les sommets, centres et arêtes sont locaux au repère. Une adjacence orientée est possible dans les données importées. Certaines passes, dont le Funnel, demandent une topologie plus restrictive. `GroundSearchSpace` permet une recherche purement topologique entre polygones. Pour planifier un corps, passez par `NavigationBuilder::ground` et fournissez un `GroundStateSampler`. Le sampler rattache une position candidate à un état canonique avec une référence de support. Respectez le plafond de projection. Une petite distance jusqu'au polygone ne garantit aucun support pour un pied ou un véhicule.

**Situation.** Deux étages se chevauchent sur la carte. Gardez les références de support distinctes, conservez leurs hauteurs et échantillonnez dans le bon polygone. Déclarez une action ou une adjacence effectivement réalisable pour changer d'étage.

### Volume

`SparseVolumeBuilder` part d'une boîte bornée et raffine les cellules mixtes sous un maximum de profondeur, de cellules, de mémoire et de travail. Fournissez une classification conservatrice. Des cellules homogènes libres ou bloquées peuvent rester grossières. `VolumeSearchSpace` explore la géométrie. Dans un plan physique, `NavigationBuilder::volume` reçoit les variantes d'état à proposer aux feuilles libres, par exemple plusieurs vitesses au même centre. Les points initial et final sont explicitement demandés, puis validés.

Une cellule libre décrit une disponibilité géométrique. L'hôte doit encore valider le volume balayé par le véritable corps, sa marge et ses contacts. Pour des transformations régionales, assurez-vous que les vues locales et communes désignent la même géométrie et respectent l'erreur de représentation autorisée.

### Deux dimensions, surfaces et espace libre

- **2D**. Choisissez un plan, contraignez les états et les commandes à ses axes, et donnez à l'hôte les règles de collision dans ce plan.
- **2,5D**. Utilisez Ground avec altitude et support explicites. Une projection horizontale sert à certains calculs, comme le Funnel plan, sans perdre la hauteur des états physiques.
- **3D**. Utilisez Volume pour des mouvements dans tout l'espace. Donnez orientation et pose à la validation lorsque le corps en dépend. Mélangez Ground et Volume seulement avec des transferts qualifiés.

## Déclarer ce que le corps sait faire

Le corps est une identité `MovementBody`. L'hôte lui associe son gabarit, ses masses ou limites utiles, sa vitesse et ses contacts selon le modèle. Trois familles couvrent les intégrations principales.

| Famille | API et contrat | Exemple |
| --- | --- | --- |
| Cubique générique | `MovementBuilder` produit une description avec métrique, bornes cinématiques, coût, contacts et transferts | Translation guidée entre deux états, avec vitesses aux extrémités |
| Trajectoire échantillonnée | `sampled_movement.h` et la source déclarée. Fournissez les états, temps et enveloppes autorisés | Saut simulé ou action exportée d'un système d'animation |
| Modèle hôte | Implémentez `MovementModel`. Prévision, échantillonnage et enveloppes conservatrices qualifient la réalisation | Locomotion d'un véhicule, impulsion ou franchissement spécifique |

Le catalogue `MovementCatalogueBuilder` associe clé, révision, description/modèle et choix de durée ou d'horizon de génération. Le profil choisit ses clés. Pour un dash, déclarez par exemple sa durée, la plage de vitesse autorisée, la façon d'obtenir ses états, sa politique de support et son prix. Utilisez des noms et des règles propres au jeu. Un type métier peut distinguer un saut chargé et un saut normal par état opaque, modèle, coût ou génération permise.

La distance de génération décide quelles arêtes seront proposées. Les limites cinématiques décident quelles arêtes sont réalisables. Le coût de mouvement sélectionne parmi les arêtes admissibles. Augmenter une priorité ou baisser un coût ne relâche aucune limite physique.

## Régler les modes de mouvement

| Réglage | Usage |
| --- | --- |
| `MovementMetric::spatial` | La métrique utilise la norme spatiale. Exemple, une translation de drone dans le volume. |
| `MovementMetric::gravityPlane` | La métrique projette dans le plan orthogonal à la gravité. Exemple, mesurer la portée au sol quand l'altitude a son propre contrat. |
| `MovementContact::continuousSupport` | Le support doit rester établi sur la phase entière. Exemple, approche sur un sol continu. |
| `MovementContact::endpointSupport` | La règle de contact porte sur les extrémités, selon la politique de support donnée. |
| `MovementContact::takeoffAndLanding` | La phase comporte un départ et un retour de support à valider avec le monde et la trajectoire. |
| `EndpointSupport::any`, `required`, `forbidden` | Déclarer le support permis, obligatoire ou interdit aux extrémités selon la politique du mouvement. |

La métrique de portée ne remplace jamais le balayage physique. Pour des vitesses initiales et terminales différentes, fournissez les états et éventuels transferts admissibles. Une pose requiert une observation et un modèle capable de conserver l'orientation nécessaire au corps.


## Valider une phase

`MovementWorld` représente le monde, la gravité et les contrôles du corps. `prepareMovement` prédit une phase, vérifie ses extrémités, puis demande une preuve de couverture de sa réalisation. Une position de référence peut désigner les pieds, un centre ou un point de châssis. Développez en conséquence son enveloppe sur le corps réel.

- Vérifiez toute la trajectoire selon ses propriétés de borne, y compris les portions entre échantillons, les orientations et les transitions de support.
- Donnez une enveloppe conservatrice. Si une boîte grossière croise un obstacle, subdivisez sous quota ou refusez. Un test des deux extrémités ne couvre pas le balayage.
- Utilisez les politiques de contact et d'extrémité pour distinguer mouvement sur support continu, décollage et atterrissage. Un support est une donnée observée ou établie dans le monde hôte.
- Pour une fermeture de porte, changez la révision du monde. Faites réparer ou réadmettre la proposition avec la mise à jour décrite dans [Navigation](../navigation/README.md).
- Une phase validée reste une proposition. L'autorité confirme l'exécution via [le protocole observé](../controle/README.md#exécution-observée).

**Exemples complets**. Le [consommateur CMake](../../../modules/rgn-kernel/tests/package/main.cpp) construit Ground et Volume, déclare un modèle et ouvre des plans. Les [contrats de mouvement](../../../modules/rgn-kernel/tests/movement_tests.cpp) démontrent les refus physiques. Les [contrats de parcours](../../../modules/rgn-kernel/tests/journey_tests.cpp) illustrent les sources et états de recherche.
