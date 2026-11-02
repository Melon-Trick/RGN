# Noyau commun de restauration physique fermée

Base `d2d996bf7`. Le producteur individuel `JoltPhysicsBranch` et la fixture de
scène collective partagent maintenant `restoreCapturedJoltScene`, dans le
propriétaire technique existant `physics/jolt_scene_capture.h`. Le noyau lie
les corps une fois, restaure les octets du solveur, puis les observations du
propriétaire. L’ancien `bindWorker` privé et la boucle collective concurrente
sont retirés ; découverte source/CMake/CI/outils/docs conservée.

## Contrat et propriétaires

`JoltSceneReplayBinding` est un contrat statique substituable : records possédés,
slots destination, état de liaison, préparation, publication de cette liaison
interne et restauration/vérification des sidecars. Les deux adaptateurs le
satisfont sans table de modes ni interface vide. Le consommateur individuel
configure son worker ; le collectif vérifie que son worker préparé est vide et
installe son listener. Le noyau ne retient aucun emprunt ni contexte supplémentaire.

Les propriétaires existants conservent leurs phases, crédits cumulés,
provenance/temps, leases, contrôle source/permission et application. Ils entrent
dans leur phase de refus avant les écritures du worker. Un statut de restauration
ne certifie ni trajectoire, ni collision, ni permission d’exécution. Un échec ou
une exception peut laisser le worker partiellement modifié ; aucun rollback
physique externe n’est promis. L’ordre et les refus typés individuels restent
identiques : création du corps ou restauration refusée, observation comprise.

Le noyau prend des spans de B records/slots ; il vérifie leur forme et les slots
non nuls avant écriture. IDs et slots sont distincts sous le contrat des owners.
Première liaison : O(B) vérifications et au plus B créations ; appels suivants :
O(B) vérifications. État auxiliaire propre O(1), copie des S octets O(S) dans le
recorder existant. Allocations/callbacks/verrous Jolt, broadphase, traversal du
solveur, observation et reclamation restent séparés. Les adaptateurs empruntent
O(B) pointeurs de slots sur la pile ; aucun champ retenu n’est ajouté aux owners.
Ni capacité de snapshot, ni nombre de workers, ni plafond/default n’est relevé.
Aucun algorithme, mode, API/ABI public ou mécanisme de recherche n’est ajouté.

## Validation ciblée

Seulement `lab-physics-branch` + `lab-shared-scene` : **six CTests par OS** avant
et après, sur Windows MinGW et WSL Ubuntu. Les **23 171 anciennes lignes** par OS
sont exactes ; seule la nouvelle ligne de suite commune est retirée pour cette
comparaison. Les trente parcours Volume et trente Ground privés conservent
intégralement leurs traces, arrivées, refus, crédits et contacts. Le maximum
Ground reste1 276/2 305 crédits. Les refus historiques du producteur individuel
restent exécutés par son CTest existant, sans campagne Java/Studio/CBS implicite.

Une **même suite A/B/A** s’exécute à travers les deux consommateurs réels :
six variantes individuelles à trois rôles et dix-huit collectives à cinq corps.
Les cardinalités décrivent tous les corps capturés, pas un nombre d’agents MAPF.
Chaque essai restaure A exactement après B, observe une réponse différente pour
B et consomme six crédits : trois restaurations et trois intégrations.
La source vivante reste inchangée. Les variantes conservent échelles, formes,
rotations et ordres de la fixture. Les trente contrats de phase/quota, permission
et source du lot précédent restent identiques, ainsi que leurs applications.

![Même contrat, deux consommateurs Jolt](replay.png)

Le tableau porte uniquement sur les calculs fermés : zéro Update vivant pendant
A/B/A. Les applications sont vérifiées séparément par la suite collective.

Les douze revues stricte/cognitive qualifiées correspondent aux six inputs
finaux ; huit revues initiales sont réutilisées par empreinte inchangée, quatre
revues de tests sont reprises après correction. Six contrôles de format et les
reconstructions effectives sont retenus. La première compilation rouge conserve
l’erreur `receipt` au lieu de `physics` dans la nouvelle suite de test, corrigée
sans changer les assertions. L’input de test existant ajouté au périmètre après
la référence est conservé séparément et correspond au blob de la base Git.

## Périmètre restant

Le mécanisme de liaison/restauration est maintenant commun en production Lab et
dans son consommateur collectif privé. Les différences de phases et d’autorité
restent dans leurs propriétaires ; elles ne sont pas forcées dans un second
moteur. Le producteur collectif, ses capacités et sa composition de source restent
à raccorder au propriétaire physique de production avant une exposition publique.
Autres contextes, replan, formations/actions et parités publiques restent ouverts.
Cette campagne ne qualifie pas un monde hôte arbitraire ou toutes les extensions
Jolt. ARCH-001/KIN-001/PLAN-001 et les onze tickets restent ouverts ;128/222
inchangé. Aucun gain CPU ou plafond RSS global revendiqué.

## Preuves et stockage

`python -X utf8 test/benchmarks/reports/jolt-replay-kernel-20261102/verify.py`
vérifie les octets, snapshots compilés, sorties avant/après, suite commune,
revues, retrait du binder et stockage, sans build ou scan du checkout.
`archive.json` associe les noms logiques aux membres canoniques dédupliqués.
Les scripts retenus utilisent `tools/test/development.py`, deux scopes et les
seuls chemins explicitement déclarés, avec les arbres configurés existants.
Scratch budgété à16Mio, aucun SDK/worktree/binaire copié ; retrait après
vérification exacte. L’absence finale de `/tmp` ne prouve pas sa rétention
historique complète. Voir `storage.json`.
