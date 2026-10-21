# Publication des mouvements par frame Studio

Lot ciblé du **21 octobre 2026**, référence `e7dd9908`.
Le Runner prépare toutes les observations corporelles dans un scratch possédé,
admet la capacité nécessaire aux traces, puis synchronise le solveur. Il ne publie
les poses, métadonnées de mouvement, propositions consommées et nouveaux points
qu'après la dernière synchronisation réussie, sans allocation ni callback.
Les getters et callbacks de synchronisation observent donc la même ancienne frame.

Le témoin de référence rejoue l'ancienne boucle Runner avec son composant gelé :
le refus du second acteur laisse deux poses modifiées (`legacy_actor_pose_prefix=2`).
Le nouveau contrat conserve toutes les observations des acteurs lors d'un refus,
d'une exception ou d'un échec d'allocation avant commit. La capacité réservée d'une
trace peut avoir grandi ; aucun échantillon logique n'est ajouté sur échec.

Deux choix publics Studio sont persistés en schéma de scène 8, copiés dans les
snapshots et exposés par les contrôles et rapports :

- `maximum_trail_points` : nombre maximal de points ajoutés par acteur, initial
  compris ; zéro désactive les nouveaux ajouts sans tronquer un historique repris.
  Le défaut généré conserve les 10 000 points historiques.
- `publication_workspace_bytes` : zéro conserve l'allocateur hôte sans ledger ;
  une valeur positive borne le propriétaire/control block et son scratch de poses.
  Ce ledger est indépendant du routage et reste cumulatif pendant le build Runner.
  Les formations mobiles refusent explicitement cette capacité positive, car elles
  ont un autre propriétaire de publication.

Les omissions des scènes anciennes utilisent les constantes générées du schéma.
Les limites mal typées ou négatives sont refusées ; aucun plafond par défaut,
baseline numérique (164), ABI native (1.136) ou contrôle physique n'est augmenté.

## Cinq catégories

| Catégorie | Preuves et périmètre |
| --- | --- |
| Publication et refus | 36 variantes de refus/exception : trois échelles, deux ordres et trois positions de refus. Callbacks avant/après, observations complètes, propositions de modèles et traces inchangées ; trois échecs d'allocation avant synchronisation ; commit sous interdiction d'allocation. Témoin rouge de l'ancienne boucle conservé. |
| Configuration et consommation | Quatre limites de trace au composant ; neuf roundtrips et snapshots, omissions v7/v8, dix limites invalides ; six exécutions avec traces 0/1/3 et ledger absent/65 536 octets. Rapports contrôlés contre le propriétaire réel, absence de ledger représentée par `null` ; budget d'un octet refusé sans avancer les observations/temps, refus explicite des formations mobiles. |
| Consommateurs historiques | 31 CTest Windows et 31 Linux, suites Java FFM/publication Maven par OS : intentions/arrêt, actions, modèles, réservations/reprises, CBS exact/borné, guidance, formations, ABI et Recast externe. Contrôles finaux ciblés après les derniers changements de métadonnées/codec/rapport ; desktop Windows et rapporteur Linux compilés. Aucun passage global Studio ou GUI interactif revendiqué. |
| Architecture et mémoire | Contrat de valeur autonome `rgn_editor_actor_motion`, ports `ILocalAvoidance`/`IPhysicalAvoidance`, orchestration Runner et transport JSON séparés. Six unités Clang/revue stricte, puis nouvelle revue du consommateur de rapport ; sanitaires partiels et Memcheck des deux consommateurs complets. Complexités, allocations, chevauchements et coûts externes commentés à l'implémentation. |
| Identité et traces réelles | SDK natifs complets Windows/Linux identiques aux références qualifiées : preuves datées des 21 benchmarks héritées par identité, sans nouvelle mesure CPU. Deux croisements réservés complets aller/retour, rapports natifs et rendu inspecté ; faits historiques, y compris chaque point des traces, identiques hors mesures temporelles et nouveaux champs de configuration/publication explicitement vérifiés. |

Les étapes, sources et recettes sont figées dans [`evidence.zip`](evidence.zip),
avec leur index [`qualification.json`](qualification.json). Le vérificateur
contrôle les preuves retenues ; `--current` compare aussi les sources/SDK courants,
sans relancer les tests. Les essais initiaux refusés restent dans l'archive :
fixture non Ground corrigée, nom d'enum erroné corrigé et include direct manquant
corrigé, sans affaiblissement des critères.

