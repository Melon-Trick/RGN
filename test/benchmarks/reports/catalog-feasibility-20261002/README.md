# PLAN-001 — distinguer coût de recherche et diversité des routes

Diagnostic Windows ARM64 Release, après `03b63d8c`. Aucun correctif natif livré
dans cette preuve ; les quotas et échecs originaux sont conservés.

## Mur Volume, trois agents au retour

Les douze prévisions physiques (quatre par agent) ont été capturées temporairement
avant publication CBS. `capture.py` restaure le source puis reconstruit le binaire
normal dans un bloc `finally`. L'instrumentation n'est pas dans la production.

`analyze.py` calcule indépendamment la séparation continue de chaque paire de
segments linéaires : union des temps, interpolation, minimum analytique de la
distance relative sur chaque intervalle. Les positions sont maintenues avant le
départ et après la fin. Il utilise le pas natif de 0,01666666753590107 s, les rayons
de réservation et la marge de suivi ; les flottants capturés gardent neuf chiffres
significatifs, les temps dix-sept.

Pour les agents 2/3, les **16 couples de routes × 201 décalages relatifs** sont
tous en conflit. La meilleure séparation minimale vaut **1,265619 m**, sous les
**1,30 m** requis. Ce constat confirme le refus du catalogue original ; il ne
prouve pas l'impossibilité de toute navigation sur ce terrain. Les deux autres
paires sont compatibles dans cette fenêtre.

Diagnostics distincts, sans remplacer le test original :

- 200/400/800 pas d'attente : refus `noPath` conservés dans la preuve
  [de destination](../catalog-slot-20261002/README.md).
- Huit routes par agent : `noPath`, 531 315 expansions ; seize routes : `noPath`,
  755 634 expansions. Aucun dépassement du million autorisé.

Prochaine étape : candidats guidés par les conflits physiques et leurs régions
de départ/but, sous un contrat commun Engine/Studio et les budgets existants.
Augmenter seulement le nombre de petites exclusions locales ne suffit pas ici.

## Catalogues Volume 12/24 : prototype rejeté

La mémorisation des bornes par sous-ensemble de routes ne résout aucun des quatre
refus. Elle ajoute du stockage et laisse la combinatoire ouverte ; son code et ses
mesures sont archivés uniquement comme expérience rejetée. Le source initial a
été restauré et les huit contrats ciblés passent après reconstruction.

Avec le binaire de référence et un quota expérimental de huit millions
d'expansions, les deux cas à douze agents atteignent encore les **4 096 états**
autorisés : 2 461 420 et 2 405 527 expansions. Réduire le coût des contacts n'est
donc pas une résolution complète de ces catalogues. Aucun de ces essais ne clôt
PLAN-001 ni ne relâche les seuils de validation.

`evidence.zip` contient prévisions, oracle, scènes, rapports et prototype rejeté ;
`manifest.json` en conserve les tailles et SHA-256.
