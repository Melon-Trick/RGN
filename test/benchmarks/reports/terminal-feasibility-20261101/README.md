# Pas immédiats admissibles, séquences terminales encore refusées

1er novembre 2026, ARCH-001/KIN-001, parent `c6c2b4c73`.
Les [témoins du premier refus](../continuation-witness-20261101/README.md)
situaient trois échecs dynamiques dès le pas0 des séquences retenues.
Ce diagnostic observe les évaluations déjà faites par la recherche, puis
rejoue une fois isolément un premier pas admissible déjà échantillonné.
La recherche, les commandes proposées et ses paramètres restent les mêmes.

| Capture terminale | Évaluations | Premiers pas natifs ET soutenus | Préfixe valide le plus long échantillonné | Séquences72 pas entièrement admissibles |
| --- | ---: | ---: | ---: | ---: |
| natural8, aller tick299, les deux OS | 940 | 190 | 8 | 0 |
| natural9, aller tick297, les deux OS | 951 | 2 | 4 | 0 |
| natural4, retour tick294, Linux | 935 | 175 | 8 | 0 |

Les deux premières captures donnent les mêmes statistiques, contrôles et reçus
sur les deux OS. Les cinq témoins de premier pas sont rejoués depuis la même
branche fermée : observation complète identique, violation dynamique nulle et
support autorisé. Ils ne sont jamais appliqués. Le cas natural4 Windows reste
un aller-retour réussi et sert de contrôle sans diagnostic supplémentaire.

Cela démontre l'existence de premiers pas admissibles dans ces captures,
pas l'existence d'un arrêt ou d'une arrivée certifiés. Aucun échantillon des
trois recherches ne satisfait les72 pas. Ce résultat fini ne prouve aucune
infaisabilité globale et n'exclut pas une meilleure recherche ou commande.

## Ce qui reste à corriger

Le préparateur actuel construit une commande constante pendant les8 pas
d'approche, puis64 commandes de repos. Pour natural8 et natural4 Linux,
les meilleurs préfixes observés atteignent précisément la transition vers
le repos : premier refus dynamique à l'index8. Cela localise l'échec de ces
échantillons ; cela ne prouve pas qu'une interpolation donnée le résoudrait.
Le meilleur préfixe de natural9 échoue plus tôt, à l'index4, et seuls5 de
ses72 échantillons géométriques sont autorisés.

Le contrôle finalement retenu minimise la violation de la séquence entière,
pas seulement celle du premier pas : son préfixe reste0 dans les trois cas.
Ce choix ne constitue pas un succès de mouvement. Admettre un autre contrôle
sur la seule base de son premier pas retirerait la garantie de continuation.
Les refus, contrôles de collision et propriétés terminales restent conservés.

Le point d'architecture à traiter avant une autre famille de commandes est
maintenant explicite : `prepareGroundTerminal` construit directement
`PhysicsVelocitySequence`, et `GroundTerminalExecution` conserve ce même type
concret. La préparation, sa certification et l'exécution doivent pouvoir
composer un contrat de séquence possédée, sans recopier leur logique par
famille ou ajouter des branches spécifiques dans les consommateurs.
Leurs propriétaires existants doivent rester en place ; aucune seconde Engine.

Suite : extraire ce contrat de séquence/fabrique entre les propriétaires
privés, avec l'implémentation constante actuelle et des tests de substitution,
sans changer le comportement. Comparer ensuite une autre forme d'approche
sous les mêmes horizons et plafonds, avant toute intégration fonctionnelle.
Le simple ajout de budget ou d'une nouvelle phase de recherche n'est pas
justifié par les seuls témoins immédiats obtenus ici.

## Diagnostic, architecture et travail

Un seul header instrumenté temporairement :
`test/lab/tests/support/ground_terminal_candidate.h`. Le décorateur statique
possède la policy Ground existante et délègue chaque vérification une fois,
puis enregistre son résultat. Le replay/certificat conserve ses propriétaires.
Les faits sont des valeurs ; aucun World, callback ou observation empruntée
ne s'échappe. La composition remplace l'héritage de la première tentative,
signalé par Clang ; aucun garde désactivé.

