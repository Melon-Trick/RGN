# PLAN-001 — dégagement des régions d'arrivée

Le blocage conservé à **118/128** est corrigé sans changer les corps, le terrain,
les vitesses, le délai de blocage ou les budgets. Le mode **arrêt collectif**
coordonne les contrôleurs partageant une région finale explicite dès l'approche.
Les premiers entrants encore mobiles peuvent proposer un pas vers l'intérieur
avant de se garer, laissant de la place aux suivants.

![Même scène, même mode, ordre inversé](crowd.png)

| Ordre | Arrivées | Pas / temps simulé | Séparation balayée minimale |
| --- | --- | --- | --- |
| Initial | 128/128 | 267 / 4,450 s | 0,600924 m |
| Inversé | 128/128 | 277 / 4,617 s | 0,600971 m |
| Mélange, graine 19 | 128/128 | 267 / 4,450 s | 0,600766 m |
| Mélange, graine 37 | 128/128 | 267 / 4,450 s | 0,601136 m |

Diamètre : 0,600000024 m. Vitesse, accélération et jerk restent dans les limites
initiales, vérifiées indépendamment sur chaque acteur et chaque segment balayé.
L'ordre initial prenait auparavant 904 pas / 15,066667 s simulées. Ces durées
sont des temps de simulation, pas des mesures de performance CPU.

## Contrat et limites

Le catalogue sélectionne la politique de déclenchement et l'implémentation.
`stopping_arrival.cpp` propose le dégagement ; `stopping_forecast.cpp` organise
la sélection. Rollout, certification, mémoire et publication sont partagés.
Les boucles doivent avoir consommé leur préfixe. Les corps déjà au repos, les
participants stationnaires sans contrôleur, le freinage explicite et les
extrémités intermédiaires ne sont pas déplacés par cette proposition. Une
proposition refusée par le terrain conserve le freinage déjà certifié.

Le mode est toujours opt-in via `AvoidanceForecastAlgorithm::stopping` / Java
`STOPPING` / C `BTS_AVOIDANCE_FORECAST_STOPPING` / Studio « Arrêt collectif ».
ABI 1.121 inchangé. La découverte de groupe est bornée par le nombre maximal
d'agents ; les vérifications de participants des propositions comptent dans le
quota commun de paires. Aucun déplacement n'échappe aux certificats physiques.

Ces quatre permutations ne prouvent pas toute disposition de foule ou la
résolution de toute destination occupée. Le rapport conserve
`physics=not_simulated` : les corps et dérivées cinématiques sont audités, sans
revendiquer une simulation physique externe. Les quatre grands lots restent ouverts.

## Rejeu et preuves

```text
python tools/test/development.py --scope editor-crowd
python tools/test/development.py --scope coordination
python tools/test/development.py --scope editor-intents
python tools/test/development.py --scope session-actions
```

`validation.zip` contient les rapports bruts et tentatives rejetées :

- `crowd-final` : quatre tests positifs, 13,36 s compilation comprise.
- `coordination` : 32 contrats natifs, Java FFM, Spotless et Javadoc passent.
- `editor-intents` : sept tests, dont 16 replays sol/vol, aller/retour,
  terrains originaux/édités et égalité des pas synchrones/asynchrones.
- `session` : sept contrôles de consommateurs et corpus Recast passent.
- `terrain-before.log` / `terrain-after.log` : la régression du refus terrain
  échoue sans la conservation du freinage puis passe avec le correctif.
- `tidy-latest` : six unités Clang sans diagnostic. `duplication.json` : sept
  fichiers de production, 23 méthodes, aucun clone exact ou normalisé détecté.
- `timing` : trois benchmarks historiques (avoidance, path-following, trajectory),
  huit alternances et contrôles selon `native-common.json`, référence `209a4af3`.
  Les seuils passent ; cette campagne ciblée ne couvre pas tous les benchmarks.

Les essais `tangent*`, `progress*`, `momentum*` et `cohort*` sont des prototypes,
pas les résultats finaux. `diagnostic-timeout` allonge seulement l'observation
pour démontrer que trois agents restent coincés : ce délai n'est utilisé par
aucune régression ni par la version livrée. L'ancien échec 118/128 reste conservé
dans `../collective-stopping-20260930/validation.zip`.
