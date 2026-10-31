# Noyau de recherche de contrôles séparé

31 octobre 2026 — ARCH-001/LINT-002/KIN-001 ; référence `38f4c416`.

`navigation_motion_driver.cpp` compose désormais un **évaluateur et un noyau
numérique distincts**, derrière le contrat statique `MotionControlEvaluator`.
La recherche existante est extraite dans `motion/models/motion_driver_search.h`.
Aucun algorithme, réglage, budget, mode ou contrat public ne change.

## Propriétaires et contrats

Le driver garde validation des entrées, rollout, objectif/limites et travail
cumulatif. Son évaluateur fournit une valeur `MotionControlScore` : coût fini,
violation non négative et admissibilité cohérente. Le noyau conserve uniquement
son meilleur contrôle et score, avec un emprunt d’évaluateur pendant cet appel.
L’interface refuse statiquement un callback retournant un autre type.

Quatre phases privées cohérentes gardent l’ordre original : orchestration bornée,
raffinement de faisabilité, sondage d’axe et acceptation/backtracking. Le résultat
`MotionControlSelection` possède ses valeurs ; aucun callback/source n’est retenu
par la sortie. Le driver refuse une violation positive puis réévalue l’immédiat
sélectionné. Les erreurs et crédits du provider gardent leur propriétaire.
Aucun cache de sondages, retry, renouvellement, allocation dynamique, interface
virtuelle supplémentaire ou autre chemin de recherche n’est ajouté.

Ce score numérique **n’est pas un Certificate de monde ni une Admission**.
Support, fraîcheur, permission, publication et application physique conservent
leurs propriétaires. Le noyau ne voit aucun Engine, World, contrôleur, Jolt,
réservation, domaine hôte ou bus global. Les événements/reçus de la feature
restent aux frontières existantes ; pas d’événement par opération mathématique.
Les modèles stateless et le rollout physique fermé utilisent le même driver.

Les constantes du stencil existant sont nommées et justifiées dans son contrat :
sept actuateurs normalisés, cinq rayons locaux, probe1/16, douze halvings et
seuil de courbure conservés. Aucune valeur utilisateur n’est recopiée depuis le
schéma ni aucun défaut/baseline élargi. Le caller choisit toujours ses sweeps.
Avec D=7, R=5, B=12, S=sweeps, les évaluations sont bornées par2+9DS sans
contraintes et2+B+DS[R(4+3B)+9(1+B)] avec contraintes. L’orchestration peut
coûter O(SD²(R+1)(B+1)), y compris interpolation et effort ; stencil partagé
O(D+R), état local et résultat O(D), aucune allocation dynamique retenue.
Coûts de modèle, requêtes, verrous, allocations et destruction exclus de ce
compte de recherche. Aucun gain CPU/RSS n’est revendiqué.

## Qualification ciblée

Trois seuls CTests avant/après par OS : `motion-model-api`, `driven-motion` et
`lab-physics-branch`. Les changements de la seule fixture modèle se rejouent
ensuite par `motion-model-api` seul. Les anciennes sorties sont identiques ;
les36 digests de sondages/résultats par OS et le CSV modèle par OS sont conservés
sans normaliser leurs valeurs. Les tests C/C++ contrôlent la parité déjà exposée.
Aucune qualification Java/Studio/Recast, SDK installé ou benchmark global déduite.

Cinq catégories nouvelles par OS :

| Contrat | Variantes |
| --- | ---: |
| Deux évaluateurs substituables, sept axes, signes, coefficients, sweeps | 126 |
| Faisabilité prioritaire sur un coût plus faible | 9 |
| Égalité standalone conservée / effort contraint minimal | 9 |
| Exception originale sans appel supplémentaire | 12 |
| Quotas parent et refus sous borne de callbacks documentée | 24 |

Le test de refus vérifie la borne du contrat et impose lui-même une limite au
callback ; il ne fige pas un nombre privé de sondages. Les traces historiques
indépendantes couvrent la conservation effective de l’ancien ordre et du travail.
Les quatre unités finales passent strict et cognitif au seuil25 inchangé.
L’ancien `driveMotionTarget` reproduit58 ; ce constat local est maintenant
corrigé par les phases partagées, sans masquer les autres dettes LINT-002.
Le header n’est compilé comme unité principale que pour sa revue isolée ; seul
le diagnostic artificiel `pragma once outside header` y est désactivé.

Les premiers casts des compteurs de fixture ont été corrigés sans suppression
de règle. Deux catalogues Linux ont échoué à cause d’une parenthèse du wrapper
de campagne ; leurs compilations étaient terminées, aucun test de ces références
n’était passant. La référence retenue est le rejeu `before-final-linux` réussi.
Le wrapper vérifie désormais son catalogue avant le build. Les métadonnées à
terminaison mal échappée restent conservées dans les preuves du consommateur
physique séparé ; elles ne remplacent pas les reçus du runner standard.

CMake a régénéré l’arbre Linux lors de l’ajout du header possédé :553,65s de
build/configuration dans ce passage, sans mesure comparative de performance.
Les commandes de compilation configurées restent identiques ; arbres et outils
cachés réutilisés, aucune nouvelle copie SDK ou worktree. Le scratch de campagne lié est désormais
archivé et retiré : [inventaire vérifié](../driver-candidate-selection-20261031/storage.json).
Cette archive Native bornée reste relue et indépendante.

## Suite

L’admissibilité numérique échantillonnée reste une recherche bornée : un échec
ne prouve pas l’infaisabilité globale. Les parcours physiques privés, leur
admissibilité géométrique et leur achèvement restent ouverts ; aucun parking ou
modèle de contact public n’est livré par cette extraction. Les cas CBS exacts,
refus enregistrés et conditions de livraison acceptées restent inchangés.
Compteur128/222,11 tickets actifs ; aucune case composite close.
