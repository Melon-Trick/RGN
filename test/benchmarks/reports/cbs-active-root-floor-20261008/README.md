# CBS exact : raccordement privé de la borne de groupe

PLAN-001 / ARCH-001, 8 octobre 2026. Référence principale `cb2e525c`, référence
de link Linux `2c63cb3b8df26c6cb58b41d19d792d3b6e17cabe`, Clang22 Release.
Essai privé : aucune activation dans les sources de production, ABI1.122 inchangé.

Le lot précédent calculait une borne de groupe et l'enregistrait seulement.
Cette expérience la transmet à la préparation de racine et à la file commune.
Les descendants héritent du maximum admissible par le kernel existant.
L'objectif et les partitions restent identiques. Un résultat absent, incomplet,
infeasible ou non pris en charge n'est pas une nouvelle borne finie et ne
transforme pas un refus en faisabilité. Les exceptions parent se propagent.

La publication possède un contrat explicite ; la politique diagnostique et
la politique certifiée sont séparées. Sélection, oracle, composition extérieure,
admission et recherche restent partagés. La présence d'un observateur ne
conditionne plus l'exécution de la politique active. Les lectures et scans
diagnostiques, lorsqu'ils sont demandés, restent facturés.

## Cinq catégories

1. **Optimalité et raccordement.** 1536 modèles indépendants à quatre membres,
   chacun en deux variantes :64 graphes,3 échelles,1/2 routes,4 rotations de
   membres. L'énumération de tous les produits admissibles donne l'optimum sans
   utiliser CBS. Résultat et absence de collisions comparés ; la borne active
   complète doit effectivement atteindre la préparation de racine. Anciennes
   suites de projections, matching, identités et sélections conservées.
2. **Capacités et refus.** 9 frontières de publication,8 configurations de ports
   sur les deux factories actives,3 statuts de projection,14 refus scoped
   (travail, admission, mémoire, hôte) avec libération PMR et aucun remboursement.
   Contrats principaux et contrats de refus exécutés séparément sous Windows
   GCC13,Linux Clang22/GCC13 et ASan/UBSan :4 builds dans chaque suite.
3. **Architecture et régression rouge.** Revue stricte à seuil17 et revue du
   consommateur natif sans suppression nouvelle. Le mutant compilable conserve
   le solve mais ignore la borne composée :il échoue sur le test de raccordement.
   Graphe d'usages de82 headers possédés :78 accessibles depuis les sources de
   production,4 depuis les tests seulement,aucun sans référence dans ce périmètre.
   Cela ne constitue pas une qualification architecturale globale. Voir la
   [revue des références et des rôles](research-review.md).
4. **Replays physiques et certificats.** 18 replays :contrôle livré,diagnostic
   historique et borne active,aux caps originaux1 000 000 contrôles/4096 nœuds/
   64MiB,objectif exact/facteur1. Six contrôles et six diagnostics identiques hors
   temps. Oracle balayé,extrémités et consommations contrôlés. Six jointures de
   groupe au graphe de la même racine,douze modèles auxiliaires revérifiés par
   certificats primaux/duaux entiers. Ces primaux ne prouvent pas un chemin physique.
5. **Provenance et image.** 73 sources finales privées identiques aux copies
   utilisées pour le link natif,mutant rejoint par restauration de sa seule
   modification. Commandes,scènes,traces,sources,preuves,delta et empreintes
   conservés dans `evidence.zip`. Figure issue des comptes natifs,axes communs,
   image inspectée. Les rapports préparatoires restent des entrées historiques ;
   le ledger final et les receipts qualifient cet état.

## Résultats

| Cas | Contrôles diagnostic / actif | Arrivées | Travail / admissions de la tentative | Marge certifiée en secondes |
| --- | --- | --- | --- | --- |
| 12 aller | 697865 / 697301 | 12 | 63895 / 34 | 0.083333338 |
| 12 retour | 169059 / 169059 | 12 | 26280 / 17 | 0.000000000 |
| 24 aller | 1000000 / 1000000 | 0 | 84629 / 11 | 0.533333361 |
| 24 retour | 1000000 / 1000000 | 0 | 107589 / 17 | 0.516666694 |
| 24 ordre | 1000000 / 1000000 | 0 | 102280 / 19 | 0.516666694 |
| 24 repère | 1000000 / 1000000 | 0 | 96168 / 19 | 0.383333353 |

La marge est mesurée contre la borne native livrée à la même racine. Les nœuds
locaux du solve de groupe restent admis après leur libération. Les caps ne sont
pas augmentés. Ces comptes ne qualifient aucune accélération CPU.

![Diagnostic et borne active](active-floor-comparison.png)

Bleu :arrivée vérifiée ;rouge :refus au quota. Échelle commune aux six cas.

## Conclusion et suite

Les deux12 arrivent aux mêmes objectifs que le livré. La borne active consomme
697301/169059 contrôles contre690750/163975 pour le livré et697865/169059 pour
le diagnostic. Les quatre24 restent au million,avec349/196/208/223 admissions,
identiques au diagnostic. Le raccordement est valide mais ne fournit pas
l'amélioration nécessaire :aucune activation proposée. La faiblesse de la borne
de racine et le coût des dépendances aux nœuds descendants restent à traiter.

Suite :déplacer le slot ancien utilisé seulement comme référence de test hors
du package de production,puis examiner les priorités de dépendances par nœud
avec preuves déjà payées et contrat explicite. Ne pas répéter les essais de
guidage/bypass refusés ni appeler cardinal un simple surcoût joint de paire.

Les quatre autres grands cas,Recast,Java,GUI et timings contrôlés ne sont pas
rejoués dans cet essai privé. L'optimalité vérifiée porte sur les catalogues et
départs admis, pas sur tous les chemins possibles d'un monde. Aucun ticket clos,
aucune preuve de progrès universel. Le mode borné conserve sa qualification datée.
