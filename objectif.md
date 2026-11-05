# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T16 : composition smoothing/steering dans les parcours

### Lot actif — T16d.2 : service natif de suivi configurable

U02/U04–U07/U16/U18–U22 demandent des services naturels, composables, légers,
configurables et exécutables par l'hôte. Le [steering pondéré](docs/kernel.md#steering-preferences),
les [shortcuts physiques](docs/kernel.md#physical-shortcuts), leur
[publication par les propriétaires](docs/kernel.md#owner-smoothing) et leur
[consommation Studio](docs/studio.md#studio-smoothing) ont leurs preuves et limites.
Le [raccord d'admission](docs/kernel.md#phase-admission-policy) accepte maintenant
une policy possédée et revalide sa proposition depuis l'observation réelle.
Ce point d'extension ne fournit pas encore le service de suivi prêt à composer.

Le nouveau service doit choisir une cible et une préférence réalisable sans
obliger chaque hôte à réécrire le suivi. Réutiliser SteeringRegistry,
prepareMovement et l'unique MovementExecution ; pas de contrôleur concurrent,
logique métier walk/jump/dash/flight ou manipulation directe de l'actionneur.
Le [classement des 126 intentions](docs/navigation.md#steering-composition) reste
la cible globale ; ni cette primitive ni les deux démonstrations ne la ferment.

### Autorité et invariants

- Choix techniques délégués dans le produit convenu : avant code, contexte,
  décision, au moins trois sources primaires indépendantes pertinentes,
  alternatives, limites et qualification. Aucune validation étape par étape ;
  demander seulement une intention produit manquante ou un changement de périmètre.
- Travail seul sur main. Préserver steering utilisateur/Foxglove/licences/
  fixtures/FlameGraph. Commits/push cohérents et ciblés ; runtime indépendant
  de Studio/Minecraft/profilage, aucune dépendance GitHub de production.
- États complets, unités/frame/corps, modèles et configurations explicites.
  Paramètres, tolérances, limites, vitesses, horizons, poids et budgets publics.
  Aucun défaut comportemental caché, faux succès, budget accru ou retry implicite.
- Une MovementExecution et un propriétaire physique. Commandes, reçus inconnus,
  arrêt observé, temps et grants restent indépendants du planning. Ni mutation
  du mouvement engagé ni remplacement d'une autorité présente.
- Une prédiction n'est jamais une observation ; la préférence n'est ni trajectoire
  ni preuve de contacts/collision/dynamique. La réalisation commune conserve
  corps, points/support/hostState, durée, événements et destination finale.
- Permissions liées au guide final exact, après smoothing éventuel. Modèle
  autorisé par identité d'objet et passages obligatoires explicites. Une nouvelle
  révision impose une nouvelle liaison ; aucun ancien ordinal réutilisé.
- Le guide/search reste canonique. Un endpoint réalisé de vitesse différente
  n'est pas un ID de graphe ; pas de projection implicite pour réparer une session.
- Partage immuable, état par agent isolé, pas de matrice de paires recopiée.
  Callbacks sérialisés, non réentrants, coopératifs/non préemptibles. Vies PMR,
  monde, modèles et registre explicites. Pas d'historique d'agent dans un registre.
- Disque : arbres/SDK réutilisés, captures possédées et bornées. Limites d'écriture
  APRÈS build ; aucune reconstruction/IO/report runtime implicite. Retirer les
  dérivés inspectés seulement par chemins et empreintes vérifiés.

### Décisions avant implémentation du service

**D22 — Composition native possédée.** Fournir un builder de données qui produit
une MovementPhasePolicy immuable, avec registre steering possédé, paramètres,
permissions de modèles et jonctions obligatoires liés à l'entrée. Le callback
reste une extension avancée, pas l'unique façon de suivre. S01/Reynolds sépare
steering et locomotion ; S03/OMPL maintient la validation du mouvement ; S18/RAII
motive l'ownership explicite des ressources retenues. Trois groupes indépendants.
Alternative écartée : nouvelle autorité, registre métier ou hôte contraint de
réimplémenter le calcul. Le builder ne doit pas prétendre posséder transitivement
une géométrie ou une PMR empruntée. Les quotas de construction/résidence/appel
et les erreurs doivent être précis avant code, sans framework général ajouté.

**D23 — Progression ordonnée, cible bornée.** Prendre l'index de phase établi par
les observations/reçus de MovementExecution. Calculer la cible vers l'avant du
guide avec distance et fenêtre publiques, sans sauter une frontière physique ou
une jonction obligatoire ; ne pas chercher globalement le point le plus proche.
S01/Reynolds donne la cible vers l'avant et ses limites aux virages ; S03/OMPL
impose une validation complète ; S83/Ruckig III–IV distingue état terminal,
durée et faisabilité dynamique. Trois groupes indépendants. Le scan ordonné
évite l'ambiguïté aux croisements/boucles mais n'est ni localisation dans un
corridor ni suivi continu en dehors des phases. Pure Pursuit S88 et Regulated
Pure Pursuit S89 restent des alternatives à hypothèses de véhicule, sans
courbure automobile transposée à toute translation 3D.

**Réalisation à trancher dans le code actuel avant implémentation.** Une seule
préférence peut refuser un guide valide dans un virage. Comparer au moins :
(a) préférence unique et refus explicite ; (b) famille finie de vitesses candidates
configurée publiquement, testant la phase courante ET une continuation physique
vers l'état suivant du guide ; (c) retiming global ou contrôleur à horizon glissant.
Pour (b), les essais sont le travail explicite d'une recherche locale bornée,
pas des retries silencieux ; épuisement/exception/stale restent fatals, aucun
budget remis à zéro. Une continuation prédite ne prouve pas son observation.
Pour (c), la sémantique sûre de continuation/hold/grants dépasse ce lot et ne
sera pas simulée par une mutation de phase engagée. S01/S03/S83 fondent cette
comparaison ; la notice DWA consultée n'autorise pas ses garanties détaillées
sans lecture du papier. Consigner le choix, son API, ses bornes et limites ici
avant code, plutôt que choisir le premier cas donnant une courbe facile.

Les références, sections consultées et limites figurent dans
[le catalogue primaire](docs/research/refoundation_sources.md). Trois sources
motivent un choix ; elles ne constituent pas une preuve du programme RGN.
Aucune nouvelle approbation utilisateur n'est attendue pour ce lot.

**D26 — Essai mémoire guidé par mesure, avant code.** Le lot natif qualifié
atteint peak_pmr=27952 sur ses six parcours de profilage ; les essais physiques
sont successifs et le pool standard réserve des lots supplémentaires. Mesurer
pool_options.max_blocks_per_chunk demandé à une unité structurelle, sans changer
la famille, les quotas, la physique ou les crédits. Ne pas supposer que la STL
réserve exactement un bloc : ses options et classes de taille restent propres
à l'implémentation. Conserver les deux captures/temps/empreintes ; ne retenir
que si le pic diminue à résultats/travail identiques et tests ciblés conservés.
S45/WG21 N4861 mem.res.pool décrit pools/options/libération ; S18/Per.6 demande
mesure et S73/Protobuf distingue granularité et vie des arènes. Trois travaux
distincts ; ni dépendance Protobuf ni allocateur maison. Alternative : croissance
standard inchangée ; supprimer le pool ferait accumuler les scratch des essais
dans l'arène du propriétaire. Aucun gain CPU promis ni budget augmenté.

**D24 — Réalisation retenue avant code.** Une liste publique finie de poids,
strictement décroissante dans [0,1], interpole la vitesse du guide vers la
préférence du registre ; aucun poids/défaut ajouté implicitement. Tester dans
cet ordre la phase actuelle depuis l'observation, puis la phase suivante vers
son endpoint complet ORIGINAL. Choisir le premier candidat dont ces deux
préparations communes respectent événements et plafond public absolu de coût
PAR PHASE. Les refus physiques/unsupported rejettent ce candidat ; erreurs,
stale et épuisements terminent l'appel sans autre essai. La liste peut omettre
zéro : aucun repli vers le guide n'est alors inventé. Une liste finie reste
incomplète ; aucune optimalité, viabilité infinie ou évitement dynamique garanti.
La continuation est une prédiction validée dans le snapshot, pas un reçu ;
l'autorité prépare encore le candidat effectivement choisi avant commande.
S01/Reynolds (préférence/locomotion et virages), S03/OMPL (validation du mouvement)
et S83/Ruckig III–IV (état/durée/faisabilité) sont trois groupes indépendants.
Cette adaptation RGN n'est ni DWA ni Ruckig. Une seule préférence se montre trop
fragile aux virages ; le retiming global et le streaming exigent d'autres contrats.

**D25 — Données et bornes retenues avant code.** PathFollowingBuilder copie
clé/poids/permissions sous quota possédé ; modèles et registre partagés sous
ownership vérifié, monde et PMR empruntés explicitement. Les fences sont triées
et liées à la révision exacte du guide ; seules les deux phases autorisées par
identité peuvent partager une vitesse éditée. Réutiliser la même règle
structurelle de jonction dans le service et MovementExecution. Cible partant
du terminal actuel, avancée le long des segments futurs sous distance et nombre
de phases publics, arrêt sur la première frontière fixe ; zéro conserve sa
sémantique. Temporaire total sous cap public, pool standard local pour réutiliser
les allocations de préparations successives, aucun cache retenu par agent.
Consigner scans/essais/préférence/poids retenu dans un résultat local, pas un
dernier-état mutable partagé. S18/RAII, S03/validité et S55/autorité sont les
trois groupes pour les vies et erreurs ; S01/S03/S83 pour la sélection.
Les epochs de modèles/monde et les quotas sont revérifiés après callbacks ET
retrait du scratch. Le pool n'a pas une taille de bloc normative ; son pic réel
est compté et plafonné. Les contrôles fixes/registre/allocateurs sont séparés.

### Travail et qualification attendus

1. Confronter la réalisation bornée aux modèles/programmes actuels, effets,
   coûts et scratch. Choisir et documenter la politique générique, la cible,
   les erreurs et les quotas ; partager les règles structurelles avec l'autorité
   au lieu de maintenir deux listes d'événements divergentes.
2. Implémenter le service natif et son builder : permissions possédées, vie du
   registre, révisions exactes, cible bornée, erreurs physiques conservées.
   Commenter tailles, complexités temps/temporaire/retenu et coûts exclus.
3. Raccorder configuration commune/profils/requêtes et owners Plan/Session
   APRES la proposition finale, puis le même consommateur Studio. Pas d'extraction
   et reconstruction manuelles du guide pour l'usage haut niveau habituel.
   Distinguer guide affiché, commande préparée et corps réellement observé.
4. Fixer tools/test/DEVELOPMENT.md AVANT le code : cinq catégories pertinentes
   sélection/progression, physique/permissions, autorité/epochs, ressources/vies,
   consommation réelle. Variantes virages serrés, boucles, événements et sol/3D ;
   vraie arrivée ou refus sûr sur hôte de forces, pas des assertions de menu.
   Seules les régressions directes des composants changés sont rejouées.
5. Conserver mesures CPU/mémoire et FlameGraph optées sur le pipeline raccordé,
   limites et commandes reproductibles. Ni score Release ni gain comparatif
   annoncé depuis une charge différente. Puis docs/, commit/push et tâche suivante.

### Prochaine action et sortie

Inspecter faisabilité de la famille bornée actuelle/suivante avec prepareMovement,
les permissions et les ressources ; inscrire la décision de réalisation puis
le scope ciblé avant code. Le service natif seul ne clôt pas le raccord profils/
Studio. T16 reste ouverte sur les autres primitives/compositions, orientation,
évitement/ORCA et coordination ; longue distance, dimensions et bindings restent
au backlog global. Aucun blocage externe identifié.
