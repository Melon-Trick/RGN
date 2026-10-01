# PLAN-001 — réorganisation entre positions traduites

Le retour Ground à 32 agents échouait à la sortie de la porte : la déformation
était préparée dans le repère mobile, sans exploiter le déplacement longitudinal
réel entre les deux dispositions. Les détours obtenus rencontraient les murs.

Après refus des candidats historiques, le même catalogue est essayé avec les
deux extrémités exprimées dans le premier repère. Une compensation C2 retire la
translation déjà incluse dans ces extrémités, puis réintroduit le mouvement
continu du centre. Le helper `mapDeformation` est commun au préfiltre et au
mouvement exécuté. Aucune stratégie, aucun oracle ni planificateur n'est copié.
Les extrémités hors support refusent immédiatement cette seconde recherche.

Les mêmes certificats vérifient les paires, le terrain, les limites physiques,
les budgets et les réservations avant publication. Il s'agit d'un changement
interne à l'exécution continue : configuration et ABI C++/C/Java inchangées.

## Résultats

- **Ground 32 retour réussit**, contre refus terrain sous `0e0eb34e` avec le même
  runner : 49,57 s simulées, **660 952 contrôles**, 4 655 pas, 5,19 Mio retenus.
  Plafond inchangé de 1 000 000 contrôles. La grille à quatre colonnes est rétablie.
- Les quatre traces déjà réussies (Ground 24 aller/retour, Ground 32 aller et
  Volume 24 retour) restent identiques octet pour octet.
- **33 contrats natifs, Java et cinq suites Studio passent**. Le profil
  `formation-scale` inclut Ground 24/32 dans les deux sens.
- Les raccords et extrémités sont vérifiés sur trois échelles et trois orientations,
  avec 100 échantillons par combinaison. Le corpus vérifie aussi les corps Jolt,
  les paires balayées indépendantes et les réservations réellement exécutées.
- Huit mesures alternées des contrats physiques historiques, avec contrôles
  référence/référence : médianes **130,26 / 129,68 ms** ; politique historique
  passée. Aucune accélération générale n'est revendiquée.
- Six unités Clang-Tidy passent. Aucun nouveau doublon substantiel détecté ; le
  copy-and-swap et la limite de parsing du constructeur DeformationSpan existaient
  déjà. L'audit global conserve ses 213 fichiers avec limites de parsing.

La matrice reste **négative, 5/8** : Volume 24 aller et Volume 32 dans les deux sens
restent refusés. Les deux allers produisent notamment des cibles anticipées hors
du terrain ; le retour 32 nécessite une autre réorganisation pour traverser la
porte. Ce refus borné ne prouve pas l'absence de toute trajectoire collective.
La fluidité des réorganisations reste également à améliorer. Aucun lot clos.

Les essais par rangées et par voies latérales, non concluants, sont retirés du
code livré ; leurs logs sont conservés. Le repère fixe sans compensation trouvait
une géométrie mais épuisait le quota de recalage physique : ce contre-test est
également conservé. Aucun essai négatif n'est transformé en résultat vert.

[Contrats](contracts.json), [Studio](studio.json), [référence en échec](reference.json),
[matrice négative](matrix.json), [timing](timing.json), [résultats et empreintes](summary.json),
[logs, scène, traces et contre-tests](validation.zip).

```powershell
python tools/test/development.py --scope coordination
python tools/test/development.py --scope formation-scale
build/Windows/native-dev/tools/editor/beyond-the-stars.editor-moving-deformation-corpus-tests.exe test/fixtures/recast-v1.6.0/dungeon.obj build/formation-diagnostic --envelope-large
```

![Ground 32, mêmes corps et identités dans les deux sens](32-ground.png)
