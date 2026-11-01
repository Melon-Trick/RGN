# Déclencher la prévision avant un changement de direction près du support

1er novembre 2026, ARCH-001/KIN-001, parent `31bfbf5b9`.

| Mêmes48 parcours privés, par OS | Avant | Après |
| --- | ---: | ---: |
| Allers-retours réellement terminés | 42 | 46 |
| Allers réellement terminés | 45 | 47 |
| Anciennes réussites conservées | 42 | 42 |
| Refus du pas piloté / préparation terminale | 5 / 1 | 0 / 2 |
| CSV entièrement identiques, travail compris, Windows / Linux | — | 15 / 17 |

Les anciens refus `barrier-linear-0/3/6` et `barrier-spline-6` terminent maintenant
leurs deux jambes. Il reste deux refus de préparation terminale : au retour de
`barrier-linear-2` (1107 updates) et à l’aller de `barrier-natural-9`
(297 updates). L’[audit des traces](../ground-terminal-classification-20261101/README.md)
distingue cette étape des causes factuelles propres à chaque famille candidate.
Les deux gardent leurs diagnostics ; aucune preuve générale d’infaisabilité
n’est déduite de ces essais finis. Les42 anciennes réussites restent des réussites.

## Cause et essais rejetés

Le coasting ne vérifiait que le déplacement dans la direction de la vitesse
observée. Un agent peut suivre une paroi sans sortir de ce chord, puis changer
de direction dans les pas suivants. La physique pilotée demandait sa prévision
trop tard, même après le raccord correct des plans discrets.

Une intervention temporaire dans le seul helper Lab a d’abord retiré le raccourci
géométrique : même préflight,32 pas configurés et quotas d’origine, mêmes fits,
support et unique application World. Sur six anciens refus et deux témoins,
trois refus terminent ; mais le témoin `barrier-linear-5`, auparavant réussi,
stagne au retour. `barrier-linear-6` stagne aussi. Cette politique systématique
est rejetée ; ses sources/patchs/traces restent archivés, aucun flag n’est livré.

L’intervention suivante réutilise la marge du provider : les quatre anciens
refus ci-dessus terminent et les deux témoins restent complets. Elle consomme
moins de crédits physiques que la politique systématique, mais davantage que
l’ancien déclencheur qui omettait ces prévisions. Ce constat n’est pas une mesure
de gain CPU. Le helper Lab temporairement modifié est restauré octet pour octet
avant la qualification finale ; le correctif est porté dans le noyau commun.

## Un contrat existant, sans nouvelle géométrie ni réglage

`MovementController::anticipationRequired` conserve le chord initial. Pour la
composition pilotée, un chord sûr est ensuite complété par
`TrajectoryConstraint::preferredRoom`. Le provider possède déjà ce contrat
polymorphe : marge latérale sur Ground, estimation sphérique ou callback sur les
autres domaines. Gonfler une sphère de support aurait aussi augmenté l’erreur
verticale d’une surface ; ce n’est pas le sens de cette marge latérale.

Le rayon de décision reste le calcul de réponse freinage/jerk existant. L’horizon
du hint est ce rayon plus `lookAheadDistance`, déjà choisi par l’utilisateur.
Cette marge de requête évite de comparer un estimateur borné à son propre
plafond : le défaut à cinq probes sous-estime son horizon même en espace libre.
Aucun nouveau coefficient, seuil, horizon de prévision ou défaut n’est ajouté.

Une marge courte ou non finie demande seulement la prévision bornée existante.
Elle ne rejette/publie aucun déplacement et ne certifie ni arrêt, ni support
futur. Un zéro fini au repos ne force pas une boucle de freinage spéculatif.
L’anticipation et la récupération cinématiques conservent leur chemin historique,
sans cette requête supplémentaire. Le garde de requêtes existant transmet déjà
la marge du provider avec ses contrôles de source/interruption ; aucune seconde
implémentation de géométrie n’est créée dans le contrôleur.

Intent reste l’observation/cible ; Candidate, le mouvement privé ; Certificate,
les portes effectivement exécutées. Admission et ExecutionAuthority restent
chez leurs propriétaires. Les limites natives, le support final, l’observation
source, les débits cumulatifs et le reçu physique ne changent pas. Erreur de hint
propagée sans modèle, suivi inchangé ; aucun retry, refund ou nouvelle autorité.
Les interfaces publiques, modes, layouts C++/C/Java et défauts ne sont pas modifiés.

