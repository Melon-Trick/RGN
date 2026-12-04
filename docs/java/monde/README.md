# Monde, corps et mouvements

## Le contrat de l'application hôte

Choisissez les unités, l'axe vertical, le point de référence du corps et une identité `long` pour chaque corps. Décrivez un état avec `State(Vec3 position, Vec3 velocity, OptionalLong support, long hostState)`. L'absence de support a un sens propre. Une vitesse, un état opaque ou un support différents peuvent changer les transitions disponibles à position égale.

Conservez une `Revision` pour chaque identité de monde, géométrie, source, profil et requête concernée. Une révision change quand les données qui fondent la décision changent. Montrez au noyau une vue cohérente pendant un appel. Les callbacks synchrones ne réentrent pas dans le propriétaire JNI qui les appelle. Les objets de contexte, les sinks et les vues empruntées expirent à la fin de leur appel.

## Entrées de géométrie

| Besoin | DSL ou entrée publique | Donnée essentielle |
| --- | --- | --- |
| Agent au sol | `GroundNavigation.World`, `GroundRequest.Mesh`, `GroundHost` | Triangles monde, cadre, support canonique et validation |
| Partager un maillage | `GroundMesh` et la source Ground de `NavigationContext` | Maillage natif fermé explicitement, politique de sampling |
| Agent dans l'espace | `VolumeNavigation`, `VolumeProvider`, `VolumeGeometry`, `VolumeHost` | Classification des boîtes et validation volumique |
| Trajet sous plusieurs contraintes | `MixedNavigation` et `NavigationSourceComposition` | Domaines d'extrémités, ports, repères et transferts déclarés |
| Géométrie par zones | `RegionalGeometry`, `RegionalWorld` et `RegionalStreaming` | Révisions de région, placement et politique de résidence |

### Ground dans une zone

Dans `GroundRequest.Mesh`, donnez des triangles monde avec une normale vers la surface praticable. Fournissez une origine locale, un des six axes de `GroundRequest.Up` et les bornes locales qui contiennent les triangles. La résolution horizontale et verticale décide des passages mesurables. Le gabarit, la pente, les marches autorisées et les seuils de contours affectent le navmesh. Si votre application possède déjà des polygones, les structures d'import de `GroundMesh` permettent de fournir la topologie au lieu de reconstruire les voxels.

`GroundHost.sample` choisit l'état canonique lié au point et au polygone fournis. Renvoyez `READY` avec une valeur, `ABSENT` pour un emplacement qui n'en possède pas, ou un refus explicite sous quota. Le callback `MovementValidator.validate` reçoit l'enveloppe de la phase. Validez le vrai corps sur le sweep et ses contacts. L'exemple [GroundPlan](../demarrage/exemples/GroundPlan.java) connaît exactement le rectangle de sol. Dans un jeu, la source de vérité est la géométrie de collision de la version courante.

### Volume et terrains mixtes

Avec `VolumeGeometry`, classifiez chaque boîte dans le cadre annoncé comme libre, bloquée ou mixte. RGN ne raffine que les zones dont la représentation a besoin, sous les plafonds donnés. Le callback de collision du `VolumeHost` doit tenir compte du corps entier. Le centre libre d'une feuille n'implique pas que le rotor, la capsule ou la charge reste dans l'espace libre. Les variantes d'état de `VolumeRequest` enrichissent les points du volume avec des vitesses ou états hôte distincts.

Pour un trajet sol–air–sol, incluez les deux sources dans `NavigationSourceComposition`. Déclarez chaque port de départ/arrivée, la liaison, son modèle et la durée autorisée. Donnez des états d'extrémité dans le cadre du domaine demandé. Les phases publiées utilisent le cadre commun du propriétaire. Ne reliez deux surfaces superposées que lorsque l'hôte peut atteindre l'autre.

- Pour un jeu 2D, représentez le plan de jeu et imposez les degrés de liberté dans l'adaptateur de monde ou de mouvement.
- Pour une surface 2,5D, gardez le support et la hauteur dans les états Ground.
- Pour un monde 3D libre, définissez des limites Volume et validez les dimensions/l'orientation de votre agent.

