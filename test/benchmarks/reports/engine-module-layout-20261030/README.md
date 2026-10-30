# Module Engine sous modules/ — ARCH-001

Relocalisation depuis `edaa4f05`, le 30 octobre 2026. Les1831 fichiers de
`native/` appartiennent maintenant à `modules/rgn-engine`. Le dossier source
ancien disparaît ; CMake racine conserve explicitement le sous-arbre **binaire**
`native/`. Gradle compose toujours trois produits et le SDK reste autonome.
Studio sera déplacé séparément. Aucun algorithme, défaut, budget ou ABI modifié.

## Cinq catégories et limites

| Catégorie | Qualification conservée |
| --- | --- |
| Sources/ownership |1317 entrées C/C++ de production inchangées en LF.14 tests changent seulement l'include de `obj_mesh.h`, porté par leur target de support ; la probe Engine-setup possède son include directement. Frontières CMake et contrats de navigation conservés. |
| Outils/consommateurs |157 tests Python sélectionnés sur15 fichiers par OS :153 exécutés/quatre skips Windows,157 exécutés Linux. Inventaires, parité Java, schéma, gardes et adaptateur de comparaison ciblés ; aucune découverte globale. La sélection réelle du formatter PowerShell conserve les2094 mêmes fichiers après rebasage, sans formater le projet. |
| Build/SDK |Les six paramètres du cache et les outils sont conservés par OS ; recettes SDK/probe identiques après substitution du seul chemin source. Reconstruction nécessaire dans les arbres existants. Installation, compilation et exécution de deux consommateurs externes C/C++ passent par OS. Entrée Gradle Engine réelle Windows : succès et Ninja sans travail restant. |
| Contrats natifs/hôtes |Treize seuls CTests sélectionnés par OS. Douze passent ; le garde `motion-control-packages` refuse `ControllerIntent`. L'ancien garde exécuté explicitement sur les sources inchangées reproduit exactement ce refus : dette héritée, pas un passage. Le [correctif séparé](../motion-package-owner-20261030/README.md) réconcilie ensuite ce garde ; les douze autres contrôles ne sont pas répétés. API, ABI, exports, schéma/shader, package ownership, Engine-setup, Studio-port et Lab-agent-body passent dans leur périmètre. |
| Java/stockage |Smoke `JavaBindingSmokeTest` via le `nativeTest` Gradle existant par OS, sans second javac autonome ni suite FFM générale.1083 IDs/décisions de revue et164 entrées numériques inchangés, seuls préfixes physiques rebasés. Preuves originales et erreurs de préparation conservées ; sorties temporaires retirées selon `storage.json`. |

## Revue d'architecture

Le produit Engine possède C++/C ; les consommateurs utilisent ses contrats,
CMake choisit ses implémentations et Gradle orchestre les produits. Aucun
propriétaire de mouvement ni événement/autorité ne change. Les helpers de scène
restent hors SDK : les tests empruntent leur include par leur cible, sans copie.
Les en-têtes installés et exports restent indépendants des chemins du dépôt.
Le transport garde ses sous-packages ; les réglages continuent de venir du schéma.

Les noms logiques `native/` des workloads/revues restent stables, indépendamment
du chemin physique. Chaque révision de comparaison résout exactement un propriétaire
source, ancien ou courant ; absence/ambiguïté, contenu changé, workload manquant et
placeholder inconnu restent refusés. Les anciennes références ne sont pas réécrites.
Les décisions de revue ne sont ni réapprouvées ni soumises à un nouveau scan global.

Les mappings CI/IDE, génération, documentation et formatting suivent les sources.
Aucune exécution distante de CI ou d'IDE, scène Studio graphique, campagne Recast,
CBS ou performance globale n'est déduite. Les deux hôtes directs ne prouvent pas
la fermeture des dettes physiques. Le refus hérité du garde motion est conservé
dans les JUnit ; ne pas présenter les treize CTests comme tous verts dans ce lot.

## Preuves et reprise

`evidence.tar.xz` conserve les inventaires avant/après, inputs modifiés, recettes,
outils, reçus natifs/Python/interop, contre-exemple hérité et erreurs initiales.
Le tableau `outcomes.png` est dérivé de ces résultats et inspecté ; ses ratios
ne qualifient que les sélections indiquées. Aucun arbre SDK complet de retry créé.

```powershell
python -B test/benchmarks/reports/engine-module-layout-20261030/verify.py --check-source
```

Le mode par défaut vérifie les preuves archivées ; `--check-source` exige les
inputs exacts de cette qualification, pas ceux d'un futur correctif.
Remaining128/222,11 tickets actifs ; aucune case close par la relocalisation.
