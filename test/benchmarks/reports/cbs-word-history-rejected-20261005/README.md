# CBS : historique dans les mots admis, groupe encore refusé

PLAN-001 / ARCH-001 / REG-002, campagne commencée le **5 octobre 2026**,
référence `00603fd3`. Le nouveau prototype remplace les4 096 octets privés
hors PMR par **960 mots uint32** dans l'étendue déjà admise du cache. Une façade
emprunte le propriétaire stable ; aucun pool supplémentaire, aucune clé de
scène/count/coordonnée dans la production. L'historique ne choisit que du travail :
identités complètes et coûts exacts sont encore vérifiés par des probes payées.
L'injection stateless est séparée du domaine, le getter d'identité est noexcept,
et le matching requiert explicitement le contrat de cache retenu.

**La composition de groupe reste hors main.** Les deux12 passent leurs gardes ;
le premier24 admet un état de plus et consomme **576 octets supplémentaires**.
Aucun quota/seuil relâché ni compensation par le précédent gain de cache.

## Quatre catégories de vérification retenues

1. **Stockage et ownership** : **153 620 contrôles** contre un modèle indépendant
   (matrice bool + ring de clés), capacités0/959/960/961/2 048 ; haut de chaque
   champ uint64, évolutions de snapshots, collisions/évictions, identités
   obsolètes, self-pairs/indices64/SIZE_MAX et canaries voisins/prefix/tail.
   Taille de la façade égale à celle de sa source, aucun tableau dans le hint.
   Deux owners PMR réels wide/packed vérifient vide avant admission, aucune
   admission indépendante, mémoire inchangée et libération au retour.
   Clang22/Linux et GCC13/Windows x86_64 O2 stricts passent.
2. **Bornes et refus** : deux substitutions ×**4 536 cas**, six exposants−1074…900,
   counts3/4/8/12/24/64/128, trois ordres/quatre graphes/neuf gains. Comparaison
   à **1 347 192 objectifs faisables** indépendamment énumérés,114 améliorations
   strictes ; chacun1 974 préfixes budget/cancel,144 transitions et48 seuils PMR.
   Clang/GCC : objectifs, travail et appels d'oracle exacts. Pour3 240 petits
   cas, le vector<bool> existant alloue4 octets sous MinGW contre8 sous Linux :
   valeurs brutes conservées, pas de parité mémoire globale ni seuil normalisé.
   Le certificat entier privé utilise la correction off-grid/modes unsupported
   déjà rouge/verte du [lot rejeté](../cbs-integral-groups-rejected-20261005/README.md).
   Le helper expérimental n'est pas copié dans main. GCC a refusé une copie
   d'optional vide ; retour construit directement, sans suppression de warning.
3. **Gardes originaux et cause mesurée** : 12aller704 224→668 487 contrôles,
   scratch3 187 092→3 163 572,907→855 états ; retour exact163 975/2 795 156/53.
   24aller reste au million,371→372 états, scratch5 323 184→5 323 760 : refus.
   Arrêt avant24retour, variantes, corpus/Java et timings, sans qualification
   d'arrivée24. Diagnostic privé sur les deux côtés : tous les champs natifs
   non temporels restent exacts ; histogrammes au pic somment exactement le
   ledger. Différence : +1 bloc24, +1 bloc48, +1 bloc128, +1 bloc384 et−1 bloc8
   =**+576**. Les options et contraintes d'un node supplémentaire sont retenues
   par l'index des états ; le cache114 688 octets est inchangé. Les registres du
   diagnostic utilisent l'allocateur du processus des deux côtés, hors quota ;
   ils ne qualifient ni timing ni mémoire totale et restent exclus de main.
4. **Architecture et conservation des preuves** : trois unités Clang-tidy
   strictes finales passent ; projection/mémoire réutilisée, source borrowed,
   contrat d'historique distinct des certificats, factory séparée. Hint record3,
   lookup2/filtrage6 ; matching/admission/numérique et budgets restent partagés.
   Les drivers privés avaient des includes indirects et une copie de snapshot
   signalée : refus/inventaires conservés, fixtures réparées sans affaiblir le
   lint. Contrat de matching renforcé et retour optional réparé donnent des
   binaires native/Studio identiques par SHA : garde refusé et diagnostic
   conservent leur preuve sans rerun inchangé. Sources finales et sorties des
   drivers Clang requalifiées ; main/native/Studio restent inchangés par SHA.
   Le premier scan d'inventaire n'est pas une qualification SRP globale.

## Suite

Le stockage de l'historique a une preuve bornée ; le groupe échoue encore son
garde. Examiner la conservation de clés canoniques pour les états développés,
sous contrat de transfert/ownership et sans hash comme seule identité. Préserver
la déduplication complète, le comparer, les objectifs, les refus PMR et les
callbacks ; qualifier cette optimisation séparément avant de reprendre les
groupes sur sa nouvelle référence. Aucun ticket clos, aucune conformité globale.
Les huit24, autres domaines/plateformes, mémoire totale et GPU restent ouverts.

Sources avant/finales, scènes, sorties, profiles, refus, producers et receipts
dans evidence.zip ; CRC et SHA par entrée vérifiés. Exécutables et archives
natives restent conservés localement, exclus du ZIP. Utiliser les producteurs
archivés et tools/test/DEVELOPMENT.md ; toute nouvelle comportement/performance
doit repasser ses scopes et tools/test/NATIVE_REGRESSION.md après les gardes.

![Gardes de l'essai](refusal.png)
Vert : baisse/égalité ; rouge : hausse refusée. Valeurs mesurées sous mêmes
configurations et quotas ; le24 reste refusé, les deux12 arrivent.
