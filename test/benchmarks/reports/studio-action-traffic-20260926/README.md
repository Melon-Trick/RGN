# Arbitrage des routes composites Studio — 26 septembre 2026

ABI **1.109**, **504 fonctions C**, 46 configurations, dispatch de 4 064 octets.
Le comparateur de prévisions préparées partage l'admission, les budgets et le
score avec les prévisions de contrôleurs Engine. C++, C et Java exposent les
mêmes entrées physiques et provenances ; Java utilise les configurations chaînées
existantes. Les deux destinations demandées doivent correspondre, indépendamment
de la petite différence possible entre positions d'arrivée des contrôleurs.

Studio capture ses actions et modèles avant prévision, puis conserve observations,
compteurs d'actions et départs différés lors d'une publication atomique. L'appel
manuel aligne la table sur le temps simulé après le dernier pas. Les actions
engagées restent non remplaçables géométriquement.

## Preuves

- Deux régressions avant/après : ancien runner refusant toute action ; premier
  raccord refusant l'arbitrage entre deux pas à cause d'une horloge décalée.
- **12 variantes** échelle/parkour, aller/retour, groupes et formations. Le stress
  à gain minimal nul exécute **32 remplacements**, conserve les compteurs, termine
  les actions et arrive au repos. Ce réglage volontairement agressif ne modifie
  pas l'hystérésis par défaut et n'est pas une mesure de prévention d'oscillation.
- Les **8 anciens scénarios Studio** sol/vol, initiaux/édités, aller/retour passent,
  avec parité entre worker et headless et rejet des résultats périmés.
- Prévisions préparées et contrôleurs natifs donnent exactement les mêmes scores,
  décisions et nombres de pas. Budgets, annulation, observations/destinations
  incompatibles et provenance tronquée sont contrôlés. Java teste retenue,
  remplacement sans publication et les bindings existants d'admission préparée.
- Campagne Windows complète : **229/229**, **62 tests Python**, Java FFM/check et
  publication, **410,67 s** (compilation 46,77 s, CTest 321,10 s). Les corpus externes
  Recast et tous les anciens contrats de benchmark sont inclus.
- Minimal **2/2**, 0,47 s. **9 unités clang-tidy propres**. Trois clones d'imports
  Java préexistants restent ; le seuil global zéro demeure refusé.
- Comparatifs isolés `navigation-engine` et `registry-pipeline` face à 209a4af3 :
  huit paires alternées et contrôles, verdicts acceptés aux seuils inchangés.
  Ils ne constituent pas une campagne temporelle complète ni une promesse de gain.

![Replays Studio issus des rapports natifs](catalog.png)

Les durées figurées sont simulées. Les traces orange représentent le mouvement
réel du runner ; les corridors et trajets sont ceux du dernier plan publié.
Le modèle de contact reste celui déclaré par Studio. GUI et headless compilent ;
aucune validation interactive du GUI n'est revendiquée pour ce lot.

## Reproduction et limites

Rejouer `tools/test/development.py --scope full --publication`. CTest
`editor-action-reservations`, `editor-reserved-traffic`, `reserved-traffic` et
`playback-schedule` couvrent directement le lot. Scripts, logs, JSON natifs,
refus initiaux et empreintes sont dans l'archive. Le test intermédiaire accédait
à un exécuteur nul après remplacement valide par une route continue ; sa faute
et sa correction sont conservées, sans modification des contraintes physiques.

Restent l'arbitrage individuel avec actions, le freinage/composition dynamique
des actions, les observations plus récentes et les mesures de foule, les graphes
fins incrémentaux/flow fields, les formations mobiles/CBS physiques et le GPU.
