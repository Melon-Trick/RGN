# STREAM-001 — Audit des six extras et du support discret

14 septembre 2026, Release, WSL Ubuntu ARM64. Le code de navigation et les
benchmarks ne changent pas. Ce lot ajoute un audit natif rejouable et ses tests ;
il **ne clôt pas STREAM-001** et ne valide pas une nouvelle campagne de performance.

## Résultats

- **88/88 tests fonctionnels** passent, dont la nouvelle régression du contrôleur
  de support, les anciens contrats, le corpus CTest et la génération visuelle.
- Le rejeu externe conserve **1 536 comparaisons**, sans trajet perdu, origine
  non couverte, résultat mal formé ni erreur de requête ; **6 extras et 49 écarts
  de nombre d'actions** restent présents.
- L'audit strict examine **280 973 points**, origines, arrivées et points
  intermédiaires compris. Il **refuse 1 330 points** dans `undulating` :
  walk 280/297, links 370/383, avant/après édition. Les quatre configurations
  `dungeon` et `nav_test` passent cet audit. Le rapport conserve `passed: false`
  et le processus de rejeu retourne **1**.
- La mutation qui réduit le contrôleur à l'origine fait échouer la nouvelle
  régression : arrivées/intermédiaires déplacés, valeurs non finies et plages de
  corridor incohérentes sont détectés. Pentes, translation et deux sens sont couverts.

Les [résultats structurés](validation.json), [rapport strict](audit.json.gz),
[JUnit](junit.xml.gz), [sortie CTest](ctest.log) et
[mutation refusée](origin-only-mutation.log) conservent les preuves.
Les refus du premier build de la fixture et de clang-tidy sont également retenus.
Après ajout de l'en-tête `<iomanip>` demandé par clang-tidy, le binaire corpus
reste **strictement identique** au binaire testé ; les empreintes finales des
sources figurent dans `validation.json`. Les deux unités passent clang-tidy.
L'ancien `audit-20260911/capture_witness.py` fonctionne toujours sans modification.

## Les six extras

Ils se répartissent en trois paires `dungeon`, walk, seed 42, dans les deux sens :

| Phase / paire | Observation native |
| --- | --- |
| Initiale / 49 | Arrivée XY demandée conservée ; projection verticale de l'autre endpoint d'environ 4,4 cm |
| Initiale / 61 | Positions demandées conservées |
| Éditée / 57 | Les deux méthodes projettent la demande sur des bords opposés de la coupure |

Les **1 488 points** de ces six routes sont couverts par les triangles détaillés
de leurs plages de corridor. Cela ne certifie ni leurs cordes entre échantillons,
ni le dégagement d'un corps, ni l'exécution physique. Les quatre extras initiaux
restent des différences de connectivité à expliquer.

Pour la paire éditée 57, la demande `(3.18478441, -32.9412727, 10.1972942)`
est projetée par le monolithique vers `(4.38478422, -34.8412743, 10.1972942)`
à **2,25 m**, et par le streaming vers `(2.20000029, -30.1000004, 10.1972942)`
à **3,01 m**. Le monolithique refuse le corridor ; le streaming atteint sa
projection. Les deux distances diffèrent d'environ 0,76 m, moins que la somme
des incertitudes de deux rasterisations à cellule de 0,3 m / hauteur de 0,2 m
(environ 0,94 m). Cette observation ne suffit pas à déclarer ce choix correct :
examiner les candidats réellement admissibles et la politique de projection
près d'une coupure avant de modifier le planner.

![Projection après édition](edited.png)

Les six captures natives sont conservées en `.json.gz`, ainsi que
[la vue de la paire initiale 49](initial.png). Les coordonnées demandées sont
exportées avec les endpoints réels. Les chronomètres affichés sont les mesures
internes de ce rejeu WSL ; la divergence d'horloge REG-002 reste ouverte.

## Ce que l'audit strict révèle, et ses limites

L'interpolation indépendante reprend les tolérances historiques de l'origine :
`1e-5` sur les coordonnées barycentriques et `1e-3` m en hauteur. Elle exige
un triangle dans une plage couvrant l'indice du point. Aucun seuil historique
n'est changé. Le mode normal conserve ses assertions historiques ; le mode
`--audit-support` ajoute cette obligation et échoue tant qu'elle n'est pas satisfaite.

Deux catégories sont observées sur `undulating`, paire 0 :

- Le point monolithique 18, vers `(5002.34619, 5010.83154, -1.49477994)`,
  dépasse légèrement une arête détaillée. L'écart horizontal est de l'ordre
  de quelques dixièmes de millimètre à des coordonnées d'environ 5 000 m.
  Distinguer arrondi de représentation et erreur de projection ; ne pas élargir
  arbitrairement la tolérance ni affirmer une collision sur cette seule base.
- Les points streaming 21/22 sont couverts respectivement par les triangles
  des plages `0..20` et `23..40`, mais sont hors de ces plages. Le point 261
  est couvert par la plage `196..260`. Les connecteurs n'ont actuellement pas
  de couverture implicite : ce résultat ne prouve pas à lui seul une mauvaise
  composition. Définir le contrat de support des points de jonction et auditer
  les consommateurs avant de changer l'attribution des plages.

Le [diagnostic des plages](support-ranges.log) et son
[probe C++ exact](support-probe.cpp.gz) sont conservés. Les captures finales
`undulating-{walk,links}-phase{0,1}-query0.json.gz` permettent l'inspection
géométrique ; [vue du relief](undulating.png).

## Rejeu

Depuis la racine du dépôt sous WSL, après configuration Release :

```sh
cmake --build build/Linux/native-performance -j 2
ctest --test-dir build/Linux/native-performance -E benchmark --output-on-failure
python3 test/fixtures/recast-v1.6.0/support-audit-20260914/replay.py \
  --output /tmp/ground-support-audit
```

Le dernier appel retourne actuellement **1**. Le dossier doit être vide ; le
script n'efface aucune preuve antérieure. Les six commandes, SHA des fixtures,
empreintes de source et du binaire, compteurs et statuts sont dans `audit.json`.
Copier le dossier terminé vers le workspace dans le même appel WSL.

Commande native individuelle :

```sh
build/Linux/native-performance/native/tests/beyond-the-stars.ground-corpus \
  test/fixtures/recast-v1.6.0/undulating.obj 64 walk 42 \
  /tmp/undulating --audit-support
build/visual-venv/bin/python tools/visualization/render_ground_evidence.py \
  /tmp/undulating-phase0-query0.json /tmp/undulating.png \
  --title 'Undulating · support des points' --context 'Release · WSL ARM64'
```

La génération capture les six extras dans les deux sens et le premier rejet de
support par phase, sans injecter de code dans le test. Les preuves utilisent
les routes et triangles natifs ; aucune trajectoire physique n'est inventée.
