# Recettes de steering et intentions hôte

Les clés du [registre Java](modes.md) désignent des primitives. Les façades spécialisées et les builders JNI composent les autres cas. Les libellés en capitales sont des intentions du catalogue de conception. Pour un cas marqué **Intention hôte**, votre programme ou votre mission choisit les données métier avant de les confier au noyau.

Exemples. Pour `CIRCLE_STRAFE`, construisez une recette `radial("rgn.maintain-range").tangential("rgn.strafe").facing("rgn.face-target")` et donnez une cible cohérente au regard. Pour `FOLLOW_OFFSET`, résolvez l'offset depuis un repère révisé, puis engagez la préférence `rgn.rendezvous`. Pour `SEEK_WHILE_AVOIDING`, laissez le suivi produire une préférence et empruntez le snapshot de voisins pour la préparation physique.

Une recette s'évalue sur des données bornées et datées. Préparez sa réalisation et traitez ses reçus comme pour tout autre mouvement. La colonne de périmètre résume les garanties de chaque cas et les validations recensées. Les preuves et références de la matrice sont conservées dans [l'inventaire de qualification](../../../tools/test/steering_coverage.csv).

## Translation et régulation

| Intention | Placement | Montage | Périmètre et vérification |
| --- | --- | --- | --- |
| `STOP` | Service natif | rgn.stop | Preference de translation seulement. Pas de certificat de mouvement ou de collision |
| `SEEK` | Service natif | rgn.seek | Preference de translation seulement. Pas de certificat de mouvement ou de collision |
| `ARRIVE` | Service natif | rgn.arrive | Preference de translation seulement. Pas de certificat de mouvement ou de collision |
| `FLEE` | Service natif | rgn.flee | Distance explicite. Coincidence sans axe invente. Realise sur hote holonome de test Ground/Volume. Pas evitement garanti |
| `MATCH_VELOCITY` | Service natif | rgn.match-velocity | Observation cinematique valide requise. Vitesse realisee sur hote Ground/Volume apres virage. Pas regulation de distance |
| `MAINTAIN_RANGE` | Service natif | rgn.maintain-range | Correction radiale et vitesse cible. Temps de reponse public et intervalle compatible requis. Hote holonome de test. Pas contrainte dure ni stabilite universelle |
| `MAINTAIN_BAND` | Service natif | rgn.maintain-band | Correction hors bande fermee et matching mobile. Bande souple avec exces fini observe au pas .125. Pas separation physique garantie |
| `HOLD_RADIUS` | Recette | MAINTAIN_BAND avec borne basse nulle et rayon en borne haute | Retour progressif vers la bande observé sur support et en volume |
| `AVOID_POINT` | Recette | FLEE vers l'extérieur autour d'un point fixe | Préférence nulle à la coïncidence et hors distance, mouvement et repli contrôlés par l'hôte |
| `SEEK_REGION` | Recette | SteeringTargets.region avec SEEK ou ARRIVE | Points admissibles fournis par l'hôte, choix déterministe sous crédits et approche vérifiée séparément |
| `DESCEND` | Recette | normalVelocity sur axe hôte et taux négatif | Taux préférentiel soumis à la régulation et aux capacités hôtes |
| `ASCEND` | Recette | normalVelocity sur axe hôte et taux positif | Taux préférentiel soumis à la régulation et aux capacités hôtes |
| `MAINTAIN_ALTITUDE` | Recette | rgn.maintain-plane avec datum et normale ascendante | Datum fixe pendant la phase et exprimé au même epoch que le corps |
| `MAINTAIN_DEPTH` | Recette | rgn.maintain-plane avec datum et normale descendante | Datum fixe pendant la phase et exprimé au même epoch que le corps |
| `MAINTAIN_PLANE` | Service natif | rgn.maintain-plane | Distance signée à un plan fixe sur une phase sous capacités hôtes |
| `HOVER` | Recette | MAINTAIN_BAND avec point fixe et rayon de tolérance | Référence renouvelée à chaque phase, force et couverture vérifiées par l'hôte Volume de Studio |
| `BRAKE` | Service natif | rgn.brake | Décélération explicite et repli physique sous contrôle de l'hôte |
| `COAST` | Service natif | rgn.coast | Translation passive déclarée et validée par l'hôte, cap conservé et orientation indépendante si réalisable |
| `ACCELERATE` | Service natif | rgn.accelerate | Accélération orientée intégrée puis régulée dans le repère daté |
| `MOVE_DIRECTION` | Service natif | rgn.move-direction | Direction et vitesse explicites sous validation de la trajectoire |
| `MOVE_VELOCITY` | Service natif | rgn.move-velocity | Vitesse vectorielle datée soumise aux limites physiques et à l'évitement |
| `MATCH_ACCELERATION` | Service natif | rgn.match-acceleration | Accélération vectorielle intégrée avant admission physique |
| `LIMIT_SPEED` | Recette | SteeringComposition.terminalSpeedLimit | Plafond terminal borné par le profil, compatible avec les axes actifs ou une dérive prédite par l'hôte |

