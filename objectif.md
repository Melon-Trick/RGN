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
publics ; U20 garde mouvements et requêtes physiques chez l'hôte. Composer des
services réels, pas des callbacks opaques d'action ni une deuxième IA générale.

Les propriétaires documentaires décrivent le contrat présent :
[profil/suivi natifs](docs/kernel.md#native-profile-following-chain),
[requête](docs/kernel.md#native-agent-request),
[contexte capturé](docs/kernel.md#native-navigation-context),
[politique de reprise](docs/kernel.md#native-recovery-policy),
[suffixe engagé](docs/kernel.md#engaged-phase-retarget),
[décisions sourcées](docs/architecture.md#engaged-phase-retarget) et
[qualification ciblée](docs/build.md#engaged-phase-retarget).
Ces preuves ne ferment pas T172 ; remaining.md reste 17/22, avec cinq obligations
larges. Le grand chaînage complet, sa parité et le produit entier restent l'objectif.

### Action courante — P36c4 — redémarrage explicite et entrées conservées

#### Problème à résoudre

Après stop confirmé, reanchorFromStop réutilise la stratégie/session courante
avec observation fraîche, ancrage/connector, version et grant explicites. Une
stratégie sans départ mobile ou un remesh sans mapping peut exiger requiresRestart.
Le choix stopThenReplan ne doit pas devenir une promesse vide face à ce résultat.

La session possède sa configuration sélectionnée, souvent repair, pas
nécessairement la configuration principale du profil. Ce constat n'impose PAS
à lui seul de retenir le profil principal : un nouveau solveur avec la même
configuration de réparation ou une nouvelle requête native possédée peuvent
être la bonne composition. Auditer le vrai besoin avant d'ajouter un owner,
un snapshot dormant, un callback opaque de redémarrage ou une API de façade.

#### Prochaine action concrète

1. Lire Session/change/reanchorFromStop, NavigationBuilder/openSession,
   AgentPlanRequest/NavigationContext et les contrats des trois familles de
   sessions incrémentales. Cartographier les factories/registries effectivement
   détenues, snapshots de planning et monde courant, source/identités canoniques,
   profil principal/réparation, demandes et grants. Examiner aussi les hôtes
   Studio qui redémarrent déjà ; ne pas créer un troisième chemin de planning.
2. Distinguer nouvel épisode, nouveau départ dans le même graphe et nouveau
   problème sans mapping. Confronter les contrats de recherche et de propriété
   à au moins trois sources primaires indépendantes pertinentes ; documenter
   ici décision, alternatives, limites et coût avant code. Les algorithmes
   incrémentaux ne confèrent ni ancrage géométrique, ni mapping, ni autorité.
3. Définir la reprise explicite minimale dans les owners existants : preuve
   d'arrêt appliqué, observation fraîche, source/capacités requises, nouvelles
   versions/grants et plan préparé avant admission distincte. Ne pas remplacer
   une autorité engagée/inconnue, réutiliser ses grants ou choisir silencieusement
   une stratégie principale que la session n'a pas conservée. Une configuration
   déjà suffisante doit être partagée, pas clonée pour rendre l'API commode.
4. Implémenter et exposer un résultat réel : reprise lorsque les entrées sont
   disponibles, refus typé qui précise les entrées manquantes sinon. Aucun
   budget remis à zéro implicitement, boucle de retry, faux chemin ou succès
   produit fondé seulement sur un enum/struct ajouté. Un remesh incompatible
   garde son exigence de nouvelles identités et de nouveau problème.
5. Avant tests, définir trois à cinq catégories ciblées dans
   tools/test/DEVELOPMENT.md : entrées/versions/capacités, propriété et fermeture,
   exact/insuffisant, barrière stop/reçus/admission et parcours Ground/Volume.
   Réutiliser arbres et artefacts ; régressions directes seulement. Supprimer
   ensemble les chemins remplacés après audit de leurs consommateurs ; ne pas
   retirer un contrat encore utilisé pour réduire artificiellement la preuve.

#### Frontières et suite à conserver

- Le retarget natif opt-in garde endpoint/deadline et même autorité, mais ses
  limites de pose, passivité, événements, actuateur discret et protection
  coordonnée/régionale restent explicites. Ne pas désactiver ces garde-fous pour
  faire croire à une capacité universelle. Position/vitesse ne prouvent pas la
  continuité en accélération/jerk.
- Les tags de commande C/FFM/Java sont synchronisés ; cela ne prouve pas
  l'activation fluide de la politique en Java. Contexte, suivi/reprise natifs
  doivent ensuite exposer leurs mêmes capacités, quotas, callbacks, diagnostics
  et durées de vie en C/Java, sans algorithme dupliqué ni DSL seulement Java.
- Les mouvements hôte, sources Ground/Volume/mixtes, corps et configurations
  gardent leurs contrats communs. Les noms walk/jump/dash restent des données
  d'hôte. Une seule autorité physique ; planning, annulation et destruction ne
  sont jamais des reçus d'arrêt. Les PMR/programmes/callbacks gardent leurs durées.
- Commenter chaque optimisation : tailles, temps, mémoire temporaire/retenue,
  hypothèses et coûts exclus. Garder preuves comparables, pas une flamme seule.
  Ni profils/caches/SDK nouveaux implicites ni campagne générale pour une tranche.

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
