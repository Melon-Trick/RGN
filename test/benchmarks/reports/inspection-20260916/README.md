# Inspection commune — 16 septembre 2026

Contrat [documenté](../../../../docs/navigation_inspection.md), ABI 1.33 et
adaptateurs Ground/Volume/Surface, Engine, streaming et repères mobiles.
Le rendu et les rapports utilisent les mêmes snapshots natifs. Les tests
vérifient limites 0/1/3, trois échelles, mutation/échec de reconstruction,
boîtes tournées, identités des tuiles, scène mixte et rétention désactivée.

Implémentation : `45f9252d` (contrat et API), `16b2c8e7` (éditeur),
`ea532025` (phase de mesure debug commune). Le dernier ajustement de mesure
passe son [rejeu mixte](timing-contract.log) et son [lint](timing-tidy.log).

| Validation | Résultat |
| --- | --- |
| [Windows complet](windows-final.log) | 134/135 ; seul `editor-reports` échoue sur le saut historique hors portée |
| [Windows minimal](minimal-final.log) | 75/75 sans Ground/avoidance |
| [Derniers contrats ciblés](inspection-contracts.log) | Inspection native/C, scène mixte, parité Java, defaults et exports passent |
| [Java complet](java-full.log), [minimal](java-minimal.log) | Suite FFM réelle et layouts ABI passent |
| [Spotless, compilation et Javadoc strictes](java-quality.log) | Passent |
| [Parité déclarative](java-parity.json) | 138 entrées C/Java, cinq politiques avoidance, requête et cinq calques d'inspection |
| [Clang-tidy](clang-tidy.json) | 25 unités modifiées, aucun diagnostic retenu |
| Linux | Deux contrats d'inspection ciblés passaient avant la dernière extension streaming ; suite globale interrompue par des attentes WSL bloquées, pas de passage global revendiqué |

Les [échecs Windows initiaux](windows-initial.log) conservent les oublis d'exports
et d'initialiseurs ABI. Les six nouveaux exports ont été ajoutés au contrat
append-only. Les trois initialiseurs structurels sont classés dans le baseline ;
la limite de capture provient du schéma généré C++/C/Java. Aucun ancien seuil
fonctionnel ou de performance n'a été modifié. Le [premier SDK minimal](minimal-initial.log)
échouait dans une fixture CMake faute de `nmake` ; son cache générateur a été
recréé avec Ninja, puis les 75 tests ont été rejoués.

## Blocage Linux et performance

Le [journal interrompu](linux-blocked.log) et les piles du
[test Engine](linux-engine-stall.log) et de [javac](linux-javac-stall.log) sont
conservés. Le test Engine attendait dans `nanosleep`, avec workers en attente ;
ce diagnostic n'établit pas à lui seul la cause racine. Ubuntu a été arrêté
après reconfirmation utilisateur ; sa relance WSL restait bloquée à ce stade.
Les [clients de lancement identifiés](linux-bootstrap-blocked.json) ont été annulés
pour éviter une campagne différée non surveillée. Une nouvelle autorisation
d'arrêt complet de WSL est demandée, car elle concerne aussi Docker.
La campagne comparative complète n'est donc **pas validée** pour ce lot.
Les 21 contrats benchmark Windows passent dans la suite complète, sans constituer
un comparatif de temps ou de ressources avant/après.

Commande prévue après récupération, référence vérifiée `4f1eb070a81bd4375facf446e6aa34843a4a7a60` :

```sh
build/visual-venv/bin/python tools/test/run_native_regression.py \
  --policy tools/test/regression/profiles/native-all.json \
  --reference-build build/steering-reference-build \
  --candidate-build build/port-regression-candidate-build \
  --output /tmp/bts-inspection-regression --jobs 2
```

## Duplication

[Tree-sitter](method-duplication-summary.json) : 894 fichiers, 4 990 méthodes,
aucun corps exact de production d'au moins 30 tokens détecté. Les 100 fichiers
avec erreurs de parsing restent explicitement listés. [PMD CPD](cpd-summary.json)
conserve ses groupes positifs et les seuils de 100 tokens. Le recouvrement
libclang et la revue exhaustive actualisée restent à faire : ceci ne remplace
pas le précédent audit approuvé et ne revendique pas zéro duplication global.

Les rapports détaillés reproductibles restent sous `build/inspection-duplication` :

```powershell
build/inspection-audit-venv/Scripts/python.exe tools/lint/audit_method_duplication.py --output build/inspection-duplication/methods
build/inspection-audit-venv/Scripts/python.exe tools/lint/run_cpd_audit.py --pmd-home build/duplication-tools/pmd-bin-7.27.0 --java C:/Users/vriegert/.jdks/ms-25.0.3/bin/java.exe --output build/inspection-duplication/cpd
```

## Captures du rendu natif

Violet : cellules occupées. Turquoise : triangles navigables Ground. Les coordonnées
et les proportions sont celles de la scène, sans exagération verticale.

![Raster Ground et relief reconstruit](ground-raster.png)

![Voxels Flight ; capacités propres à l'agent sélectionné](flight-raster.png)

Scènes créées par `beyond-the-stars.editor-tests` (fixture externe Recast), puis
calques sélectionnés dans leur JSON. Captures avec le véritable exécutable :

Données retenues compressées : [Ground](ground-scene.json.gz),
[Flight](flight-scene.json.gz), [rapport natif mixte](mixed-native-report.json.gz).

```powershell
build/Windows/native-dev/tools/editor/beyond-the-stars.editor.exe build/inspection-scenes/ground-raster.json --view navigation --capture build/inspection-ground.ppm
build/Windows/native-dev/tools/editor/beyond-the-stars.editor.exe build/inspection-scenes/flight-raster.json --view navigation --capture build/inspection-flight.ppm
```

Les données d'inspection sont visuelles ; elles ne certifient pas la physique.
ARCH-001 reste ouvert pour l'inventaire transversal, le travail/scratch de capture
et les corridors volumiques. Le ticket du saut historique reste ouvert également.
