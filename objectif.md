# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T16 : smoothing et steering composables

### Contexte et résultat attendu

U02/U06/U19–U22 demandent des déplacements naturels composant recherche,
smoothing, steering, évitement et mouvements hôtes ; pas une IA de jeu générale.
Le [socle des cinq recherches](docs/kernel.md#incremental-family) et le
[départ physique canonique](docs/kernel.md#mobile-navigation) sont les entrées
actuelles. Décisions/preuves de T15 restent dans docs/, pas dans ce contexte actif.
Les parcours Ground/Volume fonctionnent, mais leurs modèles hôtes et recherches
ne prouvent pas des services génériques de smoothing/steering encore absents.

Le [steering utilisateur](docs/edgn/steering.txt) annonce 126 entrées et des axes
combinables. Le lire entièrement sans modifier/stager son édition. Vérifier le
comptage actuel, classifier primitives/compositions/stratégies de niveau supérieur
et capacités hôtes ; ne pas présenter les noms ou IDs historiques comme une ABI
nouvelle déjà implémentée. Préserver le périmètre demandé, sans créer une classe,
interface, fichier ou moteur par entrée.

Réaliser un premier lot natif composable et qualifié dans les builders existants,
puis le faire consommer par les parcours réels. Une classification seule ne
termine pas cette tâche ; aucun menu/registre ne doit annoncer des algorithmes
absents. La couverture complète et les autres familles restent visibles au backlog.

### Autorité et invariants

- L'utilisateur délègue les choix d'architecture dans le produit convenu :
  expliquer contexte, décision, alternatives, limites et au moins trois sources
  indépendantes pertinentes avant code ; réaliser sans validation étape par étape.
  Demander seulement une intention produit manquante ou un changement de périmètre.
- Kernel C++ générique, produits Gradle/CMake approuvés, fonctionnalités cohésives
  et contrats substituables. Le support possède les mécanismes techniques, pas
  les algorithmes de navigation. Pas de framework concurrent, classe par helper,
  bus d'événements par appel ou reprise de l'ancien moteur/ABI/registries.
- L'hôte fournit corps, mouvements déclaratifs, capacités et requêtes physiques.
  Walk/jump/dash/flight ne sont pas des branches du kernel. Configurations
  commune/profil/requête et sélection explicite du catalogue sont conservées.
  Vitesses, horizons, distances, tolérances, poids et quotas sont publics ;
  aucun réglage comportemental caché ou défaut recopié de l'ancien schéma.
- Source/IDs désignent les états COMPLETS ; modifier vitesse/support/hostState
  d'un état ne permet pas de publier l'ancien ID sous la même sémantique.
  Les coûts exacts D08 et rapports/prefixes arrondis ont des rôles distincts.
  Ne pas masquer une divergence entre coût recherché et candidat transformé.
- Smoothing, préférences de steering et évitement doivent préserver le contrat
  physique du mouvement. Une courbe jolie ne prouve pas un corps valide, ni une
  vitesse souhaitée un contrôle exécutable. Préparation et admission restent
  explicites ; pas de déplacement direct ou téléportation depuis un service.
- Une MovementExecution existante conserve seule l'autorité ; saut engagé,
  commande appliquée/reçu inconnu ou interruption ne sont pas effacés par une
  nouvelle préférence. Observer/réconcilier/arrêter restent des faits physiques.
  ORCA a ses propres hypothèses et ne valide pas des mouvements arbitraires.
- Partage immuable de géométrie/configuration, état temporel éventuellement isolé
  par agent sous quotas, grants explicites et callbacks sérialisés. Ni copie de
  monde par agent, cache/historique illimité, retries ou budgets croissant cachés.

### Décisions à prendre à partir des sources et du code

1. Confronter le catalogue utilisateur aux fondements du steering. Séparer
   une intention de translation, une orientation, un suivi de chemin, leur
   composition et une décision tactique/observation hôte. Tracer chaque entrée
   vers sa responsabilité/capacité plutôt que la supprimer comme « non simple ».
2. Examiner MovementSource/MovementModel/MovementSequence, observations/autorité,
   générateurs Ground/Volume, configuration et registres existants. Définir
   précisément ce qu'un service reçoit et produit, les unités/dimensions,
   identités/versions, erreurs, mémoire/travail et durées de vie. Préférer la
   composition de primitives partagées à 126 copies de calculs ou un property bag.
3. Comparer smoothing géométrique, transformation de trajectoire et adaptation
   des états de jonction. Un shortcut absent de la source ou un état modifié
   demande une proposition réellement générable/revalidée ; pas d'ancien ID ou
   SearchReport coût/statut réutilisé pour faire passer un candidat différent.
   Étudier courbure/dynamique, obstacles/corps et contraintes de domaine.
4. Distinguer préférence de steering et réalisation physique. Définir la
   temporalité d'une préférence pendant un mouvement déjà admis et les capacités
   hôtes nécessaires. Ne pas transformer une sortie de steering en nouvelle
   autorité ou altérer implicitement un programme non interruptible.
5. Choisir le premier lot vertical après classification, avec trois à cinq
   catégories significatives : stratégies réellement enregistrées, builders,
   configuration par profil, préparation physique et consommation Ground/Volume.
   Stop/seek/arrive et leurs compositions sont des candidats à étudier, pas
   trois algorithmes annoncés livrés ni une réduction des 126 intentions demandées.
   Qualifier aussi les refus/limites, pas seulement des vecteurs attendus.

### Sources et alternatives à confronter avant réalisation

Relire S01/Reynolds (choix/steering/locomotion), S03/OMPL (validité), les sources
primaires Recast/Detour et de lissage pertinentes au contrat retenu, S05/ORCA
(hypothèses d'évitement), S18 (ownership/interfaces), S55 (intention/annulation
contre résultat), S40 (formulation d'état) et les références de contrôle physique
réellement nécessaires. [Catalogue](docs/research/refoundation_sources.md).
Compléter par des travaux indépendants primaires lorsque le choix l'exige ;
ni trois pages d'un projet ni une implémentation populaire ne prouvent RGN.

Alternatives à comparer explicitement : préférence pure contre contrôleur,
composition déclarative contre classe par mode, chemin géométrique contre
séquence physique, transformation de proposition avant admission contre mutation
active, mécanismes standards contre framework maison. Exposer coûts et capacités
perdus/gagnés. Les décisions techniques sont déléguées ; les exigences utilisateur
restent identifiées séparément. Aucune dépendance production distante/source
GitHub récupérée au build ; licences/provenance conservées pour tout code dérivé.

### Cinq catégories de qualification de cette tâche

1. **Sémantique et composition** : primitives/axes réellement retenus, cas limites
   (cible superposée, immobile/mobile, continuité temporelle), mêmes unités et
   sorties explicites, compositions réutilisant leurs primitives.
2. **Validité physique** : corps/obstacles, jonctions et dynamique, Ground/Volume,
   refus d'un shortcut ou d'une préférence inexécutable, préparation et arrivée
   réellement observées dans l'hôte supporté. Aucun point projeté pour réussir.
3. **Ressources et vies** : mémoire/temporels retenus bornés, grants exacts/refus,
   chaque allocation utile, annulation/réentrance/stale et retrait des owners,
   aucune publication partielle ou retry caché.
4. **Isolation/configuration** : profils différents et données communes, versions
   immuables/permissions, sessions intercalées et état par agent si nécessaire,
   contrat de substitution clair entre stratégies/implémentations.
5. **Consommation réelle** : registre et builder communs, SDK installé, parcours
   natifs puis Studio dans leur périmètre ; autorité/commande/reçu/interruption
   existants préservés. Un test de math seule ne qualifie pas ce pipeline.

### Lot actif T16a — préférences de translation

Décisions du 5 novembre, prises dans la délégation utilisateur, avant code :

- D01 : les 126 intentions sont conservées et classées dans docs/navigation.md.
  Reynolds S01 sépare sélection/steering/locomotion ; RVO2 S06 distingue préférence
  et évitement ; Nav2 S82 sépare consigne, observation et contraintes. Ces trois
  travaux indépendants motivent des primitives composables plutôt que 126 modes
  autonomes. Orientation, perception, coordination et tactiques restent explicites.
- D02 : premier service natif stateless `stop/seek/arrive`, registre local
  dans le propriétaire `motion` convenu, avec composition fine dans `navigation`,
  extensible et composition par moyenne pondérée positive, puis limitation de
  variation de vitesse depuis l'observation sur un intervalle public. S01 motive
  la composition (avec risque d'annulation) ; S82 les limites configurables et le
  retour observé ; S18 les interfaces/ownership locaux. Une observation en survitesse
  est ralentie plutôt que rabattue instantanément : l’accélération borne la variation,
  la vitesse de croisière borne la préférence mélangée, et le modèle décide de la
  faisabilité. Pas de priorité de sécurité
  déduite d'un poids, ni garantie d'arrivée/évitement, jerk ou dynamique non holonome.
  Alternative : contrôleur par comportement, qui dupliquerait autorité/état.
- D03 : section steering optionnelle dans le résolveur existant, commune/profil/
  requête et permission explicite ; `NavigationBuilder::steer` utilise ce snapshot.
  Un résultat est une préférence, pas un SearchState/action/coût/certificat. S01,
  S03/OMPL et S83/Ruckig distinguent intention, trajectoire valide et états/dynamique.
  L'hôte réalise l'extrémité complète et choisit son modèle ; la préparation et
  MovementExecution existantes valident/appliquent. Aucun endpoint/support inventé
  par le kernel, mutation d'un mouvement engagé ou nouvelle autorité. Alternative :
  intégrer directement la vitesse, insuffisant pour un mouvement hôte arbitraire.
- D04 : bornes publiques de termes/scratch/credits, aucun historique par agent ;
  registre/closures de composition hors quota par appel et durée de vie explicite.
  S18/C++ Core Guidelines, S72/ROS temps réel et S73/Protobuf sur les vies d'arènes
  motivent ownership, ressources et observation (S72/S82 ne comptent qu'une fois).
  Les sources ne prouvent ni temps réel dur ni respect d'un callback
  non coopératif. Préférer une passe bornée à un arbre/framework de comportements.
- D05 : le smoothing de trajectoire est le lot suivant, pas renommé « livré »
  parce que les préférences de vitesse sont régulées. OMPL PathSimplifier S03,
  Detour PathCorridor S84 et S83/Ruckig : comparer shortcuts, corridor et états
  cinématiques complets ; revalider tout remplacement avec coût/provenance distincts.
  Pas de spline universelle, suppression de jonctions imposées ou ancien ID recyclé.

Qualification T16a : cinq catégories `composition validity resources configuration
integration` ; intégration prépare/applique avec les forces hôtes existantes sur
support et en volume, conserve autorité et refuse obstacle/capacité. Régressions
directes : configuration navigation et phases, puis linkage des deux SDK installés.
T16 reste ouverte après ce premier lot : smoothing physique, autres intentions,
suivi de parcours et consommation Studio ne sont pas implicitement qualifiés.

Fixer les scopes dans tools/test/DEVELOPMENT.md avant code : composant changé et
régressions directes uniquement. Réutiliser arbres/SDK/consommateurs ; pas de
campagne complète. Commenter les optimisations avec tailles/complexités/limites,
mesurer CPU/mémoire et FlameGraph sur charge réelle quand pertinent. Captures
optées/bornées, fichiers possédés/retention et refus disque plein explicites ;
aucun rapport, compilation ou cache implicite en production.

### Sortie attendue puis suite

T16a est réalisée et qualifiée dans [les preuves natives](docs/kernel.md#steering-preferences).
Prochaine action : concevoir puis réaliser le premier smoothing de trajectoire
avant admission, avec bornes de travail/mémoire, conservation explicite des
jonctions imposées et des capacités hôtes, coût/provenance propres et validation
complète du corps. Comparer les approches D05 ; consommer un vrai parcours sans
muter ses IDs canoniques ou son rapport de recherche. La tâche T16 et l'objectif
global restent actifs ; aucun nouvel accord d'architecture n'est attendu.

Documenter les contrats retenus dans docs/navigation.md et leur réalisation/
contexte/preuves dans les propriétaires docs existants, sans nouveau journal
parallèle de dettes/stratégies/passation. Mettre remaining.md à jour seulement
sur preuves, supprimer les chemins remplacés et dossiers devenus vides,
commit/push conventionnels par unités cohérentes. Préserver steering utilisateur,
Foxglove, licences, fixtures utiles, Studio et FlameGraph.

Auditer les exigences de la tâche avant de la clore ; classifier ne suffit pas.
La suite garde toute la cible smoothing/steering/évitement, multi-agent, dimensions,
très longue distance et bindings. L'objectif global ne se termine pas par ce lot.
