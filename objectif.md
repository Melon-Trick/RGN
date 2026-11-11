# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif demeure actif jusqu'à sa réalisation complète ; terminer une unité
ne ferme aucune obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P43b — Audit géométrie, sources et ressources du contexte

#### Contexte et résultat requis

U19/U25 imposent les contrats de composition définis en C++, puis exposés par
les bindings Java : corps/mouvements hôtes, profils, domaines, recherche/réparation,
smoothing, steering/conditions/axes, évitement, reprise, monde/but, quotas,
pilotage et diagnostics. U03/U20 laissent comportements et requêtes physiques
chez l'hôte ; U04/U07 imposent configuration commune/profil et partage sobre.
Une capacité avancée peut avoir une entrée Java directe ou un écart précisément
inscrit selon U25 ; aucune de ces possibilités ne vaut façade factice ou parité
annoncée sans preuve.

La [table de destination générique](docs/kernel.md#generic-destination-table) et
ses [58 contrôles ciblés](docs/build.md#generic-destination-table) sont archivés,
commit ba0d8ca3a poussé. Le [tableau de couverture](docs/build.md#binding-contract-coverage)
distingue ce contrat désormais exposé des autres limites restant à vérifier.
L'inventaire initial est de 62 headers publics dans les six familles ; il ne
prouve pas 62 contrats qualifiés. Backlog **17/22**, T172 et refonte entière ouverts.

Résultat visé : établir la parité fonctionnelle réelle de la géométrie, des
sources et de leur détention/capture, puis corriger le premier écart important
prouvé. L'absence d'un handle par classe C++ ne suffit pas à conclure un manque :
un contexte partagé, des valeurs ou callbacks peuvent déjà exposer la même
capacité. Inversement, une recherche abstraite n'expose pas à elle seule un
MovementSource physique ni ses possibilités de composition.

#### Audit avant code

1. Comparer world/{ground,volume,geometry,cardinal_rotation,rigid_rotation,
   planar_controls}.h et les contrats pertinents de movement/navigation avec
   les transports, whitelists et façades Java actuels. Relever opérations,
   unités/capacités, erreurs, limites, versions, thread et durées de vie.
2. Examiner NavigationBuilder et NavigationContext natifs, notamment les
   surcharges ground/volume possédées ou empruntées, source(shared_ptr<MovementSource>,
   initial, terminal), capture et leurs propriétaires. Ces déclarations sont
   présentes dans navigation/navigation.h ; vérifier leurs consommateurs avant
   de juger leur équivalent Java.
3. Lire NavigationContext, NavigationSourceComposition, AgentPlanRequest,
   NativeNavigationContext et leurs codecs C/Java. Pour chaque possibilité native,
   lier choix/réglages/quotas/callbacks/diagnostics à l'entrée Java qui la fournit,
   fluide ou directe. Distinguer données copiées, ressources partagées, contrôles
   de lifetime et entrées purement techniques propres à C++ (PMR/pointeur opaque).
4. Vérifier la capture commune et ses consommateurs réels : plusieurs demandes,
   profils/corps, providers optionnels, géométrie/révisions, poses et orientation,
   sources générales ou régionales. Lire les qualifications citées et les tests
   actuels ; ne pas transformer une preuve Ground en capacité d'un autre provider.
5. Mettre à jour les lignes correspondantes de docs/build.md et l'usage dans
   docs/kernel.md, sans nouveau journal de dettes. Classer chaque point : exposé
   avec preuve, forme différente mais capacité démontrée, limitation explicite,
   manque concret ou preuve insuffisante. Corriger aussi les remarques périmées
   de remaining.md. Ne pas masquer un manque par une nouvelle promesse réduite.
6. Si un manque produit réel est confirmé, noter ici avant signatures/code son
   contrat, propriétaires, unités/quotas, alternatives, limites et trois sources
   primaires indépendantes pertinentes. Réutiliser les services existants,
   supprimer le chemin remplacé et ses registrations inutiles ; pas de second
   moteur Java, source dupliquée par domaine ou handle ajouté pour la symétrie.

Les décisions dans le produit sont déléguées ; aucun nouveau consentement par
étape d'architecture n'est requis. Demander seulement une intention produit
manquante ou un changement de scope. Cadre déjà sourcé :
[Core Guidelines I.1/R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit),
Oracle [Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)/[Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
(un travail), draft ISO C++
[shared_ptr](https://eel.is/c++draft/util.smartptr.shared)/[memory_resource](https://eel.is/c++draft/mem.res)
(un travail). Relire les sources spécifiques au premier choix nouveau issu de
l'audit ; les exigences utilisateur ne sont pas des recommandations à réapprouver.

#### Validation et fin

Fixer le scope dans tools/test/DEVELOPMENT.md avant les tests des seuls correctifs
réels : trois à cinq catégories significatives et seules régressions directes.
Un nom de méthode, un appel nul ou une génération ABI ne prouvent pas une
navigation physique ou toute une surface de configuration. Réutiliser les
fixtures avec leurs hypothèses et les mêmes produits/builds Windows/Linux.

JDK/jextract 25 locaux, cap d'arguments 65 536 inchangé, pas de SDK/cache ou
campagne/rebuild global implicite. Exclure buildNative et generateFfm seulement
quand leurs mêmes inputs/produits sont qualifiés. Cache WSL :
--project-cache-dir build/gradle/root/cache. Formatter épinglé 22.1.8, C++ via le
script du dépôt et naming scopé via les bases existantes, non parsées explicites ;
Java possédé avec garde de tokens/idempotence, commentaires/littéraux conservés.
UTF-8 explicite dans les scripts Windows. Préserver steering.txt, foxglove et FlameGraph.

Ce lot ne peut clore T172 que si l'audit complet prouve chaque exigence de
composition, ou ses écarts avancés permis par U25 sont précisément conservés
au backlog approprié. Le reste du cahier des charges et l'objectif ne se ferment
pas avec cette tâche. Archiver contexte/décisions/preuves/limites dans docs/,
commit/push des unités terminées puis remplacer entièrement ce bloc.
Prochaine action : comparer les surcharges publiques de NavigationBuilder et la
capture Java effective, puis vérifier leurs consommateurs et lifetimes avant
l'ajout de toute nouvelle API de géométrie/source.
