# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifiÃ© et des tranches qualifiÃ©es. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'Ã  sa rÃ©alisation complÃ¨te.

## TÃ¢che courante â€” T16 : composition smoothing/steering dans les parcours

### Lot actif â€” T16d.4 : scÃ©narios desktop du suivi et profilage

Le [modÃ¨le Studio du suivi](docs/studio.md#studio-following-model) consomme le
Plan.follow commun aprÃ¨s smoothing : configuration possÃ©dÃ©e, permissions par
identitÃ©, une autoritÃ©, diagnostics distincts et enveloppes de gÃ©nÃ©ration hÃ´tes.
Contexte, dÃ©cisions D35â€“D37, sept parcours positifs, refus Ã  portÃ©e exacte,
qualifications CPU et limites sont dans docs/. Le formulaire est raccordÃ© et
compilÃ© ; cela ne qualifie ni ses clics, ni les scÃ©narios graphiques avec suivi,
ni le coÃ»t CPU de ce nouveau pipeline. Finir ces preuves avant l'audit T16.

### AutoritÃ© et invariants

- Choix techniques dÃ©lÃ©guÃ©s : documenter avant code contexte, dÃ©cision,
  alternatives, limites et trois sources primaires indÃ©pendantes pertinentes.
  Aucune validation Ã©tape par Ã©tape ; demander seulement une intention produit
  manquante ou un changement de pÃ©rimÃ¨tre. Travail seul sur main, commits/push
  cohÃ©rents ; prÃ©server steering utilisateur, Foxglove, licences et FlameGraph.
- Un seul kernel et MovementExecution. Le formulaire modifie un brouillon ;
  publication par le protocole d'arrÃªt existant, puis demande de plan explicite.
  Monde courant/guide/configuration ont leurs rÃ©visions et vies propres.
- HÃ´te propriÃ©taire des mouvements et de la physique. Vitesses, tolÃ©rances,
  portÃ©es, coÃ»ts, poids et budgets restent publics. Aucun mode walk/jump/dash/
  vol ajoutÃ© au kernel. Enveloppe de gÃ©nÃ©ration distincte d'une capacitÃ© physique.
- Suivi dÃ©sactivÃ© par dÃ©faut ; activation explicite seulement. Les lignes sont
  un guide de rÃ©fÃ©rence, pas la courbe rÃ©alisÃ©e aprÃ¨s steering. Admission,
  prÃ©paration de policy, commande et observation sont des faits distincts.
  Aucune Ã©valuation de policy ni sampling supplÃ©mentaire pour l'inspection.
- Refus sans repli, zÃ©ro littÃ©ral, aucune hausse implicite de budget, retry,
  snap du corps ou sÃ©curitÃ© relÃ¢chÃ©e. Un arrÃªt physiquement observÃ© aprÃ¨s refus
  n'est pas une arrivÃ©e. Le cas exact-cap reste un refus documentÃ©/testÃ©.
- RÃ©utiliser arbres/SDK. Captures/profils optÃ©s dans emplacements possÃ©dÃ©s,
  plafonds et erreurs explicites ; appliquer limites aprÃ¨s les builds.
  Retirer seulement les dÃ©rivÃ©s dont chemin canonique/empreinte sont vÃ©rifiÃ©s.

### DÃ©cisions restantes avant code

**D38 â€” Activation reproductible des scÃ©narios.** Ajouter au parseur existant
une surcharge CLI optionnelle on/off pour le suivi ; absence hÃ©rite de la donnÃ©e
journey.json, sans deuxiÃ¨me dÃ©faut. main compose cette activation avant crÃ©ation
de SceneJourney. Le catalogue stdout optÃ© doit distinguer admission, derniÃ¨re
prÃ©paration et derniÃ¨re commande sans annoncer un effet appliquÃ©. Pas de runner
ou contrÃ´leur parallÃ¨le. S69/Spring, S70/ROS Parameter API et S79/Protobuf Presence
motivent couches, validation et prÃ©sence ; S01/S03/S55 sÃ©parent choix/validitÃ©/
autoritÃ©. Alternatives : activer silencieusement par scÃ©nario ou piloter le corps
depuis le test. Lire scripts/consommateurs avant modification ; conserver flags
et rapport historiques compatibles quand le suivi n'est pas demandÃ©.

**D39 â€” Qualification et mesure du pipeline rÃ©el.** RÃ©utiliser les scÃ©narios
forward/roundtrip/interrupt/edit et le modÃ¨le de suivi existant, sans courbe jouÃ©e
Ã  la place de la physique. ScÃ©narios Windows/D3D11 sol mixte et vol avec obstacles,
arrivÃ©e/retour, arrÃªt et Ã©dition rÃ©ellement observÃ©s. Inspecter la lisibilitÃ© des
nouveaux contrÃ´les et des faits montrÃ©s ; distinguer automatisation et clics.
Profil CPU/PMR et FlameGraph sur ce pipeline, rÃ©pÃ©titions explicites du corpus
supportÃ© ; reprendre l'outillage et les sources primaires dÃ©jÃ  consignÃ©s dans
les propriÃ©taires de profilage avant de choisir les commandes. Pas de gain CPU
comparÃ© Ã  une charge diffÃ©rente ou de qualification gÃ©nÃ©rale depuis une flamme.

### Travail et qualification attendus

1. Lire parseur/main, ScenarioDriver, format stdout, launcher et anciens pilotes
   graphiques/profilage ; prÃ©ciser options, vies et plafonds avant code.
2. Modifier ces seuls consommateurs et leurs tests directs. Scope Ã  prÃ©ciser
   dans tools/test/DEVELOPMENT.md : parseur/settings, build/help desktop et cas
   graphiques concernÃ©s. Le modÃ¨le/solveurs inchangÃ©s ne justifient pas une
   nouvelle campagne complÃ¨te ; refaire ses catÃ©gories seulement si modifiÃ©.
3. Cinq catÃ©gories : activation/provenance/refus ; parcours et vraie arrivÃ©e ;
   pause/interruption/autoritÃ© ; Ã©dition/epochs ; ressources/capture/inspection.
   RÃ©utiliser le modÃ¨le CPU qualifiÃ©, vÃ©rifier le rendu par captures bornÃ©es et
   inspection, et les contrÃ´les manuels nÃ©cessaires. Pas de desktop Linux ou
   Minecraft annoncÃ© sans leur propre preuve.
4. Conserver commandes/configuration/sources, mesures rÃ©pÃ©tÃ©es non instrumentÃ©es,
   travail/PMR avec pÃ©rimÃ¨tre explicite et FlameGraph inspectÃ©. Pas d'IO ou
   reconstruction implicite du runtime ; pas de SDK copiÃ© Ã  chaque essai.
5. Documenter rÃ©sultats/contexte/limites dans Studio/docs, mettre remaining Ã 
   jour seulement sur preuves, commit/push, puis remplacer ce bloc par l'audit
   T16 et sa prochaine famille rÃ©ellement nÃ©cessaire.

### Prochaine action

ImplÃ©menter D38 aprÃ¨s inspection des consommateurs, puis qualifier D39. L'objectif
complet reste actif : autres primitives/compositions, orientation, Ã©vitement/ORCA,
coordination, dimensions, longue distance et bindings demeurent au backlog global.
Aucun blocage externe identifiÃ© ; ne pas confondre cette Ã©tape avec le produit fini.