Les contrôles proposés, l'ordre des évaluations, objectif, scoring et
sélection restent inchangés. Après un refus final seulement, un témoin déjà
évalué est rejoué sur un pas avec les mêmes portes. Son prédicat terminal
peut rester refusé : le diagnostic vérifie uniquement le pas et ne l'appelle
jamais un certificat d'arrêt. Chaque vérification indépendante coûte un
restart et un pas, soit deux opérations du même ledger cumulatif.
Les six CLI observés coûtent ainsi10 opérations supplémentaires au total,
sans renouvellement, remboursement ou hausse de quota. Les CTests possèdent
leurs propres ledgers ; ce total ne prétend pas compter leur travail.

Pour E évaluations et N commandes : observation O(E) de travail scalaire
supplémentaire, stockage propre O(1) et aucune allocation propre. Le témoin
indépendant ajoute un seul pas/restart, pas une autre recherche. Les coûts
du backend, callbacks, formatage/IO, allocations et libération restent exclus.
Aucun gain CPU/mémoire annoncé et aucune optimisation de production intégrée.

Le header est restauré octet par octet avec une nouvelle date de modification.
Les phases `restored-*` recompilent réellement l'unité Lab dans chaque arbre
configuré ; leurs sorties ne contiennent plus d'audit et correspondent
entièrement au parent. Aucun code de diagnostic ou chemin concurrent laissé
dans les sources. Le patch et la source instrumentée restent seulement dans
l'archive de preuve. Aucun changement SDK, API/ABI, Java, Studio ou configuration.

## Validation ciblée et limites

Un seul CTest `rgn.lab-physics-branch` par OS, exécuté avec instrumentation,
puis après restauration : quatre cohortes du même contrat, pas quatre tests
distincts. Deux revues stricte/cognitive du diagnostic par composition passent.
Le format du seul header est vérifié, puis son contenu original est comparé
à Git et à la copie initiale. La première revue d'héritage est conservée comme
constat exclu, sans qualification de cette variante.

| Catégorie de preuve | Vérification retenue |
| --- | --- |
| Source et propositions | Sources exécutées identifiées ; même nombre d'évaluations et anciennes sorties, hors audit/travail facturé |
| Pas immédiat | Cinq vérifications indépendantes depuis trois captures, observations exactes et deux opérations chacune |
| Continuation entière | Chaque échantillon est vérifié sur les mêmes72 pas ; zéro succès fictif |
| Contrôle positif | natural4 Windows conserve son aller-retour et ne dépense aucun crédit de diagnostic |
| Restauration | Rebuilds réels ; six CSV, stdout, résultats et compteurs entièrement exacts au parent |

Trois seuls CLI par OS dans chaque phase : natural4/8/9 avec obstacle,
soit12 rejeux au total. Leurs CSV physiques complets sont exacts. Pendant
l'observation, seuls les deux champs de travail de chaque échec diagnostiqué
augmentent de deux ; après restauration, même ces champs sont exacts.
Les références CSV sont extraites et vérifiées avant retrait des copies.
Aucune campagne48 cas, Java, Studio, Recast ou benchmark global exécuté.
La qualification couvre ces captures et leurs configurations, pas toute
la navigation physique ni toutes les commandes possibles.

`qualification.json` contient statistiques, contrôles, reçus, comparaisons
et provenance des rebuilds. Les sources/patch temporaires, commandes et logs
sont conservés dans `evidence.tar.xz`, vérifiés via `archive.json`. Scratch
prévu16MiB par owner Windows/Linux, aucun SDK/worktree/exécutable copié,
retrait exact consigné dans `storage.json`. L'absence finale de `/tmp` n'est
pas une preuve de sa rétention historique. Les constructions configurées,
références et échecs originaux restent conservés.

ARCH-001/KIN-001 et les cas physiques restent ouverts. Aucun ticket ou case
composite clos ; compteur128/222 et11 tickets inchangés.
