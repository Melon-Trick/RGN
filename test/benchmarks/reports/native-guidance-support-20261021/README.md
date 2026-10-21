# Support géométrique de préparation dans le noyau natif

Qualification du 21 octobre 2026, parent `e3c71123`, PLAN-001 / ARCH-001.
`StationaryGuidanceSupport` appartient désormais au module natif `motion/control/guidance`.
Studio conserve sa composition de récupération et utilise ce support à travers
les contrats `TrajectoryConstraint` et `ClassifiedTrajectoryQueries` existants.
L'ancienne implémentation et son header Studio sont supprimés.

Le déplacement est exactement reproduit depuis les deux fichiers du parent,
avec seulement le namespace, l'include propriétaire, le retrait du `using` devenu
inutile et le formatage. Aucun algorithme, réglage, défaut, budget ou ABI public
n'est modifié. Les dépendances directes du test sont nettoyées séparément des
corps de ses assertions. Cette extraction ne livre pas la préparation collective
des neuf grands refus Ground et ne ferme aucune case de `remaining.md`.

## Contrat et responsabilités

La composition fournit le terrain et le snapshot immuable des corps, non nuls,
le gabarit du mobile, la réserve et les crédits. Les contrôles sont capturés
avant les requêtes, admis au ledger et conservés par le support. Proposition et
fitting partagent les crédits cumulatifs ; l'exécution ne réinitialise pas les
compteurs. Les requêtes concurrentes ne sont annoncées qu'avec la capacité du
terrain. Aucun verrou n'entoure un callback terrain.

Le support ne choisit ni route, ni ordre, ni permission ; il ne publie aucun
mouvement. La transaction de récupération, la sélection des paramètres et la
publication restent dans leurs propriétaires. Le module natif ne dépend pas de
Studio, de son Runner, de son document ou de Jolt. Les signatures publiques
C++/C/Java et leur transport restent inchangés.

Pour B corps et F signaux, les coûts conservés sont O(B) pour le fingerprint
initial, O(F) pour la capture des contrôles et O(B + F) en stockage retenu, en
incluant le snapshot partagé des corps. Chaque corde parcourt au plus B corps,
avec O(B × (1 + F) + R) de travail local pour R reprises CAS et O(1) de scratch.
Le stamp reste O(1) plus le callback du terrain. Les allocations, la réclamation,
les callbacks, le routage et le fitting gardent leurs coûts distincts ; aucune
latence lock-free ni borne RSS n'est promise. Il s'agit d'une réorganisation,
sans amélioration asymptotique ou gain CPU revendiqué.

## Cinq catégories de validation

| Catégorie | Périmètre retenu |
| --- | --- |
| Conservation mécanique | Deux fichiers égaux après transformations déclarées et formatage ; références et résultats attendus gelés sous `mechanical/` |
| Frontières et compilation | Module natif et desktop Windows compilés ; propriété des headers, cycles privés et racines IDE vérifiés ; trois unités Clang/tidy et quatre fichiers formatés |
| Contrats et ports | 37 CTests Windows et 37 Linux ; guidance, réservations, préparation, actions, formations, intentions, continuation et Recast édité aller/retour ; suite Java FFM et publication locale par plateforme |
| Consommateurs historiques | Trois scènes conservées, aller/retour/ordre permuté, 3 600 frames chacune ; mêmes faits hors CPU entre les rapporteurs référence et candidat du même système |
| Ressources et benchmarks | Consommateur configuré de guidance sous Memcheck 3.27.1, aucune erreur/fuite ; 21 clients reliés au SDK courant identiques aux références qualifiées |

Les contrôles coûteux Windows `intent-step` et `stopping` prennent 117,34 s et
114,43 s sous leurs limites inchangées de 180 s. Les campagnes ne constituent
pas une qualification globale du Studio, de son GUI interactif, des autres
plateformes ou de l'architecture du projet. Les comparaisons historiques
excluent seulement neuf noms de champs CPU énumérés dans la preuve ; leurs refus, contacts,
routes, observations et limites restent comparés. Le code CLI conserve son
verdict : ses sorties 1/3 ne sont pas une certification physique.

Les 21 contrats absolus des anciens benchmarks sont hérités par identité des
exécutables finaux, sans nouvelle mesure comparative de temps. Leur rapport
original et leurs empreintes sont conservés. Le ledger vérifié ne devient pas
une mesure du RSS. Aucun nouveau profil CPU ou test de sanitizer complet n'est
revendiqué pour ce déplacement sans changement de calcul.

La première sélection privée sans tests a été refusée avant compilation par le
runner ; sa politique est conservée. La première revue du contrat relevait cinq
dépendances d'include, corrigées sans suppression de diagnostic. Les rapports
finaux portent le périmètre réellement construit et exécuté.
Le premier rendu manquait de géométrie debug : trois exports natifs à zéro frame
fournissent le terrain du même SDK et de la même scène, sans répéter les six replays.
La preuve inachevée du rendu initial est conservée. Memcheck libère les 9 177
allocations observées, sans erreur ni fuite.

## Image native et limites

![Trois rejeux historiques conservés](support-history.png)

Axes communs ; gris : terrain, bleu : route, orange : trace, croix rouge : premier échec.
Les compteurs sont des fins observées, sans les convertir en résolution du groupe.
Les neuf grands refus Ground restent ouverts. La préparation des trajectoires
doit encore tenir compte de l'ordre et des occupations futures, sous un grant
explicite, puis passer la certification collective et la publication atomique.
Le noyau CBS borné livré et les refus exacts conservent leur périmètre accepté.

## Vérification et rejeu

```powershell
python test/benchmarks/reports/native-guidance-support-20261021/verify.py
python test/benchmarks/reports/native-guidance-support-20261021/verify.py --current
python -m zipfile -e test/benchmarks/reports/native-guidance-support-20261021/evidence.zip build/native-guidance-support-replay
python tools/test/development.py --scope support-migration-qualified --policy build/native-guidance-support-replay/support-development.json --build build/Windows/editor --publication
```

Extraire dans un répertoire neuf. `--current` compare aussi les sources et le
SDK Linux configuré au lot retenu ; il cesse normalement de correspondre après
des changements ultérieurs. Les recettes Linux écrivent leurs résultats vivants
sous `/tmp` puis copient les artefacts terminés. Les clones de référence et les
objets réutilisés des benchmarks gardent leurs empreintes, sans nouvelle racine VCS.
