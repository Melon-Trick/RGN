# Ground : observer les stagnations sans effacer les échecs

Qualification ciblée du16octobre2026, parent3fe96be0. Le profil historique reste
**29/36**. Les sept scènes refusées terminent avec leurs seize acteurs garés au
repos dans les régions originales si l'on poursuit l'observation :
**112terminaisons observées par plateforme**, Windows et Linux. Premier échec,
verdict failed et code1 conservés. Aucun quota de prévision n'est épuisé.
Ce sont des attentes finies ici, pas des impasses collectives prouvées.

## 1. Contrat d'observation

`rgn.editor-report scene.json observation.json 3600 --observe-stalls` sélectionne
une poursuite bornée explicite dans RunExecution. La classification pure appartient
à RunReport, lié sans scène ni Runner. Seules les alertes stalled l'autorisent ;
erreurs, autres refus et bodyFailed l'arrêtent, y compris un contact postérieur
au premier échec conservé. Le mode ordinaire garde sa terminaison initiale.

terminal_observed décrit le dernier état réellement garé, arrivé, vitesse et
accélération nulles. Il ne change ni arrival_s ni le verdict. body_failed expose
aussi les contacts postérieurs à une première alerte. Tests de classification,
préfixes identiques, limite de pas, terminaison ultérieure, pénétration initiale et
options invalides passent Windows/Linux. L'ancien CLI conservé refuse l'option
avec code2 ; le nouveau contrat passe.

## 2. Matrice historique et observation fidèle

36/36 replays ordinaires conservent leurs résultats sur chaque plateforme ;
**36/36 géométries Windows identiques** aux rapports précédents. Les petits
écarts Windows/Linux hérités restent décrits dans le lot précédent.
Les sept observations conservent leur préfixe ordinaire et son premier échec.
Source, seuil de stagnation1,25s, profils, corps, régions, réservations désactivées
et quotas sont inchangés. Seul le budget explicite d'observation est3600pas,
contre1800 pour le replay ordinaire.

| Scène | Arrêt ordinaire (pas) | Tous garés (pas) | Temps simulé (s) |
| --- | ---: | ---: | ---: |
| 16-original-identity-forward | 408 | 1265 | 21.083 |
| 16-original-identity-reverse | 463 | 1274 | 21.233 |
| 16-original-identity-shuffle-19 | 463 | 1274 | 21.233 |
| 16-original-quarter-turn-reverse | 821 | 938 | 15.633 |
| 16-slower-identity-forward | 583 | 1832 | 30.533 |
| 16-slower-identity-reverse | 583 | 1832 | 30.533 |
| 16-slower-identity-shuffle-19 | 583 | 1832 | 30.533 |

Les trois variantes lentes terminent à1832pas, au-delà des1800historiques.
Ces sept échecs ne sont pas reclassés en réussites de progression. Oracle indépendant :
paires sphériques balayées, régions originales, vitesse/accélération/jerk ;
contrôles Jolt corps/terrain à chaque frame. Ce n'est pas une physique hôte.

![Alertes et terminaisons](observations.png)

Triangle rouge : première alerte ; vert : tous garés au repos ; pointillé :
limite originale. Même échelle temporelle ; échecs conservés.

## 3. Modes déjà publics, seuils identiques

Sur ces sept scènes seulement, choisir explicitement le lissage2 (Hermite avec
recherche de coordonnées),3 (Catmull–Rom centripète) ou9 (spline naturelle)
produit **21/21 réussites Windows** au budget original1800pas et au seuil1,25s,
avec16courbes exécutables par scène. Seules les identités publiques du lissage
changent dans les scènes ; oracles, quotas et autres champs sont identiques.
Ce choix n'est imposé ni au mode1 ni au défaut.

Plusieurs plans Hermite simples historiques n'ont pas de courbe et suivent la
route discrète. L'association observée avec l'attente est une piste étayée ;
elle ne prouve pas une cause générale du fitter, ni une supériorité universelle.
La matrice complète de ces trois modes et son rejeu Linux restent à qualifier.

## 4. Profils CPU réels

Quatre captures perf cpu-clock:u,499Hz,DWARF65528 :0% de piles inconnues,
zéro échantillon perdu déclaré. Positions, premiers refus, arrivées et compteurs
identiques au même scénario sans profilage. Binaire et archive native identifiés
dans profiles/identity.json de l'archive.

| Capture | Pas | CPU échantillonné (ms) |
| --- | ---: | ---: |
| 16-original-identity-forward ordinary | 408 | 1174.35 |
| 16-original-identity-forward observed | 1265 | 2881.76 |
| 16-slower-identity-forward ordinary | 583 | 1725.45 |
| 16-slower-identity-forward observed | 1832 | 4649.30 |

Prévisions d'arrêt :environ64–69% inclusifs ; couverture de support Ground :
environ16–21%. Ces groupes se recouvrent et ne se somment pas. L'observation
exécute davantage de pas :**aucun gain CPU n'est revendiqué**. SVG interactifs et
piles brutes conservés ; prévisualisations inspectées.

![Quatre profils](flames-overview.png)

## 5. Architecture et anciens consommateurs

24/24contrats Studio ciblés passent, desktop compilé :rapports,codecs,frontières,
cadence différée,vues et Recast édité dans les deux sens. Contrôle final3/3 du
reporter/CLI après revue,contrat d'observation Linux passant. Trois unités
clang-tidy22 strict passent sans règle désactivée. Déclaration explicite du
Document pour conserver son include propriétaire. Complexité cognitive :main17,
classification7,exécution8/sélection3,fixture6. Aucun scan global revendiqué.

Aucun algorithme natif,ABI C/Java,réglage numérique,défaut,seuil qualité,timeout
existant ou fixture historique changé. Baseline164 conservé. Aucun nouveau
passage des21benchmarks ou de Java revendiqué ; leurs preuves restent datées.
IDE :dépôt principal seulement. Aucun paquet devenu vide ni entrée retirée.

## Reproduction et limites

tools/test/development.py --scope editor-codecs ou --scope editor-architecture
inclut ce contrat. Recettes,commandes,rapports,36entrées originales et profils
sont dans raw-evidence.zip. Les piles perf textuelles intégrales et pliées y sont
conservées ;les quatre enregistrements binaires perf.data restent dans build/,
sans suppression,identifiés par taille et SHA-256 dans profile-recordings.json
afin d'éviter leur duplication dans Git. source-manifest.json lie les sources normalisées LF
aux blobs Git ; archive-manifest.json vérifie chaque membre et l'archive.

Restent ouverts :progression Hermite historique à1,25s,qualification complète
des alternatives,grands refus Ground réservés,parité C/Java des topologies à huit,
corps mixtes/inclinés,physique hôte,matrices18/27 et flux lents non entièrement
rejoués ici. PLAN-001/ARCH-001 partiels ;huit grands optimums exacts Volume hors
clôture suivant le périmètre accepté.
