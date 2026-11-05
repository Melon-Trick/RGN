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

- [ORCA, article original des auteurs](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf) :
  agents holonomes, géométrie/perception et responsabilité compatibles.
  Préférence, contraintes, infaisabilité et sûreté physique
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

Le [service de population D57](docs/kernel.md#orca-population) assemble le
voisinage et rend une proposition cinématique. La prochaine tranche doit
relier cette proposition à la trajectoire préparée et à son admission.

1. Auditer `MovementPhasePolicy`, `MovementExecution::preparePhase`,
   `MovementTrajectory` et les vérificateurs continus existants. Localiser
   la frontière entre une préférence de vitesse, la trajectoire que le modèle
   prépare et la première commande susceptible d'être appliquée.
2. Comparer la vérification continue de la trajectoire préparée contre des
   occupations bornées, une enveloppe d'écart par rapport à la vitesse D57
   et un modèle qui applique immédiatement la vitesse. Spécifier les domaines,
   les bornes de repères/temps, la précision et les refus sous crédits avant
   le code, avec au moins trois sources indépendantes. Garder le traitement
   d'un acteur externe distinct d'un engagement réciproque.
3. Raccorder une tranche physique via les propriétaires existants. Préserver
   la version du snapshot, les permissions et la validation du corps, les
   phases verrouillées, les interruptions et les reçus. Un refus ne publie
   aucune proposition non vérifiée. La simultanéité de deux adoptions doit être
   démontrée avant d'en utiliser la garantie.
4. Qualifier trois à cinq catégories ciblées. Inclure un mouvement que D57
   proposerait mais que sa réalisation physique doit refuser, un voisin
   externe sous borne et des scénarios physiquement observés dans les domaines
   supportés. Mesurer ressources et performance dans ce pipeline consommé.

La couverture des **126 intentions steering** demeure ouverte : 9 primitives,
6 recettes composées, 28 responsabilités hôtes, 83 capacités différées dans
[le catalogue](docs/steering_coverage.csv). Ce classement n'est pas un compteur
d'implémentations terminées. Composition pondérée native disponible ; composition
avancée, orientation, autres modes et leurs réalisations restent au backlog,
comme les autres dimensions, la longue distance et les bindings. Le raccord
ORCA et les compositions avancées ont des critères de fin distincts.

Pas de blocage externe identifié.
