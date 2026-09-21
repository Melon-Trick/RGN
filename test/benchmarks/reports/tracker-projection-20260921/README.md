# Projection du tracker — 21 septembre 2026

Un espacement positif très petit pouvait produire une valeur infinie convertie
en entier avant application du quota. La projection ratait alors le milieu de
la trajectoire. Un quota de un produisait aussi une division par zéro.
La limite précède maintenant la conversion ; un seul échantillon évalue le départ.
Les valeurs par défaut et la distribution des autres échantillons restent identiques.

Le nouveau contrat spatial échoue avant correction puis passe. Windows ARM64
Release : 169/169 (198,70 s), corpus Recast, mondes édités et campagnes éditeur
inclus. clang-tidy : zéro diagnostic sur les deux unités modifiées.

Le framework de non-régression compare le workload historique `trajectory-retarget`
sans modification : huit paires alternées, une chauffe et contrôles de référence,
seuils communs 10 % / 5 ms inchangés. Tous les compteurs restent exacts (10 000
updates, zéro échec). Médiane processus : 193,074 → 193,692 ms, contrôle 192,962 ms ;
comparaison acceptée, aucune amélioration revendiquée.

Les deux exécutables utilisent le même objet de benchmark et la même archive
native ; seul l'objet tracker change, compilé avec les options Release CMake.
La source antérieure vient de `deada18d`. Les commandes, hashes et mesures sont
retenus. Cette comparaison ciblée ne remplace pas le refus historique REG-002.
Linux sera rejoué avec le port C/Java suivant.

[evidence.zip](evidence.zip) : rouge/vert, suite complète, lint, comparatif et sources.
