# Boucles chaudes et pression spatiale — 12 octobre 2026

Référence livrée : `9b576c0e`, ABI1.125. Le noyau de pression partagé par
congestion et alternatives de réservation utilise désormais un workspace par
segment : enveloppe conservatrice, oracle scalaire en repli, distance réutilisée
après le premier contact. Le moteur CBS, ses objectifs et quotas restent inchangés.

## Cinq catégories vérifiées

1. **Flamegraphs et attribution** : profils réels GCC13 Release Linux x86_64,
   `-O3 -g`, CPU-clock utilisateur199Hz, DWARF32K, FlameGraph figé sur
   `d9fcc272b6a08c3e3e5b7919040f0ab5f8952d65`. Parents inconnus0,015/0,028%,
   aucune feuille inconnue. La première capture par frame pointers avait99,95%
   de parents inconnus : conservée, inutilisable pour attribuer les appelants.
   Les profils et leurs durées ne servent pas au garde temporel. Un flamegraph
   échantillonné ne fournit pas les nombres d'appels ; les sondes ci-dessous les
   mesurent séparément, conformément à la [méthode CPU Flame Graphs](https://www.brendangregg.com/FlameGraphs/cpuflamegraphs.html).
2. **Appels réellement observés** : sondes isolées via linker GNU, scopes des
   deux consommateurs, compteurs atomiques ; aucune instrumentation livrée.
   Trois entrées originales, mêmes caps et tous les champs hors durée identiques
   avec/sans sonde, avant/après. Le nombre de régions et de requêtes ne change pas.
   Intersections de pression : mixte24 **363251788→2365780** ; retour/ordre24
   **363251466→2660804** ; aller12 **86846430→654761**. Baisse99,25–99,35%.
   Distances de pression :430591→199275,535241→221900,135011→61822.
   Tous les contacts et les nombres d'appels hors pression restent identiques.
3. **Contrat numérique** : comparaison au vrai oracle segment/boîte et à la
   distance binary32, GCC13/Clang22 sous UBSan, quatre arrondis. Chaque compiler
   compare1200288 intégrales ; valeurs non-NaN bit à bit, classe NaN conservée.
   Contrat natif ajouté au propriétaire `cbs-occupancy` : modèles binary32,
   six permutations d'axes, trois échelles, translation, inversion, cumul pondéré,
   bord exact/ULP, presque parallèle, zéro et extrêmes. Les contacts arrondis de
   largeur nulle gardent le repli, y compris leur zéro signé.
4. **Consommateurs et anciens lots** : coordination40/40, CBS/Recast24/24,
   corpus édité dans les deux sens, scènes Studio historiques, ABI et Java FFM/
   publication locale passent. Les gardes de frontière, imports et configuration
   restent propres ; baseline numérique164. Ces scopes n'établissent pas une
   qualification globale de toute l'architecture ou de toutes les boucles.
5. **Temps sans sonde et ressources** : trois triplets alternés référence/
   candidat/contrôle sur le mixte exact, politique du framework inchangée.
   Médianes **29,149→27,903s (−4,3%)**, contrôle28,584s ; verdict `passed`.
   Dispersion conservée dans le graphique et le JSON ; ne pas transformer cette
   mesure en gain universel. Aucun champ fonctionnel/ressource changé.
   Tous les replays de ce rapport exécutent **zéro pas simulé** ; les arrivées
   exercées par CTest restent distinctes de ces aperçus.

## Carte des boucles et prochaines causes à traiter

Parts inclusives pouvant se recouvrir, dans le même mixte exact ; aucune durée
profilée comparée au garde Windows ni utilisée comme verdict de vitesse.

| Propriétaire / boucle | CPU référence → candidat | Conclusion et suite |
| --- | --- | --- |
| Pression des starts/goals |10,33→5,27%|Cause corrigée dans le noyau commun ; encore une visite par région pour conserver l'ordre des additions |
| Clearance, balayage des rangées/voxel |25,44→26,52%|262559006 appels de distance hors pression sur le mixte ; les nouvelles piles attribuent8,32 points CPU à la distance des rangées. Vérifier les sqrt/coordonnées redondantes sous le prédicat arrondi existant |
| Routage incrémental, corrections/relaxations |15,28→17,24%|LPA*/D* partagé déjà optimisé dans le lot précédent ; autres corrections restent visibles, pas de nouveau gain établi ici |
| Échantillonnage des trajectoires |12,11→12,17%|Réévaluation/normalisation à vérifier avec les vrais profils de spline, sans cache persistant non invalidé |
| Scheduler CBS, bornes et admission |0,19→0,17%|Petite part de ce passage fixe, pas de conclusion sur un run automatique prolongé. Deux bornes/clear pairs et polls finis restent ouverts |

Les largeurs CPU seules n'établissent pas qu'une boucle est inutile. Cette carte
couvre les piles observées et les trois sondes retenues ; elle ne prétend pas
avoir vérifié toutes les boucles du projet sur toutes les situations.

## Contrat et architecture

`SpatialPressureSegment` est une valeur de calcul locale, sans allocation,
callback ou ownership échappé. Les deux implémentations de `NavigationQueryPolicy`
consomment ce contrat ; captures, validation, epoch, cadres mobiles, forwards
hôtes et ledgers restent dans leurs propriétaires. L'ancien helper scalaire
concurrent est retiré après découverte de ses deux consommateurs ; le même
oracle de slab reste partagé, sans duplication du calcul de collision.

Le rejet porte sur le **coût de pression**, jamais sur un certificat de collision.
Une enveloppe avec un halo d'un déplacement par composante préserve le repli près
des contacts arrondis. Le garde2^62 est un certificat de plage binary32 :
delta≤2^63, somme des trois carrés≤3·2^126<FLT_MAX. Il n'est pas une tolérance ou
un réglage métier ; coordonnées extrêmes et boîtes malformées gardent le repli.
L'ordre des régions, produits et additions est inchangé. La distance est évaluée
paresseusement une fois, seulement si l'oracle a un contact.
La [littérature sur la robustesse des slabs](https://perso.univ-lyon1.fr/jean-claude.iehl/Public/educ/M1IMAGE/williams_box.pdf)
a motivé la revue des zéros et des parallèles ; son implémentation n'est pas importée.

Les huit grands exacts gardent leurs refus au quota initial. Ce lot ne clôt
ni ces cas, ni PLAN-001/ARCH-001, ni la calibration des budgets automatiques.
Aucun défaut de configuration augmenté, ABI/mode ajouté ou algorithme copié en
Java. Aucune nouvelle allocation retenue ou reprise du travail par identité de scène.

## Preuves et limites de production des mesures

`evidence.zip` : sources avant/revues, scripts, commandes, entrées et rapports,
compteurs, tests, limites et refus. `perf-*.zip` : trois captures brutes, dont la
capture FP impropre ; SVG et piles repliées dans l'archive d'evidence.
`manifest.json` vérifie leurs SHA ; archives relues octet pour octet.
Le premier binaire de sonde, uniquement dans `/tmp`, a disparu lors du redémarrage
WSL ; son identité échouée est conservée, puis le binaire est retenu sous Linux
et les rapports vivants restent dans `/tmp` avant copie. Le formatage final ne
change que les espaces ; hashes des sources compilées avant formatage conservés.

![Appels natifs de pression](pressure-calls.png)
![Temps natifs avec contrôle de référence](pressure-timing.png)
