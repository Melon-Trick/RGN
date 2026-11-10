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

Le DSL natif existe : [profils](docs/kernel.md#native-profile-following-chain),
[requêtes](docs/kernel.md#native-agent-request),
[contexte possédé](docs/kernel.md#native-navigation-context),
[assemblage commun](docs/build.md#common-profile-assembly),
[mondes orientés C/Java](docs/build.md#java-oriented-context-worlds).
Les [ports Volume arbitraires](docs/kernel.md#native-volume-ports), avec
[leurs contrats et sources](docs/architecture.md#native-volume-ports) et
[leurs preuves ciblées](docs/build.md#native-volume-ports), permettent maintenant
plusieurs points d'entrée/sortie, avec le join et la recherche/réparation existants.
Ces bases ne démontrent pas le chaînage natif des providers sous un profil résolu.

### Action courante — P36f2b — préparation commune native sous profil résolu

#### Problème et constats dans les propriétaires actuels

La composition mixte est encore assemblée par le transport C ; les briques
réutilisables ne sont pas encore raccordées dans le service natif commun.
Ne pas ajouter un nouveau runner ou une orchestration Java pour contourner cet écart.

- NavigationBuilder::ground/volume/source sont exclusifs. buildStatic et
  buildSessionImpl dupliquent les branches de génération Ground/Volume avant
  recherche, préparation physique, admission et exécution déjà communes.
- Une source avancée avec catalogue résolu reste refusée : elle possède déjà
  ses modèles/transitions et aucun contrat ne garantit l'application du profil.
  Conserver ce garde pour source()/régional ; ne pas retirer une sélection pour
  faire passer le nouveau chemin généré. Les références/révisions seules ne
  prouvent pas que les permissions et overrides effectifs ont été appliqués.
- Le mixed C sélectionne réellement les rôles et modèles dans profile.movements()
  (lookupChoice/selectRole/selectPort), vérifie les durées, génère ses deux
  enfants, prépare les liens puis utilise withoutMovementSelection(). Ce chemin
  spécialisé ne doit pas être présenté comme une permission ignorée ; il doit
  être remplacé par le contrat natif équivalent et partagé.
- selectRole refuse les doublons de modèles ; selectPort impose une durée présente
  dans la génération résolue. Examiner la sémantique maximumDistance de génération
  pour les liens explicitement fournis : ce n'est pas automatiquement une limite
  physique. Ne pas confondre horizon de propositions, autorisation et cinématique.
- JoinedMovementSource possède déjà vues, frames, liens dirigés et incoming
  indexés ; il emprunte enfants/tables et limite les IDs locaux à 62 bits.
  Sa révision couvre enfants/corps/liens/frames ; aucun solveur par domaine.
- Ground et Volume acceptent des tables d'ancres exactes ; les nouvelles ancres
  Volume sont des sommets ordinaires dans les deux directions. Le mixed C garde
  encore ses MixedPorts/links de taille deux : migrer sans figer ce nombre comme
  une contrainte du nouveau contrat natif.
- Le contexte capture copie les tables de choix/durées/variantes sous quota et
  partage géométrie/registries/owners. Une nouvelle table de composition doit
  être possédée avec les mêmes garanties, pas recopiée par agent.
- GroundStateSampler::sample ne reçoit pas MovementBody. Sa révision couvre la
  politique de corps/états ; une capture partagée ne rend pas automatiquement un
  sampler par corps interchangeable. Auditer le raccord au corps/monde effectifs
  avant de réutiliser aveuglément un sampler pour plusieurs requêtes/profils.

#### Prochaine action concrète

1. Achever l'audit des consommateurs C++/C/Java/Studio, builds, CI, scripts et tests
   autour de la génération, sélection des rôles, ports, frames et capture ; relire
   le contrat des samplers et la résolution catalogue/profil/requête. Examiner
   les statistiques/owners existants de Plan et Session pour partager la préparation
   sans nouveau propriétaire d'autorité ni table d'états dupliquée.
2. Documenter AVANT code le plus petit contrat natif cohésif : déclaration des
   domaines et transferts, résolution contre les mouvements effectifs, corps et
   endpoints par requête, setup immuable partagé et source générée possédée.
   Au moins trois sources primaires indépendantes pertinentes, alternatives et
   limites, y compris séparation setup/query, ports explicites et identité stable
   de réparation. Les sources des ports sont des références de départ, pas une
   preuve qu'un nouveau provider/factory public serait nécessaire.
3. Implémenter la préparation dans les propriétaires C++ et la réutiliser dans
   les terminaux statique/session du DSL. Les modèles, paramètres, coûts et durées
   viennent du profil résolu au moment correct. Fixer quotas/erreurs, frames,
   révisions, lifetimes et sérialisation, avec refus explicite des capacités
   absentes. Réutiliser les générateurs et join ; pas de code par situation,
   wrapper sans réalisation, second Engine ou bibliothèque d'actions hôtes.
4. Définir dans tools/test/DEVELOPMENT.md trois à cinq catégories significatives :
   composition/profil/permissions ; propriété/ressources ; ancres/frames/IDs ;
   trajectoires/transferts ; statique/réparation/autorité. Inclure plus de deux
   ports/liens si promis, sélection vide, clés inconnues/doublons, overrides,
   durées/horizons, corps différents, fermetures, quotas exacts/moins un et stale.
   Qualifier seulement ce composant et ses régressions directes sur les deux OS.
5. Migrer le mixed C puis les façades concernées vers ce service natif ; supprimer
   la sélection/génération/assemblage redondants et leurs registrations après
   contrôle de leurs consommateurs. Ne pas recopier ces calculs en Java ni
   déclarer la parité avant les capacités et parcours réellement exposés.

#### Frontières et ressources

Les modèles sont ceux sélectionnés et autorisés ; coût/préférence ne crée pas une
capacité physique. Les mêmes requêtes et validations corps/contact/pose servent
les domaines 2D/2,5D/3D ; annoncer approximations et limites, sans complétude
continue fictive. Les transferts conservent vrais endpoints, états, contrôles et
événements ; insertion d'ancres n'est ni snap implicite ni admission.

Les IDs restent stables pour la table/révision déclarée ; remesh sans mapping
exige un restart. Réparation ne remplace pas une autorité engagée ; planning,
current et grants restent distincts. Aucun retry, cap augmenté implicitement ou
faux succès. UNKNOWN ne resoumet rien ; fermeture/annulation n'est pas arrêt
appliqué. afterStop exige preuve scellée, nouvelle demande et admission.
Ne pas inventer RETARGET supporté par ExecutionDriver.

Pas de dépendance GitHub de production, de framework/support parallèle ou
navigation dupliquée en Java. Préserver licences/provenances, steering utilisateur,
Foxglove, FlameGraph et inputs utiles. Réutiliser builds/outils ; borner outputs
opt-in et vérifier les chemins canoniques avant suppression, sans SDK/cache par essai.

Formatter C++ --write puis --check, noms conformes, audit via bases existantes et
non-parsés explicites. Java lisible, noms de types qualifiés seulement dans imports.
Commenter les optimisations avec tailles, temps/mémoire, hypothèses/exclusions et
mesures comparables pour tout gain annoncé. Pas de campagne Studio/Paper globale.

### Critères de fin et cycle

T172 conserve corps/mouvements/domaines, recherche/réparation, smoothing,
steering/gardes, évitement/reprise, quotas et agent/monde/but : grands chaînages
possédés natifs puis parité Java et réalisations physiques. Les modèles hôtes non
exposés, le reste du DSL et les obligations globales restent ouverts. À chaque
unité achevée, archiver contexte/décisions/sources/preuves dans docs/, commiter/pousser
puis remplacer entièrement la tâche courante. Aucun journal de tâches closes ici.
L'objectif global reste actif jusqu'à démonstration de toutes ses exigences.
