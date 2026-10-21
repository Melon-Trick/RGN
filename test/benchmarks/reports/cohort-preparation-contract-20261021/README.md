# Préparation ordonnée sous contrat natif

Qualification du 21 octobre 2026, parent `5b83e9ff`, PLAN-001 / ARCH-001.
Le noyau `prepareSerialCohort` partage l'énumération bornée des ordres, les
contrôles capturés, la rétention/restitution des candidats et la certification
complète. Le port `SerialCohortPreparation` laisse au domaine la géométrie,
les prévisions, les occupations et leurs crédits cumulés.

Le planificateur prioritaire existant utilise ce noyau. Il conserve ses routes
fixes, l'ordre des sorties, les reconstructions par ordre, les rappels coopératifs
sous verrou, le quantum, l'horizon, les capacités et la publication atomique.
Il désactive la réutilisation des préfixes pour préserver ces sémantiques.
Les contrôles communs utilisent le service d'annulation/échéance existant.
Aucune identité publique, ABI, configuration, valeur par défaut ou limite ne change.

**Cette livraison ne fournit pas les candidats spatiaux collectifs Ground.**
Les neuf grands refus restent ouverts ; aucune case de `remaining.md` n'est close.
L'ordre de préparation n'impose pas une exécution sérielle des trajectoires.
Le CBS reste le certifieur de son catalogue fini, dans son périmètre accepté.

## Contrat et architecture

- Entrées et port sérialisés ; indices de membres dans l'ordre initial figé.
- Au plus K permutations demandées explicitement. Seul `noPath` ordinaire permet
  une autre préparation ; budget, annulation, échéance, source périmée et erreurs
  n'accordent aucun nouvel essai ou remboursement de travail.
- La capacité de réutilisation certifie une faisabilité stable sous le même
  préfixe et la même source. Les candidats conservés ne changent pas après un
  certificat refusé. Un refus transitoire ne devient pas un certificat géométrique.
- Certification complète, dernier contrôle de source/exécution, puis résultat
  entier. Refus et exceptions ne publient aucun préfixe ; retrait RAII et refus
  de réentrance conservent l'opération extérieure.
- Le port ne publie pas. Les propriétaires revalident leurs sources et font le
  commit atomique. Aucun contrôleur ni état physique vivant n'est modifié.
- Un ledger omis utilise l'allocation ordinaire ; une ressource PMR globale
  arbitraire n'est pas une autorisation. Les ledgers explicites gardent leur
  admission. La régression échoue sur l'ancien objet préparé avant cette correction.

Pour N membres, K ordres visités et F signaux, le noyau ajoute au plus
O(K×N×(1+F)) de travail d'orchestration et O(N+F) de mémoire temporaire admise.
Il ne conserve aucun arbre et n'alloue pas à chaque ordre. La réutilisation
économise des appels, sans changer le pire cas factoriel des permutations.
Callbacks, préparation, géométrie, allocations et réclamation ont leurs coûts
distincts. Les commentaires propriétaires précisent ces exclusions. Le domaine
reste responsable des crédits cumulés de ses appels ; ce n'est pas une borne RSS.

Validation des requêtes/horizon et orchestration sont séparées dans l'adaptateur :
complexité cognitive de `schedule` 26→21, helper 6. Le cas de test d'exception
est séparé de sa grille : 42→15/6. Le noyau atteint 21 pour `prepareOrder`, 12 pour
`run` et 7 pour l'entrée. La fixture de contacts héritée reste à 62 sous ARCH-001 ;
aucune conformité globale n'est déclarée.

## Cinq catégories retenues