## Cibles prédites, offsets et relations

| Intention | Placement | Montage | Périmètre et vérification |
| --- | --- | --- | --- |
| `PURSUE` | Service natif | rgn.pursue | Observation valide et prediction bornee. Realise Ground/Volume mais oscillations observees. Pas convergence ni interception optimale |
| `EVADE` | Service natif | rgn.evade | Observation valide et prediction bornee. Realise sur hote Ground/Volume sans corps de cible. Pas evitement garanti |
| `ORBIT` | Service natif | rgn.orbit | Rayon projeté et correction normale. Progression et limites mesurées par phases sur Ground et Volume |
| `INTERCEPT` | Service natif | rgn.intercept | Rencontre à horizon borné avec cible fixe ou linéaire. Admission et passage observés en Ground et Volume |
| `LEAD_TARGET` | Service natif | rgn.lead-target | Prévision position et vitesse sous accélération hôte bornée. Admission et suivi observés en Ground et Volume |
| `RENDEZVOUS` | Service natif | rgn.rendezvous | Préférence relative position/vitesse à horizon borné. Convergence démontrée dans les bancs Ground et Volume sous admission hôte. |
| `FOLLOW` | Recette | rgn.maintain-range avec observation mobile | Recette de suivi de cible avec distance preferee. Hote holonome de test. Pas trail ni orientation ni evitement ou garantie de convergence generale |
| `FOLLOW_OFFSET` | Recette | SteeringTargets.offset + rgn.rendezvous sans avance | Suivi continu d'un repère en translation et rotation sous admission hôte. Actualisation requise à chaque frontière. |
| `TRAIL` | Recette | SteeringTargets.trail + rgn.rendezvous sans avance | Trace hôte empruntée sous quota. Suivi des virages observés sous admission Ground et Volume sans garantie de suivi exact du segment. |
| `LEAD` | Recette | SteeringTargets.offset + rgn.rendezvous | Avance positive dans le repère observé. Ground et Volume qualifiés sur une cible qui tourne. |
| `ESCORT` | Recette | SteeringTargets.offset + rgn.rendezvous | Position latérale signée fournie par l'hôte. Ground et Volume qualifiés. La politique tactique relève de l'hôte. |
| `GUARD` | Recette | rgn.maintain-band + cible observée | Garde de proximité à borne basse nulle. Retour et dérive qualifiés en Ground et Volume. Politique tactique hôte. |
| `ANCHOR` | Recette | rgn.arrive + point fixe | Retour au repos dans le rayon d'arrivée avec balayage. Ground et Volume qualifiés. |
| `LEASH` | Service natif | Vérification hôte du confinement dans la préparation du mouvement | Ancre fixe liée au monde, position de référence et repli vérifiés dans l'hôte de forces |
| `RETURN_HOME` | Recette | Objectif home fourni par hote + NavigationContext ou DSL Ground/Volume + suivi/execution | Pas de memoire home implicite. Les parcours retour testes ont une geometrie residente |
| `ORBIT_POINT` | Recette | rgn.orbit avec point fixe | Arc local qualifié sur support avec rayon et sens configurés |
| `ORBIT_TARGET` | Recette | rgn.orbit avec cible datée | Plan incliné de normale fixe et centre mobile qualifiés en Volume. Repli sur expiration |
| `SPIRAL_IN` | Recette | rgn.orbit avec programme de rayon décroissant | Contraction datée et poursuite à la borne qualifiées en Ground. Écart radial mesuré |
| `SPIRAL_OUT` | Recette | rgn.orbit avec programme de rayon croissant | Expansion datée et poursuite à la borne qualifiées en Volume. Écart radial mesuré |
| `ELLIPTIC_ORBIT` | Service natif | rgn.elliptic-orbit | Normale locale et deux demi-axes fixes. Tour complet qualifié en Ground et Volume incliné. Refus et repli observés |
| `RELATIVE_ORBIT` | Recette | Orbite circulaire ou elliptique avec Steering.Frame et epoch | Repère daté avec transport rigide. Progression et limites mesurées en Ground et Volume |
| `MOVE_TO_OFFSET` | Recette | Offset instantané du repère hôte + MAINTAIN_RANGE à distance nulle | Approche observée au sol et en volume. Prévision de la pose et orientation relative hors de cette recette. |
| `MAINTAIN_RELATIVE_POSE` | Recette | Pose instantanée du repère + MAINTAIN_RANGE à distance nulle + match-attitude | Lacet au sol et roulis en volume sous balayage hôte. Prévision et rotation physique 3D arbitraire à qualifier. |
| `SPRING` | Service natif | rgn.spring | Préférence de vitesse amortie avec observation datée et intervalle borné. Exécution Ground et Volume dans le banc natif. |
| `ELASTIC_FOLLOW` | Service natif | rgn.elastic-follow | Correction radiale amortie autour d'une distance préférée. Le terme tangent reste composable. Exécution Ground et Volume dans le banc natif. |

