# Accessibilité complète et échantillonnage borné — 21 septembre 2026

Deux régressions natives corrigées avant le port C/Java du service.

- Un `PathResult::partial` était accepté par les requêtes de longueur et les
  échantillons dits accessibles. Seul `success` certifie maintenant la destination.
- L'échantillonneur avançait par addition à une position float. À 100 000 000,
  un pas de 1 n'avançait plus : timeout après 5 s avant correction. La progression
  se fait maintenant par indice et distance d'arc, puis conversion des positions.
  Les coordonnées peuvent se répéter à cette échelle ; le calcul termine.

Une surcharge avec quota admet uniquement un résultat complet ; sinon elle lève
`std::length_error` avant l'énumération. Les extrémités, coins, points répétés et
limites zéro/insuffisantes/exactes sont contrôlés. Ce sont des échantillons
géométriques, pas une certification physique des actions.

Windows ARM64 Release : **167/167**, 177,33 s, avec contrats historiques, corpus
Recast, directions inversées, mondes édités et campagnes éditeur. clang-tidy des
deux unités modifiées : aucun diagnostic. Aucun benchmark n'appelle ce helper
d'échantillonnage ; aucune amélioration temporelle générale n'est revendiquée.
Le comparatif historique REG-002 reste ouvert.

Le premier mur de reproduction ne couvrait pas les dimensions natives du Volume
et la navigation le contournait : ce résultat est conservé. La fixture corrigée
utilise `dimensions()` ; elle obtient effectivement `partial`, échoue sur l'ancien
code puis passe après correction. Le timeout de précision est également conservé.

[evidence.zip](evidence.zip) : reproductions, XML complet, logs de compilation/lint
et SHA-256. Le port ABI est un lot distinct ; ARCH-001 reste ouvert.
