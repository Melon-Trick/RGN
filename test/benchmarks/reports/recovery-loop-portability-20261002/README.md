# Boucle de préchauffage des réservations — 2 octobre 2026

Clang 22 refuse le `for` sans incrément visible : le compteur avance dans `step`.
Un compteur local explicite effectue les mêmes 20 ou 40 appels, sans modifier
le temps simulé, les observations ou les assertions physiques.

Compilation C++20 stricte avec les options du dépôt : avant refus (1), après
acceptation (0). Les identités produit du fichier de référence sont traduites
vers les headers courants uniquement pour cette compilation. Référence
`ea907b5e`. Ce contrôle ne qualifie pas les performances ni les grandes foules.