## Catalogue de mouvements

Choisissez la forme adaptée à ce que sait l'hôte.

| Option | Quand l'utiliser | API |
| --- | --- | --- |
| Cubique | Positions/vitesses d'extrémité et paramètres cinématiques connus | `CubicMovement`, `MovementDescription` |
| Séquence ou échantillons | Phases d'une manœuvre déjà données par le jeu | `SampledMovement`, `SampledMovementStep`, `MovementPreparation` |
| Modèle propriétaire de l'hôte | Prévoir, échantillonner et borner une trajectoire selon votre simulateur | `HostMovementModel`, `MovementModel` |
| Catalogue partagé | Lier des noms métier, modèles et révisions à la sélection du profil | `MovementCatalogue`, `NavigationProfile.NamedMove` ou `HostedMove` |

Dans un profil composé, déclarez une liste disponible et sélectionnez explicitement les clés autorisées. Exemple de situation. Le profil d'un agent lourd active `surface` et un franchissement court. Un agent équipé active aussi `saut-assiste`. Les deux utilisent les mêmes requêtes de terrain et les valeurs physiques propres à leur corps. Le rôle d'une clé est de sélectionner une déclaration. La réalisation se décide dans le modèle et la validation.

Séparez :

- **Capacité** du modèle, avec bornes de vitesse, accélération, distance et durée.
- **Génération**, avec distances et durées énumérées pour la recherche.
- **Objectif**, avec coûts et préférences. Une priorité sert à départager certains candidats.
- **Permission**, avec sélection du profil et possibilités de surcharges autorisées.

## Régler les modes de mouvement

| Réglage | Usage |
| --- | --- |
| `MovementMetric.SPATIAL` | La métrique utilise la norme spatiale. Exemple, une translation de drone dans le volume. |
| `MovementMetric.GRAVITY_PLANE` | La métrique projette dans le plan orthogonal à la gravité. Exemple, mesurer la portée au sol quand l'altitude a son propre contrat. |
| `Contact.CONTINUOUS_SUPPORT` | Le support doit rester établi sur la phase entière. Exemple, approche sur un sol continu. |
| `Contact.ENDPOINT_SUPPORT` | La règle de contact porte sur les extrémités, selon la politique de support donnée. |
| `Contact.TAKEOFF_AND_LANDING` | La phase comporte un départ et un retour de support à valider avec le monde et la trajectoire. |
| `EndpointSupport.ANY`, `REQUIRED`, `FORBIDDEN` | Déclarer le support permis, obligatoire ou interdit aux extrémités selon la politique du mouvement. |

La métrique de portée ne remplace jamais le balayage physique. Pour des vitesses initiales et terminales différentes, fournissez les états et éventuels transferts admissibles. Une pose requiert une observation et un modèle capable de conserver l'orientation nécessaire au corps.


## Écrire les callbacks

- Retournez des statuts explicites. `WORK_LIMIT` signifie que le callback n'a pas terminé son travail. Une énumération tronquée ne doit pas se faire passer pour une énumération complète.
- Consommez ou déclarez les crédits selon l'interface. Les résultats d'un callback incluent le coût demandé par le contrat. Aucun calcul externe illimité ne doit se cacher derrière un crédit symbolique.
- Pour les contacts continus, vérifiez le support entre les extrémités. Pour les traversées échantillonnées, donnez une enveloppe correcte entre les points.
- Respectez la durée de vie native. En mode direct, travaillez sur le thread propriétaire. Fermez les modèles/captures lorsque leur utilisation a pris fin. Appliquez l'ordre d'ouverture/fermeture montré par le banc de la famille concernée.
- Gardez un snapshot stable pour le calcul et utilisez le monde courant pour admettre ou confirmer un déplacement en cours.

[Exemple Volume](../../../modules/rgn-java-bindings/src/test/java/rgn/VolumeContract.java) ·
[Exécution et validation Ground](../../../modules/rgn-java-bindings/src/test/java/rgn/GroundExecutionContract.java) ·
[Modèles fournis à un catalogue](../../../modules/rgn-java-bindings/src/test/java/rgn/ProfileCompositionContract.java).