Le premier Memcheck conserve zéro erreur/fuite, mais échoue au contrat d'injection :
son interception par défaut remplace l'`operator new` de test. La recette finale
emploie `--soname-synonyms=somalloc=nouserintercepts`, conformément au
[manuel Valgrind](https://valgrind.org/docs/manual/manual-core.html#opt.soname-synonyms),
pour conserver cet opérateur et observer son `malloc/free` système. Aucune erreur,
fuite ou incompatibilité de libération n'est supprimée ; l'injection et tous les
contrats doivent passer sous Memcheck. L'essai initial reste archivé.

Le consommateur Runner complet rencontre ensuite un `SIGILL` de Valgrind 3.22
sur `vmovq` dans Jolt (octets `C5 79 D6`, famille de défauts 489088/417572 décrite
dans les [notes Valgrind](https://valgrind.org/docs/manual/dist.news.html)). Ce
passage interrompu n'est pas qualifié. L'outil 3.27.1 est construit et installé
dans un préfixe temporaire, depuis l'[archive officielle](https://valgrind.org/downloads/current.html)
dont l'empreinte publiée est vérifiée. Le passage final garde les exécutables,
options AVX et bibliothèques Studio configurés, sans changer leur compilation
ni supprimer de diagnostics. Recette, version et sorties sont conservées.
Résultat final : 1 376 allocations/libérations pour le composant et
1 113 730 pour le consommateur Runner ; zéro bloc retenu, erreur ou fuite,
sans suppression de diagnostic.

Le contrôle de format porte sur les 17 fichiers C++ propriétaires modifiés ;
aucune nouvelle différence n'est admise. L'ordre d'includes déjà non conforme
de `scene/document.h` reste identifié sous ARCH-001/LINT-002. Les constantes
générées sont contrôlées séparément par `generate_navigation_config.py --check` ;
aucune conformité de format ou de lint du projet entier n'est revendiquée.

## Coûts et limites

Pour M emplacements d'acteurs et T anciens points copiés lors d'une croissance,
la préparation coûte O(M+T), avec O(M) de staging retenu et réutilisé. Le commit
coûte O(A) pour A acteurs actifs, sans allocation, callback ou destruction d'owner.
La croissance géométrique des traces évite les copies quadratiques d'une réserve
point par point : O(G) copies cumulées pour G ajouts depuis un buffer vide, O(1)
amorti par ajout, hors allocateur et chevauchement ancien/nouveau. Aucun gain CPU
mesuré n'est revendiqué ; les commentaires distinguent ces coûts.

Le ledger ne borne ni les traces, ni les autres captures/navigation, ni les coûts
administratifs de l'allocateur, ni le RSS du processus. L'admission mémoire
transversale reste ouverte sous PUB-001. Les sanitaires instrumentent les unités
de publication et le test, avec le SDK et les autres dépendances non instrumentés.

La synchronisation du solveur peut avoir partiellement réussi avant un refus :
**reset obligatoire**, sans rollback de l'état externe promis. Les métadonnées
de comportement/terminaison, la physique hôte et les formations mobiles gardent
leurs contrats distincts. Les acteurs, identités, contrôles et observations doivent
être stables et sérialisés ; les callbacks peuvent inspecter, jamais muter/réentrer.

Ce lot ne raccorde pas encore le dispatch de `ReservedMovementContinuation`,
les permissions d'ordre/dépendances, les occupations futures ou la reprise Studio.
Les neuf grands refus Ground restent ouverts, de même que PLAN-001/ARCH-001.
Aucune case supplémentaire de `remaining` n'est close.

## Traces Studio

Orange : mouvement exécuté ; bleu : route ; turquoise : corridor ; gris : terrain.
Aller à gauche, retour à droite, même échelle spatiale, Windows GCC13 Release.
Les deux acteurs terminent chaque croisement ; les rapports conservent le verdict
global `unverified`, car arrivées et audits corporels ne qualifient pas toute la
physique ou la réponse aux contacts.

![Croisements réservés réellement exécutés](studio-replays.png)

```powershell
python tools/test/development.py --scope actor-frame-publication --build build/Windows/editor --publication
python test/benchmarks/reports/studio-actor-frame-20261021/verify.py
```

La recette Linux headless figée remplace uniquement la cible GUI par le rapporteur,
conserve les 31 contrats et écrit les rapports vivants sous `/tmp` avant copie.
