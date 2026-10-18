# Guidance stationnaire : exécution Linux — 18 octobre 2026

Le contrat public ABI1.130 est désormais exécuté par C11 et Java FFM sous Linux
x86_64. Les quatre jeux C/Java Windows/Linux ont les mêmes statuts, compteurs et
288 points float32 bit à bit sur 72 cas. La publication Java locale passe.
Ce lot ne compose pas encore la guidance dans Studio et ne déclare aucune arrivée.

## Périmètre et identités

Sources natives, C, Java et configuration : `cf3f2d39d55b363650116717ce375d3c6ad173b4`,
sans modification de ces sources pendant la qualification. Build actuel
`build/Linux/editor-headless`, GCC13 Release, warnings-as-errors, CPU/headless ;
la configuration exacte est dans les reçus. Les 445 tests enregistrés ne sont
pas une campagne globale exécutée : 51 sont sélectionnés initialement.
Le SDK partagé est reconstruit depuis ce checkout, sans substitution d'objets.

Les modifications concernent uniquement l'outillage, sa fixture et le suivi :
isolation facultative des sorties/cache de projet Gradle, et entrées temporaires
des tests de mutation. L'auditeur de production, le noyau, les ABI, budgets,
défauts, seuils et timeouts restent inchangés. Les binaires Linux et trois JARs
sont gelés hors Git avec SHA-256 dans `linux-binary-identity.json`.

## Cinq catégories de validation

1. **Natif et consommateurs** : build complet des cibles sélectionnées, puis
   50/51 contrats Linux passants. Cela couvre les corpus Recast Dungeon/Undulating,
   providers/incrémental Ground/Surface, contrôleurs, intentions, formations,
   rétention du terrain et transactions Studio au repos. Le seul échec est le
   timeout du garde de parité Java ; les rapports bruts sont conservés.
2. **C ABI et refus** : fixture C11 exécutée, 72 variantes géométriques et ses
   17 contrôles/refus ; annulation, quotas, stamps, exceptions, sorties intactes
   et libération du ledger restent vérifiés. Layout courant, préfixe1.7 et registre
   des560exports passent. ABI1.130, aucun changement de record ou de transport.
3. **Java/FFM/publication** : une seule invocation Gradle `check nativeTest build
   verifyPublication`, 16 tâches exécutées, suite FFM complète et publication
   locale passantes. Sorties et cache de projet sous `/home/riege/rgn-java-current-linux`,
   cache de dépendances de l'hôte conservé. Les 3 751 chemins Windows, tailles et
   mtime_ns restent identiques ; ce contrôle de métadonnées n'est pas un hash de
   chaque fichier Windows. Aucun second compilateur Java autonome n'est utilisé.
4. **Parité observée** : trois échelles × quatre rotations × deux ordres × trois
   stratégies CPU, décalages corporels non nuls. 72 cas et288points par port,
   compteurs/statuts et tous les bits float32 identiques entre les quatre jeux.
   Le stdout C complet est capturé séparément, car CTest tronque les sorties
   passantes. Aucune observation n'est reconstruite depuis une sortie tronquée.
5. **Garde et outillage** : cinq CTests finaux passent, garde15,0424s sous délai60s
   inchangé ; neuf tests de la fixture passent aussi sous Windows en16,533s.
   Les six tests du runner passent ; la suite élargie d’outillage Windows
   passe ses160tests après restauration de Ninja dans le PATH de ce seul processus. Les sept anciens tests sont conservés :
   six corps de tests de mutation sont AST-identiques, l'assertion originale du
   contrat courant reste présente. Deux tests ajoutés détectent un changement de
   fichier et l'apparition d'un nouvel adaptateur entre deux audits. Le dernier
   ajout documentaire de complexité garde un AST identique à la fixture validée.

## Cause du timeout et coûts

Le premier garde expire à60,0323s dans la campagne à quatre workers, puis
à60,07s avec un seul worker. La concurrence ne suffit donc pas à l'expliquer.
Les mutations relisent et redécouvrent le corpus du checkout partagé pour chaque
audit. Un échantillon `/proc` montre environ24,9Mo/9350lectures pour5,18s CPU :
ce relevé ponctuel suggère un coût d'accès au système de fichiers, sans profiler
ni attribuer un gain au solveur.

