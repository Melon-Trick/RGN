# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T16e : cibles observées et primitives de translation

### Lot actif — T16e.2 : réalisation physique et vérification visuelle

Les [contrats et calculs D42](docs/kernel.md#steering-kinematic-targets) sont
qualifiés : cible cinématique empruntée par appel, repère/époque/validité,
paramètres typés, validation par stratégie et même builder/configuration.
Contexte, décisions, alternatives, sources, preuves et limites sont dans docs/.
La [couverture par intention D43](docs/navigation.md#couverture-par-intention--t16ed43)
est explicite dans un seul catalogue documentaire. Elle ne qualifie pas des
capacités absentes. T16e reste ouverte : les quatre nouvelles préférences n'ont
pas encore leur démonstration physique/visuelle dédiée.

### Autorité et invariants

- Choix techniques délégués : documenter avant code contexte, décision,
  alternatives, limites et trois sources primaires indépendantes pertinentes.
  Pas de validation étape par étape ; demander seulement une intention produit
  manquante ou un changement de périmètre. Travail seul sur main, commits/push
  cohérents. Préserver steering utilisateur, Foxglove, licences et FlameGraph.
- Un kernel, résolveur et autorité d'exécution existants. La préférence ne
  certifie ni trajectoire, ni collision, ni arrivée. Les mouvements et effets
  appartiennent à l'hôte ; aucun mode métier ajouté au kernel.
- Cible fournie par données et observations réelles de l'hôte de démonstration.
  Ne pas déplacer le corps depuis une courbe prévisionnelle ou confondre une
  cible marquée avec un second agent coordonné. Temps/repères/epochs sont explicites,
  emprunts stables pendant l'appel, état des agents jamais dans le registre partagé.
- Les limites physiques restent celles du profil hôte. Une cible dynamique ne
  permet pas d'annuler un mouvement engagé, de relâcher un contact ou d'inventer
  une vitesse manquante. Préparer un endpoint complet compatible puis utiliser
  l'autorité et les reçus existants. Aucun retarget en cours de phase.
- Pas de réglage comportemental caché ou de budget renouvelé implicitement.
  Valeurs/configurations et compteurs de travail restent publics et explicites.
  Réutiliser arbres/SDK et plafonner les sorties optées ; pas de campagne complète.

### Décisions à instruire avant implémentation du consommateur

1. Inspecter la réalisation physique actuelle dans steering_tests.cpp et l'hôte
   de forces Studio ; choisir une composition de test réutilisant les services.
   La validation mathématique de T16e.1 ne doit pas devenir une fausse preuve de
   mouvement réel. Sources : S01/Reynolds pour préférence/locomotion, S03/OMPL pour
   validation du corps et S55/ROS Actions pour demande/reçu/terminaison observée.
   Trois projets indépendants, aucune dépendance nouvelle importée.
2. Définir comment l'hôte fournit les observations de cible : position à sampledAt,
   vitesse, repère versionné, révision et validUntil, puis comment le builder est
   appelé avant préparation d'une nouvelle phase. Publier les hypothèses de cible
   et les limites ; pas de garantie de capture d'un acteur imprévisible.
3. Définir un corpus court mais varié Ground/Volume pour FLEE, MATCH_VELOCITY,
   PURSUE/EVADE, avec observations statiques/mobiles, limites et perturbations
   pertinentes. Trois à cinq catégories réelles : réalisation, composition,
   refus/capacités, autorité/epochs et ressources. Éviter les variantes qui ne font
   que répéter la même assertion ou du code par situation.
4. Choisir la vérification visuelle pertinente dans les consommateurs existants :
   corps effectivement observé, cible et référence distingués, vitesses/états
   publiés comme faits. Une figure de traces n'est pas un clic Studio ou un test
   Minecraft. Ne pas ajouter les stratégies cinématiques au suivi de guide si
   aucune observation de cible n'y existe réellement.

### Validation et fin du lot

**D44 — Réalisation de test réutilisant les propriétaires.** Après relecture de
S01/Reynolds, S03/OMPL et S55/ROS Actions le 5 novembre, ajouter un consommateur
natif de test, pas un contrôleur de production ou un moteur parallèle. Reprendre
SceneWorld/ForceHost et les déclarations hôtes de mouvement déjà utilisées par
steering_tests.cpp. L'hôte de ce corpus est holonome, accélération constante par
phase : il fournit position terminale = position observée + (vitesse initiale +
préférence)*durée/2, support/état conservés et durée explicite. Préparation du corps
entier par MovementSequenceBuilder, exécution et reçus par MovementExecution.
Aucune position du corps assignée depuis cette prédiction ; seul ForceHost intègre.
Alternatives écartées : simulateur de steering qui écrit directement la position,
contournement des contacts, nouvel acteur de coordination ou chemin Studio factice.

**D45 — Cibles, corpus et traces.** La cible est une balise cinématique de l'hôte,
signal déterministe position0 + vitesse*t avec observation datée et latence
explicite, pas un deuxième personnage physique ou coopératif. Même repère/temps
que le corps, versions nouvelles à chaque observation. Fixtures explicites :
quatre stratégies x Ground/Volume, avec perturbation de vitesse de cible pour
matching/poursuite et translation du repère de certains essais. Réglages de
test centralisés et crédits cumulatifs ; pas de réglage caché du runtime.
Comparer préférences/endpoint et observations, vérifier phases et bornes ;
ne pas exiger ni annoncer une convergence universelle de PURSUE/EVADE.

Cinq catégories : réalisation, composition/isolation, refus physiques/données,
autorité/reçus/interruption et ressources. Capture CSV stdout optée par CLI avec
plafond de lignes obligatoire, catalogue d'en-tête dans le pilote et échec sur
erreur d'écriture. Renderer scientifique hors runtime, traces observées et cible
distinctes, compteurs/versions/configurations conservés. Les figures ne sont pas
une démo Studio interactive ou une qualification Minecraft. Les limites de
naturalité (oscillations/variation de vitesse) seront mesurées, pas masquées.

Compiler seulement les composants/consommateurs modifiés et leurs régressions
directes, préciser le scope avant exécution dans tools/test/DEVELOPMENT.md.
Exiger des mouvements réellement préparés et intégrés, refus explicites sans
faux effet/succès, et retrait réel des autorités. Mesurer ressources et travail,
commenter toute optimisation avec tailles/complexité/hypothèses/coûts exclus.
La mémoire de setup/observations et la PMR par appel restent des périmètres distincts.

Les profils T16d.4 restent des références Debug à piles partielles ; ne pas les
présenter comme une mesure des nouvelles préférences. Si une optimisation ou un
profil devient nécessaire, choisir une charge comparable et des collectes optées
bornées. Aucun gain ou coût nul déduit de l'absence d'un sample.

Mettre à jour les preuves propriétaires et les limites du catalogue de couverture
seulement après cette qualification. T16e ne ferme ni les 126 intentions, ni ORCA,
la coordination ou toutes dimensions. Sur fin réelle du lot : documenter contexte/
décisions/preuves dans docs/, mettre remaining à jour, commit/push, puis remplacer
entièrement ce bloc par la prochaine tâche nécessaire. Pas de journal ici.

### Prochaine action

Inspecter le raccord physique de test existant, documenter la composition de
réalisation et le corpus avant code. L'objectif entier demeure actif : orientation,
évitement/ORCA, coordination, autres smoothing, dimensions, longue distance et
bindings restent au backlog. Aucun blocage externe identifié.
