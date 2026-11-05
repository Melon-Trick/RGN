# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T16 : composition smoothing/steering dans les parcours

### Lot actif — T16d : steering de suivi et réalisation physique

U02/U04–U07/U16/U18–U22 demandent des services naturels, composables, légers,
configurables et exécutables par l'hôte. Le
[steering pondéré](docs/kernel.md#steering-preferences), les
[shortcuts physiques](docs/kernel.md#physical-shortcuts), leur
[publication par les propriétaires](docs/kernel.md#owner-smoothing) et leur
[consommation Studio](docs/studio.md#studio-smoothing) sont utilisables dans les
périmètres qualifiés. Leurs décisions/résultats/preuves sont dans docs/, pas
un journal dans ce contexte. Le [classement des 126 intentions](docs/navigation.md#steering-composition)
reste une cible ; la refonte ne se termine ni par ces premières primitives ni
par les deux démonstrations.

Le steering fournit actuellement une préférence de vitesse. L'exécution suit
une séquence physique immuable et ne consomme pas ce service pour guider un
parcours. Combler cette frontière sans afficher une préférence comme un mouvement
validé, muter une vitesse engagée ou reconstruire un deuxième contrôleur. La
recherche incrémentale et NavigationSession ont leurs contrats propres ; une
observation non canonique n'est pas un ID de graphe par projection implicite.

### Autorité et invariants

- Choix techniques délégués dans le produit convenu : avant code, contexte,
  décision, au moins trois sources primaires indépendantes pertinentes,
  alternatives, limites et qualification. Aucune validation étape par étape ;
  demander seulement l'intention produit manquante ou un changement de périmètre.
- Travail seul sur main. Préserver steering utilisateur/Foxglove/licences/
  fixtures/FlameGraph. Commits/push cohérents et ciblés ; runtime indépendant
  de Studio/Minecraft/profilage, aucune dépendance GitHub de production.
- États complets, unités/frame/corps, modèles et configurations explicites.
  Aucun nom métier/factory walk/jump/dash/flight dans le kernel. Paramètres,
  tolérances, limites, vitesses, horizons, poids et budgets publics, validés.
- Une seule MovementExecution et un seul propriétaire physique. Commandes,
  reçus inconnus, arrêt observé, temps et grants restent indépendants du planning.
  Aucun transfert écrasant une autorité présente ; aucune mutation du mouvement
  engagé ou mise à jour de configuration implicite sur un programme déjà admis.
- Une prédiction n'est jamais présentée comme observation. Le souhait de vitesse
  n'est ni une trajectoire, ni une preuve de contacts/collision/dynamique. Toute
  réalisation doit passer par préparation commune et admission atomique hôte.
- Permissions de transformation liées à l'entrée exacte, transitions obligatoires/
  capacités/impulsions préservées. Recherche/coûts/IDs canoniques distincts des
  propositions réalisées. Remesh/non-canonical start : aucune réutilisation
  d'ordinals, pose projetée, faux succès, retry ou croissance cachée de budget.
- Cohésion et mécanismes standards, pas de cadre parallèle ou fichier par
  situation. Owners/PMR/programmes/requêtes ont des vies explicites ; callbacks
  sérialisés, non réentrants, coopératifs et non préemptibles. Mémoire/travail
  bornés, état par agent isolé, géométrie partagée sans matrice de paires copiée.
- Disque : arbres/SDK réutilisés, captures optées possédées et bornées, échecs
  explicites. Limites de capture après build, pas de reconstruction/IO/rapports
  runtime implicites. Retirer les dérivés inspectés par chemins/empreintes vérifiés.

### Confrontation initiale et choix à expliciter avant code

- D18 : séparer sélection de cible de suivi, préférence du registre, réalisation
  hôte puis autorité/observation. S01/Reynolds (path following, pages 11–12),
  S03/OMPL (état versus mouvement valide) et S88/Coulter (cible versus courbure
  d'un véhicule) sont trois groupes indépendants. La projection de la prédiction
  sur une spine n'est pas une admission du corps ou une projection de son état
  réel. S55/Actions et S18/RAII complètent ownership et arrêt.
- Alternatives à confronter sur les CONTRATS ACTUELS : transformation avant
  admission des futures jonctions compatibles ; réalisation locale à horizon
  borné à partir de l'observation ; continuation sous l'autorité existante si
  cette capacité manque. Ne pas choisir la première seulement parce qu'elle
  donne une courbe facile à tester. Décrire ce qui est réellement réactif ou
  prédictif et ce qui reste à ajouter, sans promesse de suivi basée sur un menu.
- S88/Pure Pursuit et S89/Regulated Pure Pursuit ne sont pas un steering universel
  3D : examiner leurs hypothèses de véhicule/commande/horizon/empreinte avant
  adaptation. S83/Ruckig et S85/Kunz distinguent chemin, temps et contraintes
  dynamiques. Ne pas importer plugin/défauts/garanties d'une autre famille.
  S89/S55/S82 comptent une famille ROS, S88/S40 une famille CMU ; compléter
  les travaux pertinents plutôt que compter plusieurs pages du même projet.

Sources précises, versions/sections consultées, limites et absence d'import dans
[le catalogue primaire](docs/research/refoundation_sources.md). Les décisions
précises d'API, de progression, de permissions, de réalisation et d'erreurs seront
écrites ici après confrontation avec le code, avant implémentation. La délégation
technique reste active ; ce travail n'attend pas une nouvelle approbation.

### Décisions D19–D21 — raccord d'admission, avant code

D19 : conserver un guide fini immuable, et réaliser chaque phase depuis
MovementObservation à son admission (begin/transition), avant toute commande.
Une MovementPhasePolicy possédée peut proposer UNIQUEMENT la vitesse terminale
et un plafond de coût explicite ; le noyau prépare/revalide corps, trajectoire,
contacts et dynamique avec prepareMovement. Point, support, hostState, durée,
corps et impulsions/contact/extension/priorité restent ceux du guide. Dernier
endpoint et frontières d'événements structurels sont fixes. S01/Reynolds,
S03/OMPL et S83/Ruckig (état cinématique complet) sont trois groupes indépendants.
Le guide/search reste canonique ; une vitesse réalisée n'est pas un nouvel ID
de graphe ni une preuve d'optimalité. Le coût réellement proposé est dans la
commande, distinct du coût de guide ; la policy fournit son plafond fini/public.
Précision après confrontation à compare()/prepareMovement : les phases à
impulsions ne sont jamais éditables par la policy. Si leur état initial observé
diffère du guide dans les tolérances EXISTANTES, le modèle conserve sa résolution
physique de l'impulsion depuis cet état réel (pas une valeur delta copiée qui
viserait une mauvaise vitesse). À état initial identique, ou sans impulsion
dans le guide, le programme doit garder ses deltas exacts. Contact/priorité/
extension restent fixes dans tous les cas. S03/validation complète, S83/état
cinématique complet et S55/effets réels fondent cette distinction ; aucun seuil
ou élargissement de tolérance nouveau, aucun événement nouveau autorisé.

D20 : policy retenue par shared_ptr const, liée à l'exacte révision du guide,
avec epoch contrôlée par le propriétaire.
Un alias shared_ptr sans propriétaire est refusé avant ses callbacks ; le
shared_ptr seul ne prouve pas l'honnêteté des vies de toutes les données hôtes.
Callbacks sérialisés, grants cumulatifs, scratch sous MovementChecks.maximumBytes ;
callback scratch retiré AVANT la
préparation physique, pas deux caps simultanés. Un snapshot de dernier appel
documente status/phase/work/pic/changement, sans historique. S18/RAII, S03/validité
et S55/Actions fondent vies/effets/refus. Reçu inconnu bloque toute nouvelle
évaluation ; begin/transition APPLIQUÉ change la primitive effective même si
une vérification ultérieure échoue. Annulation/réentrance/stale/erreur avant
publication n'émet aucune commande ; une autorité déjà tenue passe à l'arrêt
existant. Aucune reprise silencieuse de l'ancien programme après refus.

D21 : préférer ce point commun au retarget de programmes actifs, au pré-calcul
de toutes les vitesses depuis des états appelés observés, ou à une seconde
autorité/loop. S01/séparation steering-locomotion, S55/autorité et S88/Coulter/
limites dynamiques indépendants. La réaction est AUX FRONTIÈRES DES PHASES ;
aucune adaptation au milieu d'un saut/dash engagé, promesse ORCA/continuum ou
préemption. Un streaming à horizon glissant sera une capacité distincte :
il exige une sémantique sûre de continuation/hold/grants et ne doit pas être
simulé ici. Cette décision ne retire pas longue distance ni réactions futures.

Réaliser d'abord ce raccord physique dans le propriétaire existant, puis le
service de suivi configuré derrière le registre (permissions hôtes/cible bornée),
builders/profils et consommation Studio. Le raccord générique seul ne clôt pas
T16d. Cinq catégories ciblées : contrats/physique, événements/permissions,
autorité/reçus, ressources/epochs, consommation SDK.

### Travail à réaliser et preuve attendue

1. Lire steering.h/evaluate, séquences/programmes déclaratifs/requêtes d'endpoints,
   NavigationPlan/Session, MovementExecution et autorité hôte/contacts. Cartographier
   ce qui peut consommer une préférence AVANT admission, et ce qui exige une
   capacité physique manquante. Vérifier que les adapters Ground/Volume peuvent
   partager la même composition sans nouvelle fabrique de comportement.
2. Définir cible/corridor/progression : origine de la guide, frame/révision,
   passages obligatoires, boucles/intersections, déviation, arrivée et limites
   de scan/mémoire/travail. Le point le plus proche ne remplace pas un état
   canonique. Distinguer un contrôleur géométrique des garanties physiques.
3. Choisir le raccord minimal réellement consommé par les builders/profils et
   un parcours Studio existant. Si une continuation est nécessaire, documenter
   la propriété de la commande engagée, les reçus, le manque de prochaine phase,
   arrêt/hold et grants ; étendre le propriétaire existant au lieu d'en créer
   un concurrent. Ne pas déclarer un waypoint atteint depuis une prédiction.
4. Avant code, inscrire chaque décision/alternative/limite et ses trois sources,
   puis fixer tools/test/DEVELOPMENT.md pour le composant et ses régressions
   directes seulement. Trois à cinq catégories significatives : sélection/
   progression, physique/permissions, autorité/epochs, ressources/isolation,
   consommation réelle. Aucun lancement de campagne générale des solveurs.
5. Implémenter, retirer les chemins remplacés, qualifier avec vrais mouvements
   hôtes et corps observé sol/vol, refus/arrêts sans actuation cachée. Commenter
   les optimisations (tailles, temps, temporaire/retenu, hypothèses/coûts exclus)
   et conserver un profilage opté/borné sur charge réelle quand pertinent.
6. Auditer T16 par exigence/scopes : le socle composable ne clôt pas les 126 intentions,
   coordination/ORCA, toutes dimensions, très longue distance ou bindings. Garder
   ces exigences au backlog ; aucune redéfinition de l'objectif global autour
   du premier parcours qui passe.

### Prochaine action et sortie

Confronter les quatre frontières ci-dessus avec le code et les sources pour
choisir la réalisation de suivi, puis consigner et implémenter le contrat.
À la fin de T16 : contexte/résultats/preuves dans docs/, remaining.md sur preuves,
commit/push, puis remplacement complet du bloc courant selon
[le cycle](docs/developpement.md). Aucun blocage externe identifié.
