# Dette technique suivie

Ce registre décrit des défauts constatés et leurs critères de résolution. Il complète
[`strat.md`](strat.md), sans remplacer les contrats du code ni les tests. Ce n'est pas un audit
exhaustif : l'absence d'une entrée ne prouve pas l'absence de dette.

## SEM-001 — Sémantique de navigation fermée et imposée par le kernel

- **Statut : ouverte**, constat vérifié le 5 septembre 2026.
- **Priorité : haute** pour l'extensibilité du framework ; pas une preuve de bug de pathfinding.
- **Périmètre :** catégories des zones, métadonnées, filtrage sémantique et exposition publique.

### Preuves dans le code

- [`navigation_semantic.h`](native/include/beyond_the_stars/navigation/semantic/navigation_semantic.h)
  définit `NavSemantic` comme un enum fermé (`door`, `stairs`, `water`, `road`, `air`, `vent`,
  `cover`, `danger`, `restricted`). `NavAreaMetadata` porte une seule catégorie.
- [`navigation_semantic.cpp`](native/src/navigation/semantic/navigation_semantic.cpp) limite
  explicitement `NavAreaMetadata::valid()` aux valeurs allant jusqu'à `NavSemantic::restricted`.
  Une catégorie propre à un intégrateur n'est donc pas admise par ce contrat.
- `semanticBit()` et `NavigationSemanticPolicySettings::allowedSemanticsMask` encodent les
  catégories dans un masque public de 32 bits.
- Le vocabulaire mélange des objets (`door`), des milieux (`water`) et des propriétés (`danger`).
  Une zone pouvant être à la fois aquatique et dangereuse, une catégorie unique ne représente
  pas directement cette composition. `userData` ne fournit pas un contrat sémantique typé.

### Direction retenue, à implémenter et valider

Le kernel doit manipuler des identifiants sémantiques typés et extensibles fournis par
l'intégrateur. Les noms prédéfinis peuvent rester des constantes facultatives, mais ne doivent
pas définir la liste exhaustive des catégories acceptées. Séparer les étiquettes descriptives,
les restrictions, les coûts et les actions ; préciser les règles de composition et de priorité.

Le stockage interne peut rester compact. Un masque optimisé ou un index local ne doit cependant
pas imposer sa capacité ou son numérotage aux identités publiques. Ne pas remplacer cet enum par
des chaînes allouées ou un registre recherché à chaque expansion du pathfinder.

### Critères de fermeture

1. Une application définit des catégories sans modifier ni recompiler le kernel.
2. Une zone peut combiner des étiquettes orthogonales, avec une politique de filtrage et de coût
   explicite, déterministe et testée.
3. Identités inconnues, doublons, collisions éventuelles et limites de ressources ont un
   comportement documenté ; aucune dépendance à l'ordre implicite d'un enum public.
4. Les contrats C++ et leur exposition C/Java prévue sont alignés, sans dupliquer la logique
   de résolution dans les bindings.
5. Les tests couvrent les catégories personnalisées, les combinaisons, les zones superposées,
   les priorités, les restrictions et les coûts. Les consommateurs de l'ancien contrat migrent.
6. Temps et mémoire du filtrage sont mesurés avant/après sur les mêmes scénarios ; aucune
   allocation par expansion n'est introduite par cette extensibilité.

**Ne pas clôturer cette entrée sur un renommage, l'ajout de quelques valeurs d'enum ou la seule
création de ce document.**
