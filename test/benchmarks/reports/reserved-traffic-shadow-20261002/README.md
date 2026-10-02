# LINT-002 — paramètres de trafic réservé

Ubuntu / GCC 13.3, C++20, `-O3 -Wall -Wextra -Wshadow -Werror`.
La version de référence `0c782e33` refuse le fichier
`navigation_reserved_traffic.cpp` : les paramètres `check` et `decision` de
deux lambdas masquent les variables de la fonction propriétaire.

Les paramètres deviennent `interruption` et `scored`. Le même callback est
transmis deux fois au contrat de récupération et la même décision reçoit les
scores ; les capacités, quotas et branches ne changent pas.

La compilation indépendante avec les headers du dépôt, `-fsyntax-only` et les
options ci-dessus renvoie 1 avant (`before.log`) et 0 après (`after.log`).
Cette preuve ne remplace ni le scan global des 21 diagnostics historiques,
ni l'exécution des contrats de trafic, ni une qualification globale Linux.

La reprise du build GCC Release révèle ensuite un refus distinct de
`-Wnull-dereference` dans l'implémentation standard de `vector::insert`, appelée
par `addBoundaryRuns` : diagnostic conservé dans `gcc-release-refusal.zip`,
à qualifier séparément, sans suppression de warning ni modification du lissage.
