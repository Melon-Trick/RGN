# Conversions du proposant cinématique — 27 octobre 2026

ARCH-001, depuis `f736d1cb`. Les six élargissements float→double des états du
proposant couplé sont maintenant explicites. La conversion reste exacte ; aucun
calcul, ordre de visite, callback, quota, contrat public ou propriétaire ne change.
Le helper pur garde son contrat de calcul et son certificat emprunté ; aucune
autorité ni interface supplémentaire n'est créée.

Trois catégories de preuves ciblées :

1. Le scan cognitif de `controller_frontier_tests.cpp` reproduit les six erreurs
   avant, puis passe sans erreur après. Même commande Clang22, seuil25, aucun
   diagnostic désactivé ; ce résultat ne qualifie pas le follower cognitif113
   ni l'ancienne fixture59.
2. Seuls `rgn.velocity-envelope` et `rgn.controller-frontier` sont construits et
   testés par `tools/test/development.py`, sous Windows/Linux. Les deux passent
   par OS : construction bornée à729 candidats,216 continuations et24 arrivées
   Ground. La politique locale archivée expose cette sélection exacte.
3. Les deux bibliothèques SDK restent **identiques au bit près** avant/après.
   Aucune performance nouvelle n'est annoncée ; pas de remesure de benchmark,
   Java/Studio ou campagne générale pour cette explicitation de types.

Le premier build Windows, lancé sans le dossier runtime MinGW dans PATH, échoue
sans diagnostic compilateur ; il est conservé. La reprise ajoute ce dossier,
réutilise les mêmes chemins mis en cache et passe sans reconfiguration. Sous
Linux, l'inventaire Git préalable parcourt le checkout partagé et émet des
avertissements de fins de ligne ; ses étapes effectives de build/test restent
distinguées de cette attente. Les budgets comportementaux ne changent pas.
Le premier rapport Linux sous `/tmp` n'était plus accessible à l'appel suivant ;
ses deux contrats sont rejoués avec copie dans le workspace avant la fin du même
appel WSL. Les XML conservés proviennent de cette seconde exécution, également
passante. Aucun résultat manquant n'est présenté comme une preuve archivée.

Les preuves incluent source avant/après, commandes et sorties, rapports CTest
et empreintes SDK. Vérification sans rebuild :

```sh
python test/benchmarks/reports/kinematic-widening-20261027/verify.py --check-source
```

Cette dette locale est retirée des états courants. ARCH-001/KIN-001 et le contrat
global d'enveloppes restent ouverts ;125/222 cases validées. Le diagnostic
V8/A16/D16/J32 est la prochaine action fonctionnelle, sans relever ses2048 pas.
