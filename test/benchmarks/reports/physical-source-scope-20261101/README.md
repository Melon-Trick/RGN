# Prévoir depuis un état intermédiaire sans cloner le monde

1er novembre 2026, ARCH-001/KIN-001, parent `3aaa2156b`.
Ce lot prépare le raccord de l’anticipation physique ; il ne modifie pas encore
le choix de commande des parcours. Les 48 situations par OS gardent exactement
CSV, stdout, travail et résultats : 40 allers-retours et huit refus par OS.

Le chemin public du mouvement piloté prévoit une courte suite de fits lorsque
le contrôleur le demande. Le consommateur physique privé appelle son pas sans
anticipation ; son fournisseur actuel ne peut repartir que d’une source fixe.
Réutiliser cette source pour une observation future serait une substitution
incorrecte. Le nouveau service fournit précisément une source intermédiaire
fermée, derrière les mêmes contrats de replay et de rollout.

## Propriétaires et pipeline

`JoltPhysicsBranch::withCurrentSource` capture le worker privé après un pas réussi.
Le callback reçoit une source non copiable/non déplaçable : `restart`, `step` et
`linearSource` satisfont les interfaces déjà consommées par le driver. Les faits
retournés peuvent être possédés ; aucun pointeur, référence ou closure empruntant
la source ne peut sortir du callback. Une référence de résultat est refusée à la
compilation. Branche, ledger et callback restent synchrones et sérialisés.

```mermaid
flowchart LR
    Root[Capture initiale conservée] --> Worker[Pas sur le worker fermé]
    Worker --> Scope[Source intermédiaire dans le buffer admis]
    Scope --> Fit[Replays et fits depuis cette source]
    Fit --> Next[État privé suivant]
    Next --> Scope
    Root --> Restore[Rejeu initial explicite toujours disponible]
```

Le snapshot initial occupe le préfixe du buffer ; la source intermédiaire utilise
uniquement sa partie libre. La somme des deux doit respecter la capacité admise.
Un débordement refuse `storageLimit`, sans tronquer le snapshot initial ni
empoisonner le worker par une sauvegarde en lecture seule. Aucun deuxième worker,
buffer alloué, quota ou réglage de scénario n’est ajouté. La source intermédiaire
est un calcul, pas une publication ou une autorité d’exécution.

Une seule source emprunte ce worker à la fois. Rejeu initial, pas initial ou
capture imbriquée pendant le callback refusent explicitement, avec leur débit
d’opération. Libérer la portée ne restaure aucune physique : le worker reste à son
dernier état effectivement prévu. Une exception conserve son type et les crédits
déjà consommés. Le prochain rejeu initial nécessite son redémarrage explicite.
Le read-set d’admission reste celui du véritable World capturé, jamais celui
d’une prévision future. Aucune application au World ou permission n’est exposée.

La documentation primaire de [Jolt sur le replay](https://github.com/jrouwe/JoltPhysics/blob/master/Docs/Architecture.md#rolling-back-a-simulation)
précise que la sauvegarde couvre l’état modifié par l’intégration, et non toutes
les propriétés éditables ou les créations/destructions de corps. Ici le même
worker conserve ses corps, leurs identités et les paramètres fermés déjà possédés ;
aucun éditeur ou callback de modification du backend n’est exposé.

## Validation ciblée et coûts

Le seul CTest `rgn.lab-physics-branch` passe sur Windows/Linux. Les 90 variantes
existantes servent d’oracle indépendant après destruction de leur source réelle :
cinq catégories physiques, trois échelles, deux hauteurs et trois intervalles.
Leurs six réponses initiales avaient été confrontées à la véritable physique.
Les nouvelles sources prévoient exactement la suite de ces réponses, peuvent la
rejouer plusieurs fois, puis laissent le snapshot initial entièrement exact.

Le vrai `PhysicsMotionDriverRollout` est composé avec cette deuxième implémentation
de source : réponse immédiate, horizon de deux pas et immédiat indépendant donnent
les états attendus dans tous leurs champs. Les 128 Hz utilisent un horizon légal
de deux pas, sans modifier la limite native. Erreurs de callback, refus de
réentrance, capture vide/non redémarrée, source non linéaire, stockage saturé et
travail épuisé sont vérifiés. Les premiers échecs de fixture (horizon invalide,
puis décompte attendu des redémarrages) sont conservés et exclus des passes.

Par OS : 1350 intégrations privées supplémentaires, 2520 crédits d’opération.
Chaque variante passe des 35 crédits historiques à 63, sous le plafond initial
de 64. La destruction ne rembourse aucun travail. La branche conserve ses
1376 octets déclarés et son buffer de 16 384 octets ; le guard réutilise le padding.
La source scoped a des métadonnées de pile en O(1), sans historique de frames.
Pour S octets sérialisés, sauvegarde/restauration copient O(S), avec
S_initial + S_courant ≤ capacité déjà réservée. Parcours Jolt, locks, callbacks,
allocations internes et destruction restent des coûts séparés. Aucun gain CPU
ou borne de RSS globale n’est annoncé.

Huit revues stricte/cognitive sur les quatre fichiers passent ; les revues de
production sont réutilisées par hash après les seules corrections de tests.
Les anciens stdout Lab sont identiques hors nouvelle ligne de contrat.
Les 48 parcours directement consommateurs du replay sont rejoués par OS avec les
mêmes paramètres 64/8, quotas et horizons, sans campagne Native/Java/Studio générale.
[Qualification](qualification.json), [index des preuves](archive.json),
[rétention](storage.json). Les CSV/stdout identiques ont des références vérifiées
au parent ; arbres configurés réutilisés, scratch propre archivé puis retiré.

Suite : extraire la boucle d’anticipation pilotée existante dans un propriétaire
commun, puis composer le fournisseur physique avec ces sources intermédiaires.
L’absence d’anticipation n’est pas encore prouvée comme cause suffisante des huit
refus ; aucun de ces cas, ticket ou point global n’est déclaré clos par ce lot.
