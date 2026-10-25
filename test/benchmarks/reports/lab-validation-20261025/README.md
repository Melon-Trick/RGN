# Lab optionnel : analyse propre, trois contrats fonctionnels en échec

Lot LINT-002/REG-002/ARCH-001 du 25 octobre 2026, source `577b97a2`.
Les **neuf fichiers Lab/benchmark et leurs douze recettes Linux passent sans
diagnostic**. Cela couvre les six dernières sources absentes de l'inventaire
principal, plus les trois sources partagées avec Studio et leurs nouvelles
recettes. Avec les [cinq consommateurs installés](../sdk-consumer-qualification-20261025/README.md),
les onze sources initialement hors base sont couvertes dans ces configurations.

Les parcours fonctionnels donnent **10/13 passages par OS**, avec les mêmes
trois échecs présents dès le premier rejeu. Les douze destinations Lab sont
atteintes par OS ; cela ne suffit pas à valider leurs autres critères.
Les refus restent ouverts sous REG-002, avec les entrées, sorties et seuils
d'origine. Aucune source C++/CMake, aucun comportement de navigation, défaut, budget ou ABI
n'est modifié. La date d'introduction et la cause de ces échecs ne sont pas
attribuées par ce lot.

| Critère refusé | Windows et Linux | Attendu conservé |
| --- | --- | --- |
| `dynamic_interception` : replans refusés | 6 | Au plus 5 |
| `megalabyrinth` : clearance minimale | 0,093317 m | Au moins 0,2 m |
| `narrow_tunnel` : clearance minimale | 0 m | Au moins 0,3 m |

![Mesures natives et critères conservés](refusals.png)

Barres : mesures des résumés natifs ; pointillés rouges : seuils inchangés.
Les deux panneaux en mètres utilisent la même échelle. L'image est générée depuis
les données natives puis inspectée ; aucun parcours
n'est recalculé pour la produire. Son producteur exact est figé dans [render.py](render.py),
pour rejouer ce format de preuve sans ajouter un consommateur permanent au Lab.
Matplotlib 3.6.3 déjà installé sous Linux est
utilisé ; la dépendance est absente du Python Windows. Aucune installation de
paquet ni qualification générale des dépendances graphiques n'est revendiquée.

| Catégorie | Preuve conservée |
| --- | --- |
| Configuration et couverture | Vrais propriétaires CMake, option locale `RGN_BUILD_LAB=ON` dans les arbres existants. Les 843 anciennes recettes Linux restent identiques ; neuf s'ajoutent, soit 820 sources/852 recettes dans la base principale. Ce rapprochement complète le relevé daté, sans nouvelle analyse globale. |
| Analyse et immutabilité | Neuf analyses Clang22, douze recettes effectivement observées ; politique racine inchangée, 1 781 empreintes de sources/headers revérifiées et quatre bibliothèques SDK/C identiques octet par octet. |
| Parcours natifs | Treize commandes issues du catalogue CTest par OS : douze scénarios Lab et le catalogue avoidance-smoke. Propriétés/limites de 60 s conservées ; sous Linux seule la destination des rapports est déplacée sous `/tmp`. Aucun fixture, verrou ou dépendance de test n'est omis. |
| Outillage et reprise | Scope `tools` de `development.py` : 208 tests recensés, 204 passages et quatre skips conservés. Les secondes demandes de build avec le CMake du cache ne compilent rien ; onze objets/produits par OS restent identiques. |
| Rétention | Archive relue et vérifiée, producteurs et refus de métadonnées conservés ; rapports originaux et miroirs fermés retirés, builds et sources conservés. |

Le premier rapprochement lisait à tort `[1/1]`, index du fichier Clang, comme
index de recette. Son producteur et son refus sont conservés ; le vérificateur
lit maintenant les vrais marqueurs `(1/2)` et `(2/2)`, sans relancer l'analyse.
L'ancien vérificateur de l'inventaire refuse aussi correctement le mode
`--check-source` avec la nouvelle base : il exige son hash exact. Il reste
inchangé ; son refus est conservé. La présente réconciliation vérifie séparément
les 1 781 empreintes et l'identité des 843 recettes précédentes, puis les neuf
recettes ajoutées. La preuve archivée précédente et celle des consommateurs
installés passent leurs contrôles respectifs.

Le build Windows initial a recompilé des dépendances après passage du chemin
long du compilateur à son alias 8.3 dans les commandes générées. Remplacer
uniquement cet exécutable dans la commande courante restitue exactement son
ancien hash Ninja ; les deux chemins désignent actuellement un binaire identique.
Le [format Ninja 1.12.1](https://github.com/ninja-build/ninja/blob/v1.12.1/src/build_log.cc)
explique cette identité de commande. Les bibliothèques SDK terminées gardent
leurs octets. Le cycle de stockage et AGENTS imposent désormais de réutiliser
`CMAKE_COMMAND`/`CMAKE_MAKE_PROGRAM` du cache hors migration d'outillage explicite.
Les demandes de build suivantes ne font aucun travail, sous les mêmes critères.

Temps mur conservés : configuration/build Windows 33,47/969,20 s ; Linux
1 062,89/94,32 s. Le build Linux compile seulement les neuf unités optionnelles
et lie deux programmes. La demande sans compilation prend 0,81 s Windows et
66,22 s Linux, avec vérification des globs. Aucun gain CPU du moteur n'est déduit.

L'archive contient **238 fichiers**, **34 302 776 octets décompressés** pour
**6 086 995 octets**. Retraits vérifiés : **79 888 024 octets Windows** et
**15 628 686 octets Linux logiques**, dont deux scratchs `/tmp`. Les exécutables
et objets courants restent réutilisables ; aucun nouveau clone SDK/source,
aucune suppression de worktree et aucune réduction NTFS/VHD revendiquée.

```text
python test/benchmarks/reports/lab-validation-20261025/verify.py
python test/benchmarks/reports/lab-validation-20261025/verify.py --check-source --check-build
```

Le second mode exige les sources et binaires de cette qualification. Les autres
portées statiques Windows, headers système, Studio/Java et Vulkan complet
restent ouvertes ; le catalogue avoidance-stress n'est pas rejoué. Ce lot ne
qualifie pas globalement navigation, physique, mémoire, architecture ou CPU.
**120 cases validées / 102 ouvertes**, onze tickets actifs, aucun clos.
Prochaine action : diagnostiquer les trois refus Lab dans les propriétaires
existants de préparation, suivi, physique et replan avant toute modification ;
rejouer ensuite les treize contrats par OS sans relever leurs seuils.

[Qualification](qualification.json) · [Preuves](evidence.zip) ·
[Cycle de vie du stockage](../../../../docs/storage_lifecycle.md).
