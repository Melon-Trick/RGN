# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif demeure actif jusqu'à sa réalisation complète ; terminer une unité
ne ferme aucune obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P43 — Audit de clôture du contrat fluent et de sa parité

#### Contexte et résultat requis

U19/U25 imposent une composition définie en C++, puis exposée par de vrais
bindings Java : corps et mouvements hôtes, profils, domaines, recherche/réparation,
smoothing, steering/conditions/axes, évitement, reprise, monde/but, quotas,
pilotage et diagnostics. U03/U20 laissent les comportements et requêtes physiques
chez l'hôte. U04/U07 imposent configuration commune/profil et partage sobre.
U25 permet une entrée Java directe pour une capacité avancée non couverte par
la chaîne, ou un écart explicitement inscrit au backlog ; cela n'autorise ni
une façade factice, ni une parité déclarée sans preuve.

Le [catalogue public partagé](docs/kernel.md#java-movement-catalogue), ses
[22 contrôles ciblés](docs/build.md#java-movement-catalogue) et ses décisions
sont archivés, commit 5ce889725. Le [tableau de couverture](docs/build.md#binding-contract-coverage)
a été corrigé pour les registres/couches/catalogue récemment qualifiés ; ses
autres limites doivent maintenant être vérifiées dans le code actuel. Le backlog
**17/22**, les cinq obligations globales et la refonte entière restent ouverts.

Résultat : une matrice exacte des contrats publics, raccords et preuves, puis
les correctifs réellement nécessaires à T172. Eviter de poursuivre une série de
bindings par intuition alors que les écarts actuels peuvent être documentaires,
des points d'usage direct ou des capacités véritablement manquantes. Ne pas
réduire le contrat approuvé à ce qui est déjà implémenté pour clore la tâche.

#### Démarche et décisions

1. Relire U19-U25, docs/navigation.md et le vocabulaire de docs/kernel.md#native-dsl-usage.
   Inventorier les contrats publics actuels sous modules/rgn-kernel/include/rgn,
   les déclarations C, whitelists/stubs FFM et façades Java. Exclure les détails
   privés/upstreams de la promesse publique ; ne pas confondre allocation PMR,
   pointeur C++ arbitraire et capacité de navigation absente d'un binding.
2. Pour chaque famille, comparer choix extensibles, réglages/unités, capacités,
   versions/provenance, quotas, erreurs, thread/callbacks, lifetimes et effets.
   C++ reste la source du contrat. Une forme Java différente doit expliquer
   comment elle conserve son contrôle réel ; ne pas recopier un algorithme ou
   multiplier les propriétaires pour imiter un type C++.
3. Lier chaque capacité à une chaîne fluide OU une entrée Java directe compilée,
   puis à ses consommateurs physiques/contrats ciblés. Distinguer preuve native,
   transport C, génération ABI, façade et exécution réelle. Une présence de nom,
   un test d'appel nul ou un résultat d'une autre couche ne ferme aucun écart.
4. Réconcilier le tableau existant dans docs/build.md et l'usage dans docs/kernel.md,
   pas de nouveau registre de dettes/tickets. Lire les sections de qualification
   citées et leurs consommateurs actuels ; relever celles qui ne prouvent pas
   le contrat annoncé. Vérifier aussi les remarques périmées de remaining.md.
5. Les lignes encore annoncées partielles guident le prochain audit : ressources
   Ground/Volume partagées, champs de destination, géométrie/orientation/protections,
   sources régionales/longue distance et évitement/coordination. Vérifier les
   écarts précis avant d'ajouter un handle ou une sous-chaîne. Les familles de
   registres, la réparation par couche et le catalogue disposent déjà de lots
   qualifiés ; ne pas recommencer leur implémentation.
6. Corriger le premier écart concret important en conservant le noyau unifié.
   Avant code, noter ici contrat, ownership, unités, quotas, alternatives,
   limitations et trois sources primaires indépendantes pertinentes. Les choix
   d'architecture dans le périmètre sont délégués ; aucune nouvelle validation
   étape par étape n'est requise. Demander seulement une intention produit
   absente ou un changement de scope.

Cadre technique déjà sourcé :
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(contrats et ownership), Oracle
[Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)/[Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
(un travail pour ABI/callbacks/lifetimes), draft ISO C++
[shared_ptr](https://eel.is/c++draft/util.smartptr.shared)/[memory_resource](https://eel.is/c++draft/mem.res)
(un travail). Relire les sources spécifiques lorsqu'un nouveau choix découle
réellement de l'audit ; les décisions utilisateur restent des exigences, pas
une recommandation présentée comme approuvée.

#### Validation et critères de fin

Pour les corrections de code seulement, fixer le scope avant tests dans
tools/test/DEVELOPMENT.md : trois à cinq catégories significatives par comportement
et seules régressions directes des composants touchés. Réutiliser les produits,
fixtures, JDK/jextract 25 et arbres Windows/Linux existants. Aucun SDK/cache ou
rebuild global par défaut, ni cap augmenté implicitement. Exclure buildNative et
generateFfm seulement quand leurs mêmes inputs/produits sont déjà qualifiés.
Le cache WSL est --project-cache-dir build/gradle/root/cache.

Formatter épinglé 22.1.8, commentaires/littéraux préservés, C++ via le script du
repo et naming des seules unités modifiées avec bases existantes ; Java possédé
avec garde de tokens/idempotence. UTF-8 explicite pour tout script Windows de
modification de texte. Préserver steering.txt, foxglove et FlameGraph.

T172 ne peut être close que si chaque exigence de composition a un raccord et
une preuve de portée suffisante, ou si ses écarts avancés permis par U25 sont
précis et conservés dans le backlog approprié. L'audit doit prouver cette fin,
pas seulement ne rien trouver. Le reste du cahier des charges et l'objectif
Codex ne se ferment pas avec T172.

Archiver contexte/décisions/résultats dans docs/, commit/push des unités terminées,
puis remplacer entièrement ce bloc. Prochaine action : relire les lignes encore
partielles de la matrice et leurs déclarations/consommateurs ; établir le premier
écart concret avant d'écrire de nouveaux bindings.
