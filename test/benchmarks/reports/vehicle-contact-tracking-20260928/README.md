# Contact du véhicule et suivi des accès obliques — 28 septembre 2026

Ces premières preuves sont des diagnostics isolés, pas une campagne globale. Les
objets modifiés ont été compilés avec les flags réels de `compile_commands.json`
et liés aux archives cohérentes du build commun, dans un répertoire distinct.
L'orchestrateur conserve la validation finale via `tools/test/development.py`.

## Défaut reproduit

Le véhicule manquait l'accès oblique au premier saut de `parkour-islands`.
Transmettre seulement une orientation ne suffisait pas : le pilote pénalisait
également la rotation nécessaire. Une fois l'accès presque atteint, le modèle
conservait un glissement latéral que ses freins longitudinaux ne dissipaient pas.
Le frein pouvait aussi transformer une faible vitesse positive en vitesse négative.
La régression des forces échoue avant correction sur ce dernier défaut
([sortie avant](forces-before.log)).

## Correction testée

Le fitter de trajet reçoit la cible géométrique indépendamment de la vitesse
limitée pour le prochain tick. Son objectif angulaire utilise la vitesse requise
pour fermer cet angle sur son horizon. Le fitter autonome de vitesse conserve son
objectif précédent ; les budgets de sondage du modèle sont inchangés.

Le contact du véhicule vise la vitesse sans glissement dans le repère tourné puis
borne l'impulsion complète par le cercle d'adhérence. Cette mise à jour ne crée
pas d'énergie cinétique sans propulsion. Le frein passif ne peut pas propulser le
corps en sens inverse. Sans adhérence, aucun moment linéaire n'est supprimé.
Les tests couvrent ces invariants, la force combinée, le repos et les deux signes
de faible vitesse ([sortie après](forces-after.log)).

Le scénario Studio conserve son véhicule natif, ses paramètres du pilote par
défaut, ses capacités, ses tolérances et sa politique explicite de réception
inélastique. Le même runner prédit puis exécute les actions réservées et une
récupération pendant l'action. Aucun seuil d'arrivée ou de parking n'est augmenté.

| Scène | Sens | Durée simulée | Actions achevées |
| --- | --- | ---: | ---: |
| ladder-loading-dock | aller | 9,5 s | 1 |
| ladder-loading-dock | retour | 9,5 s | 1 |
| parkour-islands | aller | 17,4333 s | 3 |
| parkour-islands | retour | 18,1 s | 3 |

[Sortie du diagnostic Studio](studio-diagnostic.log). Ces durées simulées ne sont
pas des mesures de performance CPU. Les nouvelles assertions C/Java comparent les
forces et états du noyau ; leur résultat final dépend du checkpoint commun.
L'interruption physique des actions et l'exécuteur Studio conservant l'élan sont
des travaux distincts, encore ouverts à ce stade.
