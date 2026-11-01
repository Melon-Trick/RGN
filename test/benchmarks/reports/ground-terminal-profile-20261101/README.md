# Les48 parcours Ground privés terminent leurs allers-retours

1er novembre 2026, ARCH-001/KIN-001 ; parent fonctionnel `3349e92b1`, intégration après `04309ea1c`.

| Même corpus individuel privé, par OS | Référence | Résultat |
| --- | ---: | ---: |
| Allers-retours terminés au repos | 46/48 | 48/48 |
| Anciennes réussites exactement conservées | — | 46 |
| `barrier-linear-2`, updates | refus au retour,1107 | 1171 |
| `barrier-natural-9`, updates Windows / Linux | refus à l’aller,297 /297 | 708 /707 |
| Maximum de crédits physiques observé | 8 150 380 | 8 150 380 |
| Plafond de crédits par épisode | 81 920 000 | 81 920 000 |

Les46 anciennes réussites gardent exactement leurs CSV, mesures et crédits
sur chaque OS. Dans les deux dernières captures, aucune séquence constante/linéaire
échantillonnée n’était entièrement certifiée, comme le montrent les [traces parentes](../ground-terminal-selection-20261101/README.md).
Les refus initiaux restent conservés ; leur disparition ne repose ni sur un
élargissement de rayon/durée/budget, ni sur un arrêt physique synthétique.

L’[audit des identités](../ground-mode-identities-20261101/README.md) précise
que les IDs0/7/8 exécutés ici sont des polylines, avec optimisateurs distincts.
Les libellés de fixtures « spline/natural » restent historiques ; ces48 cas
ne qualifient pas l’exécution physique des courbes cubiques du catalogue.

## Préparer une commande depuis les conditions observées

La vitesse initiale et sa dérivée sont des conditions aux limites du profil.
Les deux familles existantes ne les raccordaient pas dans leur représentation
de commande ; la validation pouvait seulement refuser leur réponse physique.
Le nouveau `ClampedVelocitySequence` propose, sur le même intervalle T :

```text
s = temps / T ; u = commande normalisée transformée par la map fournie
v(t) = vr + [(v0-vr)(1+2s) + a0*T*s + 16*u*s²] * (1-s)²
```

