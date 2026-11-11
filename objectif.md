# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète ; terminer une
unité ne ferme ni cet objectif ni une obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Contexte et résultat visé

U19/U25 imposent les grands chaînages définis d'abord en C++, puis exposés par
les vrais bindings Java : corps/mouvements, routing/réparation, smoothing,
steering/gardes/axes, évitement/reprise, limites et agent/monde/but. U03/U20
laissent les mouvements et requêtes physiques chez l'hôte. U04/U07 gardent
les couches communes/par profil et les quotas publics. Le backlog **17/22**
et le produit complet restent la cible.

Consommer les propriétaires existants : [profil fluide natif](docs/kernel.md#native-profile-following-chain),
[capture et requête](docs/kernel.md#native-navigation-context) et
[composition générale C/Java](docs/kernel.md#captured-source-composition-binding).
Le transport ABI 11 expose les sources Ground/Volume, ports/transferts, profils
et corps. Le même catalogue natif compose les mouvements déclaratifs et
les modèles hôtes. Le DSL existe en C++ ; la façade Java ne constitue pas
un second moteur et ne doit pas contenir une copie des algorithmes natifs.

### Action courante — P40b.2 — Réparation extensible dans la navigation capturée

#### Contexte et résultat requis

U05/U07/U25 demandent les stratégies incrémentales personnalisées dans les mêmes
chaînes natives et Java, sous quotas communs et par profil. T15 garde les IDs
stables, graphes/changements immuables, sessions isolées et grants explicites.
LPA*/D* Lite/D* sont les solveurs existants ; aucune copie de leurs calculs.

Le [registre incrémental C](docs/kernel.md#incremental-registry-transport),
commit 4e5150657, est une dépendance qualifiée. Son contrat, ses alternatives,
sources et preuves sont dans docs/architecture.md, docs/kernel.md et docs/build.md.
Ce transport direct ne raccorde pas encore les contextes ni les clés de réparation
commune/profil/requête. Ces consommateurs réels sont le périmètre du lot courant.
P40/T172, le grand DSL et le backlog **17/22** restent ouverts.

#### État constaté et propriétaires canoniques

- navigation_context.cpp::captureNavigationContext injecte déjà le registre
  statique choisi, mais crée toujours un IncrementalSearchRegistry intégré.
  Les entrées Ground/Volume et source_composition.cpp partagent cette capture.
  incremental_registry.h::shareRegistry permet désormais de retenir le vrai
  registre natif derrière le handle C. Aucune nouvelle session propriétaire.
- NavigationBuilder::repair accepte le shared_ptr canonique ; NavigationContext
  partage les ressources et AgentPlanRequest conserve ce contexte. Le plan et
  NavigationSession restent les seuls propriétaires du planning/exécution.
  Vérifier leur destruction avant les callbacks et le grant qu'ils empruntent.
- NavigationProfileBuilder::Routing::repair accepte une clé ouverte C++.
  NavigationProfile::request applique NavigationRepairOverride dans le résolveur
  existant, avec snapshots/révisions séparés. Le transport profile/request utilise
  encore les enums historiques à certains endroits. La composition possède déjà
  RgnNavigationRepairSelection à clé ouverte ; ne pas créer une seconde résolution.
- RgnNavigationProfileSearchKeys et ResolveSectionsWithSearchKey concernent le
  statique. Ils ne sont pas une clé de réparation : le second refuse actuellement
  les données incremental combinées. Les profils sont des valeurs sans registre.
  Les permissions externes de stratégie/incremental sont distinctes des droits
  internes nécessaires pour dériver le snapshot réparable.
- Les entrées historiques d'incremental_navigation.cpp doivent garder leur
  comportement intégré. Les nouveaux consommateurs utilisent la capture commune,
  pas une réouverture du service direct avec budget ou autorité renouvelés.

#### Décisions de raccord et limites

1. Conserver la capture commune et y transmettre les propriétaires partagés des
   registres statique et incrémental sélectionnés. Les créateurs existants gardent
   leurs choix intégrés ; une API additive doit distinguer absence de sélection,
   handle invalide et mauvais thread. Le contexte/session retient les callbacks
   après fermeture du handle public. O(1) propriétaires partagés par capture,
   jamais copie du registre par agent. Contrôles/refcounts/VM restent hors PMR.
2. Transporter des clés de réparation ouvertes vers le builder/résolveur C++
   existant, avec ressources, permissions et révisions explicites. Auditer d'abord
   les rôles commun/profil/requête et leurs origines : ne pas substituer une clé
   statique ni faire deviner un enum inactif. Les anciens records ABI 11 restent
   inchangés ; valeurs ambiguës rejetées avant décodage, aucune sélection cachée.
   Si le builder natif ne porte pas un rôle requis, corriger ce propriétaire
   avant son portage C/Java, plutôt que simuler la priorité dans le binding.
3. Qualifier une vraie factory sélectionnée déléguant aux solveurs C++ sur les
   parcours physiques Ground/Volume/mixte jusqu'aux commandes et reçus. Retenir
   un registre inutilisé ou seulement tester un solveur intégré est insuffisant.
   Réparer le planning ne remplace jamais une autorité engagée ni son échéance.
   L'adoption d'épisode doit fonctionner avec le WorkBudget cumulatif réel.

Alternatives écartées : changer les layouts historiques, ajouter une seconde
navigation Java/C, conserver un pointeur brut de handle, rouvrir une requête
indépendante depuis une factory, renouveler grants/autorité, ou qualifier les
parcours par la seule existence d'un registre. Une clé ouverte ne prouve pas
l'optimalité/physique d'une extension ; les validateurs existants restent requis.
Ces décisions sont nos déductions des contrats et des sources, pas des garanties
que ces références apporteraient sur l'ABI RGN.

Sources primaires relues le 11 novembre 2026, trois travaux indépendants :
[Core Guidelines R.1/R.3/I.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii)
(propriété explicite/RAII et pointeurs empruntés),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(ABI, upcalls et durée de vie ; un seul écosystème),
[Koenig/Likhachev D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)
(réutilisation d'état, changements d'arcs orientés et déplacement du départ ;
ni protocole FFM ni validation du corps). Préserver les capacités réellement
supportées et le refus explicite de remesh sans mapping.

#### Prochaine action et critères de fin

1. Tracer capture Ground/Volume/composition, profils, requêtes et teardown, puis
   préciser les nouveaux descripteurs de sélection et leurs ambiguïtés rejetées.
   Réutiliser les fixtures de navigation physique et de délégation ; les assertions
   du graphe scalaire 0..3 ne doivent pas être imposées aux sources physiques.
2. Implémenter le raccord propriétaire et les clés dans les propriétaires actuels,
   avec ressources/origines/capacités et erreurs par session. Ne pas recopier
   algorithmes, tokens, budgets, providers ni protocole de publication.
3. Fixer le scope dans tools/test/DEVELOPMENT.md avant les tests : trois à cinq
   catégories composition/réparation réelle, contrats/couches/révisions, ressources,
   ownership/confinement et publication/refus physiques. Windows/Linux, arbres
   existants, régressions directes seulement. C++ : formatter épinglé write/check
   et naming ciblé par compdb, fichiers non parsés signalés.
4. Archiver les résultats dans docs/, commit/push segmentés et remplacer ce bloc
   lorsque ce lot est démontré. La génération FFM/façade Java complète du registre
   incrémental et ses parcours physiques vient ensuite ; vérifier le plafond
   d'arguments jextract Windows. Aucun algorithme natif recopié en Java.

#### Contraintes et continuité

ABI additive, C++ autoritatif, runtime indépendant du Studio/profilage/hôte.
Distinguer work natif/grantWork, PMR/scratch, wire et VM/hôte/allocateur : aucun
plafond RSS déduit des bytes logiques. Pas de retry, fallback implicite, quota
augmenté, copie SDK, campagne globale ou cache/profil runtime implicite.
L'édition utilisateur docs/edgn/steering.txt reste hors modifications et index.
L'objectif complet et ses cinq obligations globales restent actifs.
