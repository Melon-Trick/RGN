# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète ; terminer une
unité ne ferme ni cet objectif ni une obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Contexte et résultat visé

U19/U25 imposent les grands chaînages définis d'abord en C++, puis exposés par
les vrais bindings Java : corps hôte, mouvements sélectionnés, routing/réparation,
smoothing ordonné, steering/gardes/axes, évitement, reprise, limites et ouverture
agent/monde/but. U04/U07 conservent configuration commune/par profil et quotas
publics ; U20 garde mouvements et requêtes physiques chez l'hôte. Le rappel de
l'utilisateur du 10 novembre confirme cette autorité native ; il ne demande pas
un DSL Java autonome ni un langage textuel à implémenter maintenant.

Les propriétaires documentaires décrivent le contrat présent :
[profil/suivi natifs](docs/kernel.md#native-profile-following-chain),
[requête](docs/kernel.md#native-agent-request),
[contexte capturé](docs/kernel.md#native-navigation-context),
[politique de reprise](docs/kernel.md#native-recovery-policy),
[suffixe engagé](docs/kernel.md#engaged-phase-retarget),
[requête après arrêt](docs/kernel.md#explicit-navigation-restart),
[décisions sourcées](docs/architecture.md#explicit-navigation-restart) et
[qualification ciblée](docs/build.md#explicit-navigation-restart).
Le grand chaînage complet, sa parité et le produit entier restent l'objectif.
remaining.md reste 17/22 ; une tranche ne ferme pas les cinq obligations larges.

### Action courante — P36d1 — contexte et requête natifs dans le transport

#### Problème à résoudre

Le C++ possède NavigationContext et AgentPlanRequest. Le transport possède déjà
les profils composés via NavigationProfileBuilder, mais ne référence pas ces deux
owners natifs ; les ouvertures Ground/Volume passent encore par leurs entrées
historiques de transport. Les sous-chaînes récentes following/execution/recovery
et afterStop n'ont pas encore toute leur parité C/Java. Faire découler la suite
du contrat C++, en réutilisant les propriétaires, configurations, providers,
callbacks et autorités, sans un second moteur ou une copie d'algorithme en Java.

La priorité est de raccorder le contexte et les requêtes possédées avant d'étendre
le vocabulaire Java de reprise. Auditer les capacités et durées réellement
exposables ; ne pas annoncer une façade complète à partir d'un handle ajouté.

#### Prochaine action concrète

1. Cartographier context.cpp, AgentPlanRequest/AgentScope, profils natifs et
   transport navigation/profile/incremental, handles et owners Java. Vérifier
   comment partager mesh/SVO, sampler, registries, modèles, monde courant et
   planning, PMR, callbacks et grants sans allonger artificiellement leurs durées.
   Relever fermetures anticipées, réentrance, concurrence et erreurs existantes.
2. Confronter les choix de transport à au moins trois sources primaires
   indépendantes pertinentes : contrats C++ de propriété/ressources, FFM du JDK
   épinglé et invariants de publication/erreur. Documenter ici décision,
   alternatives, limites, unités, coûts et compatibilité avant implémentation.
   Une page supplémentaire du même travail ne constitue pas une source distincte.
3. Choisir une tranche verticale minimale qui compose réellement le contexte
   natif puis ouvre le même plan/session sous profil, monde, but et grant
   explicites. L'hôte générique doit fournir les mêmes requêtes physiques.
   Une entrée indisponible reste un refus/capacité visible, jamais un service
   fictif. Ne pas dériver de nouvelles politiques ou retries dans le transport.
4. Exposer ensuite la même tranche par la façade Java fluide : signatures
   générées du contrat C, owners/lifetimes explicites, configurations et
   diagnostics natifs, aucune logique de navigation dupliquée. Conserver les
   imports Java et l'organisation par famille. Le contexte appartient au C++.
5. Avant tests, inscrire trois à cinq catégories ciblées dans
   tools/test/DEVELOPMENT.md : composition/réalisation Ground/Volume, fermeture
   et callbacks, entrées/versions/capacités, budgets/mémoire et autorité si touchée.
   Qualifier C++/C/JVM sur l'hôte générique puis seulement l'intégration concernée.
   Réutiliser arbres/FFM/paquets lorsque leurs vrais prérequis le permettent.
6. Auditer builds/CI/scripts/docs/tests avant suppression des chemins remplacés.
   Retirer ensemble leurs registrations et dossiers vides, sans ressusciter les
   anciens runtimes ni conserver des alias morts. Formatter puis vérifier,
   auditer le nommage des unités touchées et annoncer les fichiers non parsés.

#### Frontières à conserver

- Le profil est défini par les builders natifs, pas par des classes Java qui
  imposent un contrat concurrent. Java expose choix, réglages, quotas, callbacks,
  pilotage et diagnostics ; les écarts concrets demeurent visibles au backlog.
- Contexte partagé immuable et requêtes possédées ne signifient pas état d'agent
  partagé. Le monde courant reste distinct du snapshot de planning ; les données
  PMR/programmes/callbacks conservent leurs durées externes documentées.
- Une seule autorité physique. Planning, annulation, fermeture et corps libre ne
  sont pas des reçus d'arrêt. afterStop exige la preuve scellée, une observation
  fraîche, les entrées d'un nouveau problème et une admission distincte. Pas de
  reuse d'ordinals après remesh sans mapping ni de grant renouvelé implicitement.
- Les capacités poses/événements/passivité/coordination/évitement protégés gardent
  leurs refus explicites de retarget ; ne pas les retirer pour élargir une démo.
  Les mouvements walk/jump/dash sont des déclarations hôtes, jamais des branches
  de kernel ou des algorithmes Java nommés d'après Minecraft.
- Commenter chaque optimisation avec tailles, temps, mémoire temporaire/retenue,
  hypothèses et coûts exclus. Conserver preuves comparables sans campagne générale,
  nouveaux caches/profils/SDK ni écritures de production implicites.

### Qualification et critères de fin de T172

Conserver tout le périmètre : corps/mouvements/domaines, recherche/réparation,
smoothing, steering/gardes, évitement/reprise, limites et agent/monde/but. Il faut
les grands chaînages possédés natifs, puis la parité Java, mêmes configurations/
provenances/permissions et réalisations physiques Ground/Volume. Un transport
ou une syntaxe ne qualifie pas un service absent ni toute une obligation globale.

Après chaque unité qualifiée : archiver contexte/décisions/sources/preuves dans
docs/, commiter/pousser conventionnellement par lots cohérents, puis remplacer
ce bloc par la prochaine lacune réelle. Aucun journal de tâches closes ici.
Préserver steering utilisateur, licences, FlameGraph et intégrations non concernées.
Architecture déléguée : poursuivre sans validation étape par étape, demander
seulement une intention produit manquante ou un vrai changement de périmètre.
L'objectif global reste actif tant que ses exigences complètes ne sont pas prouvées.