## Translation avec orientation

| Intention | Placement | Montage | Périmètre et vérification |
| --- | --- | --- | --- |
| `STRAFE` | Service natif | rgn.strafe | Preference tangentielle signee. Realisation combinee sur une phase locale sol/volume chez les hotes d'essai. |
| `CIRCLE_STRAFE` | Recette | MAINTAIN_RANGE + STRAFE + FACE_TARGET | Arc guide valide sur support plan et en volume chez les hotes d'essai. Les erreurs sont mesurees sur les recus. |
| `BACKPEDAL` | Recette | MOVE_DIRECTION sur le cap arrière observé + FACE_TARGET | Vitesse de recul explicite et locomotion hôte compatible. Cap rééchantillonné aux frontières |
| `APPROACH_FACING` | Recette | ARRIVE + FACE_TARGET | Cible commune datée et rayons du profil. Approche physique qualifiée sur support et en volume |
| `RETREAT_FACING` | Recette | FLEE + FACE_TARGET | Retrait radial avec distance de retrait du profil. Réalisation sur support et en volume |
| `SEEK_WHILE_AVOIDING` | Recette | SEEK + projection ORCA + admission de phase locale | Ground et Volume avec séparation continue sous couverture et permis si applicable. La progression est locale. |
| `FOLLOW_WHILE_FACING` | Recette | Suivi adaptatif d'un guide + FACE_TARGET indépendante avec évitement optionnel | Guide fourni via Plan Ground et Session Volume. Évitement sous hypothèses de sphère et de couverture. Replanning de la cible de translation à qualifier. |
| `ORBIT_WHILE_FACING` | Recette | MAINTAIN_RANGE + STRAFE + FACE_TARGET avec cible indépendante | Arc fourni via Plan Ground et Session Volume. Balayage orienté et limites hôtes contrôlés. Pas de génération d'orbite. |

## Orientation

