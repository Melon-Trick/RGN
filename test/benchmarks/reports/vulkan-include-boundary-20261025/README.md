# Frontière conditionnelle des imports Vulkan

Sous LINT-002/ARCH-001, le 25 octobre 2026, base `c26e23b5` : les douze imports
de `vulkan_field.cpp` sont placés sous son garde Vulkan existant. Les méthodes,
leurs positions de ligne, les modes, le shader et les réglages restent inchangés.
La variante de refus `vulkan_unavailable.cpp` conserve son garde complémentaire.

## Quatre catégories de preuves

| Catégorie | Résultat et portée |
| --- | --- |
| Contrat de source et dépendances | Déplacement exact du garde et indentation des imports ; aucune ligne de méthode modifiée. Headers Khronos v1.3.295 récupérés depuis l'archive dont le SHA-256 était déjà enregistré dans le manifeste du shader. Treize fichiers nécessaires, environ 1,1 Mo ; aucun SDK installé. |
| Matrice des drapeaux | Drapeau absent, zéro et un, avant/après, sous GCC Windows/Linux. Les cinq états compilables gardent leurs objets identiques. Vulkan activé : prétraitement identique sur les deux OS. Désactivé : plus aucune déclaration importée dans cette unité vide. |
| Analyse stricte | Linux/Clang22 : 12 diagnostics avant pour chacun des deux états désactivés, zéro après ; l'état activé passe avant et après. Politique inchangée, warnings fatals conservés. |
| Consommateurs configurés | 25 contrats incrémentaux et Gradle/FFM/publication par OS, soit 50 contrats. Les deux archives natives complètes et leurs 427 membres par OS restent identiques ; 193 headers publics et trois fichiers de configuration gardent leurs hashes. |

Les objets activés Linux sont compilés seulement pour la comparaison ; les
deux arbres SDK courants restent configurés sans Vulkan. Leurs archives complètes
identiques conservent les campagnes précédentes dans leur périmètre daté ; aucun
benchmark inchangé n'est répété. Aucun gain de temps de compilation n'est mesuré.

## Refus Windows activé conservé

**La compilation Vulkan activée Windows échoue déjà avant le correctif** :
le cast de `FARPROC` vers `PFN_vkGetInstanceProcAddr` dans le chargement de symbole
est refusé par `-Werror=cast-function-type`. Le même diagnostic est conservé
octet par octet après déplacement du garde ; le prétraitement activé est également
identique. Ce refus n'est ni un passage ni un backend Windows qualifié.
Le traiter ensuite sous LINT-002/ARCH-001/PLAN-001 en réutilisant le contrat de
conversion typée déjà employé par le chargement de plugins, sans désactiver
le warning. Aucun nouveau ticket artificiel n'est créé.

Le premier lancement du compilateur Windows avait échoué sans sortie avant
l'ajout explicite de son dossier MinGW à `PATH`. Les trois sorties et le driver
initial restent dans `preparation/` du ZIP. Une première indentation des imports
gardés est également conservée avant le passage final ; aucune méthode n'a changé.

## Architecture et limites

`IBatchBackend` reste le contrat des implémentations CPU/Vulkan ; sa composition
et ses refus de capacités sont inchangés. Les spans restent empruntés à `solve`,
le budget retenu appartient au backend et les contrôles restent synchrones. Aucun
nouveau candidat, certificat, droit d'admission, événement ou propriétaire
d'exécution n'est créé. Le déplacement des imports ne change aucune publication.

Le [relevé Linux configuré de départ](../native-static-inventory-20261025/README.md)
avait 65 fichiers en refus. Après les [21 sources de dépendances](../production-dependencies-20261025/README.md)
et ce fichier, **43 autres refus de cette base** restent à qualifier : quatre
sources de production et 39 fixtures. Cela ne constitue pas un nouveau scan global.
Le refus Windows activé découvert ici reste distinct de cette base. Ni exécution
GPU réelle, ni shader régénéré, ni conformité globale architecture/GUI/CPU n'est
qualifiée. `remaining` reste ouvert : **120 validés / 102 ouverts**.

```text
python test/benchmarks/reports/vulkan-include-boundary-20261025/verify.py
python test/benchmarks/reports/vulkan-include-boundary-20261025/verify.py --check-source --check-build --check-headers
```

La seconde commande dépend des sources, builds et headers locaux de la date
qualifiée ; les SDK restent réutilisés. L'archive téléchargée a été retirée après
extraction vérifiée des headers minimaux. Les grands prétraitements ont été hashés
en mémoire, sans nouvelles copies persistantes du SDK ni des sorties développées.
Les reçus sont publiés par `tools/editor/campaign/evidence.py`.
Le staging exact est ensuite retiré après comparaison de ses 101 membres :
[1 616 358 octets Windows](retirement-windows.json). Quatre scratchs WSL terminés
sont retirés après comparaison intégrale avec leurs miroirs conservés :
[867 454 octets Linux](retirement-linux.json), sans contraction du VHD déduite.

[Qualification et limites](qualification.json) · [Preuves](evidence.zip) ·
[Source Khronos épinglée](https://github.com/KhronosGroup/Vulkan-Headers/tree/v1.3.295).
