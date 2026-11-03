# Progression scalaire des formations

Qualification ciblée du 3 novembre 2026, parent `b62e64f39`, sous
ARCH-001/KIN-001. Aucun nouveau mode, API/ABI, défaut ou budget.

## Défaut et contrat partagé

Le [montage mixte précédent](../mixed-service-capabilities-20261103/README.md)
reconstruit un slot à `2,98023224e-8` de son observation. Le suivi scalaire
utilisait des tolérances spatiales : il retournait succès au repos après un pas,
mais à l'origine. Le consommateur refusait ensuite `noPath/dynamics`.
Les deux régressions rouges, noyau et Service, sont conservées sur chaque OS.

`moving_formation_detail::Work::progress` possède désormais la garantie : une
longueur finie positive donne, sur succès, son endpoint exact et au moins deux
échantillons temporels ; une progression non représentée refuse dans ce même
propriétaire. Les tolérances waypoint/arrivée valent l'identité mathématique zéro
sur cet axe synthétique. Les deux littéraux de tolérance recopiés sont retirés ;
anticipation et ralentissement gardent leurs défauts générés existants.

Le profil du driver, les crédits cumulatifs et les contrôles monde indépendants
restent en place : support, séparation balayée, vitesse, accélération, jerk et
repos terminal. Le forecast reste un candidat privé ; admission et autorité
d'exécution gardent leurs propriétaires existants. Deux contrôles concurrents
dans `leg` et `executeRetimed` sont supprimés au profit du contrat commun.
L'assemblage artificiellement décalé de la fixture mixte est retiré : le montage
initial et ses voisins sont maintenant testés par l'API publique Service.

Le premier candidat imposait aussi anticipation/ralentissement égaux à la
longueur scalaire. Il régressait sur le suivi continu ordinaire sur les deux OS.
Ce candidat et ses résultats sont conservés ; ces changements supplémentaires
ont été retirés, sans modifier l'oracle ou augmenter un plafond.

## Validation bornée

Les **neuf seuls CTests** suivants passent avant/après sur Windows et Linux :
`moving-formation`, `moving-formation-extent`, `engine-moving-formation`,
`moving-formation-api` et les cinq `lab-shared-scene-{0..4}`.
Sélection explicite temporaire par la politique conservée, via
`tools/test/development.py` ; mêmes arbres/outils configurés, un job par build.
Aucune campagne Java/Studio, Recast, CBS ou benchmark général.

Trente variantes nouvelles par OS couvrent cinq catégories : six petites
longueurs scalaires, six longueurs ordinaires à trois échelles, six épuisements
de quota, six refus de support précédés d'une jambe nulle et six corrections
monde d'un ULP. Les dernières varient les trois axes, le signe, la translation
et l'orientation. Endpoint et repos sont comparés exactement dans le test.
Le cas initial progresse désormais au repos en trois pas. Les refus de quota
gardent leur pas consommé ; le support bloque avant tout rollout.

**11 010 anciennes lignes Lab par OS sont exactement identiques** ; les autres
sorties historiques des quatre contrats de formation sont conservées après
retrait des trente nouvelles lignes. Les six formations réellement admises du
batch mixte gardent leurs douze membres ; aucun mode collectif public déduit.
Les logs prouvent la compilation réelle du noyau et du test final ; le header
mixte conserve exactement l'identité de sa compilation rouge effective.

Les cinq sources passent la revue stricte. La revue cognitive garde deux constats
hérités, sans suppression : `buildMovingFormation`53 et `supportedPlacement`32,
corps exactement inchangés face aux sources de référence. Les autres revues
cognitives passent. Ces deux dettes restent sous ARCH-001/LINT-002.

Le rollout scalaire garde O(S) appels de noyau et échantillons pour S pas ;
construction du contrôleur, copies des domaines/actions, callbacks, allocations
et certification aval restent des coûts distincts. Aucun gain CPU/RSS annoncé.
La campagne ne qualifie pas tous les extrêmes flottants, tous les corps ou les
contacts physiques des formations, ni les frontières collectives C++/C/Java/Studio.

![Mesures natives des cinq catégories](capture.png)

Chaque ligne décrit six variantes sur chacun des deux OS. « Pas observés »
compte les pas scalaires ; un refus de terrain n'en consomme aucun.

## Conservation et suite

`evidence.tar.xz` conserve sources, commandes/logs des phases rouge/candidat/finale,
références, sélection, revues, métriques et scripts. `archive.json` authentifie
chaque fichier logique ; `storage.json` décrit le retrait vérifié du seul scratch
possédé, sous le budget32 MiB. Builds et références actives sont conservés.

```powershell
python -X utf8 test/benchmarks/reports/formation-progress-contract-20261103/verify.py
```

Suite : qualifier les frontières publiques et les parcours composés manquants.
ARCH-001/KIN-001/PLAN-001 restent ouverts ; compteur global128/222 inchangé.
