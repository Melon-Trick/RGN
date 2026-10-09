# Flags de capacités C : refus GCC réparé

LINT-002, 9 octobre 2026. Les trois opérateurs conditionnels des flags compute
mélangeaient un enum C et `0U`. Leur branche enum est convertie explicitement
vers `uint32_t`, le type du champ public ; les valeurs des bits sont conservées.

Compilation isolée avec les flags CMake Release et `-Wextra -Werror` :
[avant refusé](native_api_compute-before.log), [après accepté](native_api_compute-after.log),
[commandes et empreintes](native_api_compute.json), référence `9b1e26f5`.
Pas de qualification matérielle GPU ni de scan global ; consommateurs en reprise.
