# PLAN-001 — observations fraîches et stabilité des réservations

Windows ARM64 Release, 1er octobre 2026. Extension des gardes existants,
sans modification des algorithmes ou du transport C/Java.

- Réconciliation : 64 agents historiques, 128 agents sur deux niveaux, puis
  128 en sens et ordre inversés ; vitesses 2/3/4 m/s. Correction d'observation
  aux pas 12/48/96, reprise depuis pose/temps courants et **320 arrivées au repos**.
  Un horaire daté du pas précédent est refusé sans remplacer l'occupation publiée.
- Trafic réservé : 2 puis 64 agents aller-retour, **132 arrivées**. Les grands
  groupes utilisent 32 composantes spatiales disjointes dans une même table.
  Quinze changements rapides de pression par exécution : les 60 demandes restent
  différées pendant le cooldown de deux secondes. Le refus de budget ultérieur
  conserve les requêtes, routes et horaires exécutables.
- Oracle indépendant : séparation des sphères sur chaque segment entre images,
  en double précision ; un croisement invisible aux seuls endpoints est rejeté
  par son contrôle négatif. Les déplacements des corrections d'observation hôte
  ne sont pas présentés comme des mouvements produits par le moteur.
- **32 contrats natifs + Java FFM**, puis **six tests Studio** passent, dont
  modèles/actions composés et corpus de formations. Deux unités et leur helper
  commun passent clang-tidy. Compilation avec les avertissements en erreurs.

Les plafonds des cas historiques sont conservés. Le nouveau trafic à 64 agents
dispose de 5 000 points par agent, comme le cas historique à deux agents ; la
réconciliation 64/128 conserve 65 536 points. Les refus de petits budgets restent
testés. Les temps ponctuels sont dans `summary.json`, sans revendication de gain.

Le premier essai de disposition à 128 agents sur un seul axe dépassait les
dimensions du volume par défaut : la fixture étendue utilise deux niveaux, sans
modifier cette limite native. Elle ne certifie pas des dimensions arbitraires.

Ces scénarios valident l'intégration des réservations et du trafic ; ils ne
résolvent ni ne remplacent les neuf échecs de foule sans coordination, différés.
Les actions hôtes et combinaisons physiques non couvertes restent suivies.

Rejeu : `python tools/test/development.py --scope coordination`, puis
`--scope editor-actors`. `coordination.json` et `studio.json` décrivent exactement
la sélection ; `validation.zip` conserve sorties, JUnit et analyse statique.
Les empreintes des sources et sorties détaillées sont dans `summary.json`.
