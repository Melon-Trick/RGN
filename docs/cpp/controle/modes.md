# Catalogue des modes

Les modes de steering produisent une préférence locale. Composez-les par le [DSL de contrôle](README.md), puis préparez et admettez le mouvement. Les réglages de vitesse, rayons, poids, prévision, accélération et temps de réponse appartiennent au profil. Un calcul refusé doit rester visible dans le rapport.

## Primitives de steering

Les constantes ci-dessous vivent dans rgn/motion/steering.h. Les rôles indiquent la contribution principale dans une recette.

| Constante C++ | Rôle | Choix et résultat |
| --- | --- | --- |
| `steeringAlgorithms::stop` | Linéaire | Préférence d'arrêt dans la limite d'accélération. À distinguer d'une interruption confirmée. |
| `steeringAlgorithms::seek` | Linéaire | Se diriger vers un point, avec la vitesse bornée par le profil. Pour un point intermédiaire. |
| `steeringAlgorithms::arrive` | Linéaire | Ralentir en entrant dans le rayon d'approche et atteindre la zone d'arrivée. Pour une fin de trajet. |
| `steeringAlgorithms::flee` | Linéaire | S'éloigner d'une position dangereuse selon la distance de sécurité configurée. |
| `steeringAlgorithms::matchVelocity` | Linéaire | Rapprocher sa vitesse de celle d'une cible observée sans chercher sa position. |
| `steeringAlgorithms::pursue` | Linéaire | Poursuivre une position de cible anticipée sur un horizon borné. |
| `steeringAlgorithms::evade` | Linéaire | S'éloigner de la position prédite de la menace, avec observations fraîches et horizon borné. |
| `steeringAlgorithms::intercept` | Linéaire | Viser un point et un temps de rencontre faisables pour le modèle de prédiction demandé. |
| `steeringAlgorithms::leadTarget` | Linéaire | Viser en avance sur la cible. La variante accélérée demande une estimation et des limites explicites. |
| `steeringAlgorithms::rendezvous` | Linéaire | Réduire l'écart de position et de vitesse pour rejoindre un mobile avec une vitesse compatible. |
| `steeringAlgorithms::spring` | Linéaire | Rappel et amortissement sur les écarts de mouvement. Régler la réponse selon le pas et les saturations. |
| `steeringAlgorithms::elasticFollow` | Radial | Rappel amorti selon la séparation radiale, associable à un terme tangentiel. |
| `steeringAlgorithms::maintainRange` | Radial | Corriger vers une distance préférée par rapport à la cible. |
| `steeringAlgorithms::maintainBand` | Radial | Corriger hors de l'intervalle de distances. Le terme de correction de bande s'efface à l'intérieur. |
| `steeringAlgorithms::strafe` | Tangentiel | Se décaler latéralement par rapport à une cible dans le plan fourni. |
| `steeringAlgorithms::orbit` | Linéaire | Combiner avance tangentielle et rappel vers un rayon autour d'une cible. |
| `steeringAlgorithms::ellipticOrbit` | Linéaire | Suivre une référence elliptique dans un repère observé. Fournir axes et dimensions de l'ellipse. |
| `steeringAlgorithms::maintainPlane` | Normal | Corriger la distance signée à un plan. Exemple, maintenir un écart de sécurité par rapport à un guide. |
| `steeringAlgorithms::moveDirection` | Drive | Demander un mouvement selon une direction et une vitesse configurées. |
| `steeringAlgorithms::moveVelocity` | Drive | Demander un vecteur de vitesse explicite, soumis aux bornes. |
| `steeringAlgorithms::accelerate` | Drive | Appliquer une préférence d'accélération le long d'une direction. |
| `steeringAlgorithms::matchAcceleration` | Drive | Suivre une accélération cible vectorielle dans les limites du contrôleur. |
| `steeringAlgorithms::brake` | Drive | Réduire une vitesse observée selon la cible et les limites de freinage. |
| `steeringAlgorithms::coast` | Drive passif | Conserver une intention de translation passive. Un rôle qui exige une correction active refuse ce choix. |
| `steeringAlgorithms::faceTarget` | Regard | Orienter vers une cible de regard. Donnez le plan ou le repère et la pose nécessaires. |
| `steeringAlgorithms::faceVelocity` | Regard | Orienter vers la direction de la vitesse observée. Traiter le cas où elle ne définit aucune direction. |
| `steeringAlgorithms::lookAhead` | Regard | Regarder une cible anticipée fournie par le guide ou l'observation. Utile avant un virage. |
| `steeringAlgorithms::matchAttitude` | Regard | Rapprocher l'attitude de celle observée sur une référence. |
| `steeringAlgorithms::alignOrientation` | Regard | Aligner l'orientation sur le cadre cible en respectant les axes et limites angulaires. |
| `steeringAlgorithms::matchAngularVelocity` | Regard | Rapprocher la vitesse angulaire d'une valeur cible dans le cadre annoncé. |