Le raccord Hermite satisfait v(0)=v0, v’(0)=a0, v(T)=vr et v’(T)=0,
pour la dérivée par rapport au temps.
L’ajustement intérieur16*s²*(1-s)² a une valeur et une dérivée nulles aux
extrémités, avec pic unitaire à1/2 : coefficients mathématiques, aucun poids
ou réglage caché. Le [contrat d’interpolation Hermite de Drake](https://drake.mit.edu/pydrake/pydrake.trajectories.html)
décrit ce raccord valeurs/dérivées ; aucune bibliothèque externe n’est ajoutée.
Le profil échantillonne la fin de chaque intervalle ; la dernière commande
d’approche et celles de repos valent exactement vr. T est dérivé du nombre
de pas et du dt explicites existants, validé fini ; aucun horizon ajouté.

**C’est une consigne, pas une prédiction ni un certificat de contact.** Gravité,
forces, clamp, sommeil, arrondis et contacts restent chez le backend existant.
Chaque candidat doit encore passer le rejeu entier, les dérivées réelles natives,
le support balayé et le repos exact dans le rayon du but. La nouvelle famille
vient après les deux historiques, avant Admission, sous le même source/read-set
et ledger cumulatif. Erreur backend/quota/interruption termine la préparation,
sans passage à une autre famille ou application implicite.

Intent reste le but et les observations ; Candidate possède sa séquence et
Certificate rapporte ce qui a été effectivement rejoué. Admission revalide la
source/permission et ExecutionAuthority reste World, avec reçu réel égal à la
prévision, une seule application. Pas de nouvelle API/ABI, famille publique,
capture/worker ou chemin d’exécution concurrent. SOLID : même concept de commande,
valeur stateless dans son fichier, orchestration commune inchangée, composition
dans AttemptJourney ; reporting extrait dans son propriétaire sans autorité.
Les paramètres communs sont construits une fois ; le trajet reste à598 lignes.

## Validation ciblée

- Régressions parentes : les deux refus sont retenus par OS. Première sonde
  Windows et sources finales donnent ensuite deux vrais allers-retours ;
  le compteur d’updates compte uniquement les applications physiques réelles.
- Dix-huit variantes/cinq catégories : trois échelles, deux sens,1/2/8 pas
  d’approche ; référence Hermite développée indépendamment, rotation du repère,
  ownership/substitution des contrôles, endpoints de commande exacts et refus
  de sources/dérivées/grilles/durée non représentables. Les contrôles de quotas,
  erreurs et autres familles continuent sous les contrats communs antérieurs.
- Un seul CTest `rgn.lab-physics-branch` par OS, via le runner de développement.
  Toutes ses anciennes sorties sont exactes après retrait des nouvelles lignes
  de contrat et normalisation du seul `sizeof` du choix privé160→184 octets.
  La différence24 octets est sur pile ; payload16384 et métadonnées de branche1376
  restent inchangés. Pas de promesse de RSS totale du solveur.
- Les deux anciens refus deviennent des CTests permanents `lab-terminal-linear`
  et `lab-terminal-natural`, derrière le scope explicite `lab-terminal-profile`.
  Même exécutable et CLI, deux traces écrasées dans leur emplacement choisi,
  aucun historique automatique. Ils passent par OS, ainsi que les16 tests du
  seul fichier Python de sélection ; aucun autre module Python n’est lancé.
- Les48 cas par OS : plat/obstacle, linéaire et modes7/8, trois échelles,
  orientations et deux sens. Les46 anciennes réussites sont exactes, les deux
  anciens refus terminent. Aucune autre campagne Native/Java/Studio implicite.
- Format et dix revues stricte/cognitive des cinq unités passent. Aucun réglage,
  seuil de collision, limite native ou budget n’est relevé. Les deux familles
  historiques restent utilisées ; aucun ancien chemin utile n’est retiré.

Pour D=7 contrôles/K=3 axes, validation/mapping/copie et évaluation utilisent
O(D+K) temps et mémoire locale, sans allocation ou historique propre. Pour E
évaluations/N commandes, le préparateur commun garde O(E*N) orchestrations ;
la nouvelle famille n’est visitée qu’après deux refus complets, avec tous leurs
crédits conservés. Backend, callbacks, restauration, allocation, diagnostics et
destruction gardent leurs coûts. Aucun gain CPU ou optimalité n’est annoncé.

![Deux parcours désormais complets et bilan du corpus](journeys.png)

1172/709 frames natives Windows, mêmes axes et normalisation par échelle ;
aucune trajectoire interpolée pour combler une observation manquante. Violet :
échelle0,5 ; jaune :2. Barres : les48 cas Windows, vert aller-retour, orange
aller seul, gris aucun aller. Les48 résultats Linux sont vérifiés séparément.

![Piles mesurées du parcours polyline optimisé désormais complet](stacks.png)

8 piles GDB du thread principal, intervalle demandé200ms, plafonds128 piles/45s,
même binaire Release final :8 contiennent Jolt,3 le fitter/replay privé et3
l’application effective. Comptages inclusifs et échantillon court, sans part CPU
ou conclusion sur les autres threads ; interruption/unwind biaisent la collecte.
CSV et stdout complets restent exacts. Bleu : RGN ; orange : Jolt ; violet :
autres. [SVG avec symboles au survol](stacks.svg), [faits du profil](profile.json).

[Qualification](qualification.json), [index des preuves vérifiées](archive.json),
[stockage](storage.json). Les sorties provisoires et erreurs d’outillage restent
conservées : lancement initial non démarré, matplotlib absent sous Windows,
vérification refusée tant que la matrice était partielle ; rendu via WSL existant,
qualification finale seulement après terminaison des deux campagnes. La reconfiguration a aussi exposé le dépassement natif602 lignes, corrigé
[dans son propre commit](../controller-validation-owner-20261101/README.md),
sans relever le seuil ; quatre contrats directs et quatre revues passent.
Les48 cas sont rejoués après cette extraction : toutes leurs traces/mesures
restent exactes face à la première qualification du profil. Le premier
échec Python Windows venait du temp sandbox ; le temp explicitement possédé
dans le scratch permet les16 tests, sans changement de leurs assertions.
Aucun SDK ou arbre de build parallèle pour ces incidents. Scratch borné vérifié puis retiré.

Le résultat ferme les deux refus de **ce corpus privé individuel**. Les contacts
avec actions, autres corps, perturbations, dense et parités physiques publiques
restent ouverts sous ARCH-001/KIN-001. Compteur128/222 et11 tickets actifs
inchangés ; aucune qualification universelle ou clôture de ticket déduite.
Suite : varier corps et perturbations sur les mêmes propriétaires avant toute
généralisation publique de la composition physique.