La fixture commence par un **audit obligatoire du dépôt réel**, en capture tous
les textes effectivement consommés, puis matérialise ces entrées sous un répertoire
temporaire. Les mutations utilisent cette copie, supprimée par le cycle de vie du
test. L'audit de production n'a aucun cache persistant ajouté ; il relit ses données
et redécouvre les fichiers à chaque appel. Les deux nouvelles régressions vérifient
ces propriétés sur des fichiers réellement modifiés/créés dans la copie.

Pour A audits, F fichiers et S caractères, les lectures du checkout partagé
passent d'O(A·S) àO(S). Les analyses et lectures temporaires restent d'O(A·S),
la découverte d'O(A·F). Le pic de données Python reste O(S+F) ; la copie ajoute
O(S+F) de stockage temporaire. Copie, parsing, allocations et nettoyage ne sont
pas O(1). Le commentaire propriétaire détaille mécanisme, hypothèses et coûts.
Les mesures censurées par timeout ne permettent pas de calculer un facteur de
gain général. Aucun gain CPU de navigation ni nouvelle borne RSS revendiqué.

Les deux campagnes négatives restent archivées ; la tentative initiale de
métadonnées Git a été arrêtée avant compilation. Les lectures Git suivantes
utilisent Git Windows via un shim WSL local, sans changer le format du dépôt.
Une erreur de chemin dans le nouveau test de fraîcheur, corrigée avant le passage
final, et l'absence de matplotlib dans le Python Windows restent signalées.
L’essai élargi d’outillage sans Ninja dans le PATH conserve ses onze échecs
d’amorçage CMake ; les tests sont inchangés et la suite finale passe après
restauration du chemin Ninja de l’arbre Windows configuré.
La figure a ensuite été produite par le renderer du dépôt sous WSL et inspectée.

![Observations Linux C11 et Java](parity.png)

Bleu=C11, croix orange=Java FFM Linux ; projection XY des ancres, mêmes échelles.
Les expansions/paires sont des compteurs, pas des durées. Aucun mouvement corporel
ou comportement d'arrivée n'est simulé par cette image.

## Reproduction et limites

`run_r2.py` conserve la politique initiale : mêmes51tests que le scope public,
seule la cible GUI `rgn.editor` est omise dans cet arbre headless. `run_r3.py`
reproduit le timeout isolé ; `run_r4.py` exécute les cinq frontières ciblées avec
`--jobs 1 --publication --java-build-dir /home/riege/rgn-java-current-linux`.
Politiques, commandes, init Gradle et rapports sont dans l'archive. Le build
vérifie ses dépendances à chaque fois. `compare_runtime.py` compare les quatre
jeux ; `freeze_linux.py` identifie les artefacts réels. Les observations Windows
proviennent du [lot public précédent](../stationary-guidance-public-20261018/README.md).

La navigation n'a pas changé : aucune nouvelle campagne chronométrée des21benchmarks,
flamme de solveur ou campagne sanitaire n'est revendiquée pour ces changements
d'outillage. Leurs preuves datées restent dans leurs rapports. Le passage de
50 contrats initiaux puis cinq ciblés ne requalifie pas tout le projet.

Prochaine action : composer la guidance publique dans Studio avec permission
distincte, freinage, observations retenues, fitting/certification corporelle et
publication protégée. Deux capsules lentes, autres blocages Ground, corps mixtes,
physique hôte et autres chantiers restent ouverts. PLAN-001/ARCH-001/REG-002/PUB-001
restent partiels. Les huit grands optimums exacts CBS restent hors critères de
clôture selon le périmètre accepté ; ils ne sont pas déclarés résolus.

[Archive vérifiée](validation.zip) : 403495 octets ; SHA-256 `8b0a11b080013744a6cfb3ada977d8d4f1377d3025b0f10a550bd6cfae92b1d6`. Chaque entrée est vérifiée par manifeste.
