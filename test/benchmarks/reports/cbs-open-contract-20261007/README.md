# Propriétaire de la file exacte CBS sous contrat

ARCH-001 / PLAN-001, **7 octobre 2026**, référence `a929c7a4`. Clang22 Linux
x86_64 Release, GCC Linux/Windows13, ASan/UBSan. Six fichiers intégrés ; aucune
variante focale ni configuration publique ajoutée, ABI conservé.

## Contrat et composition

`CbsFrontier` garde l'admission canonique, les quotas, clés, rebind et rétention.
Il dépend du port `CbsOpenQueue`, propriétaire query-local non copiable/non
mobile des payloads et du stockage PMR. La ressource empruntée survit à la
recherche ; clear libère les payloads et peut conserver la capacité. Pop exige
une file non vide. L'ordre et sa garantie appartiennent à la famille de recherche.

`CbsOpenOrder` décrit un ordre strict faible, const, sans effets métier ni
exception. `CbsBinaryHeapOpen` possède son comparateur par valeur et conserve
exactement le priority_queue/vector PMR historique. Son implémentation reste
dans son fichier. La factory ne vit que pendant la construction et retourne un
prvalue avec élision garantie ; le propriétaire n'est pas déplacé. La géométrie,
les budgets et la stratégie de conflit restent chez leurs propriétaires.

CBS physique et MAPF consomment le même contrat ; leurs sémantiques de route
restent distinctes. Les deux unités réelles ont été reconstruites dans l'essai,
puis dans le build intégré. La factory stateful est substituée par le contrat
de test ; aucun focal de recherche n'est implicitement activé.

## Cinq catégories vérifiées

1. **Équivalence et ordre** :48 traces/33952 opérations, tailles0/1/2/7/64/2048,
   quatre seeds, deux sens de priorité, ties et mêmes pointeurs. Comparaison au
   std::priority_queue PMR original ; mêmes allocations, live et pic mémoire.
2. **Ownership et refus** :état de factory move-only détruit avant utilisation, ordre
   possédé ; doublon canonique, quota, clear et destruction, bad_alloc/reprise,
   propriétaires copiables et mauvais retour de comparateur refusés au compile.
   La factory reste en scope ; son unique_ptr<Order> est reset avant push/pop.
   Ancienne rétention56 cas/60 matrices,128 recherches/16384 combinaisons et
   six bound scales conservés. Clang/GCC/ASan/UBSan et GCC Windows, NDEBUG actif.
3. **Architecture ciblée** :contrats, heap et admission séparés ; fixture stricte
   finale≤8, nouvelles fonctions intégrées≤17, seuil17 inchangé. Deux unités
   consommatrices privées revues sur les nouveaux headers, puis deux unités
   intégrées ; aucune qualification globale. Trois diagnostics initiaux de
   fixture conservés puis corrigés (copie inutile, less non transparent, import
   direct manquant). Imports explicites corrigés ; bibliothèque et headless
   restent byte identiques avant/après cette réparation.
4. **Consommateurs réels** :CBS11, Recast18, coordination35, Gradle check,
   nativeTest/publication passent sur les sources intégrées.23 anciens tests
   CBS/Recast/MAPF C++/C et cinq Studio passent par identité SHA avec le build
   intégré. Tous les champs non temporels des replays sont exacts, y compris
   routes/coûts/travail/PMR. Studio Windows réel, CTest domaine et launcher3
   passent ; les captures défaut/import ont été inspectées.
5. **Gardes historiques** :19/20 benchmarks byte identiques. Moteur absolu et
   huit rondes appariées avec contrôles stables passent ; huit catalogues
   2/16/64/128 aller/retour,41 champs non temporels, timings natif et processus.
   Seuils originaux conservés. Médianes moteur33.975→35.151ms ; catalogues
   processus524.117→521.666ms et natif425.260→426.246ms. Aucun gain CPU annoncé.

![Mesures natives identiques](resources.png)

Vert : baisse/égalité ; rouge : hausse. Échelle commune par panneau. Tous les
écarts mesurés de ce lot sont nuls. Les deux12 arrivent ; les trois24 restent
au million, sans arrivée déclarée ni augmentation de budget.

## Limites et suite

L'inventaire élargi des propriétaires inchangés conserve `searchReservationCbs`
22, MAPF `path`29, `conflicts`21 et `run`67. Ce sont des constats ARCH-001 et
PLAN-001 ouverts, pas des suppressions de diagnostics. La revue des nouveaux
headers ne certifie pas leurs consommateurs historiques dans leur ensemble.

Prochaine unité :famille bornée explicitement sélectionnée avec facteur et
garantie, préfixes C ABI/constructeurs Java/documents Studio rétrocompatibles,
puis corps/dynamique/topologie et huit grands cas. Les trois minimums exacts
refusés par le focal privé interdisent de remplacer silencieusement le mode
exact. Référence focale et refus conservés dans leur rapport précédent.

Onze tickets, huit grands refus24 exacts, Ground/modèles mixtes, GPU, streaming
et architecture globale restent ouverts. Aucun dossier propriétaire vidé ;
aucun fichier public déplacé. Archive commandes/sources/configurations/refus
vérifiée CRC/SHA sous Linux et Windows, portée source native explicitée dans
summary.json. Une campagne finie ne démontre pas toute situation possible.
