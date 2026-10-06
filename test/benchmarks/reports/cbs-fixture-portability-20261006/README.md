# Deux refus GCC dans les fixtures CBS

LINT-002 / PLAN-001, **6 octobre 2026**, Windows x86_64 / GCC13 / Release.
Le build strict des contrats CBS refusait deux anciennes fixtures : la copie
des paires d'une boucle structurée et le paramètre `memory` masquant un membre
hérité. La boucle emprunte désormais sa paire ; le paramètre devient `resource`.
Les comportements, quotas, warnings et seuils restent identiques.

## Trois catégories vérifiées

1. **Refus reproductibles** : compilation originale refusée avec les deux
   diagnostics attendus, puis compilation corrigée sous les mêmes options.
2. **Anciens contrats indépendants** : trois layouts de contraintes sans clone,
   propriété du stockage retenu, limites agents/points et refus d'allocation.
   Exécutable dédié construit depuis les deux fixtures et le service mémoire
   partagé ; contrôles actifs sous `NDEBUG`. Première tentative de lien sans
   le service mémoire refusée et conservée, puis producteur corrigé.
3. **Consommateurs Windows réels** : build Studio et contrats de domaine,
   CTest CBS de domaine passé ; launcher `tools/editor/run.ps1` 3/3 : compilation
   et capture, import depuis un chemin avec espaces, binaire absent refusé.
   Les deux captures ci-dessous ont été inspectées.

![Scène initiale](build.png)

![Scène importée](skip-build.png)

La construction complète contient aussi l'extraction du contrat de sélection
relative encore en cours de qualification ; elle n'est pas la preuve isolée
de ces corrections. Le témoin dédié ci-dessus ne dépend pas de cette nouvelle
stratégie. Aucun ticket clos, aucune qualification globale ou session longue.
`summary.json` décrit les commandes et sources ; `evidence.zip` conserve les
refus, fixtures, logs et captures, vérifiés par CRC et SHA-256.
