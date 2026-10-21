# Transfert d'une récupération au repos vers la cohorte réservée

PLAN-001 / ARCH-001, base `e480d044`, 21 octobre 2026.
[Contrat](../../../../docs/studio_stationary_cohort.md#transfert-dune-récupération-déjà-au-repos),
[empreintes](qualification.json), [preuves](evidence.zip).

## Comportement livré

L'ancien garde Runner refusait toute récupération encore marquée `braking`,
même à la première frame de repos physique complet. L'appel collectif explicite
peut maintenant préparer/revalider ce repos, publier atomiquement puis installer
la table et l'unique exécuteur. Ensuite seulement, le port de cycle de vie
`retireRestedArrivalRetarget` détache les anciens propriétaires ; ses tokens RAII
retardent leur destruction jusqu'à la fin du commit.

L'audit réel est figé : `braking` devient `transferred` (identité 3), sans modifier
refus, compteurs ni états physiques. Les phases idle/published restent inchangées.
Un refus ne retire rien. Le port ne freine pas, ne réarme pas une tentative et
ne se déclenche ni au chargement ni au reset. Aucun algorithme n'est ajouté.

## Quatre catégories qualifiées

1. **Régression et composition.** La nouvelle régression échoue sur l'ancien
   garde, puis passe. Trois phases de propriétaires vérifient retrait, rétention
   jusqu'au commit, libération finale, compteurs et absence de nouvel `update`.
   Douze variantes indépendantes d'échelle, rotation et ordre utilisent un vrai
   propriétaire : freinage par le contrôleur natif, intégration/publication de
   chaque pas, repos exact, préparation/publication de cohorte, retrait puis
   exécution jusqu'à l'arrivée au repos. Les corps fixes gardent leur état complet
   bit à bit. Deux vrais premiers pas Runner conservent le refus des corps en
   mouvement. Les quatre arrivées Recast et les anciens refus restent vérifiés.
2. **Consommateurs historiques et frontières.** 26 contrats Windows et 22 Linux
   passent, puis cinq contrats finaux par OS après extension de la fixture et
   réparation des includes. La campagne inclut retarget/replay, corpus Recast
   édité et sens inverse, réservations, rapports/codec, contrôle ImGui réel,
   configurations et frontières. Windows passe aussi une seule suite Gradle
   `check`/`nativeTest`/publication Maven complète. Ces sélections ne qualifient
   pas tout le catalogue Studio.
3. **Deux grands replays et refus sans effet.** Première alerte aux frames 445/447,
   premier repos complet aux frames 1815/1087 : 15 membres à préparer + 49 fixes,
   puis 41 + 23. Une seule demande atteint le certificat natif et refuse avant
   recherche/prévision : 75/72 contrôles, zéro ordre/pas/publication. Les snapshots
   physiques complets avant/après sont identiques octet par octet. En poursuivant
   l'ancien pipeline jusqu'à 3 600 frames, tous les faits des rapports restent égaux
   au binaire de référence capturé avant modification, hors neuf champs CPU et
   le seul reçu racine de la demande ajoutée. Un audit rationnel des centres et
   rayons binary32 trouve 31/65 intersections strictes d'enveloppes élargies et
   **aucune intersection stricte des corps dans ces deux captures**. Il ne juge
   ni la tangence ni les réserves numériques. Les neuf grands refus restent ouverts.
4. **Architecture, mémoire et revue.** Cinq unités Clang/tidy ciblées ; les includes
   directs manquants des fixtures sont réparés, sans suppression de règle.
   Le rejeu unique est séparé de son pilote de variations : cognition 31→13,
   pilote 6 ; retrait 3, orchestrateur Runner 6. Aucun scan global n'est revendiqué.
   Memcheck exécute retrait, douze freinages/transferts, transactions/refus et
   codec : 912 459 allocations et libérations, zéro fuite/erreur. Liaison avec les
   archives complètes ; aucun objet de production remplacé. Le chemin Runner
   Jolt/Recast n'est pas qualifié sous Memcheck, en raison de la limite AVX déjà
   documentée ; il est couvert fonctionnellement dans ses tests ordinaires.

![Corps et réserves au premier repos](rest-boundary.png)

Les disques montrent les corps ; les tirets rouges, la marge demandée de 0,05 m
des membres à préparer. Deux zooms de même échelle ; comptages sur 64 corps dans
chaque capture. Image issue des observations natives et inspectée.

## Limites et suite

Sources SDK natives/C/Java, ABI 1.137, schéma de navigation, défauts et schéma
Studio 10 inchangés. Aucun budget, rayon, marge ou seuil de validation augmenté
ou réduit. Aucun gain CPU n'est revendiqué. Les anciens propriétaires devenus
inutiles après publication sont retirés ; les chemins ordinaires restent actifs
sur refus. Le mandat d'architecture global reste partiel.

Une demande anticipée unique et la coordination avant recouvrement des réserves
restent à composer. Le transfert au repos ne rend pas faisable un état initial
incompatible avec ces réserves. Aucun ticket/cas Ground n'est clos ; `remaining`
garde **108/212 validés, 104 ouverts**.

```sh
python tools/test/development.py --scope stationary-cohort-publication --build build/Windows/editor
python test/benchmarks/reports/studio-rested-handoff-20261021/verify.py --current
```
