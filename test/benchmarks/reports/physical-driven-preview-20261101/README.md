# Composer la prévision physique sur la source capturée

1er novembre 2026, ARCH-001/KIN-001, parent `055ffc654`.

| Mêmes 48 parcours privés, par OS | Avant | Après |
| --- | ---: | ---: |
| Allers-retours réellement terminés | 40 | 41 |
| Allers réellement terminés | 43 | 44 |
| Anciennes réussites conservées | 40 | 40 |
| CSV entièrement identiques, travail compris | — | 44 |
| Refus de support / natif / certificat terminal | 6 / 1 / 1 | 5 / 1 / 1 |

Le cas `barrier-spline-11`, refusé après104 updates, termine maintenant ses deux
jambes en727 updates. Les trois autres CSV modifiés conservent leurs observations
et ne changent que le travail de prévision. Aucun refus n’est assimilé à une
arrivée. Les sept autres parcours restent incomplets ; aucune infaisabilité
générale ni clôture de ticket n’est déduite de cette campagne finie.

## Un seul propriétaire de prévision

Le consommateur physique privé appelait directement le noyau de pas, sans
composer l’anticipation déjà offerte par le contrôleur. Le helper
`test/lab/src/physics/driven_prediction.h` raccorde maintenant les deux ports du
[propriétaire natif existant](../driven-prefix-owner-20261101/README.md).

Le préflight natif conserve capacités, géométrie et limite configurée. Si une
prévision est demandée, le même worker reprend une fois sa source initiale ;
chaque pas utilise ensuite `withCurrentSource`, dans la partie libre du même
buffer admis. Le fitter reçoit la véritable source physique précédente. La
préparation finale reprend indépendamment le rollout et l’observation initiaux,
après restauration du suivi provisoire. Elle ne publie jamais la dernière pose
prévue. Un refus constaté sélectionne l’anticipation existante, sans retry.

Le concept `ContinuingPhysicsBranch` exige le contrat de replay linéaire et son
emprunt synchrone. Il est substitué par un producteur de test indépendant et par
la branche Jolt réelle ; aucun World, interface Jolt ou algorithme de navigation
n’est ajouté au contrat natif. Les entrées empruntées appartiennent à la même
capture, restent immuables et ne sortent pas de l’appel. Le backend possède ses
captures/erreurs ; la composition possède l’ordre des appels ; le propriétaire
natif possède limites, sélection et transaction du suivi.

Intent reste l’observation/cible, Candidate le déplacement privé, Certificate les
vérifications natives/support et la borne réellement parcourue. Admission garde
source/permission et l’unique ExecutionAuthority reste World, avec son reçu réel.
La préparation conserve le monde vivant et les applications comparent exactement
position, vitesse et dérivée à la réponse prévue. Pas d’Engine parallèle, bus,
nouveau mode, ABI, défaut ou capacité publique de contact.

Le report du corps final garde une origine vide et aucun appel à son modèle.
Il conserve toutefois le travail déjà effectué par le préfixe ; le garde Lab
ne confond plus ce cumul avec un calcul du corps final. Erreur de capture, quota
et exception restent typés, sans restauration externe ni remboursement.

## Validation bornée et limites

- Un seul CTest par OS, `rgn.lab-physics-branch`, via le runner de développement
  et les arbres configurés existants. Anciennes sorties exactement conservées,
  hors la nouvelle ligne de contrat.
- Six variantes (trois échelles, deux sens), cinq catégories : désactivation,
  préfixe complet, refus physique, exception de capture et quota. Douze cas
  supplémentaires reportent le corps après un préfixe complet ou interrompu :
  travail positif conservé, aucun modèle sur la source initiale, suivi restauré.
- Les48 parcours concernés par OS : plat linéaire et obstacle linéaire/modes7/8,
  trois échelles, orientations et sens. Chaque application reste acquittée une
  fois et égale au modèle ; les40 anciennes réussites restent des réussites.
- Dix revues stricte/cognitive et format des cinq fichiers passent. Les premières
  erreurs de fixture, dont le diagnostic GCC d’optional dans les variantes
  fusionnées, restent archivées. Les variantes différées sont séparées
  statiquement, sans désactiver un warning ou réduire les assertions.

Le déclencheur natif exige toujours une trajectoire courbe. Les plans discrets
ne demandent donc aucune prévision dans cette matrice ; ce raccord ne corrige
pas cette limite, ni le freinage lié. Le cas `barrier-spline-6` garde son refus
au retour malgré une prévision refusée ; `barrier-natural-9` garde son refus de
certificat terminal. Les refus linéaires et leurs preuves restent conservés.
Suite : isoler le déclenchement discret et le contrat commun de freinage, en
préservant les règles de récupération du contrôleur cinématique historique.

Pour N pas configurés : O(N) comptabilité propre, O(1) pile, aucune allocation
ou histoire propre. Chaque capture/restauration copie O(S) octets sérialisés dans
le buffer admis ; géométrie, fitter, intégrations, callbacks, solveur, allocations
et destruction gardent leurs coûts distincts. Un worker, métadonnées1376 octets,
buffer16384 octets et plafonds2048 pas/jambe,81920000 opérations/épisode conservés.
Ces bornes ne représentent pas la RSS complète du solveur. Les compteurs sont
des opérations du ledger ; aucun gain CPU n’est annoncé.

![Parcours nouvellement complet et résultats natifs](journeys.png)

Traces : observations physiques de `barrier-spline-11`, même échelle et repos aux
deux arrivées. Barres : vert aller-retour, orange aller seul, gris aucun aller ;
les mêmes48 cas Windows avant/après. Linux conserve les mêmes totaux, vérifiés
séparément. [Qualification](qualification.json), [preuves](archive.json),
[stockage](storage.json). Les références de CSV identiques sont vérifiées ; les
traces modifiées sont compressées. Scratch propre archivé puis retiré après
vérification ; aucun arbre, SDK ou binaire dupliqué. Dense, perturbations, autres
corps et parité de navigation physique publique restent ouverts ;128/222 inchangé.
