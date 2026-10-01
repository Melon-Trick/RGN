# PLAN-001 — neuf dispositions, 27 exécutions

Windows ARM64, 1er octobre 2026, natif `76ec6ffc`. Même runner que Studio.
La campagne complète **échoue : 15/27 réussites**, réparties sur cinq scènes.
Le correctif précédent 128/128 n'établit donc pas une résolution générale.

![Neuf scènes : résultats natifs, ordre initial](matrix.png)

| Scène | Acteurs | Initial | Inversé | Mélange 19 |
| --- | ---: | ---: | ---: | ---: |
| Cercle, région de 6 m | 64 | 64 | 64 | 64 |
| Ellipse 25 × 15 m | 128 | 74 | 72 | 74 |
| Rayons 0,22/0,28/0,34 m et vitesses 1,5/2,25/3 m/s | 128 | 128 | 128 | 128 |
| Cible décentrée (8, −7) | 96 | 96 | 96 | 96 |
| Deux destinations | 128 | 128 | 128 | 128 |
| Passage de 6 m entre deux zones de vide | 64 | 0 | 13 | 0 |
| Contournement d'un trou de 8 × 6 m | 64 | 0 | 0 | 0 |
| Flux opposés | 64 | 0 | 0 | 0 |
| Vol, altitudes initiales de 3 à 7 m | 64 | 64 | 64 | 64 |

Chiffres : arrivées observées à la fin de chaque exécution. Aucun délai de
blocage ni quota augmenté : 1,25 s, 128 agents, 8 192 étapes de prévision,
100 000 vérifications de paires, 2 MiB. Échéance de processus 120 s et maximum
1 800 pas à 60 Hz. Le runner s'arrête au premier échec ; **0/64 ne signifie pas
que chacun des 64 acteurs échoue individuellement**.

Les douze cas non réussis restent conservés : `stalled`, sauf le passage dans
l'ordre initial/mélangé qui émet `invalid_command`. Il reste à diagnostiquer et
corriger ces situations. Ni seuil relâché, ni xfail, ni échec compté comme succès.

## Contrôles et portée

Les 27 rapports passent l'audit géométrique/cinématique ciblé : observations
complètes, contrôles natifs du corps, plafonds de vitesse/accélération/jerk
rapportés et distance indépendante entre **toutes les paires balayées** sur
chaque pas. L'oracle tient compte des rayons différents et refuse les corps
autres que les capsules sphériques de ces fixtures. Il ne se limite pas aux
positions de fin de frame. Les contrôles négatifs couvrent notamment une
collision entre frames, une pénétration initiale, un corps non validé et des
traces absentes/non finies.

La simulation physique externe n'est pas exécutée : `physics=not_simulated`
reste dans chaque rapport. Cette campagne synthétique complète les corpus
Recast existants ; elle ne constitue pas un remplacement de ces corpus.
Construction et dernier pas affichés sont des mesures ponctuelles, sans
revendication de gain de performance.

Le garde `editor-crowd-diverse` couvre les cinq scènes aux arrivées établies,
les quatre permutations du cercle historique et l'oracle partagé : six entrées
CTest, **6/6 en 40,57 s**, compilation comprise. Les quatre dispositions en échec restent exécutées par défaut dans
la campagne complète, qui retourne un code d'échec. Le garde ciblé vert ne
rend pas cette campagne complète verte.

![Vol : positions observées et région d'arrivée, échelles cohérentes](matrix-flight.png)

## Rejeu et artefacts

[Commandes et import Studio](../../../../tools/editor/tests/CROWD_MATRIX.md).

`validation.zip` conserve les scènes JSON importables, rapports, résumés,
logs et contrôles. `initial`, `reverse` et `shuffle` contiennent les 27
exécutions et leurs verdicts d'origine ; `final-audit.json` conserve leur
contrôle avec l'oracle partagé final. `importable` contient les neuf scènes
nommées pour l'import GUI. Les images ont été générées depuis les traces
natives puis inspectées, sans génération artificielle de chemins.

Les quatre nouvelles reproductions sont suivies sous PLAN-001 dans
`remaining.md`, `tickets.md`, `debt.md` et `strat.md`.
