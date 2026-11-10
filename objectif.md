# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète ; terminer une
unité ne ferme ni cet objectif ni une obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Contexte et résultat visé

U19/U25 demandent les grands chaînages définis d'abord en C++, puis de vrais
bindings Java : corps hôte, mouvements sélectionnés, routing/réparation,
smoothing ordonné, steering multi-axes, évitement, reprise, limites et ouverture
agent/monde/but. U04/U07 imposent configurations communes/par profil et ressources
publiques ; U20 garde les mouvements chez l'hôte. Les conditions composent les
services réels. La physique et l'admission restent natives ; Java transporte.

Le contrat présent est documenté dans les propriétaires existants :
[profil et suivi natifs](docs/kernel.md#native-profile-following-chain),
[requête native](docs/kernel.md#native-agent-request),
[contexte capturé](docs/kernel.md#native-navigation-context),
[politique de reprise](docs/kernel.md#native-recovery-policy),
[décision sourcée](docs/architecture.md#native-recovery-policy) et
[preuves ciblées](docs/build.md#native-recovery-policy).
Ces preuves ne ferment pas le grand DSL ; [remaining](remaining.md) reste 17/22.
L'objectif global reste actif, avec ses cinq obligations larges.

### Action courante — P36c3 — reprise sûre d'une phase engagée

#### Problème actuel vérifié

La politique native execution(limites).recovery(politique).end() possède ses
seuils et ses continuations. Le pont ordinaire ne fonctionne qu'aux jonctions
admissibles. En cours de phase, une déviation dépassant les tolérances de mesure,
même dans l'enveloppe comportementale rejoin, déclenche l'arrêt. Ce refus est
sûr, mais ne répond pas encore à la reprise fluide des petites perturbations.
Les tests actuels attestent cette limite, sans en faire une réussite produit.

Le contrat MovementCommandTarget de execution.h autorise transition seulement
après l'extrémité précédente. MovementEngagement décrit une phase appliquée ;
son maintien ne prolonge ni l'autorité ni la validité du modèle. Une simple
modification de canRecover pour accepter un milieu de phase violerait donc le
contrat de l'hôte. Chercher une capacité réelle de raccord, pas supprimer ce garde.

#### Prochaine action concrète

1. Auditer execution.{h,cpp}, guide_recovery, MovementEngagement,
   SteeringExecution, les hôtes ForceHost et les consommateurs/transport C.
   Cartographier observations reçues, temps de phase, durée restante, effets
   initiaux/terminaux, contacts et impulsions. Vérifier ce qui est substituable
   pendant une phase, avec preuve d'arrêt/refus conservée. Lire les comportements
   équivalents déjà utilisés en Studio ; aucun ancien owner à restaurer.
2. Confronter au moins trois sources primaires indépendantes pertinentes sur
   suivi avec dynamique, contrôle/replanification et remplacement/effets atomiques.
   Distinguer correction de tracking, nouvelle trajectoire sous la même autorité
   et nouvelle recherche. Consigner ici décision, justification, alternatives,
   limites et coûts avant code. Ne pas importer le modèle voiture d'un papier
   comme garantie sur les mouvements déclaratifs génériques.
3. Choisir le raccord minimal dans les owners présents : observation fraîche,
   enveloppe publique distincte des tolérances, préparation physique du corps
   complet et conservation des événements/fences/capacités. Si le remplacement
   engagé exige une capacité hôte supplémentaire, la rendre explicite, refusée
   avant effets quand absente, sans changer silencieusement transition. Les reçus
   inconnus retiennent le mouvement réellement possible et son propriétaire.
   Une préférence ORCA/steering ne remplace jamais cette preuve physique.
4. Préserver arrêt/replan/attente comme repli honnête pour modèle/contact/temps
   incompatible, source périmée, quota insuffisant, coordination/régional sans
   autorisation ou modification d'un événement irréversible. Ne pas annoncer un
   support générique en n'autorisant qu'un cas hôte caché. Exposer les capacités
   effectivement prouvées et conserver les autres dans le périmètre restant.
5. Avant tests, définir trois à cinq catégories ciblées dans
   tools/test/DEVELOPMENT.md : petites/grandes perturbations avant et après reçu,
   physique/contacts/événements, capacités et sources, quotas exacts/insuffisants,
   autorité/refus/reçus inconnus jusqu'à arrivée ou arrêt Ground/Volume.
   Réutiliser les builds existants ; régressions directes seulement. Commenter
   tout gain avec complexité et preuves comparables ; aucun benchmark global
   ni artefact disque implicite pour cette tranche.

#### Décision avant code — P36c3

- D1 : ajouter rejoinDuringPhase, faux sans opt-in, à NavigationRecoverySettings.
  La section execution du profil reste propriétaire. Réutiliser l'échantillon de
  comparaison pour l'enveloppe position/vitesse, à l'instant confirmé, sans second
  sampling pour classer, seuil caché ou renouvellement du budget.
- D2 : commande retarget distincte de transition : begin contient l'ancien elapsed,
  end=0, owner/modèle/corps/endpoint complet inchangés, durée restante exactement.
  Préparer physiquement depuis l'état observé, sans sauter de phase/fence/événement.
- D3 : capacité pure O(1) MovementModel::permitsRetarget(active,elapsed,replacement),
  refusée par défaut. L'interpréteur stateless sans transfert impulsionnel, takeoff
  ou pose peut l'attester ; modèle opaque/discret/pose reste opt-in. Ajouter
  MovementPhasePolicy::permitRetarget refusé par défaut. Following partage sa
  recherche de modèles autorisés, sans franchir de jonction. Le target vérifie
  cette opération à l'application ou refuse avant effets ; le profil ne lui
  confère pas une capacité d'actuation.
- D4 : seul le reçu appliqué remplace le candidat et décale son origine locale ;
  movementIndex/deadline restent inchangés. Inconnu conserve candidat précédent,
  commande et autorité inconnue, sans resubmit ; refus conserve l'ancien mouvement
  et demande stop. Une interruption pendant le reçu vise le mouvement réellement
  appliqué ensuite. Une erreur après effets ne peut prétendre annuler les effets.
- D5 : ForceHost réutilise ses forces/contrôles existants pour cette transaction,
  sans seconde physique ni nouvelle impulsion initiale. Refuser régional/coordonné/
  local/groupe, passivité, pose, contacts ou modèles non supportés. Ajouter le kind
  aux catalogues de transport et à l'enum Java, sans changer les layouts C. L'option
  de profil reste native jusqu'au raccord fluent C/Java ; pas d'activation implicite.

Calcul dans algorithms/phase_retarget.cpp, mécanismes partagés dans detail/ et
mêmes owners. Une tentative, espace retenu O(1), scratch physique borné ; permission
indexée O(log M), hors coûts modèle/monde comptés au même grant. Pas de copie du
guide/recherche. Continuité depuis position/vitesse observées, pas promesse de
continuité en accélération/jerk que les modèles actuels ne décrivent pas tous.

Alternatives rejetées : élargir silencieusement transition ; publier avant reçu ;
inférer la capacité d'un nom ou des seuls endpoints d'un modèle opaque ; recalculer
tout le chemin ; nouveau contrôleur de reprise. Les capacités absentes gardent le
repli arrêt, sans les retirer du périmètre restant.

Sources primaires indépendantes consultées le 10 novembre 2026 :

1. [ROS 2 Control, Trajectory Replacement, rolling](https://control.ros.org/master/doc/ros2_controllers/joint_trajectory_controller/doc/trajectory.html#trajectory-replacement) :
   ancrage temporel et préfixe exécuté. Documentation de développement, sans
   garantie sur les contacts/corps RGN ; aucune dépendance ROS ajoutée.
2. [Berscheid et Kröger, RSS 2021](https://arxiv.org/pdf/2105.04830) : génération
   depuis l'état courant sous contraintes. Son modèle accélération/jerk n'est pas
   importé ; aucune optimalité ou régularité d'ordre trois revendiquée.
3. [Fox, Burgard et Thrun, 1997](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf) :
   atteignabilité, préférence et repli physique restent distincts. Le modèle
   synchro-drive ne valide pas les mouvements génériques RGN.
4. [Abrahams, Exception Safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
   invariants de publication/refus ; validation et effets inconnus ne sont pas
   un rollback de l'autorité.

Qualification avant tests : cinq catégories retarget-{journeys,capabilities,
receipts,resources,epochs}, perturbations Ground/Volume, endpoint/deadline,
physique/événements/target refusés, inconnu/interruption, quotas exacts/insuffisants,
versions. Régressions directes recovery-policy/following/ForceHost et commande.

#### Frontières de suite à conserver

- La session conserve sa configuration sélectionnée, souvent repair, sans
  snapshot principal. Un restart statique à partir du profil principal doit
  d'abord définir les entrées réellement détenues ; ne fabriquer ni configuration,
  ancrage canonique, mapping de remesh ou grant pour simplifier la reprise.
- Contexte, suivi fluent et politique execution/recovery ne sont pas encore
  exposés par les nouvelles chaînes C/Java. Les entrées directes existantes
  restent des consommateurs conservés, pas une preuve de parité de ces proxies.
  Exposer ensuite les mêmes capacités/quotas/diagnostics natifs, sans dupliquer
  d'algorithmes ni introduire un DSL seulement Java.
- Les compositions de smoothing/steering, profil commun/individuel/requête,
  permissions, versions et catalogues gardent leurs contrats. Le noyau ne crée
  pas de comportements walk/jump/dash ; les descriptions restent chez l'hôte.
- Toute entrée détenue a une durée de vie explicite, y compris PMR, programmes,
  callbacks et reçus. Une autorité à la fois ; ni planning ni annulation ni
  destruction ne prouve un arrêt. Ne pas renouveler implicitement les budgets.

### Qualification et critères de fin de T172

Le périmètre entier reste corps/mouvements/domaines, recherche/réparation,
smoothing, steering/gardes, évitement/reprise, limites et agent/monde/but : grands
chaînages natifs possédés, puis parité Java, mêmes configurations/provenances/
permissions et réalisations physiques Ground/Volume. Une syntaxe fluide ou un
transport ne qualifie pas un service absent. Le backlog global ne se réduit pas
aux tests qui passent ; aucune case fermée sans preuves de son périmètre.

Après chaque unité qualifiée : archiver contexte/décisions/sources/preuves dans
docs/, commiter et pousser le lot conventionnellement, puis remplacer le bloc
courant par la prochaine lacune réelle. Aucun journal de tâches closes ici.
Préserver steering utilisateur, licences, FlameGraph et intégrations non concernées.
Architecture déléguée : poursuivre sans validation étape par étape, demander
seulement l'intention produit manquante ou un véritable changement de périmètre.
