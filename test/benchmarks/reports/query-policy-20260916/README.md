# ARCH-001 — politiques de recherche spatiales communes

Validation Windows ARM64 Release du 16 septembre 2026. Référence `ab1d7572`,
implémentation native/C `35bca95d`, bindings Java `7d0d58ac`.
Le contrat et ses limites sont décrits dans [query_policies.md](../../../../docs/query_policies.md).

## Résultats

| Contrôle | Résultat |
| --- | --- |
| CTest complet, après le dernier correctif | **138/138** |
| CTest minimal | **78/78**, puis rejeu du contrat renforcé réussi |
| Java FFM complet et minimal | Réussite ; suite complète rejouée après le dernier correctif |
| ABI et builders C/Java | **142** fonctions, **26** groupes d'options ; layouts et opérations concordants |
| clang-tidy, unités modifiées | **17/17**, aucun diagnostic restant |
| Spotless et Javadoc stricte | Réussite |
| Comparatifs sur les binaires finaux | **20/21** concluants dans la campagne, dernier confirmé par mesure isolée |

CTest conserve le corpus externe Recast, les mondes modifiés et trajets inversés,
les campagnes de l'éditeur, les tests de fluidité et les variantes de lissage.
Les 24 rapports de cartes du dernier runner sont conservés avec les paramètres,
traces d'agents et verdicts. Les grosses géométries d'inspection sont retirées des
copies compactes, avec empreinte de l'original et liste explicite des champs omis.
Les rapports bruts slalom et vol en spirale sont aussi inclus.

Le nouveau contrat couvre Ground, Surface et Volume à trois échelles, dans les
deux sens : filtrage, coût nul, coût personnalisé, heuristique, erreurs hôtes,
annulation/délai, repères mobiles et durée de vie des callbacks en file.
Les cinq recherches Volume doivent contourner une zone interdite, y compris
après lissage. Java vérifie aussi Surface et le contournement du cache géré.
Les préfixes ABI async v1/v2 restent testés, avec leurs offsets historiques.

## Mesures et contrôle de stabilité

La politique de `tools/test/regression/profiles/native-common.json` est inchangée :
huit mesures alternées, contrôle référence/référence, seuil de 10 % et allowance
de 5 ms. Les binaires de référence ont été copiés et hachés avant compilation.

La campagne finale conserve **un verdict indécis**, sans le transformer en succès :
`ground-scenarios` mesure 33,460 ms pour la référence et 38,956 ms pour son propre
contrôle, au-delà de 38,460 ms autorisés. Le candidat est dans la limite à
37,349 ms. Le rejeu isolé, mêmes binaires et même politique, passe avec une
référence stable : **29,624 → 29,370 ms**. Il confirme ce benchmark séparément ;
le rapport complet initial reste inchangé. Aucun échec fonctionnel ni changement
des métriques contractuelles n'a été accepté.

Quelques médianes de la campagne finale, référence → candidat :

| Benchmark | Temps écoulé (ms) |
| --- | --- |
| Volume query | 44,076 → 44,211 |
| Ground navigation | 175,447 → 175,944 |
| Surface navigation | 35,383 → 35,404 |
| Trajectory | 684,332 → 676,276 |

Ces mesures vérifient les seuils existants ; elles ne démontrent pas un gain
général de performances. La première campagne intermédiaire avait passé 21/21
avant le dernier correctif d'heuristique Ground ; elle est conservée à part.
Ce lot ne valide pas la campagne globale Linux et ne clôture pas REG-002.

## Régressions et qualité

Les traces rouges sont conservées : coût ignoré dans une cellule unique,
lissage Volume traversant le filtre spatial et heuristique Ground recomptant
le dernier segment déjà facturé. Les tests corrigés passent sur les sources finales.

L'audit AST examine **924 fichiers / 5 148 méthodes** : aucun nouveau groupe
exact substantiel de production. Le seul nouveau groupe normalisé substantiel
correspond aux copies immutables `PathQuery.with…`, qui changent des champs
différents. Il a été revu et conservé. Les **103 fichiers avec erreurs de parsing**
restent une limite de l'analyse, dont deux nouveaux sur les déclarations utilisant
la macro ABI `BTS_NATIVE_CALL` dans `native_api_query_policy.cpp` et
`query_policy_tests.cpp` ; ces unités
compilent et passent clang-tidy. L'audit ne prouve donc pas une absence absolue
de toute duplication. CPD ne signale aucun groupe exact de production touchant
les fichiers modifiés ; jscpd rapporte **0 clone sur 696 fichiers** selon la
configuration du dépôt.

Les premiers diagnostics, erreurs de compilation et échecs Java restent dans
l'archive, avec les passages finaux. `logs/query-policy-tidy-verified.json`
rassemble les résultats finaux ; le premier scan est conservé séparément.

## Image native et rejeu

![Filtre spatial sur les cinq recherches Volume](query-policy.png)

L'image lit les positions exportées par le test C++, sans simuler une seconde
navigation. La ligne rouge représente une interdiction hôte, pas un mur physique.
Les deux vues gardent la même échelle spatiale et montrent les longueurs mesurées.

```powershell
ctest --test-dir build/Windows/native-dev -C Release -R query-policy --output-on-failure
build/Windows/visual-venv/Scripts/python.exe tools/visualization/render_query_policy.py `
  --input build/Windows/native-dev/query-policy.csv `
  --output test/benchmarks/reports/query-policy-20260916/query-policy.png `
  --configuration 'Windows ARM64 · Release'
```

[evidence.zip](evidence.zip) contient les logs, sorties natives, rapports de
benchmarks, audits, configurations, patch et empreintes SHA-256. Son manifeste
et son intégrité ZIP ont été vérifiés après création.

SHA-256 : `d86728abee24dabd9b67648448e276bb928f93cc8dffc8effcfee9be17a28b38`.

ARCH-001 reste ouvert pour les autres ports hôtes et les implémentations de
lissage remplaçables. Ce port filtre et chiffre les recherches ; la physique
d'un dash ou d'une téléportation appartient toujours à l'exécuteur de mouvement.
