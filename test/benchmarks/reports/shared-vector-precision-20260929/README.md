# Produit scalaire partagé — ARCH-001

Le helper privé `geometry_detail::dotWide` conserve exactement les conversions
et opérations de l'ancien produit scalaire Surface. Il élargit les coordonnées
avant multiplication ; son contrat est indépendant des domaines de navigation.
Surface le consomme ; les nouveaux solveurs physiques peuvent réutiliser cette
primitive sans copier son calcul. Aucun changement d'API/ABI ou de formule.

[validation.json](validation.json) retient les cinq contrats Surface réussis de
la campagne Windows ARM64 Release du 29 septembre, dont les corpus externes
Dungeon/Undulating. L'unité Surface passe aussi clang-tidy dans le balayage
`build/plan-team/tidy-quantized/`. La campagne globale reste en échec sur neuf
contrats Studio ; ce lot ne prétend pas les résoudre ni clôturer ARCH-001.

Rejeu : `tools/test/development.py` avec les cibles Surface et les cinq noms
exactement recensés dans le rapport. Aucun gain de performance n'est revendiqué.
