# PLAN-001 — contre-exemples de récupération locale

Ces essais sont **rejetés pour intégration**. Le natif livré reste `0a18a1f6`
(correctif de visibilité), avec l'audit `1ceccfc3` et **15/27 réussites**.
Les patches expérimentaux sont conservés séparément, sans branche ni code de
production spécifique aux scènes.

| Expérience | Ellipse | Passage | Vide | Flux opposés |
| --- | ---: | ---: | ---: | ---: |
| Directions alternatives après conflit, ordre initial | 128/128 | 22/64 | 0/64 | 0/64 |
| Directions latérales et vérification de reprise, initial | 128/128 | 23/64 | 0/64 | 0/64 |
| Même proposition, ordre inverse | 128/128 | 21/64 | 0/64 | 0/64 |
| Proposition réactive conservée, ORCA | 74/128 | 0/64 | 0/64 | 0/64 |
| Proposition réactive conservée, freinage réciproque | 73/128 | 0/64 | 0/64 | 0/64 |

Les deux premiers prototypes essaient des directions relatives à la route et à
l'axe vertical observé après refus d'une proposition. Chaque résultat publié
reste soumis aux contraintes de corps, cinématique, terrain et freinage collectif.
La seconde version ajoute une vérification de reprise du contrôleur. Les audits
indépendants des douze rapports correspondants passent, mais pas la navigation.
La version expérimentale n'a pas achevé la validation architecturale, les budgets
complets, les benchmarks ni les autres régressions : ne pas la reprendre comme
correctif prêt à intégrer.

Un **diagnostic séparé** prolonge seulement le délai de détection de blocage à
60 s, avec le plafond inchangé de 1 800 pas (30 s simulées). Il reste à 12/64 en
flux opposés, 24/64 au passage, et échoue après 562 pas autour du vide. Ce n'est
ni un résultat officiel ni un seuil proposé : allonger l'attente ne résout pas
ces interblocages. Les scènes officielles conservent 1,25 s.

Le troisième prototype conserve la proposition réactive déjà calculée comme
première commande de la prévision d'arrêt, sauf dégagement d'arrivée. Il échoue
avec les deux algorithmes publics. La perte de cette proposition n'explique donc
pas à elle seule les blocages ; ce patch ne constitue pas une solution.

## Suite générale

La prévision d'arrêt certifie une continuation sûre mais n'établit pas une
progression collective. Une variation directionnelle ponctuelle ne suffit pas
non plus. La prochaine tranche doit définir une manœuvre de dégagement retenue
sur plusieurs pas, compatible avec le corridor et les autres corps, puis certifier
sa reprise du suivi. Réutiliser les contrats de trajectoires/réservations et leurs
budgets ; ne pas ajouter des exceptions par effectif, position ou scène.

Les conditions d'échec et les transformations doivent faire partie des contrats
communs, avec les corps hétérogènes, les obstacles, le vol et les anciens corpus.
PLAN-001 et les quatre dispositions restent ouverts. Les deux ordres réussis de
l'ellipse ne sont pas présentés comme une correction générale livrée.

`outcomes.json` conserve les 23 résultats et empreintes des rapports natifs.
`experiments.zip` conserve les patches et les résumés audités. Les fixtures sont
produites par `tools/editor/tests/crowd_scenarios.py` ; appliquer chaque patch
séparément à `f53b610b`, reconstruire le runner, puis utiliser `crowd_matrix.py`.
Pour `reactive2`, seules les variantes de `avoidance_motion.algorithm` valent
respectivement 0 et 1. Les rapports complets de diagnostic restent localement dans
`build/crowd-fixes-20261001`, sans dupliquer leurs dizaines de Mo dans Git.
