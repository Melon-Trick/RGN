# Ground horizontal — prototype non intégré

État historique de cet essai : ses refus restent conservés. Le correctif Ground
a ensuite été réintégré sur le noyau de coût corrigé et qualifié dans le
[rapport d'intégration du 25 octobre](../ground-raster-integration-20261025/README.md).

**Qualification incomplète : aucun passage global annoncé.** Le noyau
mathématique est livré séparément dans le [rapport dédié](../binary32-plane-construction-20261024/README.md).
Les sources Ground candidates restent des modifications locales, également
retenues dans l'archive comme prototype ; leur présence dans les preuves ne
signifie pas leur intégration en production.

La référence complète `05943554` perd 150 variantes de couverture sur 432,
quatre classifications horizontales sur 18 et 216 constructions publiques
sur 648. Le candidat final passe 64 contrats CTest Windows/Linux, les deux
graphes Gradle/FFM/publication, 432 variantes brutes, 21 normales horizontales,
32 pentes/sens et 648 constructions publiques par OS. Les 32 pentes passent
contre 12 erreurs dans la référence. Java ajoute 324 constructions,
324 publications Engine et 648 directions par OS. La préparation d'indices
comprend soustraction débordante, subnormaux, frontières int32 et troncature
négative. Ces corpus finis ne prouvent pas une rasterisation universelle.

Les dix unités courantes de revue stricte sont couvertes ; cinq producteurs
et la fixture instrumentés passent ASan/UBSan. Le SDK complet sous Memcheck
libère 84 242 allocations, sans erreur ni fuite. Les 208 paires Recast éditées,
dans les deux sens et sur les deux plateformes, gardent leurs résultats ; seuls
quatre champs CPU et des identifiants de processus bijectifs sont normalisés.

Le contrôle de performance bloque toujours l'intégration. Parmi 21 entrées,
18 binaires sont identiques ; navigation et scénarios passent leurs comparatifs.
Streaming dépasse son plafond absolu : 446,462 ms contre 320 ms lors du contrôle
candidat initial ; le contrôle relatif est alors inconclusif. Après diagnostic
des compteurs, de la charge hôte et des flamegraphs, une seule campagne ciblée
sur le premier CPU autorisé stabilise les comparatifs relatifs, mais la série
de 32 requêtes dépasse encore 320 ms pour la référence et le candidat. Aucun
seuil, budget, workload ou défaut n'est relevé, aucun échec transformé en succès.

Les deux profils PMU ne perdent aucun sample ; leurs piles DWARF de 4 Kio sont
partiellement résolues. Les poids des stacks sont des cycles, pas un compte
uniforme de samples. Ils servent au diagnostic, sans qualification CPU globale
ni attribution certaine de toutes les piles parentes. Les données perf brutes
restent locales pendant cette investigation ; l'archive conserve les métriques,
commandes, piles symboliques et figures, sans capturer ces blocs de stack bruts.

La figure `coverage.png` vient du même plan natif : 13/16 puis 16/16 cellules.
Vert : span présent ; rose : absence de span. Axes et paramètres sont communs.
Elle illustre un défaut précis, sans lever le contrôle CPU ou qualifier Studio
interactif, les autres capacités Ground, ARCH-001, LINT-002 ou PLAN-001.

`verify.py` vérifie l'intégrité des preuves et leur statut **incomplet** ;
il ne rejoue pas les tests et ne produit pas un succès de performance.
L'archive exclut SDK, objets, exécutables et caches. Après vérification,
598,6 Mo logiques de captures remplacées ont été retirés :451,3 Mo dans le
checkout et 147,3 Mo de doublon sous /tmp. Références, SDK et profils encore
utiles sont conservés ; les 16 entrées source et les 193 headers publics gardent leurs
empreintes. [Reçu du nettoyage](retirement.json) et
[cycle de vie du stockage](../../../../docs/storage_lifecycle.md).

[Statut et reçus](qualification.json) · [Empreintes](manifest.json).
