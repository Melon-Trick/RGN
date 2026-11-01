# Continuations liées à la source réellement acquittée

1er novembre 2026, ARCH-001/KIN-001 ; parent `dbfebdd98`.

Une continuation privée pouvait conserver ses commandes après une modification
autorisée du World, puis les recertifier sur une capture étrangère. La garde
existante protégeait les mutations entre capture et application, sans comparer
deux captures successives. Le témoin rouge Windows applique effectivement un
pas après changement de permission de sommeil ; un refus était attendu.

Le stamp opaque existant (identité possédée et version saturante) appartient
maintenant au contrat commun `physics/context.h`. Le backend garde seul son
invalidation. WorldAttempt conserve ce fait après son unique application
réussie, sans retenir le World ni lire plus tard une nouvelle observation.
Refus, exception et échec ne créent aucun nouvel acquittement ; un résultat
physique terminé reste un fait, sans promesse de rollback.

Le suivi et l'exécuteur terminal partagé arrêt/arrivée comparent ensuite la
capture chargée à la dernière source acquittée. Une autre version ou identité
rend ce propriétaire terminal avant rejeu/application ; les appels suivants
ne dépensent plus de travail. La validation du World vivant avant application
reste nécessaire et conservée. La première préparation exige toujours la
sérialisation de sa source par l'appelant ; horloge, profil et support restent
ses contrats explicites. Ce lot ne certifie aucune mutation concurrente.

Trente variantes par OS croisent trois échelles, arrêt retenu/actif et cinq
mutations : permission, déplacement aller-retour du World, remplacement à la
même position, update externe et permission modifiée après capture. Les
lectures seules et une initialisation refusée gardent la source utilisable.
Six cas d'arrivée vérifient le refus typé `staleSource`, sans nouvelle
application ni replay, puis le caractère terminal du refus. Les anciens
contrats restent actifs, dont432 applications d'arrêt après refus de quota
et les fautes après update physique.

Les huit seuls CTests directement concernés passent sur Windows et Linux :
physics-branch, terminal-linear/natural et les cinq catégories corporelles.
Les quinze allers-retours corporels par OS conservent exactement leurs CSV,
updates et crédits du [lot précédent](../ground-body-qualification-20261101/README.md).
Vingt décisions finales strictes/cognitives couvrent les dix sources courantes ;
format vérifié. Les premiers diagnostics d'include et l'échec de compilation
sur un accès privé sont conservés, corrigés avant la validation finale.

La comparaison et la copie des faits sont O(1) en temps et mémoire propre ;
elles n'allouent pas, n'appellent pas de callback et n'ajoutent pas d'opération
au ledger. Les coûts du backend, des allocations/reclamations et de la capture
restent séparés. Le champ supplémentaire de WorldAttempt est inclus dans son
`sizeof`, donc admis par ses exigences existantes ; aucun plafond augmenté.
Aucun gain CPU ou plafond RSS revendiqué. Une seule identité existante est
retenue ; aucune nouvelle physique, autorité, horloge ou hiérarchie ajoutée.

Le refus d'une ancienne source ne signifie pas que le corps s'arrête
instantanément. L'hôte doit observer puis autoriser explicitement une nouvelle
composition. Cette reprise, dense, actions, autres acteurs et ports publics
restent à qualifier ; aucun nouveau mode C++/C/Java/Studio n'est annoncé.
Les96 parcours antérieurs gardent leur preuve datée, sans rejeu global ici.
ARCH-001/KIN-001 ouverts ;128/222 inchangé.

Rejeu ciblé : `python -B -X utf8 tools/test/development.py --build
<build-existant> --scope lab-physics-branch --scope lab-terminal-profile
--scope lab-ground-body --path test/lab/src/physics/world_attempt.cpp`.
Ground activé, mêmes outils/arbres configurés ; aucun SDK, binaire ou worktree
recopié. Scratch16MiB par plateforme, sorties closes compressées, archive
SHA-256 vérifiée avant retrait exact. `storage.json` borne la portée de
l'inventaire final Linux. Navigation sans nouveau writer persistant implicite.

`python -B verify.py` vérifie les preuves retenues sans compiler.