| Intention | Placement | Montage | Périmètre et vérification |
| --- | --- | --- | --- |
| `KEEP_FACING` | Recette | Translation indépendante + FACE_TARGET | Échantillon de regard daté et balayage hôte. Déplacement latéral qualifié sur support et en volume |
| `ALIGN_ORIENTATION` | Service natif | rgn.align-orientation | Attitude fixe datée et balayage de la rotation par l'hôte |
| `FACE_TARGET` | Service natif | rgn.face-target | Visee planaire ou spatiale avec realisation et balayage sur une phase locale chez les hotes d'essai. Roulis prescrit ouvert. |
| `FACE_VELOCITY` | Service natif | rgn.face-velocity | Cap selon la vitesse observee en plan ou espace. Freinage sans direction. Suivi physique guide chez les hotes d'essai. |
| `LOOK_AHEAD` | Service natif | rgn.look-ahead | Cap selon un deplacement prevu par l'hote dans le repere courant. Horizon borne et balayage oriente sur les parcours d'essai. |
| `MATCH_ORIENTATION` | Service natif | rgn.match-attitude | Attitude et vitesse angulaire observées dans le même repère et au même instant |
| `MATCH_ANGULAR_VELOCITY` | Service natif | rgn.match-angular-velocity | Consigne de taux datée et limites angulaires communes sous admission hôte |

## Chemins, régions, champs et exploration

| Intention | Placement | Montage | Périmètre et vérification |
| --- | --- | --- | --- |
| `AVOID_REGION` | Recette | Sortie par résolveur régional ou détour fourni avec exclusions du monde | Sorties et détour fournis par l'hôte, validation du corps et du repli en Ground et Volume |
| `WANDER` | Recette | Cap borné puis MOVE_DIRECTION | Cap précédent et graine hôte, phases observées Ground et Volume |
| `ROAM` | Recette | WANDER avec contrôle continu du confinement | Banc sphérique du point de référence, continuation et freinage contrôlés |
| `PATROL` | Recette | Boucle de curseur de points maintenu par l'hôte via NavigationPlan et MovementExecution | Liste hôte révisée et progression sur arrivée observée Ground et Volume |
| `PING_PONG` | Recette | Aller-retour de curseur de points maintenu par l'hôte via NavigationPlan et MovementExecution | Inversion aux extrémités et progression sur arrivée observée Ground et Volume |
| `RANDOM_POINT` | Recette | Index tiré dans une liste révisée puis NavigationPlan | Accessibilité évaluée en Ground et Volume, refus sans remplacement implicite |
| `LANE_FOLLOW` | Recette | Visée longitudinale datée puis ARRIVE | Distance bornée à la section et déplacement Ground et Volume sous contrôle hôte |
| `LANE_CENTER` | Recette | Visée longitudinale et MAINTAIN_PLANE | Correction vers le centre et conservation du guidage tangent avant régulation |
| `KEEP_SIDE` | Recette | Décalage signé dans le guide puis MAINTAIN_PLANE | Guidage tangent préservé avant régulation et cible dans l'intervalle latéral déclaré |
| `PATH_FOLLOW` | Recette | PathFollowing / OrientedFollowing + preparation + MovementExecution | Famille finie de vitesses, permissions et guide admissible. Pas de convergence universelle |
| `CORRIDOR_FOLLOW` | Recette | Visée hôte bornée puis ARRIVE | Boîtes de section chevauchantes et contrôle continu du corps et du repli par l'hôte |
| `FLOW_FIELD` | Recette | Champ Dijkstra inverse partagé puis MOVE_VELOCITY | Graphe borné et complet avec localisation hôte et contrôle du corps réel |
| `VECTOR_FIELD` | Recette | Vitesse hôte datée puis MOVE_VELOCITY | Observation exacte et absence de couverture distincte d'un vecteur nul |
| `SURFACE_FLOW` | Recette | Projection du champ dans le plan tangent puis MOVE_VELOCITY | Support courant attesté par l'hôte et validé sur la trajectoire |
| `CLIMB_DIRECTION` | Recette | Autorisation de mouvement hôte et projection SURFACE_FLOW | Contact continu déclaré et vérifié jusqu'au freinage sur paroi fixe |
| `FOLLOW_SURFACE` | Recette | Plan tangent daté et MAINTAIN_PLANE | Distance signée de référence et validation physique du corps entier |
| `TERRAIN_FOLLOW` | Recette | Conversion de la garde axiale en distance au plan | Garde qualifiée sur une pente locale et refus de projection mal conditionnée |
| `RESUME_PATH` | Recette | PathFollowing / OrientedFollowing + raccord physique + MovementExecution | Suivi linéaire opt-in Ground et Volume et raccord régional avec permis renouvelé. Reprise après arrêt qualifiée pour une vue locale et un itinéraire régional. Pilotage hôte à qualifier. |

