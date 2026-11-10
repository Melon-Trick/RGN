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
steering/gardes/axes, évitement/reprise, limites et agent/monde/but. U04/U07 gardent
configurations communes/par profil et ressources bornées ; U20 garde les mouvements
et requêtes physiques chez l'hôte. Le produit complet et le backlog 17/22 restent
la cible : cinq obligations globales ouvertes, aucune réduction aux témoins.

Les bases sont [le profil C++](docs/kernel.md#native-profile-following-chain),
[la requête](docs/kernel.md#native-agent-request), [le contexte possédé](docs/kernel.md#native-navigation-context),
[l'assemblage commun](docs/build.md#common-profile-assembly) et
[les mondes orientés C/Java](docs/build.md#java-oriented-context-worlds), avec
[leurs décisions sourcées](docs/architecture.md#java-oriented-context-worlds).
Le raccord de monde ne démontre pas une composition de providers mixtes encore absente.

### Action courante — P36f2 — préparation native des sources composées

#### Problème à résoudre

Le grand DSL ne peut pas encore composer Ground et Volume sous le même profil
au travers du contexte natif. Les setters ground/volume se remplacent ; une source
avancée avec catalogue résolu est refusée car l'application de cette sélection
n'est pas définie. Le mixed du binding prépare actuellement ses enfants et ses
transferts lui-même, puis ouvre avec withoutMovementSelection(). Ce parcours
spécialisé peut fonctionner mais ne remplace pas le contrat natif manquant.

Conserver le garde source/catalogue jusqu'à l'implémentation de ce contrat.
Ne pas recopier cette orchestration dans Java, retirer silencieusement les
permissions ou multiplier les variantes par situation. Les modèles doivent venir
du catalogue sélectionné/résolu pour le profil et la requête ; la source composée
ne doit pas utiliser une ancienne physique/coût ou un modèle non sélectionné.

#### Constats à approfondir dans les sources

- NavigationBuilder::ground/volume/source dans navigation.cpp sont exclusifs.
  buildStatic et buildSessionImpl préparent séparément les sources générées,
  puis utilisent recherche/préparation/admission/exécution communes. Auditer
  ce partage avant de créer un nouveau protocole ou de dupliquer ces branches.
- Le contexte capture les inputs possédés et copie choix/durées/variantes bornés ;
  la géométrie, les registries et les mondes restent partagés. Un éventuel template
  de composition doit respecter cette frontière setup/query et les corps/profils.
- JoinedMovementSource compose déjà deux vues, transformations et liens dirigés,
  avec IDs taggés et index incoming explicite pour les versions réparables. Les
  données empruntées doivent survivre au join ; révision et identités couvrent
  enfants, corps, liens et frames. Ne pas fabriquer une nouvelle recherche par domaine.
- Ground accepte un span d'ancres exactes. L'API publique Volume reçoit initial et
  terminal seulement. mixed_navigation.cpp contient deux liens et MixedPorts de
  taille deux. Auditer les besoins de ports/ancres arbitraires avant de présenter
  ce cas sol–volume–sol comme toute la composition demandée.
- Auditer les samplers par corps, mouvements sélectionnés, variantes d'état,
  support/vitesse/pose, coût/priorité, frames et mapping de révision. Un handle
  possédé ou un état inséré ne certifie pas sa faisabilité physique.

Ces observations n'imposent pas encore une nouvelle factory/provider public,
un graphe de modules ou un layout de transport. L'architecture est déléguée :
décider avec sources, alternatives et limites, puis implémenter sans vote par étape.

#### Prochaine action concrète

1. Relire les contrats et implémentations de génération Ground/Volume,
   JoinedMovementSource, configuration/capture, navigation statique/session,
   et le mixed C complet (y compris selectPort, frames et ownership). Rechercher
   tous leurs consommateurs natifs/C/Java/Studio, builds/CI/scripts/docs et tests.
   Établir les véritables écarts de contrat, pas seulement les points de compilation.
2. Consulter au moins trois sources primaires indépendantes pertinentes pour
   composition de domaines/transferts, propriété setup/query et recherche
   incrémentale sur identités stables. Comparer préparation commune native,
   sources préconstruites et adaptation par factory/provider sous quotas. Inscrire
   ici la décision, ses raisons, alternatives, limites et coûts AVANT code.
   Une recommandation de source n'est pas une nouvelle exigence utilisateur.
3. Choisir le plus petit contrat cohésif qui prépare la composition pour le corps,
   les endpoints et le profil effectifs, sans recopier la géométrie/registries par
   agent ni conserver un second owner d'autorité. Expliciter quand les modèles,
   durées, clés et liens sont résolus/capturés et comment les permissions s'appliquent.
   Définir quotas, work cumulé, erreurs, concurrence et lifetimes des substitutions.
4. Implémenter d'abord cette capacité dans le DSL/services C++, avec un chemin de
   préparation commun aux terminaux concernés. Réutiliser les providers et join
   existants ; logique de composition à la racine, mécanismes partagés en detail/,
   calculs concrets dans leur famille. Pas de fichiers par situation ou aliases
   de factories. Tout mouvement reste une description hôte, jamais un walk/jump/dash
   réservé au kernel. Les extensions non prises en charge refusent explicitement.
5. Qualifier trois à cinq catégories significatives définies dans
   tools/test/DEVELOPMENT.md avant tests : composition/profil/permissions ;
   propriété des enfants/modèles et ressources ; ancres/frames/révisions ;
   trajectoires physiques/transferts génériques ; statique/réparation et autorité.
   Inclure plusieurs ports/liens si le contrat les promet, les sélections vides,
   overrides, références fermées, limites exactes/insuffisantes et données périmées.
   Tester seulement le composant et ses régressions directes sur les deux OS.
6. Migrer ensuite les consommateurs C/Java vers cette même préparation. Retirer
   l'orchestration/raccords devenus inutiles avec leurs registrations, après revue
   des consommateurs. Ne pas déclarer la parité si une capacité manque encore.
   La façade World orientée est déjà disponible, ne pas recréer ses propriétaires.

#### Frontières et ressources

Les modèles sont ceux sélectionnés et autorisés ; coût/préférence ne crée pas une
capacité physique. Les mêmes requêtes et validations de corps/contact/pose servent
les domaines 2D/2,5D/3D ; annoncer les approximations/limites, pas de complétude
continue fictive. Les transferts doivent conserver leurs vrais endpoints, états,
contrôles et événements ; insertion d'ancres n'est ni snap implicite ni admission.

IDs stables sous la révision déclarée ; remesh sans mapping impose restart.
Réparation ne remplace pas une autorité engagée. Planning/current et grants restent
distincts, aucun retry/cap augmenté implicitement. UNKNOWN ne resoumet rien ;
fermeture/annulation n'est pas arrêt appliqué. afterStop exige preuve scellée,
nouvelle demande et admission. Ne pas inventer RETARGET supporté par ExecutionDriver.

Pas de dépendance GitHub de production, de nouveau framework/support parallèle,
de code navigation dupliqué en Java ou d'artifact ancien présenté comme nouveau.
Préserver licences/provenances, steering utilisateur, Foxglove, FlameGraph et inputs
utiles. Réutiliser builds/outils, borner les outputs opt-in et vérifier les chemins
canoniques avant suppression ; pas de package/SDK/cache par essai.

Formatter C++ --write puis --check, style/noms conformes, audit via bases existantes
avec non-parsés explicites. Java lisible, types qualifiés seulement dans imports.
Commenter toute optimisation avec tailles, temps/mémoire, hypothèses/exclusions
et mesures comparables pour tout gain annoncé. Pas de campagne Studio/Paper globale.

### Critères de fin et cycle

T172 conserve corps/mouvements/domaines, recherche/réparation, smoothing,
steering/gardes, évitement/reprise, quotas et agent/monde/but : grands chaînages
possédés natifs puis parité Java et réalisations physiques. Les modèles hôtes non
exposés, le reste du DSL et les obligations globales restent ouverts. À chaque unité
achevée, archiver contexte/décisions/sources/preuves dans docs/, commiter/pousser
puis remplacer entièrement la tâche courante. Aucun journal de tâches closes ici.
L'objectif global reste actif jusqu'à démonstration de toutes ses exigences.
