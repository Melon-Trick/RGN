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
configurations publiques commune/par profil et ressources bornées. U20 garde
les descriptions de mouvements et requêtes physiques chez l'hôte. Java compose
et transporte ces contrats, sans algorithme ni autorité de navigation copiés.

Les contrats/propriétaires et preuves se trouvent dans :
[profil C++](docs/kernel.md#native-profile-following-chain),
[requête native](docs/kernel.md#native-agent-request),
[contexte capturé](docs/kernel.md#native-navigation-context),
[chaîne Java de contexte/requête](docs/build.md#java-native-context-chain),
[suivi/reprise de profil C/Java](docs/build.md#profile-following-recovery-bindings),
[preuve d'arrêt et afterStop C/Java](docs/build.md#owned-stop-restart-binding) et
[ses décisions sourcées](docs/architecture.md#owned-stop-restart-binding).
L'entrée commune complète de reprise, les contextes mixtes/orientés, les modèles
hôtes non exposés dans les profils et le reste du DSL gardent leurs écarts.
Le grand chaînage complet, sa parité et le produit entier restent l'objectif.
remaining.md reste 17/22 ; une tranche ne ferme pas les cinq obligations larges.

### Action courante — P36e3 — configuration commune complète des profils

#### Problème à résoudre

Le kernel accepte MovementExecutionSettings.recovery dans les valeurs communes
de NavigationConfigurationBuilder, puis les sections entières de profil/requête
peuvent le remplacer sous leurs contrats. Les bindings exposent ces dernières
sections et leurs diagnostics, mais leur entrée commune historique ne fournit
que les tolérances/pas/bytes d'exécution. commonSteering traite un cas particulier ;
il ne représente pas un mécanisme général de réglages communs typés. Il manque
la possibilité de configurer la reprise commune sans fausser son origine en profil.

Rendre cette composition fidèle aux owners et au résolveur C++, sans ajouter
un endpoint par champ, un résolveur Java ou un second graphe de configuration.
Ne pas rétrécir le grand DSL à cette lacune ; les autres écarts restent au périmètre.

#### Audit initial constaté

RgnNavigationProfileInput contient positionError/velocityError/timeError,
maximumStep et samplingBytes, sans politique de reprise. RgnNavigationSteeringLayers
contient seulement commonSettings/common/profile/composition pour les choix
steering. Builder.execution(PreparationSettings) règle le niveau commun ;
execution(NavigationSections.Execution) appelle la sous-chaîne du profil.
Aucun commonExecution complet n'est présent. Les C Compose/Sections/Steering
convergent déjà sur composeProfile/resolve ; il faut auditer cette composition
avant d'étendre sa surface. Les DTO ABI 6 existants ne peuvent pas s'agrandir
silencieusement. Aucun choix de transport nouveau n'est décidé par ce constat.

#### Prochaine action concrète

1. Auditer configuration/capture/ProfileComposition C++, NavigationSettings et
   origines/permissions ; puis toutes les entrées C de profil, leurs consommateurs
   C/Java, couches steering, encodeurs et limites. Identifier réglages communs
   encore incomplets et rôles réellement nécessaires ; ne pas confondre bloc
   atomique commun, bloc de profil et override de requête.
2. Rechercher au moins trois sources primaires indépendantes pertinentes, puis
   écrire ici décision/alternatives/limites avant code. Comparer entrée agrégée
   et couches typées avec wrappers actuels ; éviter nouvelles variantes par champ,
   layouts ABI 6 cassés implicitement, configuration parallèle ou handlers sans
   consommateur. La décision d'architecture est déléguée, pas un nouveau vote.
3. Composer les valeurs communes via le vrai NavigationConfigurationBuilder avant
   capture/résolution, sous les grants et limites publics. C++ garde le contrat de
   propriété, priorité/provenance et validation ; Java ne fusionne pas les couches.
   Réutiliser les sections et propriétaires actuels, avec clés/poids/choix acquis
   correctement, sans placer observations/callbacks/exécution dans un profil.
4. Garder les blocs entiers : absence hérite, zéro est littéral, substitution
   explicite remplace. Une configuration commune de reprise doit rester COMMON
   dans les snapshots principal/réparable ; profil et requête gardent leurs origines
   et permissions exactes. Coût/préférence ne crée aucune capacité physique.
5. Migrer les consommateurs nécessaires vers le chemin réellement unifié ; avant
   suppression, vérifier builds, scripts, CI, tests et documentation. Retirer les
   aliases/registrations devenus inutiles avec leurs usages, conserver explicitement
   les consommateurs encore nécessaires. Pas de bloat de wrappers prétendument SOLID.
6. Définir avant tests trois à cinq catégories pertinentes dans tools/test/DEVELOPMENT.md :
   valeurs/origines/substitutions, permissions/validation, ownership/immutabilité,
   quotas exacts/insuffisants, parcours physiques Ground/Volume statiques/réparables
   avec la reprise commune. Qualifier C++/C/JVM et leurs seules régressions directes
   sur Windows/Linux ; probes ABI/FFM si touchées, sans Studio/Paper global.
7. Réutiliser builds/outils/JDK/jextract/produits, aucune copie SDK ni nouveau cache
   par essai. Formatter C++ --write puis --check avant compilation, Java lisible,
   types qualifiés seulement dans imports ou par owner imbriqué importé. Auditer
   nommage via bases existantes, unités non parsées annoncées. Commenter les coûts
   des optimisations et mesurer toute affirmation CPU/RSS.

#### Frontières à conserver

- Le DSL et les services sont d'abord C++. Une option Java ne qualifie pas une
  capacité absente ni une physique copiée. Les mouvements restent déclarés par l'hôte.
- Une seule autorité : planning/annulation/fermeture ne sont pas un arrêt appliqué.
  UNKNOWN garde commande/autorité ; aucun effet resoumis, retry ou grant renouvelé.
- afterStop copie les faits scellés et au plus un modèle partagé. Un Info/diagnostic,
  une preuve vide ou Java étrangère ne remplace pas la preuve native. Nouvelle
  demande, révisions, budgets et admission demeurent explicites ; pas de vieux IDs
  réutilisés après remesh sans mapping, ni anciennes exécutions retenues en cache.
- Les refus orientés/poses/coordination/passivité et évitement protégé restent
  explicites. Le contexte C/Java n'a pas les callbacks orientés ; ces axes n'ont
  pas de pont de reprise. ExecutionDriver refuse RETARGET.
- Portées/racines fortes des callbacks conservées, fermeture refusée sans retrait
  prématuré. Capture, wire, géométrie, calcul et publication ont leurs quotas.
- Préserver docs/edgn/steering.txt, licences, FlameGraph et intégrations non concernées.

### Qualification et critères de fin de T172

Conserver tout le périmètre : corps/mouvements/domaines, recherche/réparation,
smoothing, steering/gardes, évitement/reprise, limites et agent/monde/but. Il faut
les grands chaînages possédés natifs, puis la parité Java, mêmes configurations/
provenances/permissions et réalisations physiques Ground/Volume. Un transport
ou une syntaxe ne qualifie pas un service absent ni toute une obligation globale.

Après chaque unité qualifiée : archiver contexte/décisions/sources/preuves dans
docs/, commiter/pousser conventionnellement par lots cohérents, puis remplacer
ce bloc par la prochaine lacune réelle. Aucun journal de tâches closes ici.
Architecture déléguée : poursuivre sans validation étape par étape, demander
seulement une intention produit manquante ou un vrai changement de périmètre.
L'objectif global reste actif tant que ses exigences complètes ne sont pas prouvées.
