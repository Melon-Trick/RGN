# Catalogue de chemins : partitions et minorants exacts

Ce lot étend le domaine relatif aux catalogues, sans modifier l’objectif (somme des arrivées), les capacités physiques ni les plafonds. Undulating 16 atteint auparavant 16 millions d’expansions ; le domaine mixte seul atteint ensuite 4096 nœuds. Ces refus intermédiaires sont conservés. La correction d’approche quantifiée est documentée séparément dans `physical-actions-20260929/quantized-approach`.

## Responsabilités

La boucle best-first commune demande explicitement `lowerBound` au contrat du domaine, conserve séparément coût réel et clé de recherche, et possède toujours admission, mémoire, déduplication, résultat et publication. Le domaine général renvoie son coût réel. Le domaine relatif possède les masques de chemins et les bornes de différences ; les helpers distincts traitent identité exacte des prévisions et minorants de paires. La sélection d’un chemin réutilise l’énumérateur de départs commun via un filtre, sans algorithme parallèle.

Une partition fixe le chemin courant d’un agent, ou conserve tous ses autres chemins autorisés. Elle est disjointe et exhaustive. Une contrainte temporelle relative ne concerne que deux chemins définitivement fixés. Les choix libres restent leurs minima unaires parmi tous les chemins autorisés ; les composantes fixées utilisent la même propagation des différences. Les clés des bandes incluent les deux identités de chemin. Les doublons sont supprimés seulement dans le masque de recherche : tous les champs du contrat de prévision sont comparés exactement, flottants bit à bit, et le premier indice source reste le représentant. Engine conserve et revalide ses contrats hôtes associés.

## Minorant admissible

Pour chaque paire, le helper part des premiers départs admissibles vis-à-vis des tiers. S’ils se heurtent, il cherche symétriquement la première différence relative libre. Ignorer les trous de départ ultérieurs et les autres bandes ne peut qu’abaisser ce coût de paire. Il retient le minimum sur tous les chemins autorisés. Le surplus positif sur le coût courant est additionné uniquement pour des paires sans agent commun : aucune dépense n’est comptée deux fois. Une feuille sans conflit a un surplus nul. Le cache borné appartient à une recherche immutable ; ses collisions de hash comparent les identités complètes et ne changent jamais la réponse.

La grille dyadique satisfait `4*M*2^ceil(log2(n))/g <= 2^52`, où M couvre dates, horizon et quantum. Elle couvre les timestamps et toutes les sommes/différences d’objectif/minorant ; le calcul utilise `ldexp`, sans `bit_ceil` débordant. Toute route hors garde conserve le catalogue complet dans le domaine général. Travail, allocations et replis conservent leurs budgets communs.

## Preuves

- Deux oracles indépendants : 256 problèmes fixes ×125 affectations et 256 catalogues ×1000 affectations ; chacun 240 coûts optimaux exacts et 16 impossibilités.
- Tests ciblés : identité des observations/capacités/terminal et zéros signés, collisions du cache de minorants, garde des 64 chemins et de la somme dyadique, anciens débordements/coûts/cycles.
- Contrats CBS historiques et 11 refus d’allocation passent ; catalogues 2/16/64 dans les deux sens passent.
- Undulating 16, original/édité, aller/retour : **4/4**, chaque fois **16 arrivées**. Aller : 1605 admissions, 12 668 889 expansions, coût 355,65625 s, séparation minimale 0,420314 m. Retour : 67 admissions, 1 800 744 expansions, coût 350,15625 s, séparation 0,440893 m. Plafonds inchangés : 4096 nœuds et 16 millions d’expansions.

Les sondes compilent les sources concernées contre l’archive cohérente du coordinateur. La validation commune suivante couvre les autres tailles et consommateurs. Aucun gain de temps mural n’est revendiqué.

`undulating-16.png`, inspectée, est générée exclusivement depuis les sorties natives conservées dans `undulating-16.csv.gz`. Une couleur par agent, carré au départ, cercle à l’arrivée, projection xy à échelles communes et séparation mesurée en 3D. Rejeu du rendu : `python tools/visualization/render_cbs_domains.py <csv.gz> <log> <png> --scene Undulating`.
