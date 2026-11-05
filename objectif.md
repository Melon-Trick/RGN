# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T17b : calcul d'évitement et domaine physique

### Contexte et exigences

U02/U03/U05/U07/U19–U22 demandent un multi-agent générique, composable avec
mouvements hôtes et préférences steering, faible mémoire, réglages communs et
par profil, 2D/2,5D/3D. Le [voisinage observé T17a](docs/kernel.md#observed-neighbors)
fournit un snapshot cohérent, enveloppes et requêtes complètes sous quotas ; ce
n'est pas un évitement. Le [rangement D54](docs/architecture.md#séparation-des-stratégies-et-de-leur-backend--d54)
est terminé : chaque implémentation concrète va sous algorithms/, backend partagé
sous detail/, composition et registres à la racine. Aucune restauration de CBS.

Les primitives steering donnent une préférence. La navigation possède déjà
préparation physique, MovementPhasePolicy et unique MovementExecution ; ne pas
recopier la physique, le suivi ou la publication dans un second simulateur.
Une vitesse constante admissible n'atteste pas une trajectoire exécutée avec
rampe d'accélération, saut, impulsion ou mouvement verrouillé.

### Autorité et invariants

- Décisions techniques déléguées : alternatives/limites et trois sources
  indépendantes avant réalisation, sans validation utilisateur par étape.
  Seul sur main, commits/push cohérents, steering utilisateur/upstreams/licences/
  Foxglove préservés. Runtime sans I/O/profilage/build implicite.
- Mouvements et géométrie/capacités fournis par l'hôte, mêmes contrats et owners.
  Pas de mode natif walk/jump/dash/flight, moteur par provider ou copie Java.
- Réutiliser observations/identités/epochs et partages bornés. Buffer, crédits,
  scratch et éventuel état individuel explicites. Pas de voisins tronqués,
  vitesse inconnue supposée nulle, coopération déduite d'owner ou crédits renouvelés.
- Configuration publique des distances, horizons, bornes, précision et ressources ;
  profils sélectionnent explicitement leurs capacités. Ne pas exposer de réglage
  ORCA/évitement inactif, de poids qui annule silencieusement une contrainte,
  de fallback non demandé ou de résultat infaisable qualifié de sûr.
- Déclarer le modèle physique soutenant chaque garantie. L'hôte inconnu ne prend
  pas la moitié d'une responsabilité réciproque par défaut. La fraîcheur d'une
  observation ne garantit pas son comportement futur.
- Exécution engagée non retargetée silencieusement ; protocole de reçus,
  interruptions observées et autorité existante conservé. Pas de snapping ou
  publication au monde par un solveur d'évitement.

### Recherche relue et direction à détailler avant code

Trois groupes pour les responsabilités : S01/Reynolds, S05–S06–S102/ORCA–RVO–AVO
(un seul groupe lié) et S103/Nav2, consignés dans docs/research/refoundation_sources.md.
Relecture complémentaire déjà engagée :

- [ORCA, article des auteurs conservé par Utrecht](https://ics-websites.science.uu.nl/docs/vakken/mcrws/papers_new/van%20den%20Berg%20et%20al%20-%202011%20-%20Reciprocal%20n-body%20collision%20avoidance.pdf) :
  agents holonomes, géométrie/perception et responsabilité compatibles. Le lien
  PDF de la page historique des auteurs est cassé ; ce miroir universitaire est
  l'article original. Préférence, contraintes, infaisabilité et sûreté physique
  restent distinctes. Aucun code RVO2 importé.
- [Seidel, Small-Dimensional Linear Programming](https://people.eecs.berkeley.edu/~jrs/meshpapers/SeidelLP.pdf) :
  algorithme incrémental en dimension fixe et complexité espérée sous ordre
  aléatoire. Un ordre déterministe ne bénéficie pas automatiquement de sa borne.
- [Shewchuk, Robust Predicates](https://www.cs.cmu.edu/~quake/robust.html) :
  signes géométriques fragiles près des dégénérescences ; long double ou un
  epsilon caché ne constituent pas une preuve portable. Pas de code repris.
- [CGAL QP Solver](https://doc.cgal.org/latest/QP_solver/index.html) :
  distinguer contraintes, objectif et certificat/infeasibilité ; représentation
  dense et calcul exact ont des coûts. Alternative documentaire, pas dépendance.

Cette lecture n'approuve pas une nouvelle API ni un solveur déjà implémenté.
Les choix dans le produit convenu sont délégués : consigner le contrat précis,
ses trois sources pertinentes et ses limites ici avant l'implémentation.
Comparer ORCA cinématique puis réalisation certifiée, dynamique réellement
supportée et validation de trajectoire hôte, sans attribuer les garanties du
premier à une rampe physique différente. Une première tranche limitée doit
laisser explicitement ouverts les domaines et mouvements non qualifiés.

### Réalisation et critères de fin

1. Auditer les capacités actuelles, corps/enveloppes, bornes de vitesse, temps,
   frames et admission physique. Définir une tranche d'évitement réelle et ses
   hypothèses ; ne pas ajouter une interface ou option factice pour la forme.
2. Écrire le contrat de calcul/erreurs/configuration/ressources et la composition
   existante avant code. Comparer alternatives, préciser 2D/2,5D/3D, coopération,
   acteurs inconnus, overlaps initiaux et absence de solution. Relever les coûts
   de sélection des voisins, contraintes, solveur, état conservé et validation.
3. Implémenter le calcul retenu dans avoidance/algorithms et ses mécanismes
   partagés sans duplication. Oracles indépendants et trois à cinq catégories
   ciblées : géométrie, dynamique/modèle, composition, validité/refus, ressources.
4. Consommer les observations communes et préférences steering par les builders/
   owners existants ; démontrer ce qui est réellement réalisé physiquement.
   Ne pas cocher un évitement complet ou la coordination depuis le seul calcul.
5. Tests ciblés Windows/Linux et instrumentation appropriée ; corpus variés,
   budgets/mémoire, captures/FlameGraph utiles avec sorties optées bornées.
   Réutiliser les arbres/SDK ; pas de campagne entière par défaut.
6. Documenter résultats/contexte/limites dans docs/, actualiser remaining et les
   intentions couvertes avec preuves, commit/push puis remplacer ce bloc par la
   tranche suivante. L'objectif global garde tous ses besoins non réalisés.

### Prochaine action

Le [backend privé D55](docs/kernel.md#velocity-projection) est implémenté et
qualifié dans son périmètre numérique. Son contexte/décisions/preuves sont
conservés dans ce propriétaire ; T17b reste ouverte, sans API/clé ORCA disponible.

**Étape D56 à définir avant code.** Spécifier le corps géométrique conservateur,
le modèle de prédiction des voisins, horizons/repères et coopération explicites,
la construction des demi-espaces et les marges numériques réservées avant appel
à D55. Relire la formulation originale et les alternatives, conserver trois
sources indépendantes pertinentes, puis réaliser l'algorithme concret sous
avoidance/algorithms et sa composition dans les owners existants. Aucune vitesse
inconnue supposée nulle ni responsabilité réciproque attribuée à un acteur inconnu.
L'absence de candidat et les limitations physiques restent des refus explicites.

La couverture des **126 intentions steering** demeure ouverte : 9 primitives,
6 recettes composées, 28 responsabilités hôtes, 83 capacités différées dans
[le catalogue](docs/steering_coverage.csv). Ce classement n'est pas un compteur
d'implémentations terminées. Composition pondérée native disponible ; composition
avancée, orientation, autres modes et leurs réalisations restent au backlog,
comme les autres dimensions, la longue distance et les bindings. ORCA est une
prochaine tranche, pas le dernier travail de l'objectif global.

Pas de blocage externe identifié.