Les modes visant une cible mobile sont sensibles à la fraîcheur, à l'horizon et aux hypothèses de prédiction. Préférez une courte anticipation validée à une longue projection qui dépasserait les observations. Pour un arrêt réel, exécutez le protocole d'arrêt de l'autorité. Un mode radial et un mode tangentiel permettent de suivre une distance et de se décaler ensemble, avec une gestion cohérente des unités et du plan.

## Choix de composition

| Choix | Dans quel cas |
| --- | --- |
| Primitive seule | La position ou vitesse cible est directement connue. |
| Contribution pondérée | Plusieurs propositions partagent un même rôle compatible. Vérifier limites, poids et résidu. |
| Recette | Les axes ont des rôles distincts et des paramètres conjoints, par exemple distance et regard. |
| Programme à gardes | Plusieurs recettes sont possibles, mais une branche doit être choisie pour cet état observé. |
| Suivi adaptatif | La distance du point de guide varie selon la vitesse, le virage et les limites du profil. |
| Préférence avec évitement | Le choix est corrigé par l'observation des voisins avant la préparation physique. |

Une garde peut tenir compte de relations d'état, de la présence d'un support ou d'une mesure telle que la distance, selon le builder public de la garde. Déclarez une branche de secours quand votre programme sait quoi faire si aucune condition ne convient. Une donnée absente et une condition fausse peuvent conduire à des résultats différents. Une recette ne peut activer deux corrections incompatibles sur le même axe.

## Services guidés et collectifs

| Famille | API | Situation |
| --- | --- | --- |
| Champ de vecteurs, champ de destination et flux sur surface | `steering_field.h` | Projeter une préférence provenant d'un champ ou d'une surface. Vérifier cellule, epoch et disponibilité avant de suivre. |
| Plans de surface, terrain, grimpe | `surface_steering.h` | Suivre un plan observé, adapter l'altitude au relief ou demander une direction de grimpe sur un support réellement disponible. |
| Couloir, voie et centrage | `steering_section.h` | Produire une préférence latérale à partir des sections déclarées. Une trajectoire sûre garde les limites et choix du modèle hôte. |
| Côté et passage | `passing_side.h` | Conserver le côté déclaré ou évaluer un passage gauche/droite sur un guide versionné. |
| File | `queue.h` | Utiliser le prédécesseur ou l'ordre observé pour avancer ou ralentir. L'hôte décide de la permanence de l'ordre. |
| Cession de passage | `yield.h` | Approcher la zone d'attente, céder, maintenir ou reprendre après la libération de l'interaction et le contrôle de zone. |
| Dépassement et insertion | `traffic_steering.h` | Déporter, dépasser, revenir dans la voie, adapter la vitesse au flux puis rejoindre une ouverture observée. |
| Formation | `formation.h` | Construire centre, slots, affectations et emplacement libre dans un repère observé, avec contrôle d'epoch et de population. |
| Groupe cohésif | `flock.h` | Calculer cohésion, alignement et séparation comme préférences. Combiner avec la validation et l'évitement physique. |
| Cibles et exploration | `steering.h` | Résoudre une cible anticipée, interception, offset, pose, piste, région, errance ou point échantillonné. Ces helpers préparent des entrées au steering. |

