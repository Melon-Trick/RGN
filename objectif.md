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

Les propriétaires à consommer sont le [DSL natif de profils](docs/kernel.md#native-profile-following-chain),
les [requêtes possédées](docs/kernel.md#native-agent-request), le
[contexte capturé](docs/kernel.md#native-navigation-context) et la
[composition native des sources](docs/kernel.md#native-source-composition).
Les [ouvertures mixtes à profil](docs/kernel.md#profile-composition-transport) et
les [entrées historiques sans profil](docs/kernel.md#raw-composition-transport)
consomment le même service. Décisions et preuves sont dans docs/architecture.md
et docs/build.md. Le DTO historique à deux transferts n'est pas toute la
composition native, ni la parité complète Java ou l'achèvement de T172.

### Action courante — P36f3 — composition capturée et ports arbitraires C/Java

#### Écart à corriger

Le natif compose domaines optionnels Ground/Volume, rôles de mouvements,
ports/transferts arbitraires, frames, corps et profils résolus sous quotas. Son
NavigationContext possède les tables une fois, partage les providers/géométries
et prépare une source privée par requête, statique ou réparable. Il acquiert un
GroundStateSampler compatible avec le corps via GroundSamplerProvider et expose
les IDs immuables de ports dans NavigationSession::sourcePorts.

Le transport de contexte C/Java expose les setups Ground ou Volume et les requêtes
possédées, mais pas encore cette composition générale. Le mixed historique est
une ouverture dédiée à deux transferts. Il faut exposer le service natif complet
dans les mêmes propriétaires C puis Java, sans nouvelle orchestration de graphes,
faux builder, source()/catalogue contourné ou algorithme recopié en Java.

#### Périmètre et invariants

- Setup possédé et partagé : domaines Ground/Volume optionnels, rôles par clés,
  variantes, ports avec état complet, liens dirigés avec clé/durée, frame du
  Volume et domaines initial/terminal explicites. Tables et clés copiées une
  seule fois sous le quota de capture ; géométrie et registries partagées.
- Quotas natifs publics, transmis explicitement : comptes, octets de clés,
  retenu/scratch de composition, génération des enfants et capture. Ne pas
  reprendre les tailles fixes 4/2 ou le mapping de caps du DTO historique comme
  nouveaux défauts. Zéro reste un vrai plafond, overflow/refus explicites.
- Résolution de mouvement et préparation restent natives, contre la configuration
  complète effective de chaque requête. Sélection explicite par profil, surcharges
  autorisées et modèles immuables ; générations distinctes conservées sans union
  des couples horizon/durée. Pas d'activation automatique de catalogue.
- Contrat de sampler réellement adapté au corps : ne pas partager une politique
  préliée à un autre corps. Auditer les callbacks/acquisitions et leur propriété
  avant de choisir une représentation C. Sampler immuable, planning snapshot et
  monde courant restent distincts. Un callback ne construit pas un graphe.
- Callbacks et données étrangères restent valides après fermeture du contexte
  public tant que requêtes/plans/sessions dérivés les utilisent. Propriété,
  confinement/réentrance, exceptions, erreurs d'acquisition et retraite explicites,
  sans cycle ni arena de pile retenue. Réutiliser les mécanismes des bindings.
- from/goal et ports gardent le repère canonique du domaine explicitement choisi :
  Ground commun, Volume local, séquence physique commune après transport unique.
  Bornes de rotation inchangées. Pas de snap ou observation mondiale interprétée
  comme locale ; afterStop Volume conserve son from explicite requis.
- Les IDs publiés viennent de la session native, qualifiés par la source et dans
  l'ordre des ports. Réparation et delta restent la responsabilité du publisher ;
  aucun ID dense deviné, remesh sans mapping ou couverture géométrique prétendue.
- Les requêtes statiques/réparables, profils et corps différents réutilisent les
  propriétaires existants. Une autorité engagée n'est jamais remplacée par la
  réparation ; UNKNOWN ne resoumet rien, fermeture n'est pas arrêt appliqué.

#### Audit et sources avant implémentation

Lire navigation_context.cpp, ses owners ContextData/AgentData/Plan, les callbacks
Ground/Volume, les convertisseurs, les façades/contextes Java et leurs leases.
Comparer au capture/prepareSource/AgentPlanRequest natifs et à leurs limites.
Inspecter builds, jextract, probes de layout/symboles/ABI, scripts et tous les
consommateurs concernés. Les nouvelles structures/fonctions et leur politique de
version doivent être cohérentes avec ces probes ; aucune décision d'ABI acquise ici.

Les [contrats natifs sourcés](docs/architecture.md#native-source-composition) et
les [règles de transport](docs/architecture.md#profile-composition-transport)
sont le départ : setup/query, corps/physique, ports, C/RAII/erreurs. Relire au
moins trois sources primaires indépendantes pertinentes pour le choix précis
de représentation, callbacks, mémoire et durée de vie FFM. Consigner ici décision,
rationale, alternatives, limites et exigences utilisateur séparées, AVANT code.
L'architecture est déléguée ; ne demander que l'intention produit réellement
manquante ou un changement de périmètre, pas une nouvelle approbation par étape.

Alternatives à comparer : adaptation des propriétaires actuels avec DTO typés,
handles possédés des inputs nécessaires, ou callback d'acquisition ciblé conforme
au provider natif. Exclure factories de graphes opaques, modèle généré par cas,
state machine d'exécution concurrente et duplication de préparation dans Java.
Les modèles hôtes non exposés demeurent une obligation de T172 ; ne pas annoncer
leur disponibilité avec cette surface de composition seule.

#### Prochaine action concrète

1. Auditer les propriétaires natifs/C/Java, leurs callbacks, scopes/lifetimes,
   frames, états et caps ; relever précisément ce qui manque dans le transport.
2. Documenter le contrat minimal de représentation/acquisition/capture, ses
   limites, erreurs et version/probes avec trois sources indépendantes, puis
   l'implémenter dans les propriétaires existants sans nouveau moteur/support.
3. Exposer le même chaînage à Java, avec données/handles typés et contrôle natif,
   sans calcul de navigation Java. Retirer les convertisseurs/registrations
   devenus obsolètes après recherche de leurs consommateurs.
4. Qualifier cinq catégories : composition/parcours (>2 liens et plusieurs
   profils), ownership/callbacks/corps, ressources exactes/moins un, frames et
   statique/réparation/autorité. Domaine unique et mixte, sélection vide/inconnue,
   générations partagées, fermeture/exception/réentrance et stale inclus.
   Windows/Linux, produits et arbres existants ; seuls consommateurs directs.
5. Archiver les décisions/preuves dans docs/, commit/push, remplacer entièrement
   ce bloc par la prochaine capacité manquante, notamment les modèles hôtes non
   exposés et le reste du grand chaînage. Ne pas réduire T172 à ces témoins.

#### Frontières et critères de fin

Un seul kernel/recherche/préparation/exécuteur, configuration complète et données
possédées sous quotas. Pas de retry, faux succès, budget accru ou renouvelé, snap,
contrôle physique affaibli ou stub d'algorithme. Conserver les accords T13/T15 et
les gardes avancés/régionaux sous catalogue, unités, capacités et versions.

Formatter --write puis --check sans compilation pendant write ; nommage via bases
existantes et fichiers non parsés explicites. Commenter les optimisations :
tailles, temps/mémoire, hypothèses/exclusions et mesures pour tout gain annoncé.
Java : types qualifiés seulement dans imports. Intégrations hors modules core.
Pas de campagne globale Studio/Paper, nouveau paquet/SDK/cache par essai ou rapport
runtime implicite. Réutiliser builds/outils, borner les sorties opt-in, vérifier
les chemins canoniques avant suppression. Préserver steering utilisateur,
Foxglove, licences, FlameGraph et inputs utiles. L'objectif global reste actif,
backlog 17/22 ; aucune clôture avant preuve de toutes les exigences.
