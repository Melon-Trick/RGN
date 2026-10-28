# Frontière de compilation de la collision Studio

ARCH-001 / KIN-001 / REG-002, 28 octobre 2026. Base
`1ba898060ecfab4c83366035dcdf5a252a7fe6d8`. Ce lot retire la définition complète
de `BodyAudit` des façades `Runner`, `ActionTrajectory` et `ground_motion`.
Leurs références et propriétaires partagés utilisent les déclarations opaques ;
les implémentations de requêtes incluent leur propre contrat complet.

Le point de composition de `Runner::planLeg` garde ce contrat complet dans son
`.cpp` et nomme l'emprunt avec la même catégorie `BodyAudit&` qu'auparavant.
Le constructeur de session continue de recevoir sa référence constante ; ni
propriétaire, ni durée de vie, ni publication n'est transféré par ce nom local.
Les cinq rôles de navigation restent dans leurs propriétaires existants ;
aucun nouvel Engine, backend, événement, mode ou chemin d'exécution.

Le commentaire du garde arithmétique précise aussi ses coûts : aucune allocation
sur le chemin de succès, construction d'exception et coûts Jolt séparés.
Aucun calcul, réglage, budget, tolérance, format ou ABI native/Java modifié.
Ce découplage concerne la propagation d'une modification du contrat de collision,
pas la vitesse d'un solveur ni un gain mesuré de temps de build global.

Les graphes mesurés sont ceux des seules cibles ci-dessous, avec les outils et
options CMake/Ninja déjà configurés. Aucun checkout ou SDK de référence ajouté.

| Contrôle | Windows | Linux |
| --- | --- | --- |
| Cibles directes | contacts, support Ground, consommateur Runner/ImGui | contacts, support Ground |
| Objets propres sélectionnés | 120 | 96 |
| Dépendants de `body_audit.h` avant → après | 64 → 14 | 52 → 14 |
| Dont objets de production avant → après | 61 → 12 | 50 → 12 |
| Objets comparés identiques octet par octet | 120/120 | 96/96 |
| Probes de headers avant/après | 3 + 3 | 3 + 3 |
| CTests finaux sélectionnés | 3 | 2 |

![Dépendances mesurées](dependencies.png)

Orange : référence ; bleu : version retenue. Même axe pour les deux graphes.
Les autres cibles, objets et configurations du projet ne sont pas qualifiés par
ces nombres. Les 50/38 dépendances retirées limitent les invalidations futures
du header ; aucun pourcentage de gain CPU ou de réduction du build complet.

Les probes compilent chaque façade seule, constatent `BodyAudit` complet dans
la référence puis opaque dans la façade retenue, et vérifient que l'inclusion
explicite de son API rend les requêtes accessibles. Tailles identiques dans les
probes de chaque OS : Runner 2 992, trajectoire 40, propriétaire partagé 16 octets.
Cela ne qualifie pas d'autres options de compilation ou plateformes.

Les régressions restent celles des consommateurs directs : contacts historiques,
204 refus de données, 72 variantes de support par OS, et sélection/publication
ImGui sous Windows. Les scopes explicites `studio-body-support` et
`studio-body-shape-ui` sont conservés. Le build de référence Windows actualise
seulement ces cibles avant comparaison ; Linux réutilise les objets et contrats
du correctif précédent. Aucun corpus Recast, benchmark, suite native générale
ou Java relancé. Les contrôles stricts des trois adaptateurs et du point de
composition sont conservés séparément.

L'essai de façades opaques sans définition complète au point de composition
est conservé mais exclu : sous GCC Linux, `runner_behavior.cpp.o` était différent
(60 968 → 61 000 octets, `.text` +64 octets). La reconstruction d'un seul objet
avec les anciens headers retrouve exactement l'empreinte de référence ; les
sections, symboles et désassemblages sont retenus. Une inclusion complète locale
rétablit également cette empreinte. L'inclusion seule échoue ensuite au lint
d'usage direct ; l'emprunt nommé et typé résout ce constat sans suppression de
lint et retrouve la même empreinte. On ne revendique pas le mécanisme précis
d'optimisation interne de GCC à partir de ce seul constat contrôlé.

La première reconstruction a été interrompue par un contrôle trop strict de la
précision des dates WSL ; les contenus finaux ont été reconstruits et vérifiés
par empreinte. Le script corrigé restaure tous les contenus avant de contrôler
les résultats. Les compilations/tests finaux reprennent ensuite la version
retenue. Un lancement de revue au statut shell incorrect est aussi exclu ; son
diagnostic d'inclusion inutilisée est conservé, remplacé par la revue Python
structurée du véritable emprunt. Aucun de ces essais ne compte comme passage.

`qualification.json` et `evidence.tar.xz` conservent sources, commandes, graphes
Ninja compressés, hashes de tous les objets sélectionnés, probes, reçus et essais.
Les binaires complets ne sont pas dupliqués ; seuls les petits objets du contrôle
ciblé sont conservés. L'archive vérifiée fait 447 876 octets ; 8 256 608 octets
logiques de scratch Windows sont retirés, ainsi que 1 039 822 octets des deux
campagnes Linux et les temporaires des helpers à leur sortie. Builds courants
conservés, aucune contraction du VHD revendiquée. [Rétention](storage.json).
Vérification :

```text
python test/benchmarks/reports/collision-header-boundary-20261028/verify.py --check-source
```

Les contacts physiques, les mutations en vol et les autres dettes d'architecture
restent ouverts. Aucune qualification globale ou clôture de physique déduite ;
**128/222**, soit **94** actions ouvertes.