Pour traverser une foule, séparez les étapes. Le champ peut guider vers la destination, le steering choisit une préférence locale, le voisinage et l'évitement ajustent la préférence, et la phase physique passe les contrôles d'exécution. Un agent qui reçoit le droit d'utiliser un passage doit encore respecter l'enveloppe et la validité du permis.

## Modes de lissage

| Sélection | Effet et limites |
| --- | --- |
| `smoothingAlgorithms::greedyShortcut` | Essaie des raccords couvrant plusieurs phases, dans une fenêtre bornée. Sert à supprimer des détours quand le modèle accepte le segment. |
| `smoothingAlgorithms::catmullRom` | Calcule de nouveaux nœuds et tangentes à partir de voisins locaux. Utile pour adoucir un tracé, sous réserve de marge et de validation entre les points. |
| `smoothingAlgorithms::gradientDescent` | Optimise un compromis de régularité et fidélité au guide, avec déplacement maximal et pas bornés, seuil d'arrêt et maximum d'itérations. |
| `smoothingAlgorithms::naturalCubic` | Construit une spline en temps physique, avec continuité d'accélération et conditions naturelles sous tolérance. Demande une référence cubique attestée. |
| `smoothingAlgorithms::cubicBSpline` | Utilise le support local de la B-spline cubique. Les nœuds intérieurs sont lissés, et le modèle doit réaliser les raccords aux extrémités imposées. |
| `smoothingAlgorithms::groundFunnel` | Reconstruit les portails parcourus sur un étage Ground plan et resserre le chemin dans le corridor. À chaque segment proposé, le modèle et le monde valident le mouvement. Une rampe, un changement d'étage, une ambiguïté ou une frontière de maillage conserve la portion incompatible ou rend la passe indisponible selon le contexte. |
| `smoothingAlgorithms::adaptiveOptimal` | Évalue les raccords candidats et le suffixe conservé. Privilégie le meilleur coût exact au curseur et le moindre nombre de phases en cas d'égalité, sous les quotas. |
| `smoothingAlgorithms::adaptiveComfort` | Sélectionne la spline naturelle si elle est configurée ou la B-spline cubique. À utiliser lorsque la continuité réalisée compte pour le mouvement. |
| `smoothingAlgorithms::adaptiveBalanced` | Essaie un raccourci sur un alignement. Sur un changement de direction, choisit le gradient projeté s'il est configuré ou la B-spline. |
| Clé hôte | Enregistrez une `SmoothingFunction` dans `SmoothingRegistry`. Les opérations autorisées sont celles du `SmoothingPass`. |

Dans une chaîne, les passes s'exécutent dans l'ordre et réévaluent les protections sur la séquence qu'elles reçoivent. La combinaison Funnel puis lissage de courbe peut changer la rectitude publiée par le Funnel. Activez le remodelage explicitement, renseignez les règles de programme et surveillez les refus. Une passe de confort n'est pas activée par défaut. Quand vous choisissez `.mode()`, son choix adaptatif initial est `optimal`. Les autres choix de l'enum sont `comfortable` et `balanced`.

**Exemple de décision.** Dans un hall plan où la trajectoire reste au sol, commencez par Funnel et regardez le nombre de phases et le coût. Pour une caméra qui traverse un volume, essayez la spline naturelle en conservant les jonctions nécessaires. Si des mouvements de ports ou d'impulsion prescrits sont présents, protégez leurs frontières. Sous un budget serré, préférez des fenêtres courtes et vérifiez le coût avant/après sur des traces représentatives.

[Guide des 126 recettes et intentions recensées](recettes.md) · [Retour au contrôle et à l'exécution](README.md).
