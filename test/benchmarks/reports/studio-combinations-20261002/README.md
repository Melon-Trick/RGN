# Combinaisons Studio — 2 octobre 2026

**32/32 scènes, 128/128 arrivées**, sous Windows ARM64 Release.
Le runner headless est celui de Studio ; les scènes JSON archivées se réimportent
dans l'éditeur. Aucun simulateur de remplacement.

- Ground et Volume ; trois agents homogènes ou cinq aux rayons, vitesses,
  accélérations, freinages et jerks différents.
- LPA* avec champ, D* Lite avec route, Bellman–Ford avec champ CPU puis Vulkan.
- Aller et retour, rotation de 90°, translation, inversion de l'ordre des acteurs.
- Affectation de formation, horaires CBS exécutés et collecte de trafic active.
- Oracle indépendant des corps balayés, contrôles de terrain, limites physiques,
  arrivées dans les places affectées, réglages incrémentaux réellement consommés
  et observations de trafic vérifiés. Les budgets CBS historiques sont conservés.

Le garde CPU contient 24 cas et celui Vulkan huit. La campagne `compute-gpu`
passe **9/9** contrôles, y compris matériel Vulkan, corpus Recast modifiés et
anciennes exécutions Studio ; un backend absent n'est pas remplacé par le CPU.
Le transformateur partagé conserve les places locales et transforme les repères
du guide ; son aller-retour géométrique est vérifié par le garde Python.

```powershell
python tools/test/development.py --scope coordination-variants --build build/Windows/native-dev
python tools/test/development.py --scope compute-gpu --build build/Windows/native-dev
```

![Ground, champ LPA* et horaires](ground-3-lpa-field-True.png)
![Volume, champ Vulkan et horaires](volume-3-vulkan-field-True.png)

Ces scènes libres étendent la couverture des combinaisons ; elles ne remplacent
pas les passages contraints, les formations mobiles ou la preuve de faisabilité
des catalogues 12/24. Neuf cas locaux Ground et les autres limites PLAN-001
restent ouverts. Aucun gain de performance GPU global n'est déduit de ces succès.