## Voisinage et coordination

| Intention | Placement | Montage | Périmètre et vérification |
| --- | --- | --- | --- |
| `SEPARATE` | Recette | Répulsion linéaire bornée puis MOVE_VELOCITY | Groupe hôte et rayon public, aucune direction inventée à la coïncidence |
| `COHERE` | Recette | Déplacement moyen vers les membres puis MOVE_VELOCITY | Rayon public et snapshot physique partagé |
| `ALIGN` | Recette | Moyenne des vitesses linéaires observées puis MOVE_VELOCITY | Les observations de position seule ne donnent aucune vitesse |
| `FLOCK` | Recette | Moyenne pondérée de SEPARATE, COHERE et ALIGN | Phases physiques Ground et Volume avec évitement du voisinage entier |
| `QUEUE` | Recette | Prédécesseur révisé puis MOVE_VELOCITY avec limite terminale | Écart entre enveloppes projetées, attente et reprise physiques en Ground et Volume |
| `SLOT_FOLLOW` | Recette | Affectation révisée puis MAINTAIN_RANGE | Vérification du corps et du repère, réaffectation au prochain mouvement admis |
| `FORMATION_CENTER` | Recette | Centre cinématique de la liste déclarée puis MAINTAIN_RANGE | Snapshot partagé, vitesses connues et quotas explicites |
| `FORMATION_SLOT` | Recette | Décalage cinématique dans le repère puis MAINTAIN_RANGE | Translation et rotation du repère, approche physique Ground et Volume |
| `YIELD` | Recette | Approche de la place d'attente puis maintien | Priorité hôte et admission physique Ground et Volume |
| `GIVE_WAY` | Recette | Approche d'un refuge explicite puis maintien | Contrôle du gabarit à l'arrêt et refus de trajectoire obstruée |
| `PASS_LEFT` | Recette | Décalage gauche selon les enveloppes puis MAINTAIN_PLANE | Repère daté et validation physique du côté demandé en Ground et Volume |
| `PASS_RIGHT` | Recette | Décalage droit selon les enveloppes puis MAINTAIN_PLANE | Repère daté et validation physique du côté demandé en Ground et Volume |
| `OVERTAKE` | Recette | Contrôle de vitesse et de gabarits puis côté demandé et retour | Réévaluation du voisin à chaque phase et admission physique Ground et Volume |
| `MERGE` | Recette | Plage de vitesses entre deux voisins puis recentrage | Ouverture assignée par l'hôte avec horizon explicite et contrôle du mouvement et du repli |
| `SURROUND` | Recette | sélection de placement dans SteeringTargets + affectation + admission groupée | Place d'arrivée observée et choix sous quota. La publication de l'affectation appartient à l'hôte. |
| `ENCIRCLE` | Recette | affectations de formation et observation dans SteeringTargets + admission groupée | Anneau à trois corps sur un hôte synchronisé Ground ou Volume. Les phases ont des endpoints au repos. |
| `YIELD_UNTIL_CLEAR` | Recette | Maintien puis libération et requête conservatrice | Couverture du voisinage et règlement de la phase avant reprise |

## Manœuvres hôtes

| Intention | Placement | Montage | Périmètre et vérification |
| --- | --- | --- | --- |
| `DOCK` | Intention hôte | Déclarer un port de service et la pose d'approche. Planifier l'approche, puis faire vérifier la manœuvre finale par le modèle. | DOCK/LAND/TAKEOFF sont des objectifs et transitions exécutables composés avec les mouvements fournis . Aucun mouvement métier universel dans le kernel. Ce placement ne prouve pas que tous ces services existent. |
| `LAND` | Intention hôte | Sélectionner un support d'arrivée et publier une liaison air–sol. Confirmer le contact et la libération depuis le reçu. | DOCK/LAND/TAKEOFF sont des objectifs et transitions exécutables composés avec les mouvements fournis . Aucun mouvement métier universel dans le kernel. Ce placement ne prouve pas que tous ces services existent. |
| `TAKEOFF` | Intention hôte | Choisir le port de départ au sol et un état libre en Volume. Déclarer la phase de décollage et ses contacts. | DOCK/LAND/TAKEOFF sont des objectifs et transitions exécutables composés avec les mouvements fournis . Aucun mouvement métier universel dans le kernel. Ce placement ne prouve pas que tous ces services existent. |

