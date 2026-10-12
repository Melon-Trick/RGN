# Trajectoires : une dérivée par sample

13 octobre 2026, référence `be1abfd3`, GCC13 Release Linux/Windows. Le lot
clearance précédent reste la base ; ABI1.125, configurations et quotas inchangés.

## Contrat et changement

Le sampling synchrone lit un segment de courbe immuable. Sa dérivée polynomiale
est calculée une fois et gardée par valeur. La tangente reçoit ensuite son repli
et sa normalisation ; vitesse et courbure utilisent la dérivée brute initiale.
Les autres calculs et leur ordre restent conservés. Aucun callback, stockage
retenu, allocation, réglage ou mode ajouté. Le noyau polynômial existant est
partagé, sans duplication dans les bindings.

Revue ARCH-001 : contrat de calcul sur le segment inchangé, durée de vie bornée
au sample, responsabilité dans le package `motion/trajectory`, consommateurs
C++/C/Java/Studio conservés. Le retarget concurrent reste hors contrat. Aucune
conformité architecturale globale ni performance multi-plateforme revendiquée.

## Appels mesurés et temps

Sondes privées séparées des mesures de temps ; seuls les corps réellement
compilés du sampler sont instrumentés. Tous les champs des rapports, sauf les
durées suffixées `_ms`, `_us`, `_ns`, sont identiques, ressources comprises.

| Aperçu, zéro pas | Samples identiques | Dérivées avant → après |
| --- | ---: | ---: |
| 24, aller mixte exact | 72 039 928 | 216 119 784 → 72 039 928 |
| 24, retour ordre borné1,25 | 65 294 108 | 195 882 324 → 65 294 108 |
| 12, aller borné1,25 | 18 179 108 | 54 537 324 → 18 179 108 |

Dans ces trois aperçus, deux tiers des évaluations disparaissent. En général,
la branche de courbure nulle faisait deux évaluations, la branche positive trois ;
elles en font désormais une. Aucun quota ni résultat de solveur n'est changé.

Comparatif sans sonde : profil `native-common`, échauffement1, huit triplets,
CPU0 pour chaque enfant, seuils10%/5ms conservés. Médianes `build_ms`
**18 697,946 → 18 359,797 ms, −1,8%**, contrôle18 771,962 ms stable dans les
deux directions. Verdict `passed`. Gain modeste sur cette préparation mixte
exacte ; aucune extrapolation à tous les workloads. Le gain clearance19,0%
précédent est une campagne distincte, les pourcentages ne s'additionnent pas.

Captures CPU réelles,199Hz/DWARF32K : parents inconnus0,0249%/0,0831%, aucune
feuille inconnue. Sampling inclusif14,24%→13,19%. Ces parts se redistribuent et
peuvent se recouvrir ; elles ne remplacent pas le comparatif sans sonde.

## Cinq catégories de validation

1. GCC13/Clang22 UBSan : chacun240 000 samples des vrais corps avant/après,
   quatre arrondis, cinq échelles, linéaires/courbes/stationnaires, paramètres
   aux extrémités et intermédiaires. Présence, position, tangente, facing,
   distances et courbure bit à bit. Le défaut injecté qui utilise la tangente
   normalisée pour la courbure échoue ; le calcul brut passe.
2. 6 240 propriétés publiques de sampling : trois axes, deux sens, quatre
   échelles dont le repli de petite dérivée, deux origines,65 paramètres ;
   courbure nulle, orientation, absence de déplacement transverse et extrémités.
3. Mouvement/Studio12/12 puis toute la suite Java FFM, contrats et Javadoc :
   visibilité, suivi, formes de trajectoires, Volume/Ground et replays Recast
   édités aller/retour. Pas de nouvelle qualification interactive Studio.
4. CBS/Recast24/24 : optimalité, domaines, corps balayés, corpus externes et
   deux directions. Les grands exacts au budget initial restent ouverts.
5. Trois replays instrumentés ci-dessus, ressources inchangées, huit triplets
   et deux vrais flamegraphs. Images générées depuis les rapports et inspectées.

![Évaluations effectivement exécutées](sampling-derivatives.png)

![Huit triplets contrôlés](sampling-timing.png)

`summary.json`, `manifest.json`, `evidence.zip` et les deux `perf-*.zip`
conservent les sources, scripts, entrées, défaut rejeté, replays, distributions
et données CPU brutes, avec SHA-256 relus entrée par entrée. Ces aperçus à zéro
pas n'ajoutent aucune arrivée physique ; le lot ne clôt ni les huit grands CBS
exacts, ni l'audit de toutes les boucles, ni PLAN-001.
