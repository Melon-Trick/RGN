# PLAN-001 — cohérence spatiale des formations

Le certificat conserve la permutation spatiale de l'appel précédent. Il recalcule
**toutes les boîtes balayées**, vérifie leur ordre et ne trie à nouveau que si cet
ordre change. Les paires potentiellement en collision passent toujours le même
contrôle continu exact. Aucun verdict géométrique n'est mis en cache.
Le quota, l'annulation et la mémoire restent communs ; un tri interrompu invalide
sa permutation avant réutilisation. Aucun nouveau mode public ni changement ABI.

## Résultat physique

L'aller Ground à **32 agents** franchit maintenant la porte de 1,60 m et restaure
sa grille à quatre colonnes : **48,78 s simulées, 770 388 contrôles, 6 060 pas et
5,16 Mio retenus**. Le même cas épuisait le plafond de 1 000 000 contrôles sous
`3de6c352`. Les corps, la scène, les capacités, la résolution et le plafond sont
inchangés. Les réservations exécutées, les corps Jolt, les paires balayées et les
limites vitesse/accélération/jerk sont vérifiés indépendamment.

Les trois trajectoires à 24 agents déjà réussies restent identiques octet pour
octet. Leur coût descend de 434 475 à 322 256 contrôles (Ground aller), de 545 403
à 404 327 (Ground retour), et de 623 512 à 463 803 (Volume retour).

La matrice complète reste **négative, 4/8** : refus terrain de Volume 24 aller,
Ground 32 retour et Volume 32 dans les deux sens. La géométrie des déformations
et les ralentissements restent ouverts ; ce correctif ne clôture pas PLAN-001.
Les [anciens échecs](../formation-footprints-20261001/README.md) sont conservés.

## Validation

- 33 contrats natifs, Java et cinq suites Studio passent. `formation-scale`
  inclut désormais le nouveau Ground 32 aller, aux extrémités dégagées, dans
  `--ground-large`. Les cas Ground 24 historiques sont conservés sans changement.
- 630 cas comparés à l'oracle indépendant, cette fois en réutilisant le même
  espace mémoire entre géométries, offsets et ordres différents. Croisements,
  tangences, budgets et reprise après interruption d'un tri sont vérifiés.
- Le nouveau contrat de budget échoue avec l'ancien certificat `3de6c352`.
- Huit mesures alternées et contrôles référence/référence : **64,10 → 52,86 ms**
  pour 2 000 certifications de 128 agents. Toutes les tailles 8/16/24/32/64/128
  passent la politique historique (10 % et 5 ms). Ce microbenchmark ne mesure
  pas la navigation complète et ne prouve pas une accélération de chaque scène.
- Clang-Tidy : trois unités propres. Aucun nouveau doublon substantiel ni erreur
  de parsing dans les fichiers modifiés ; 213 limites historiques de parsing
  restent déclarées par l'audit global, sans prétendre à zéro duplication.

[Contrats](contracts.json), [Studio](studio.json), [timing](timing.json),
[matrice négative](matrix.json), [résultats et empreintes](summary.json),
[logs, sources de comparaison, scène et traces](validation.zip).

```powershell
python tools/test/development.py --scope coordination
python tools/test/development.py --scope formation-scale
build/Windows/native-dev/tools/editor/beyond-the-stars.editor-moving-deformation-corpus-tests.exe test/fixtures/recast-v1.6.0/dungeon.obj build/formation-diagnostic --envelope-large
```

![Ground 32 aller : exécution native et mesures](32-ground-out.png)
