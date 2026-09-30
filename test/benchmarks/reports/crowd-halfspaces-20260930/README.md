# PLAN-001 — contradiction exacte des contraintes de foule

30 septembre 2026, Windows ARM64 Release, solveur livré `93095ec4`.
Le scénario Ground à 128 agents reste refusé après **151 pas / 2,5167 s**.
Le correctif du participant immobile ne change pas ce groupe entièrement mobile.

## Cause démontrée

Pour l'agent interne 15 (identité publique 16), trois contraintes du noyau sont
déjà incompatibles avec toute vitesse de norme ≤ 3 m/s. Les lignes 3, 20 et 22
de `native-planes.txt` sont respectivement un plan instantané et deux plans de
continuation. La somme pondérée non négative de leurs seconds membres vaut
**0,000023092480340237036**, alors que le membre gauche ne peut dépasser
**2,348923849525529 × 10⁻¹⁶** dans la boîte de vitesse [-3,3]³.

`verify_witness.py` recalcule cette contradiction avec les fractions exactes des
valeurs binaires natives, sans bibliothèque externe ni tolérance numérique.
Le témoin a été trouvé avec SciPy/HiGHS ; sa vérification n'en dépend pas.
Augmenter le budget de projection ne rendrait pas ces trois contraintes compatibles.
Cela ne démontre pas l'impossibilité géométrique du scénario : la répartition
locale des corrections et leur continuation doivent être reprises collectivement.

```sh
python test/benchmarks/reports/crowd-halfspaces-20260930/verify_witness.py
```

Les contraintes sont extraites avec les mêmes produits élargis et la même fraction
temporelle que `reachableVelocity`. L'instrumentation temporaire et le rapport de
capture sont conservés dans `diagnostics.zip` ; l'instrumentation a été retirée.
Le rapport natif confirme le même refus après capture et restauration.

## Essais refusés, non livrés

- Les projections collectives explorées repoussent certains refus, jusqu'à 291
  ou 292 pas, sans réussir le parcours complet. Leurs rapports, captures et
  prototypes sont dans `collective-prototypes.zip` ; ce ne sont pas des validations.
- La suppression des seuls plans instantanés refuse à 145 pas et casse le contrat
  historique de tangence ORCA. Le basculement vers les seuls plans instantanés
  quand l'état courant les viole refuse à 55 pas. Aucun de ces changements n'est livré.
- ORCA configuré à la place du freinage réciproque refuse à sept pas : changer
  le mode de la scène n'est pas un correctif. La scène de référence reste intacte.

Prochaine correction : admission collective avec une continuation physique
réalisable et récupération certifiée, puis destination occupée et progrès du
groupe. Conserver les limites corporelles, cinématiques, mémoire et travail.
Le lot congestion/réservations reste ouvert.

## Régression immobile renforcée

Le contrat `physical-avoidance` vérifie désormais huit variantes : deux modes,
deux ordres d'insertion, mouvement planaire en X et volumique en Z. Sur 240 pas,
ORCA passe le corps immobile (progrès 10,7016 m, séparation minimale balayée
0,600302 m) ; le freinage réciproque reste devant (progrès 1,28578 m,
séparation 1,71422 m). Le diamètre cumulé vaut 0,6 m. Les limites strictes de
vitesse, accélération, jerk et l'immobilité sont contrôlées à chaque pas.
Les anciens croisements et la tangence passent aussi, ainsi que clang-tidy.
Ces assertions renforcent le [correctif précédent](../stationary-responsibility-20260930/README.md)
sans autre changement de production ni nouvelle campagne générale inchangée.
