# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T16 : composition smoothing/steering dans les parcours

### Lot actif — T16d.4 : scénarios desktop du suivi et profilage

Le [modèle Studio du suivi](docs/studio.md#studio-following-model) consomme le
Plan.follow commun après smoothing : configuration possédée, permissions par
identité, une autorité, diagnostics distincts et enveloppes de génération hôtes.
Contexte, décisions D35–D37, sept parcours positifs, refus à portée exacte,
qualifications CPU et limites sont dans docs/. Le formulaire est raccordé et
compilé ; les [scénarios graphiques et le freinage libre](docs/studio.md#freinage-et-temps-représentable--t16d40)
ont leur preuve distincte. Cela ne qualifie ni les clics du formulaire, ni le
coût CPU de ce nouveau pipeline. Finir ces preuves avant l'audit T16.

### Autorité et invariants

- Choix techniques délégués : documenter avant code contexte, décision,
  alternatives, limites et trois sources primaires indépendantes pertinentes.
  Aucune validation étape par étape ; demander seulement une intention produit
  manquante ou un changement de périmètre. Travail seul sur main, commits/push
  cohérents ; préserver steering utilisateur, Foxglove, licences et FlameGraph.
- Un seul kernel et MovementExecution. Le formulaire modifie un brouillon ;
  publication par le protocole d'arrêt existant, puis demande de plan explicite.
  Monde courant/guide/configuration ont leurs révisions et vies propres.
- Hôte propriétaire des mouvements et de la physique. Vitesses, tolérances,
  portées, coûts, poids et budgets restent publics. Aucun mode walk/jump/dash/
  vol ajouté au kernel. Enveloppe de génération distincte d'une capacité physique.
- Suivi désactivé par défaut ; activation explicite seulement. Les lignes sont
  un guide de référence, pas la courbe réalisée après steering. Admission,
  préparation de policy, commande et observation sont des faits distincts.
  Aucune évaluation de policy ni sampling supplémentaire pour l'inspection.
- Refus sans repli, zéro littéral, aucune hausse implicite de budget, retry,
  snap du corps ou sécurité relâchée. Un arrêt physiquement observé après refus
  n'est pas une arrivée. Le cas exact-cap reste un refus documenté/testé.
- Réutiliser arbres/SDK. Captures/profils optés dans emplacements possédés,
  plafonds et erreurs explicites ; appliquer limites après les builds.
  Retirer seulement les dérivés dont chemin canonique/empreinte sont vérifiés.

### Décisions restantes avant code

L'activation CLI et ses limites sont documentées dans
[Studio, T16/D38](docs/studio.md#activation-reproductible-du-suivi--t16d38).

**D39 — Qualification et mesure du pipeline réel.** Réutiliser les scénarios
forward/roundtrip/interrupt/edit et le modèle de suivi existant, sans courbe jouée
à la place de la physique. Scénarios Windows/D3D11 sol mixte et vol avec obstacles,
arrivée/retour, arrêt et édition réellement observés. Inspecter la lisibilité des
nouveaux contrôles et des faits montrés ; distinguer automatisation et clics.
Profil CPU/PMR et FlameGraph sur ce pipeline, répétitions explicites du corpus
supporté ; reprendre l'outillage et les sources primaires déjà consignés dans
les propriétaires de profilage avant de choisir les commandes. Pas de gain CPU
comparé à une charge différente ou de qualification générale depuis une flamme.

### Travail et qualification attendus

Le [correctif D40 et ses décisions/preuves](docs/studio.md#freinage-et-temps-représentable--t16d40)
sont documentés chez leur propriétaire ; aucun travail de solveur n'en découle.

1. Ouvrir le formulaire réel : vérifier activation, poids, permissions et édition
   via le protocole existant, navigation des sections et lisibilité. Capturer
   les faits utiles avec emplacements/plafonds explicites, sans surinterpréter
   les deux captures finales déjà inspectées. Tester seulement les consommateurs
   modifiés si une correction UI devient nécessaire.
2. Profiler le pipeline CPU réel avec configuration identifiée et répétitions
   bornées. Éviter de mesurer un autre parcours ou les seuls validateurs du test.
   Réutiliser arbres/SDK/outils ; inspecter les piles et distinguer CPU, PMR,
   géométrie et allocations ordinaires. Pas de qualification desktop Linux.
3. Conserver commandes/configuration/sources, mesures répétées non instrumentées,
   travail/PMR avec périmètre explicite et FlameGraph inspecté. Pas d'IO ou
   reconstruction implicite du runtime ; pas de SDK copié à chaque essai.
4. Documenter résultats/contexte/limites dans Studio/docs, mettre remaining à
   jour seulement sur preuves, commit/push, puis remplacer ce bloc par l'audit
   T16 et sa prochaine famille réellement nécessaire.

### Prochaine action

Inspecter les contrôles du formulaire, puis finir le profil CPU/FlameGraph D39.
L'objectif
complet reste actif : autres primitives/compositions, orientation, évitement/ORCA,
coordination, dimensions, longue distance et bindings demeurent au backlog global.
Aucun blocage externe identifié ; ne pas confondre cette étape avec le produit fini.
