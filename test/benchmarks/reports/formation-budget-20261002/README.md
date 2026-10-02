# PLAN-001 — Certifier la géométrie après un timing physiquement viable

Base `3442e76d`, Windows ARM64 Release. Le retour Volume à 28 agents, auparavant
refusé, arrive sous le budget original : **980 494 / 1 000 000 contrôles**,
12 754 pas de préparation, 104,65 secondes simulées. La grille finale et le
repos de chaque membre sont vérifiés. Les variantes 20/28 passent de **7/8 à 8/8**.

## Cause et correction commune

L'instrumentation du cas refusé situait les essais de timing aux compteurs
191 588, 452 638 puis 825 923. Chaque préfixe était déjà certifié contre le
terrain et les autres corps avant qu'une limite cinématique plus tardive ne
rejette le timing. Ces certificats étaient ensuite recalculés lors du nouvel essai.

`Work::append` orchestre maintenant deux responsabilités :

1. Calculer tous les états, vérifier vitesse/accélération/jerk et repos terminal.
   Un refus retire tous les points provisoires. Ce parcours est borné par le
   budget de pas du rollout ; chaque échantillon ajoute un contrôle coopératif.
2. Certifier chaque segment accepté contre son terrain et chaque paire balayée,
   dans `moving_execution_certification.cpp`. Les quotas des requêtes terrain,
   des boîtes et des paires restent inchangés, ainsi que les contrôles de révision.

La publication et les réservations restent postérieures à ces deux étapes.
Aucun certificat terrain/collision n'est mémorisé, aucun nombre d'agents ni
domaine n'est codé en exception. Aucun budget, délai ou limite physique augmenté.
Le noyau partagé est utilisé par C++, C, Java et Studio ; aucune option publique
ni ABI nouvelle n'est nécessaire.

## Validation

| Vérification | Résultat |
| --- | --- |
| Contre-test avec l'ancien `Work::append` | Refus `budgetExceeded` reproduit ; nouvelle version réussie |
| Nouveau contrat ciblé, groupes 2/12/28 | Refus dynamique tardif sans requête terrain inutile, rollback puis retry validé |
| Contrôles négatifs | Collision, terrain interdit, révision périmée, annulation et vitesse terminale non nulle refusés |
| Coordination | 34 contrats natifs, puis suite Java FFM/contrats/Spotless/Javadoc réussis |
| Corpus Dungeon édité, 8/16/20/24/28/32, deux domaines et deux sens | 25 parcours réussis, ancienne capture grossière incluse |
| Trajectoires précédemment réussies | 24 traces CSV exactement identiques |
| Groupes compatibles et tiers réservés | Suites Studio réussies |
| Clang-tidy | Unité de production et nouveau contrat sans diagnostic |
| Audit de duplication | Aucun nouveau groupe substantiel ni nouveau fichier en erreur de parsing |

Le contre-test compile le nouveau contrat avec le corps inline précédent de
`Work`, en utilisant les primitives compilées inchangées. La reproduction
native complète précédente reste dans
[le rapport de généralité](../generality-20261002/README.md).

Le premier `formation-scale` a réussi cinq suites sur six ; les quatre grands
replays Volume ont dépassé les 240 s sous concurrence. Ces mêmes quatre cas ont
ensuite réussi seuls en **176,88 s**, sous la même échéance. CTest enregistre
désormais `RUN_SERIAL` pour cette suite ; `catalog-check.json` vérifie que la
sélection et les 240 s restent identiques. Le timeout initial est conservé.
Les huit variantes 20/28 rejoignent le profil via
`editor-moving-deformation-diverse`.

Ces replays contrôlent les états réellement exécutés par le runner, les corps,
la séparation continue et la restauration. `physics=not_simulated` reste explicite :
ils ne certifient pas un moteur physique hôte externe arbitraire.

## Coût et limites

Le comparatif utilise le framework de régression, huit répétitions alternées
par rôle après échauffement, même microbenchmark historique et même compilateur :

| Médiane | Millisecondes |
| --- | ---: |
| Référence | 127,57 |
| Correctif | 137,88 |
| Contrôle de référence | 129,22 |
| Maximum admis par la politique inchangée | 140,33 |

Le garde passe, avec un surcoût mesuré d'environ **8 %**, pas un gain de vitesse.
La marge du cas 28 sous le quota reste limitée. Les arrêts et les 104,65 s simulées
ne constituent pas une navigation parfaitement fluide. Les capacités mixtes,
les grands groupes CBS physiques et les neuf blocages de foule Ground restent
ouverts ; les quatre lots PLAN-001 ne sont pas clos.

## Reproduction et preuves

```powershell
python tools/test/development.py --scope coordination --jobs 4
python tools/test/development.py --scope formation-scale --jobs 2
```

`summary.json` donne les 25 résultats et les hashes des 24 traces identiques.
`validation.zip` conserve les journaux, commandes, refus de prototypes, contrat
antérieur, comparaison de performance et scène/rapport/trace du retour corrigé.
`manifest.json` donne les SHA-256. Une sonde explicitement diagnostique à quota
plus élevé est conservée pour expliquer les coûts d'un prototype ; elle ne fait
pas partie des réussites de qualification, toutes exécutées avec le quota initial.
Les anciennes traces inchangées restent dans leurs archives précédentes.

![Volume 28 : exécution et métriques mesurées](28-volume.png)
