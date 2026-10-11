# Retrait de la façade de cache CBS — 11 octobre 2026

PLAN-001 / ARCH-001. Le header privé `relative_conflicts/cache.h` ne contenait
qu'un alias de `ReservationRelativeConflictStorage<>`. Il n'était plus utilisé
par la composition native ; ses quatre consommateurs de test utilisent désormais
le stockage commun directement. La façade est supprimée, sans alias de remplacement.
La carte des frameworks est actualisée. Le package reste utilisé et non vide.
Aucun algorithme, test, API/ABI C++/C/Java/Studio ou seuil n'est retiré.

Quatre catégories passées dans l'arbre Windows GCC13 Release existant :

| Catégorie | Validation |
| --- | --- |
| Contrats/cache/contacts | Tests de cache creux, contacts et index historiques conservés ; consommation directe de la même spécialisation |
| Exact/borné et consommateurs | `cbs-bounds` 21/21 via `tools/test/development.py`, avec composition/domaines, optimalité finie et consommateurs Studio |
| Corpus extérieur | `cbs-scale` 24/24 : Recast Dungeon/Undulating, catalogues, modifications et directions des contrats existants |
| Frontières/build | Garde des packages incluse dans les deux scopes ; GCC strict ; diff propre, chemin retiré absent des sources et documentation courante |

Le premier build a refusé TEMP inexistant ; ce refus est conservé. Après création
du répertoire temporaire, les deux scopes passent sans modification de source
ou de seuil. Les builds de ces deux scopes ont été lancés trop rapprochés ; leurs
rapports passent, mais ils ne constituent aucune mesure de performance.

L'inventaire préliminaire retrouve 175 headers CBS avant retrait, dont neuf
sans chemin d'inclusion depuis `native/src` dans ce scan. Huit ont encore des
usages de tests distincts et nécessitent une revue avant retrait ; ce scan seul
ne prouve pas qu'ils sont inutiles. Aucune suppression massive n'est certifiée.
Les dix grands bornés/216 arrivées et huit refus exacts restent les résultats
antérieurs : ce lot ne relance pas leurs campagnes ni ne débloque les exacts.

[Résultats](summary.json), [logs et rapports](evidence.zip), [empreintes](manifest.json).