## Décisions tactiques et temporelles

| Intention | Placement | Montage | Périmètre et vérification |
| --- | --- | --- | --- |
| `TAKE_COVER` | Intention hôte | Dans un jeu, proposer des emplacements de protection simulés, les classer puis valider le chemin vers l'emplacement choisi. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `PEEK` | Intention hôte | Dans un jeu, une observation autorise une courte phase latérale et un retour vers le point d'attente. Déclarer les deux mouvements. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `HIDE` | Intention hôte | Choisir un objectif hôte d'après les mesures de visibilité simulée et appliquer la planification normale. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `BREAK_LINE_OF_SIGHT` | Intention hôte | Filtrer les positions candidates par la visibilité du monde simulé avant le classement des trajets. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `GAIN_LINE_OF_SIGHT` | Intention hôte | Évaluer des points d'observation candidats comme destinations. Vérifier la visibilité une fois le point atteint. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `MAINTAIN_LINE_OF_SIGHT` | Intention hôte | Évaluer périodiquement la visibilité simulée en garde de mission et ajuster la destination sous quota. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `FLANK` | Intention hôte | Dans un jeu, construire un décalage latéral de cible et demander un parcours vers une position admissible. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `BEHIND_TARGET` | Intention hôte | Transformer un offset arrière dans le repère observé de la cible, puis planifier ou suivre. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `FRONT_TARGET` | Intention hôte | Transformer un offset avant et tenir compte de la prochaine position admissible. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `KITE` | Intention hôte | Dans un jeu, alterner une préférence de maintien de bande et un retrait via un programme conditionnel. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `CHASE` | Intention hôte | Combiner une destination prédite, le suivi du guide et une garde de fin de poursuite choisie par le jeu. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `DISENGAGE` | Intention hôte | Décider d'un retrait, demander une interruption et repartir depuis la preuve d'arrêt. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `PANIC` | Intention hôte | Choisir une branche de mission de repli quand la garde hôte la déclenche. Garder les limites et le contrôle de collision. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `DODGE` | Intention hôte | L'hôte choisit une direction, la durée et les conditions du mouvement d'esquive, puis valide la phase entière. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `SIDESTEP` | Intention hôte | Déclarer un déplacement latéral court sur un support disponible, par exemple pour libérer un passage. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `JUKE` | Intention hôte | Un programme hôte alterne des directions déclarées. Réévaluer l'état et la capacité physique avant chaque phase. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `BLOCK` | Intention hôte | Réserver un emplacement voulu dans le monde du jeu et utiliser un maintien validé. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `SCREEN` | Intention hôte | Dans un jeu, placer un agent sur un slot de formation entre des référents observés, puis valider le placement. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `BODYGUARD` | Intention hôte | Associer une cible hôte et un offset révisé. Composer escorte, marge et règles d'admission du groupe. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `CUT_OFF` | Intention hôte | Pour une simulation, choisir un emplacement de rencontre à partir de la prédiction, puis l'évaluer comme destination. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `HERD` | Intention hôte | Coordonner des slots et des préférences collectives sur une population simulée sous les règles du jeu. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `CORRAL` | Intention hôte | Déclarer une zone de jeu, ses guides et les slots. Le comportement collectif choisit les destinations. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `PUSH` | Intention hôte | Décrire le couplage contact/force dans le moteur de simulation et fournir un modèle validable à RGN. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `RETREAT_TO` | Intention hôte | Déclarer une destination de repli, puis ouvrir le plan après règlement de l'autorité précédente. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
| `WAIT` | Intention hôte | Définir l'événement ou délai dans la mission. Si le corps doit rester sur place, préparer et valider un maintien. | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives . WAIT ne prouve ni freinage ni support. Ce placement ne prouve pas que tous ces services existent. |
