# ARCH-001 / PLAN-001 — pointeur de génération des alternatives

Référence `58893c77`, Ubuntu / Clang 22 et libstdc++ 13, C++20 strict.
Le catalogue des alternatives de réservation a le même défaut de déduction
que la table de largeur des formations : `std::pair` instancie un membre de
type fonction à partir du nom de la stratégie.

L'entrée prend explicitement l'adresse de
`engine_detail::spatialReservationRouteCandidate`. La signature, la sélection,
les refus et les algorithmes restent inchangés. Les autres catalogues de
pointeurs sont inspectés ; les fonctions y sont déjà adressées explicitement
ou transportées par un enregistrement à champs typés.

Compilation indépendante des sources et headers de référence :

```sh
clang++-22 -std=c++20 -Wall -Wextra -Werror -I native/include -I native/internal \
  -fsyntax-only navigation_reservation_route_candidates.cpp
```

Code 1 avant (`before.log`), code 0 après (`after.log`). Cela qualifie la
portabilité de la déclaration, pas les performances des catalogues ni les
grands groupes CBS. Les défauts de progression restent ouverts.
