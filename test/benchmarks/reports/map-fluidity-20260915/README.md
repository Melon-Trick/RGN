# Navigation et fluidité — 15 septembre 2026

Les **24 cartes d'origine arrivent**, avec la politique de fluidité activée,
sur Windows ARM64 et Linux ARM64. Les **24 variantes** de six régressions passent
aussi : deux sens de parcours, avant/après ajout d'un obstacle. Les scènes du
catalogue et leurs SHA-256 sont inchangés. Le runner est celui de l'éditeur,
exécuté sans fenêtre ; aucune nouvelle comparaison avec le rendu GUI n'est revendiquée.

| Scène initialement refusée | Arrivée Windows, secondes simulées |
| --- | ---: |
| Escaliers / terrasse | 13,10 |
| Rampe / passerelle | 12,78 |
| Patrouilles et avoidance | 39,23 |
| Essaim en vol | 19,22 |
| Spirale du réacteur, programme complet | 120,28 |

La ville passe de **43,18 à 25,68 s**, soit **40,5 % de temps en moins**.
Le plus long épisode sous 20 % de la vitesse maximale entre objectifs, sur les
trajets continus du catalogue, dure **0,30 s**. Ces temps décrivent le déplacement
simulé, pas la durée CPU du test.

## Corrections

- Le suivi contraint applique une seule fois les limites d'accélération/jerk.
  Une cible mobile de courbe ne provoque plus le freinage d'un waypoint discret.
  La courbure du knot final ne bloque plus l'approche ou le retour après dépassement.
- La réparation de courbes parcourt les subdivisions dans les deux sens et ne
  consomme pas une tentative pour un déplacement dû aux seuls arrondis. Chaque
  candidate conserve les mêmes contrôles géométriques et budgets.
- `ground_motion` intersecte le corridor Ground et le gabarit balayé contre le
  terrain source. La marche autorisée borne le relèvement ; les corrections
  latérales restent dans le corridor. Les rapports conservent la route initiale.
- Les programmes sans pause conservent leur mouvement entre étapes. Les casts
  Jolt utilisent une tolérance de convergence de 1 µm au lieu du défaut de 0,1 mm,
  afin de calculer correctement
  les normales de contact rasant. La tolérance de pénétration reste **1 mm**.

## Contrôles retenus

- 85/85 contrats natifs Windows, dont le corpus Recast et les anciens contrôles
  Ground/Volume. Les rejoueurs du port et du mur restent actifs.
- 24/24 cartes et 24/24 variantes sur chacun des deux hôtes ; rapports natifs
  avec géométrie, traces, métriques et verdicts. CTest intègre le catalogue complet.
- Régression du contrôleur : échec avec la bibliothèque `8f7ecbbb`, succès après
  correction. Contact rasant isolé : échec avec la précision Jolt par défaut,
  succès avec la précision corrigée ; une traversée franche reste refusée.
- Java ABI/FFM, ruff et clang-tidy sur les huit unités C++ modifiées.
- Audit de duplication : 894 candidats avec décisions conservées, couverture
  compilateur et détecteurs complémentaires. Ce n'est pas une garantie de
  « zéro duplication sémantique » dans toute la codebase.
- Campagne historique complète **acceptée** contre `8f7ecbbb` : 89/89 contrats
  par version sous Linux (85 natifs et quatre contrôles du framework), 21 benchmarks,
  streaming et catalogues d'avoidance. Verdict, métriques et échantillons dans
  `summary.json` et l'archive. Aucun seuil historique n'est modifié. Ce passage
  ne clôt pas la dette d'horloge REG-002 ni les différences de routes du lot port
  précédent, qui utilisait une référence plus ancienne.

La politique [JSON](../../../../tools/editor/campaign/quality-policy.json) limite
les épisodes lents continus à 0,5 s et leur cumul à 0,5 s par étape. Les durées
des anciennes réussites proviennent du lot précédent + 1 % + 20 ms ; la ville
possède une borne renforcée de 30 s. Les cinq anciennes défaillances disposent
de budgets explicites pour leur parcours complet. Les essais intermédiaires
qui régressaient sont conservés et leurs correctifs ne sont pas retenus.

Les vitesses d'actions et leurs atterrissages ne sont pas évalués comme une
vitesse de croisière ; leur durée totale est contrôlée. Une arrivée trop lente
renvoie un échec de campagne, vérifié avec un rejeu natif et une politique de 1 s.

## Rejouer

```sh
cmake --preset editor-headless
cmake --build build/Linux/editor-headless --parallel 4
ctest --test-dir build/Linux/editor-headless/tools/editor -R 'editor-(campaign|fluidity)' --output-on-failure
python3 tools/editor/headless.py --all
```

Pour un autre hôte, utiliser son répertoire de build et son compilateur. Les
rapports vivants WSL restent dans `/tmp`, puis sont copiés après exécution.

## Limites et preuves

Un ancien contrat éditeur reste refusé : le second saut projeté mesure environ
4,17 m pour une portée autorisée de 4 m. Les droits ne sont pas augmentés pour
le faire passer. Le contrat historique de corps mixtes passe dans ce lot.

Les rapports indiquent toujours `physics=not_simulated`. Les sweeps de corps,
les budgets de marche et les critères du catalogue ne prouvent ni une simulation
de contact/gravité complète, ni une trajectoire optimale dans tout monde.
EDIT-001 et KIN-001 restent partiels.

[Mesures de vitesse](images/fluidity.png) · [Catalogue 3D](images/catalog.png).
Les images proviennent des rapports natifs, avec échelles cohérentes et légendes
brèves. Les temps de construction affichés sont ceux de ces exécutions Release,
pas une comparaison isolée de performance.

`evidence.zip` contient les rapports Windows/Linux, variantes, échecs retenus,
contrats, audits et mesures historiques. `summary.json` conserve les empreintes
et le résultat de chaque contrôle. Les exécutables et builds de référence ne
sont pas recopiés dans Git.

Les mesures précèdent les commits : le framework indique donc `8f7ecbbb` pour
le HEAD des deux sources. La référence est propre ; le candidat contient les
correctifs du lot. `source.patch` et la révision publiée dans `summary.json`
identifient le code correspondant.