| Catégorie | Périmètre |
| --- | --- |
| Port et substitutions | 144 variantes de géométrie sphérique, échelle, translation, plan, sens et ordre ; cinq catégories couvrent préfixes, certificats, bornes, contrôles capturés, refus, réentrance et exceptions |
| Adaptateur réel | 7 776 sorties ancien/nouveau SDK identiques, y compris délais, appels de contrôle, capacités, tables et vecteurs ; 18 variantes d'exception avant/pendant/juste avant publication |
| Consommateurs et ports | 48 contrats Windows/Linux puis 18 contrôles finaux par OS et FFM/publication ; six consommateurs Studio supplémentaires Windows ; Recast édité aller/retour inclus dans le périmètre initial |
| Architecture et ressources | Quatre unités Clang/tidy, complexités mesurées, sept fichiers formatés ; Memcheck sur les deux exécutables configurés : 931 et 1 364 allocations libérées, zéro erreur/fuite |
| Historique et coût | Six paires de replays, quatre navigations réussies et deux refus initiaux identiques ; 21 benchmarks, sept binaires identiques et 14 comparatifs contrôlés ; profil Studio et 16 JSON concordants |

Les 48 contrats initiaux passent après intégration. La séparation ciblée des
responsabilités est ensuite couverte par les 18 contrôles finaux et Java sur chaque
OS. Le format final passe deux contrats ciblés par OS : archives natives identiques
avant/après, ainsi que les cinq binaires Linux observés. L'identité des exécutables
PE Windows n'est pas annoncée ; huit contrôles de bindings et FFM/publication sont
rejoués après leur reliaison. La réécriture de headers identiques pendant ce
formatage a provoqué un rebuild inutile ; la recette corrigée conserve leurs mtimes.
Les sources revues avant format et la correspondance des empreintes sont retenues.

Les refus de première revue, de dépendances de liaison et de préparation d'outils
restent dans les preuves datées. Ils ne deviennent pas des passages. Les campagnes
isolées antérieures ne remplacent pas les contrôles du SDK intégré.

Les 14 clients modifiés passent leurs contrats absolus et huit mesures appariées
avec contrôles de référence, seuils d'origine 10 % / 5 ms, sans inconclusif.
Schémas, valeurs fonctionnelles et ressources sont vérifiés par le framework de
régression ; aucun seuil n'est relâché. Les sept clients identiques conservent leur
contrat absolu. Aucun gain CPU global n'est revendiqué.

Le profil du vrai consommateur Studio inclut préparation, attente, récupération,
publication et rapports : 108 échantillons, aucune perte/pile inconnue, 16 JSON
identiques hors CPU. `prepareSerialCohort` et le planificateur prioritaire couvrent
1,85 % inclusifs sur ce run ; ce poids se recouvre et reste trop court pour une
distribution robuste. L'échantillonnage de position apparaît en feuille à 16,67 %,
le calcul d'intention à 10,19 %. La capture n'établit aucun gain temporel ni
qualification globale des boucles.

## Replays et limites

![Quatre replays natifs conservés](cohort-historical.png)

Axes communs ; gris : terrain, vert : corridor, bleu : route, orange : trace.
Les quatre vues réussies comptent deux fins chacune, en 420/315/294/301 frames.
Deux entrées de tests de reprise, qui demandent normalement une commande explicite
du test C++, sont aussi rejouées au CLI : leurs refus initiaux à zéro frame restent
identiques. Ces deux sorties ne qualifient pas une reprise ; les 18 contrôles
configurés exécutent les interactions de reprise réelles. Le verdict physique
des rapports reste conservé, sans certification générale d'un hôte externe.

Le port ne garantit ni complétude MAPF générale, ni résolution des neuf foules,
ni progrès universel. Il manque encore la préparation conditionnelle des chemins
et des occupations futures, son grant, son intégration et sa qualification.
Ne pas remplacer ces obligations par une hausse de budget ou une marge nulle.

## Vérification

```powershell
python test/benchmarks/reports/cohort-preparation-contract-20261021/verify.py
python test/benchmarks/reports/cohort-preparation-contract-20261021/verify.py --current
python -m zipfile -e test/benchmarks/reports/cohort-preparation-contract-20261021/evidence.zip build/cohort-preparation-replay
python tools/test/development.py --scope serial-cohort-final --policy build/cohort-preparation-replay/ordering-final-policy.json --build build/Windows/editor --publication
```

Extraire dans un dossier neuf. `--current` vérifie aussi les sources et le SDK
Linux retenu ; une modification ultérieure peut légitimement invalider cette
correspondance. Les recettes Linux écrivent sous `/tmp` puis copient les résultats
terminés. Les compilations de référence restent des entrées, sans nouvelle racine VCS.
