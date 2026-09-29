# Refus de capture Ground — PLAN-001

L'appel direct à `GroundNavigationProvider::captureRoutingGraph` traduit un
refus d'allocation en `budgetExceeded`, sans publier de graphe partiel.
Le wrapper de routage retenu gérait déjà ce refus ; son contrat reste identique.

Le contrat ajouté appelle directement le provider avec un budget de **1 octet**
et exige un résultat typé, un graphe absent et une charge mémoire revenue à zéro.
La suite conserve ensuite le budget positif, la rétention/libération et les
politiques de requête existants. Trois tests passent, dont les corpus externes
Dungeon/Undulating, mondes édités et parcours inverses.

Les noms exacts, sorties et temps figurent dans [validation.json](validation.json).
Le périmètre concerne le refus du budget de capture ; il ne certifie pas tous
les postes mémoire de Ground ni toute panne d'allocation du processus.
