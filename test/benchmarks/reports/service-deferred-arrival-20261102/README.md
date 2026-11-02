# Service privé : approche et arrivée différée physiques composées

ARCH-001/KIN-001 — 2 novembre 2026 ; parent `2940fafec`.

`GroundCapturedArrivalSource` reçoit les paramètres explicites du propriétaire
et le même attempt capturé. Le corps de recherche du trajet historique est
déplacé sans changement d’algorithme : mêmes trois familles, ordre, critères,
ledger et événements. Le reporter rejoint le préparateur partagé. Le trajet
historique délègue cette préparation ; sa méthode privée n’est plus `const`,
car elle lie désormais explicitement le ledger mutable déjà consommé par
l’attempt, sans cast. Délai restant et transport des refus ont aussi un unique
helper partagé entre les consommateurs.

`GroundArrivalServicePreparation` prépare l’exécuteur et sa lease depuis le
contrôleur effectif du Service, sans World ou autorité physique. Le composite
`GroundJourneyServicePreparation` dépend des ports `IDrivenMovementPreparation` :
suivi ; choix différé vers arrivée ; refus de candidat vers arrêt déjà retenu.
Une exécution sélectionnée refusée ne déclenche aucune alternative. Toutes ces
décisions précèdent l’unique admission native. Les comptes retournés sont
additionnés avec contrôle de débordement avant publication de l’origine.
L’application et l’acquittement restent chez les propriétaires existants.

Un nouveau claim initialise ses faits de sortie, même si une capacité manque
avant la préparation. Un producteur non appelé conserve ses faits et aucune
lease étrangère n’est effacée. Les ports, faits et sources doivent être ceux
de la même frame, avec leurs propriétaires vivants jusqu’à application/destruction.
Débuter un nouveau claim ne renouvelle aucun crédit ou permission.

## Validation ciblée

Arbres configurés Windows/Linux réutilisés par `tools/test/development.py`,
scopes explicites `lab-physics-branch` et `lab-terminal-profile` : trois seuls
CTests avant/après pour le préparateur partagé et ses deux anciens consommateurs.
Les réparations d’includes/faits sont rejouées sur la branche seule ; les trois
consommateurs sont rejoués après centralisation du délai/refus, puis branche
seule finale sur les derniers includes. Aucun autre produit/corpus/Java/Studio.

36 nouveaux cas/cinq catégories par OS, trois échelles et deux orientations :
six approches physiques complètes suivies de72 pas d’arrivée chacune ;24 refus
après un premier pas d’arrivée réel et mobile ; six refus de recherche qui
publient/appliquent l’arrêt retenu dans le même callback.1764 applications
physiques par OS :1302 de suivi,456 d’arrivée et six d’arrêt. Les six approches
complètes ont16/16/31/31/62/61 pas de suivi, sans arrêt intermédiaire.

Les catégories couvrent succès, révision de réservation périmée, source vivante
modifiée, gate hôte et quota. Le quota distingue recherche refusée avant sélection
et refus d’une exécution déjà sélectionnée ; seul le premier choisit l’arrêt.
Chaque corps admis est appliqué exactement comme publié, avec son vrai reçu.
Six contextes vérifient aussi deux claims sur faits réutilisés, sans replay,
commande ou World modifié : douze contrôles, ports inactifs conservés.

Les anciennes sorties des trois CTests sont identiques :12701 lignes Windows
et12923 Linux ; les deux CSV par OS sont exacts. Les sources finales sont liées
par empreinte à la reconstruction effective du consommateur. Quatorze décisions
strictes/cognitives propres sur sept headers. Trois includes manquants hérités
du trajet existant sont réparés. Les premiers échecs de compilation — liaison
const du ledger et appel de longueur de vecteur — et diagnostics de revue sont
conservés, avec les mêmes arbres réutilisés ; aucun seuil de revue modifié.

![Comptes physiques natifs](arrivals.png)

Bleu : pas de suivi réellement appliqués ; orange : séquence d’arrivée certifiée.
Axes communs aux deux OS, comptes natifs, aucune trajectoire reconstruite. La
figure est générée par `tools/visualization/render_service_arrival.py` et inspectée.

## Limites et prochain propriétaire

La fixture réserve exclusivement une sphère englobant la région de build pour
un seul agent, sur son délai explicite entier : rayon dérivé des bornes et du
corps, deux endpoints stationnaires, aucune extension/renouvellement par frame.
Cette qualification porte sur une admission exclusive de région ; elle ne
qualifie pas une réservation dense ou optimisée, ni une enveloppe Jolt continue
entre observations. Les anciens tests de tubes ajustés restent conservés.

Les six parcours atteignent réellement le but ordonné au repos, sous certificat
physique. La sortie native reste `followingPath`/`model`/`advanced` : le Service
ne reçoit pas encore l’acquittement logique de fin. Aucun parking indéfini n’est
déduit du repos fini. Raccorder cette fin effectivement acquittée au propriétaire
du cycle de vie précède toute clôture de composition ; dense, perturbations
complètes, autres topologies/domaines et ports restent ouverts. Aucun nouveau
mode ou ABI public C++/C/Java/Studio, défaut ou budget relevé. `remaining` reste
128/222 et11 tickets actifs ; aucune qualification globale.

O(1) propre au dispatch/comptage ; O(V) valeurs des familles/candidats et coûts
existants de recherche/replay sur H commandes. Backend, support, callbacks,
allocations/libérations gardent leurs contrats. Aucune optimisation/mesure de
gain CPU annoncée. Source et producteurs ne possèdent aucune application World.

Scratch dédié16MiB, compression vérifiée des phases terminées, archive relue
avant retrait du seul scratch. Arbres configurés conservés, aucun SDK/source
dupliqué. Le contrôle Linux final reste de portée limitée, décrite dans
`storage.json`. Exécuter `python -B -X utf8 verify.py` dans ce dossier pour
vérifier archive, sources, comparaisons et figure retenues.
