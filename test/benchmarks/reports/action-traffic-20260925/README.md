# Arbitrage de congestion avec actions — 25 septembre 2026

ABI **1.108**, **503 fonctions C**, 46 configurations, dispatch de 4 056 octets.
Engine compare les prévisions complètes des trajets composites, avec provenance
par segment et prédicteur pur fourni dans chaque observation C++/C/Java. Le
comparateur, les quotas et la publication atomique restent partagés.

## Validation

- Régression reproduite sur les trois anciennes unités Engine, puis corrigée :
  quatre trajets (une/deux actions, aller/retour). Les routes équivalentes restent
  actives ; sous congestion une alternative utilisant un autre lien est admise
  puis exécutée exactement. Le recalage pendant l'action reste couvert.
- Les provenances Ground/Volume et les attentes de départ sont testées avec
  coûts contrôlés ; une provenance tronquée est refusée.
- Campagne complète Windows ARM64 Release : **229/229**, **62 tests Python**,
  Java FFM/check/publication ; **393,46 s**, dont compilation 43,01 s et CTest
  331,77 s. Le catalogue inclut les corpus Recast édités et les consommateurs Studio.
- Profil minimal : **2/2**, 0,44 s. Onze unités clang-tidy propres.
- Deux comparatifs isolés `navigation-engine` / `registry-pipeline` passent face
  à 209a4af3 : huit paires alternées et contrôles, politique inchangée. Aucun gain
  de performance revendiqué. Ce sont deux comparatifs, pas une campagne globale.
- Duplication : les trois anciens blocs d'imports Java restent ; seuil global
  zéro refusé, aucun nouveau clone. Une erreur initiale du test Java associait
  deux pas de prévision différents ; elle est conservée, puis corrigée à 0,03125 s.

![Prévision et exécution de la route alternative](playback.png)

Sur cette trace à deux actions : **244 pas**, **7,625 secondes simulées**, écart
3D maximal nul entre prévision et exécution. Le modèle d'action de ce test est
une loi hôte prescrite ; cette image ne certifie pas toute physique de contact.

## Reproduction et limites

`tools/test/development.py --scope full --publication`, CTest `playback-schedule`
et `reserved-traffic`, puis scripts de comparaison archivés. L'archive contient
les sorties brutes, refus initiaux, commandes et empreintes des sources.

Une action engagée ne peut pas être remplacée géométriquement. Les modèles
combinés aux actions, leur freinage et les échecs d'exécuteur restent ouverts.
L'arbitrage composite Studio, les graphes fins incrémentaux, les formations
mobiles/CBS physiques et le GPU ne sont pas clos par ce lot.
