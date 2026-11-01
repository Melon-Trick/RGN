# Producteur physique capturé et admission réservée commune

1er novembre 2026, ARCH-001/KIN-001 ; parent `ab55bea7f`.

La capture Lab satisfait maintenant le contrat privé natif
`IDrivenMovementPreparation`, déjà utilisé par le modèle historique et le
contexte Engine. Son adaptateur emprunte la branche, le rollout original et la
conversion de contrôle de la même source fermée. Il appelle la préparation
existante avec un sélecteur d'intention nul : candidat corporel ordinaire complet,
sans stratégie différée ni fallback. Le corps de la préparation existante est
inchangé, vérifié dans `extraction.json`. Cette fonction reste nécessaire pour
les alternatives terminales et leurs diagnostics ; aucun second algorithme ajouté.

L'admission réservée commune consomme ce candidat sans dépendre de Jolt. Le
contrôleur fournit l'intention, le producteur le candidat et son origine ; les
garanties natives de limites/support restent chez leurs propriétaires. Les
réservations sont revalidées avant publication logique. Une transaction externe
de curseur reste ouverte jusqu'à l'application unique par `PhysicsWorldAttempt`
et son acquittement réel. Un refus de source après admission logique n'avance
pas le World et restaure le suivi. La publication interne n'est pas présentée
comme une transaction physique externe.

La branche garde son contexte, son worker et son ledger cumulatif ; aucune
recapture, aucun remboursement de travail ou renouvellement de permission. Les objets
empruntés doivent appartenir à la même capture et vivre au-delà de l'adaptateur
non copiable. Les réglages, observation et sortie d'origine ne survivent pas à
l'appel. Aucun World vivant n'est converti en `INavigationMotionModel`, dont le
contrat public reste stateless et thread-safe. Aucune autorité globale ajoutée.

Trente variantes par OS couvrent trois échelles, deux parcours/repères et cinq
catégories : application acceptée, conflit de réservation, source modifiée par
l'hôte avant application, quota indisponible et réglages incompatibles avec la
source fermée. Six applications réelles par OS acquittent exactement position,
vitesse et dérivée du candidat. Le volume réservé utilise la sphère englobant
la capsule et son véritable offset centre/ancre, sans réduire son rayon.

Chaque cas prépare d'abord une référence directe indépendante sous rollback,
puis passe par le nouveau producteur et la vraie admission réservée. Le témoin
compte exactement un appel de producteur. Les états corporels/contrôles et le
débit de préparation sont identiques ; le travail de référence reste consommé.
Les échecs conservent leur cause brute et ne publient aucune commande physique.
Le quota est volontairement retenu sur le même ledger, sans nouvelle tentative.
Les mutations explicites invalident le stamp, sans permission de recapture.

Trois seuls CTests passent avant/après sur Windows et Linux :
`rgn.lab-physics-branch`, `rgn.lab-terminal-linear`,
`rgn.lab-terminal-natural`. Leurs anciennes sorties sont exactement conservées
après retrait du seul nouveau bloc de fixture : 7 942 lignes Windows et 8 164
lignes Linux. Les deux CSV historiques de
parcours sont identiques octet pour octet par OS. Les parcours CLI terminaux
ne passent pas par le nouveau bloc, et gardent leurs réussites/refus antérieurs.
`qualification.json` conserve les compteurs, hashes et résultats par cas.

Six décisions finales strictes/cognitives et le format couvrent les trois sources.
Les premiers diagnostics de compilation/revue sont conservés : promotions de
temps float vers double et include inutilisé, corrigés explicitement. Aucun
seuil de revue relâché. Les builds configurés sont réutilisés, sans autre campagne
native, Java, Studio ou benchmark. Aucun gain CPU déduit des durées de validation.

L'adaptateur ajoute O(1) temps et stockage propres de liaison/dispatch, sans
allocation, copie de World, nouvel appel de modèle ou évaluation supplémentaire.
Pour N pas de prévision, la préparation conserve sa comptabilité O(N) ; fitting,
capture/restauration, géométrie, callbacks, allocations et libérations gardent
leurs coûts séparés. Les budgets, défauts, API/ABI publiques et limites physiques
ne changent pas. Les constantes de quota de fixture restent dans les tests.

Ce lot qualifie une admission physique réservée d'un seul pas dans un port privé.
Il ne livre pas de capacité physique publique Engine/C/Java/Studio, ni de parcours
réservé physique complet. Suite : qualifier ce parcours complet avec le même
ledger, les réservations et l'acquittement réel avant d'exposer un port. Dense,
actions, autres perturbations et parités restent ouverts ; ARCH-001/KIN-001
partiels, compteur128/222 inchangé.

Rejeu ciblé : `python -B -X utf8 tools/test/development.py --build <build-existant>
--scope lab-physics-branch --scope lab-terminal-profile
--path test/lab/src/physics/driven_prediction.h
--path test/lab/tests/support/physical_preparation_contract.h
--path test/lab/tests/physics_branch_tests.cpp`.

Scratch8MiB par plateforme, sorties closes compressées avec vérification avant
retrait exact du scratch ; aucun SDK, binaire ou worktree copié. Les arbres
configurés sont conservés. `storage.json` décrit le contrôle final Linux sans
prétendre reconstituer toute la rétention historique de `/tmp`.
`python -B verify.py` vérifie l'archive et les preuves sans compiler.
