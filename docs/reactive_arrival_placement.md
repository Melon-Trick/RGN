# Places d’arrivée réactives dans Studio

Le choix **Places d’arrivée réactives** prépare des destinations d’exécution
distinctes avant de démarrer l’évitement. Il conserve les buts et rayons demandés
dans le document et les rapports. Il reste désactivé par défaut et n’active
aucune réservation ni recherche CBS.

```json
"arrival_placement": {
  "enabled": true,
  "algorithm": "tangent_grid",
  "option": 1,
  "maximum_options": 4,
  "margin": 0.05,
  "maximum_agents": 64,
  "maximum_preparation_bytes": 2097152
}
```

Le catalogue propose aussi `minimum_cost_perimeter` : un périmètre régulier
avec affectation native de coût d’approche minimal. Le choix reste explicite ;
la grille conserve son identité et reste le défaut. Le [contrat de groupe](arrival_placement.md)
décrit les ressources, les refus et les limites de cette proposition.

Les omissions utilisent le schéma partagé et ses constantes générées. L’option
positive choisit une orientation pour tout le groupe ; elle est strictement
inférieure à `maximum_options`. Le slot zéro appartient à la route originale
du contrat géométrique. La précision d’une place est la tolérance de waypoint
choisie pour son acteur. Une tolérance trop grande ou une région trop petite
peut rendre la proposition indisponible ; aucune valeur n’est élargie.

La transaction lit un snapshot immuable des acteurs. Le service natif
public de préparation de groupe propose les places, puis Studio relance les requêtes fines avec
les mêmes politiques de recherche, contraintes et budgets. Les nouvelles routes
doivent rester dans les régions originales, avant et après projection Ground.
La fabrique commune de contrôleur adapte seulement la précision d’exécution
du sous-plan ; elle emprunte la configuration utilisateur inchangée.

La publication attend toutes les routes, vérifie annulation, échéances et
révision, puis transfère les résultats sans exception. Un refus conserve tous
les contrôleurs initiaux lorsque le placement lui-même est refusé. Un refus de
réservation ultérieur reste inspectable avec les contrôleurs placés, sans autoriser
le premier mouvement. Aucun agent n’est déplacé par cette préparation et
aucune horloge de stagnation n’est réinitialisée pendant l’exécution. Le
diagnostic de progression suit la place réellement exécutée. Le viewport
distingue « But demandé » et « Place d’arrivée » ; le rapport conserve la
politique, les compteurs et `arrival_subset` pour chaque acteur concerné.

Le mode prend en charge les trajets simples cinématiques, continus, à un span
Ground dans un repère fixe. Actions, modèles pilotés, programmes répétés,
callbacks de politique externes, formations et trafic combinés sont explicitement
refusés. Les réservations peuvent être activées séparément pour admettre les
contrôleurs placés avant tout mouvement ; les marges et les plafonds du service
restent inchangés. Un placement réussi n’empêche pas un refus de réservation.
Les permissions de remplacement au repos et de guidance stationnaire restent
incompatibles avec les réservations : aucune relance dynamique sous réservation
n’est ajoutée par cette composition au démarrage. Le recalage des réservations,
explicitement autorisé séparément, conserve les régions actives et les membres
arrivés immobiles pendant la préparation des autres contrôleurs. Les acteurs immobiles/désactivés restent des
obstacles observés par les services physiques ; ils ne reçoivent pas de place.

L’enveloppe sphérique commune du corps alimente les propositions. Le placement fini
peut refuser une disposition pourtant réalisable autrement. Le terrain projeté,
les groupes de buts différents ou les obstacles peuvent encore empêcher la
progression : une préparation réussie n’est pas un certificat d’arrivée ni
une réservation de toutes les trajectoires. Les contrôles physiques habituels
restent actifs pendant chaque pas ; les refus et stagnations sont conservés.

Le plafond de préparation couvre les records de transaction, les sous-régions,
le scratch natif du groupe et les tableaux de chemins retenus ; les vecteurs
utilisent le ledger partagé du framework. Le pic conserve le maximum observé
pendant ces phases, y compris le matching temporaire.
Chaque record conserve uniquement les champs publiés (route, contrôleur, politique,
aperçu, routage retenu et diagnostics), avec un `ActorState` temporaire par requête.
Les historiques et états d'autres fonctionnalités restent dans l'acteur vivant.
Le stockage reste O(n + P), pour n participants et P octets de chemins admis :
la compaction réduit le coût par record, sans changer cet ordre de grandeur.
Le transfert effectue O(n) mouvements de champs ; les parcours de topologie et
la destruction des anciens payloads ont leurs propres coûts. Les tableaux de
chemins et snapshots gardent leur décompte conservateur.
Les requêtes, courbes, aperçus et données du monde gardent leurs budgets et
propriétaires existants. Ce plafond n’est donc pas une borne de mémoire totale
du processus. `maximum_agents` borne les acteurs inspectés, y compris ceux que
la transaction ne déplace pas.

Les [services de géométrie et d’affectation C++/C/Java](arrival_placement.md)
partagent leurs kernels natifs et leurs contrats. La transaction de route décrite ici
est l’adaptateur Studio ; son orchestration réactive complète par les hôtes
C/Java n’est pas qualifiée. Les refus et extensions de cette parité restent
suivis sous ARCH-001 et PLAN-001.

Le scope `tools/test/development.py --scope reactive-arrival --publication`
réunit les contrats ciblés, anciens consommateurs et Java FFM. La campagne
`modules/rgn-studio/tests/reactive_arrival_placement.py --matrix` complète les quatre
régressions causales par les topologies, populations, transformations, ordres
et dynamiques. Ajouter `--algorithm minimum_cost_perimeter` sélectionne le nouveau
mode et ses neuf témoins ciblés ; `--matrix` étend le même choix à 109 scènes.
Un passage fini n’établit pas de progression universelle.

Le scope `--scope arrival-storage` vérifie la préparation compacte sur quatre
variantes de population, pose et ordre, avec des quotas explicites serrés et
un refus à un octet sous chaque pic mesuré. Ce test observe un seul pas : il ne
qualifie pas l'arrivée d'une foule ni l'admission de 64 participants au quota omis.
