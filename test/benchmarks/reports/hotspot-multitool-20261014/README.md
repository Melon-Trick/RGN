# PLAN-001 — diagnostic CPU, lectures et allocations

Lot du **14 octobre 2026**, référence native `48159a31`.
**Prototype d’encodage spatial rejeté : aucune amélioration CPU établie.**
La production, ses budgets et ses modes restent identiques. Les nouveaux gardes
d’encodage et la procédure de diagnostic sont conservés.

| Catégorie | Preuve retenue | Résultat et périmètre |
| --- | --- | --- |
| Bits et contrats numériques | GCC13/Clang22 UBSan, oracle radix-8 indépendant | 2 525 824 cas historiques et 1 700 064 cas d’encodage supplémentaires par exécution ; coordonnées de 8/16/32/64 bits, mots de 32/64 bits, groupe XYZ final partiel. Trois fautes compilées échouent sous les deux compilateurs. |
| Travail machine | PMU matériel et Cachegrind, checksums identiques | Coordonnées 32 bits : lectures de tables 12 → 9 par appel ; coordonnées 64 bits : 24 → 9. Le relevé matériel du grand cas réduit les instructions de 173,593 à 171,735 milliards ; diagnostic isolé, aucune preuve temporelle. |
| Temps complet | Échauffement et huit triplets CPU0, même workload | Préparation `build_ms` : référence **19 139,71 ms**, prototype **19 486,76 ms**, contrôle **17 942,83 ms**. Non-régression conforme aux seuils inchangés ; aucun gain CPU, prototype non intégré. |
| Allocations et propriétaires | Heaptrack, sortie native comparée | **5 332 799 allocations**, pic heap affiché **122,21 MB** sur la préparation complète du mixte exact à 24, zéro pas. Piles dominées par les listes d’adjacence entrantes/sortantes. Vérifier les symboles fusionnés/inlinés contre la source avant refactorisation. |
| Noyau Windows actuel | Runner de développement, JUnit retenu | **3/3** : math-svo, morton-lut, morton-decode. Baseline numérique **164** inchangée ; racine VCS IDE unique. Aucun rejeu global revendiqué pour ce lot de tests, sans changement de production. |

L’encodage existant consulte des groupes qui ne peuvent plus contribuer après
les décalages du résultat non signé. Le prototype borne cette boucle par les
largeurs du mot et de la coordonnée, sans nouvelle table ni stockage. Les
compteurs confirment le travail supprimé ; la campagne complète confirme
uniquement la non-régression. Cette distinction motive son rejet.

Les gardes nouveaux vérifient aussi le bit 63, exclu des anciens tests de
triplets XYZ complets. La faute qui retire ce dernier bit passe cette ancienne
portion puis échoue sur le nouvel oracle. Les deux autres fautes tronquent
un groupe ou échangent des axes. Un premier probe utilisait une coordonnée
64 bits avec un mot 32 bits, combinaison hors contrat historique qui produisait
un décalage invalide ; son refus UBSan est conservé. Les gardes finaux couvrent
les combinaisons existantes définies, sans assimiler ce probe à un défaut public.

La première campagne de temps a été interrompue après **15 observations** :
elle reste incomplète et n’est pas utilisée pour le verdict. La campagne
complète séparée conserve ses **24 observations**, ses chauffes et les JSON
natifs. Tous les champs hors temps des comparaisons sont identiques. Les mesures
sous PMU, Cachegrind ou Heaptrack n’entrent pas dans ces chronométrages.
Cachegrind exige ici `--cache-sim=yes` ; le premier essai sans cette option
et son refus d’annotation `Dr` sont conservés. L’annotation du symbole de coût
Volume ne contenait aucun échantillon : aucun diagnostic de coût n’en est déduit.

![Préparation contrôlée, prototype rejeté](timing.png)

Orange : référence ; bleu : prototype rejeté ; violet : même référence de
contrôle. Le trait représente la limite de médiane du contrat de non-régression,
pas un objectif de performance. Le libellé générique « code actuel » du renderer
désigne le binaire candidat de l’essai, qui n’a pas été intégré.

![Allocations de la préparation native](allocation-flame.png)

Largeur : **nombre d’allocations**, hauteur : profondeur de pile, couleurs :
symboles. Ce graphique n’est ni un profil CPU ni une répartition en octets.
Les noms sont abrégés pour l’affichage, les poids sont conservés ; les piles
brutes et les propriétaires complets restent dans la preuve.
[SVG recherchable](allocation-flame.svg).
Le pic RSS inclut le profiler. Le heap de toute la préparation n’a pas le
périmètre du plafond PMR de la recherche CBS ; les temps Heaptrack ne qualifient
aucune vitesse et son petit reliquat de sortie n’établit pas une fuite native.

Les piles CPU annotées réutilisent la capture complète du
[lot de frontière](../incremental-unchanged-frontier-20261014/README.md),
dont le binaire de production est exactement celui de la référence de ce lot.
La qualification précédente reste datée : 183 contrats dont 102 Studio,
21 benchmarks à contrôles et 192 arrivées bornées. Ce lot n’ajoute aucune
arrivée exacte : les huit grands au quota original restent refusés.

**Prochaine action :** instrumenter les croissances des listes d’adjacence,
puis comparer un stockage compact partagé, sous contrat d’ordre des voisins,
d’immuabilité des snapshots et d’admission/libération mémoire. Mesurer à nouveau
le workload complet, les anciens benchmarks, les corpus édités dans les deux
sens et les consommateurs Studio avant intégration.

Le compromis utilisateur autorise la clôture de l’objectif d’optimisation
quand les pistes utiles seront épuisées et le palier réaliste rejoué. Il ne
transforme pas un refus de budget exact en solution ou en arrivée validée.
Il reste ici une piste d’allocation mesurée : cet objectif n’est pas clos.

[Résumé](summary.json), [414 entrées de preuve](evidence.zip),
[manifeste SHA-256 et CRC vérifiés](manifest.json).
Sources officielles pour les outils : [perf](https://perfwiki.github.io/main/tutorial/),
[Cachegrind](https://valgrind.org/docs/manual/cg-manual.html),
[Heaptrack](https://github.com/KDE/heaptrack).
