# Contraintes CBS répétées — 22 septembre 2026

Correctif `3167e78d`, base `4e9d42ff`, Windows ARM64 Release, LLVM MinGW 22. Les sources et fixtures
candidates sont identifiées dans `evidence.zip`. Le contrat public et l'ABI 1.74
restent inchangés.

## Défaut et correctif

CBS pouvait retrouver le même ensemble d'interdictions dans un ordre différent,
recalculer les chemins correspondants et consommer à nouveau le plafond des
nœuds de recherche. Les contraintes sont maintenant ordonnées puis indexées
avant l'admission d'une branche. Un ensemble déjà rencontré n'est pas réexploré,
y compris lorsque sa recherche a été épuisée.

L'identité utilise agent, source, portail et tick. La capture, les vitesses et
les géométries sont fixes pendant le job ; l'ordre d'insertion ne change donc
pas le sous-problème. Les quotas et la vérification continue des collisions
restent inchangés. L'index disparaît avec le job et reste borné par le plafond
des nœuds CBS ; il ajoute de la rétention de contraintes, sans constituer un
budget exact de mémoire physique.

## Régression avant/après

| Corpus Recast | Solutions avant | Solutions après | Plafond après | Sans solution dans l'horizon |
| --- | ---: | ---: | ---: | ---: |
| dungeon | 13 | 15 | 5 | 0 |
| undulating | 12 | 15 | 3 | 2 |
| Total | 25 | 30 | 8 | 2 |

Les cinq nouvelles obligations sont `dungeon` avant édition, cas 2 et 7, puis
`undulating` avant édition, cas 1, 9 et 11. Elles échouent sur le solveur précédent
et passent avec le correctif, sans augmenter le plafond de 512 nœuds CBS.
Les 25 solutions antérieures restent obligatoires. Les graphes édités et les deux
directions sont rejoués ; chaque horaire réussi est accepté par les réservations
continues et ses portails sont contrôlés contre la génération publiée.

Les huit plafonds ne prouvent pas l'impossibilité. Deux `noPath` concernent le
modèle et l'horizon de 32 ticks. Les compteurs de chaque cas sont conservés dans
`comparison.json`. Certains cas refusés explorent davantage d'états utiles après
déduplication : le lot ne revendique pas une accélération de tous les cas.

## Validation

- 63 comparaisons contre une recherche indépendante en espace joint : même
  somme des arrivées finales. Corps/vitesses/échelles, quotas, annulation et
  publication vide en échec restent testés.
- **171/171** contrats fonctionnels du profil complet ; **4/4** contrats CBS du
  profil minimal, dont les deux corpus externes.
- Suite Java complète, incluant CBS, formations et réservations : passage.
- Deux unités clang-tidy : aucun diagnostic appartenant au projet.
- Audit AST des deux fichiers contre les sources possédées : aucun groupe
  substantiel exact ni erreur de parsing ; les deux ressemblances normalisées
  concernent les comparateurs de clés et constructeurs déjà revus au lot CBS.
- Framework `native-common` accepté : **144 tests référence, 171 candidat et
  21 benchmarks comparés**, huit tours alternés avec contrôles de référence,
  seuils inchangés. La référence conservée est `441c3faa` ; elle précède aussi
  les lots CBS et formations, donc ces mesures vérifient la pile accumulée,
  sans attribuer un gain de temps au seul correctif CBS. Le profil n'ajoute pas
  les processus Linux de streaming/catalogues du profil `native-all`.

Les refus congestion et les adaptateurs Engine/Studio ne sont pas clôturés par
ce correctif. Les allocations de l'index sont bornées en cardinalité, sans mesure
de gain mémoire. Aucun nouveau test Linux n'est annoncé.

## Rejeu

```powershell
ctest --test-dir build/Windows/native-dev -R 'beyond-the-stars\.mapf' -V
python tools/test/run_native_regression.py `
  --policy tools/test/regression/profiles/native-common.json `
  --reference-build build/Windows/congestion-reference `
  --candidate-build build/Windows/native-dev --output build/cbs-regression --jobs 2
python tools/visualization/render_mapf.py build/Windows/native-dev/mapf-undulating.csv `
  build/cbs-undulating-1.png --phase 0 --case 1
```

L'image représente le cas natif 1 d'`undulating`, auparavant refusé. Un agent
contourne pendant que l'autre rejoint sa cible ; les paliers incluent les attentes
et le maintien au but. Les axes utilisent les mêmes unités et proportions.

![Cas Recast désormais coordonné](undulating-case-1.png)
