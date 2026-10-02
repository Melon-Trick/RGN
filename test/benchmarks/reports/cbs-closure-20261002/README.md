# Fermeture incrémentale des contraintes CBS — 2 octobre 2026

Une branche ajoute une seule contrainte à une matrice déjà fermée. La mise à jour
max-plus visite au plus N² couples ; elle refuse le nouveau cycle positif avant
publication. L’ancien recalcul complet visitait N³ triplets.

- Oracle indépendant : **2 688 insertions**, 2/3/8/12/24/28/64 participants,
  quatre graines, deux orientations ; matrices acceptées et refus identiques.
- À 64 participants : **4 097 opérations comptées**, contre 262 144 triplets
  pour la fermeture complète, hors propagation des départs et collisions.
- Les contraintes redondantes, cycles et dépassements gardent leur refus explicite.
- Ce gain local ne clôt pas les catalogues physiques 12/24 ni PLAN-001.

Rejeu : `python tools/test/development.py --scope cbs-bounds --build build/Windows/native-dev`.
Le contrat `cbs-difference-bounds` est indépendant de l’index spatial.