## Validation ciblée et coût explicite

- Rouge Windows : le nouveau test vérifie un chord tangent permis puis échoue
  sur la prévision latérale absente. Build passant, seul `driven-motion` en échec.
- Quatre seuls CTests directs par OS : `driven-motion`, `driven-motion-api`,
  `movement-controller`, `lab-physics-branch`. Toutes leurs anciennes sorties sont
  identiques. Douze variantes/cinq catégories enrichies : paroi tangentielle,
  marge ample, scores courts/non finis, exception, repos et préflight désactivé.
  Les callbacks ne peuvent intégrer un modèle ou publier du suivi.
- Les48 parcours concernés par OS : trois échelles, orientations et sens,
  linéaire plat/obstacle et deux modes courbes. Les applications restent uniques
  et égales à leur prédiction. En Windows,33 CSV changent dont27 seulement par
  le travail ; en Linux,31 changent dont25 seulement par le travail. Six traces
  diffèrent aussi hors travail sur chaque OS ; toutes sont conservées.
- Trois meshes Recast, versions éditées et les deux sens :60 requêtes par OS,
  48 candidats et12 refus avant fit ; stdout identiques aux références. Aucune
  arrivée physique Recast n’est déduite de ces requêtes.
- Format et six revues stricte/cognitive, dont le helper Lab restauré, passent.
  Aucun nouveau fichier de production ; le noyau et son contrat de test existants
  portent le changement. Les phases diagnostiques ne qualifient pas une politique
  à livrer. L’erreur initiale du wrapper de rendu reste conservée ; seuls les
  rendus ont été relancés après création explicite de leur destination.

Le maximum observé vaut8 150 380 opérations physiques pour81 920 000 admises par
épisode. Les coûts augmentent aussi sur des parcours déjà réussis : cette unité
corrige une validation omise, sans prétendre améliorer leur performance. Les
plafonds2048 pas/jambe,32 pas configurés, le worker préadmis, les1376 octets de
métadonnées et16384 de payload sont conservés. Les crédits ne représentent ni
le CPU ni la RSS totale du solveur. Aucune qualification générale de performances
ou des anciens benchmarks n’est revendiquée par ces seuls passages.

Le déclencheur ajoute O(1) temps/stack propre, au plus un callback de marge et
aucune allocation/histoire propre. Géométrie, budgets de requêtes, callbacks,
allocation et destruction gardent leurs coûts ; Ground parcourt sa frontière,
le défaut utilise ses probes bornées. Le préfixe garde O(N) préparations et O(1)
pile, avec les coûts du fitter/backend distincts. Un hint peu informatif peut
demander davantage de prévisions ; la limite publique et les refus restent
obligatoires. Aucun gain asymptotique ou CPU n’est annoncé.

![Observations et résultats natifs](journeys.png)

Traces : `barrier-linear-3`,1203 frames réellement observées ; même échelle,
repos aux deux arrivées. Barres : mêmes48 cas Windows ; vert aller-retour,
orange aller seul, gris aucun aller. Totaux Linux vérifiés séparément.

![Piles échantillonnées du parcours corrigé](stacks.png)

Collecte GDB finale :33 piles du thread principal, intervalle demandé200ms,
plafond128 piles/45s, même binaire Release. CSV et stdout complets restent exacts.
29 piles contiennent Jolt,27 le fitter/replay privé, cinq l’application réelle ;
comptes inclusifs, sans pourcentage CPU. Arrêt/reprise/unwind, ordonnanceur,
autres threads et inlines manquantes interdisent toute conclusion de vitesse.
Le [protocole GDB déjà qualifié](../driven-discrete-preview-20261101/README.md#un-graphe-de-piles-exploitable-sans-prétendre-mesurer-le-cpu)
est réutilisé, sans rebuild/instrumentation. Bleu : RGN ; orange : Jolt ; violet :
bibliothèques/autres. [SVG avec symboles au survol](stacks.svg), [profil](profile.json),
[qualification](qualification.json), [preuves](archive.json), [stockage](storage.json).

Suite : analyser les captures finales des deux refus plutôt qu’augmenter le
budget ou imposer une autre heuristique. La prévision systématique ne les résout
pas non plus. Dense, perturbations, autres corps et navigation physique publique
généralisée restent ouverts ; compteur128/222 inchangé. Scratch borné archivé,
vérifié puis retiré ; arbres configurés conservés, aucun SDK/binaire dupliqué.
