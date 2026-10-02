# ARCH-001 / PLAN-001 — table de modes de formation sous GCC 13

Référence `38ce2e5d703be017f11f38387f6c3738a338b8c9`, Ubuntu / GCC 13.3,
C++20. Le build Release strict refuse `moving_modes.cpp` : la déduction de
`std::pair` avec un nom de fonction tente d'instancier un membre de type
fonction. Le défaut existe avant le renommage RGN.

Les deux entrées prennent explicitement l'adresse des stratégies de largeur.
Le contrat `WidthMode`, les IDs, la sélection et les algorithmes restent
identiques. Les autres catalogues de pointeurs utilisent déjà cette forme.

Reproduction indépendante sur les headers et le fichier source extraits du
commit de référence :

```sh
g++ -std=c++20 -Wall -Wextra -Werror -I native/include -I native/internal \
  -fsyntax-only native/src/motion/control/formation/moving_modes.cpp
```

Avant correction : code 1, erreur de type fonction conservée dans `before.log`.
Après ajout de `&` aux deux stratégies : code 0, `after.log` vide. Cette preuve
qualifie la déclaration et sa portabilité de compilation, pas l'exécution des
formations, les performances ni la campagne Linux globale. Les contrats
fonctionnels complémentaires du renommage sont conservés dans leur rapport.
