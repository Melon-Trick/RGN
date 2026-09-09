# Arrivée ordonnée sur une boucle Ground

![Courbe et progression native](motion-loop.png)

Le test permanent `ground-trajectory` construit une courbe Ground certifiée dont
le départ et l'arrivée coïncident. Avant correction, la première observation
renvoyait déjà `reachedPathEnd`, avec zéro distance restante. La régression rouge
est conservée dans `build/motion-loop-before.log` ; elle couvre aussi une arrivée
à 0,1 m du départ.

Le contrôle corrigé exige aussi la consommation ordonnée de l'arc. La matrice
exerce 32 variantes (deux endpoints, deux translations XYZ, deux miroirs, deux
sens, deux installations : MotionPlan ou trajectoire directe), avec dix appels
immobiles et 500 observations successives par variante, puis réinstallation.
Le test `provider-link-motion` vérifie séparément qu'une action Ground ne démarre
pas au premier passage sur son futur point de décollage.

La capture présente une variante fermée : points source, polygone de corridor,
500 échantillons de la courbe, distances réellement renvoyées par le contrôleur,
états d'arrivée et chronomètres. La progression attendue est l'abscisse de
l'observation sur la courbe ; la progression mesurée vaut longueur moins distance
restante. Les observations sont fournies au contrôleur dans l'ordre : ce test ne
simule ni la dynamique d'un corps ni les entrées Minecraft. Les croisements
internes et les sauts de projection restent un périmètre distinct à auditer.

« Construction » mesure le build du MotionPlan de cette variante. Médiane/p95
portent sur les 500 appels `MovementController::update` avec un pas fourni de
0,05 s. L'échantillonnage de la courbe, les assertions et l'export sont hors
chronométrage. Ces mesures Debug ne constituent pas une cible de performance
ni une mesure avant/après du gain CPU.

La commande `cmake --build build/native-dev --target beyond-the-stars.visual-evidence`
et le CTest visuel génèrent cette planche avec celles des obstacles lorsque
`BEYONDTHESTARS_NATIVE_VISUAL_EVIDENCE=ON`. Le lot n'est publié qu'après succès de
toutes les assertions et des deux renderers. Les métadonnées d'environnement
sont partagées avec les captures. Voir [activation et dépendances](../../engine-obstacles/evidence/README.md).

Pour rerendre cette archive sans changer les chronomètres :

```sh
build/visual-venv/bin/python tools/visualization/render_motion_loop_evidence.py \
  test/fixtures/motion-loop/evidence build/motion-loop.png
```

Validation : 77/77 tests natifs hors corpus, suite Java ABI, 31 intégrations
Minecraft. Valgrind ne signale aucune erreur ni fuite sur `ground-trajectory`
(279 623 allocations/libérations) et `provider-link-motion` (6 827).
La cible de rendu et les contrôles d'échec de publication sont rejoués ; la planche
est relue après correction des espacements. Logs : `build/motion-loop-*`.
