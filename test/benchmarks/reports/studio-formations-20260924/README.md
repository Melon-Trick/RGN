# PLAN-001 — formations Studio et endpoints exécutables

Windows ARM64, Release, LLVM MinGW 20260826. Base du lot : `4bbbe252`.
Référence des benchmarks : `50c48d7f`, conservée dans `build/Windows/traffic-reference`.
Les sources exactes sont identifiées dans `source-sha256.json`. Aucun seuil relâché.

## Livraison

- Formations Studio au sol/en vol : six dispositions, coûts fins par agent,
  admission des réservations, reprise depuis les observations, persistance,
  contrôles Chronologie et rapports. GUI et headless partagent le runner.
- Génération des places partagée C++/C/Java, ABI 1.90, quotas et résultats immuables Java.
- Arrêt exact des résidus flottants sous limites de décélération et jerk.
- Interpolation Ground conservant les extrémités des portails sans trou numérique.
- Endpoints Volume exacts reliés par des segments certifiés ; les bornes pessimistes
  de clairance peuvent être vérifiées continûment, sans ignorer le rayon du corps.

## Validation

| Contrôle | Résultat |
| --- | --- |
| Suite complète | 216/216, 307,54 s |
| Profil minimal | 139/139, 122,91 s |
| Studio formations | 48/48 scènes, quatre arrivées par scène ; six formes × deux domaines × deux directions × terrain initial/édité |
| Reprise Studio | Groupe déjà mobile, nouvelle disposition, refus atomique sur quota, agents immobiles/désactivés |
| Corpus Recast Dungeon | 26 formations arrivées/32 scénarios ; les six autres refusent également le trajet individuel dans cette version |
| Régressions avant correctifs | 3/3 échouent sur la base : arrêt résiduel, support Ground, endpoints Volume |
| Java | FFM, layouts ABI, tests SDK, Gradle build/publication validés |
| Parité API | 462 entrées C, 44 familles de configuration ; tests du contrôleur de parité validés |
| Analyse C++ | 26 unités clang-tidy validées ; aucune inspection GUI CLion revendiquée |
| IDE/Git | Une seule racine VCS, diff sans erreur d'espacement |

Les six refus Recast ne sont pas comptés comme des arrivées : deux échecs de support
physique (`recast-2`, sens inverse, initial/édité) et quatre corridors n'atteignant
pas la destination (`recast-4`, deux sens, initial/édité). La règle historique du
corpus n'a pas été abaissée. Les refus négatifs de place bloquée sont conservés.

## Performance et revue géométrique

La première campagne a détecté une régression réelle du benchmark cinématique :
1 954,66 → 4 421,33 ms de médiane. Elle reste dans `benchmarks/` de l'archive.
Le rejet immédiat des points effectivement en collision évite de répéter une preuve
continue complète. Après correction, les huit paires et contrôles passent :
1 954,19 → 1 968,53 ms, mêmes chemins, nœuds et coûts.

La campagne finale passe **20 comparaisons strictes**. Le refus strict du pipeline
est conservé, puis deux changements déterministes sont revus explicitement :

- longueur lissée : **74,31 → 73,50 m**, grâce aux segments continûment certifiés ;
- nœuds de réparation courte : **123 → 111** (la base du lot précédent en explorait 115).

Le benchmark vérifie désormais les segments des sept routes concernées avec
`VolumeTrajectoryConstraint`, y compris après édition et pour le corps de rayon 0,75 m.
Les autres métriques restent identiques. La comparaison contrôlée du pipeline passe :
439,12 → 438,99 ms. Cette revue ne transforme pas le refus strict en égalité de routes.

## Duplication et limites d'audit

jscpd refuse toujours son seuil zéro sur **quatre blocs d'import Java** (0,05 %),
sans nouveau clone substantiel de production détecté. L'analyse AST signale
**160 fichiers avec erreurs de parsing**, dont le nouveau macro-sérialiseur
`formation_json.h` ; ce n'est pas une preuve de zéro duplication globale.
Les journaux et groupes de candidats sont dans l'archive. Le compilateur et
clang-tidy valident les consommateurs du macro-sérialiseur.

## Reproduction et images

Les entrées CTest `beyond-the-stars.editor-formations` et
`beyond-the-stars.editor-formation-corpus` sauvegardent scènes et rapports.
`tools/visualization/render_studio_formations.py` produit `formations.png` à partir
des rapports 7 et 31 ; les temps imprimés sont ceux des exécutions concernées,
ils ne constituent pas une comparaison de performance isolée.
Les deux captures PNG proviennent de l'exécutable graphique, après 200 pas, et ont
été inspectées. L'inspection du vol est volontairement bornée à 2 048 primitives.

```powershell
ctest --test-dir build/Windows/native-dev -R 'editor-formations|editor-formation-corpus' --output-on-failure
build/Windows/native-dev/tools/editor/beyond-the-stars.editor.exe build/Windows/native-dev/tools/editor/formation-tests/7-scene.json --steps 200 --view navigation --capture capture.ppm
```

`evidence.tar.xz` conserve les rapports natifs, scènes, échecs initiaux, suites,
benchmarks bruts, scripts de validation et analyses. Les captures montrent une
exécution en cours ; `formations.png` montre les trajectoires achevées.

PLAN-001 reste ouvert : alternatives d'affectation, maintien de forme en mouvement,
largeur mesurée automatiquement, actions/modèles réservés, arbitrage collectif,
adaptateurs incrémentaux/flow fields, CBS physique et GPU. Cette livraison ne
prétend pas terminer ces intégrations ni valider Linux/macOS.
