# V1 : navigation individuelle, contrats réutilisables en V2

Décision explicite de l'utilisateur du3novembre2026 : un seul agent pour la
première version. CBS et tout le système multi-agent associé sont retirés.
Cette décision remplace l'ancien ordre de livraison de PLAN-001. Les anciens
cas collectifs ne sont pas déclarés corrigés ; leurs exigences sont hors V1.

## Ce qui doit disparaître

CBS/MAPF, calendriers et réservations entre agents, formations, trafic et
congestion collective, évitement entre agents, préparation/publication de
cohortes et scénarios de foules. Retirer leurs API C++/C/Java, implémentations,
options Studio, clés de formats, configurations, scripts, dépendances et tests
devenus sans objet. Supprimer les dossiers devenus vides. Ne pas simplement
désactiver les fonctionnalités ni garder des stubs de compatibilité pour V2.
Les suppressions publiques exigent une révision ABI cohérente et des bindings
concordants ; ne pas présenter des changements de layout comme compatibles.

## Ce qui reste et prépare la V2

La pipeline individuelle reste : intention → provider → candidat privé →
certification → admission atomique → autorité unique → observation et décision
de continuer, replanifier si autorisé, ou freiner selon le contrat physique.

Les providers Ground/Volume/Surface, recherches et routages individuels,
trajectoires, actions et modèles conservent leurs abstractions et garanties
propres. La géométrie et le mouvement restent indépendants de la cardinalité
du runtime. La limitation V1 est portée par l'admission et la composition ; pas
de singleton global, d'exception par scène ou de constante cachée dans un algo.

Conserver les sources/révisions, observations, reçus, annulations, budgets de
travail cumulatifs et admissions mémoire utilisés par les parcours individuels.
Une future coordination V2 devra consommer ces contrats, sans refaire recherche,
fitting, physique ou publication. Aucun orchestrateur V2 n'est implémenté ici.
Les régions, obstacles et snapshots d'un monde ne sont pas des agents : leur
pluralité et leurs contrats géométriques restent nécessaires à un seul agent.

Précision et légèreté sont des propriétés mesurées : erreurs géométriques et
dynamiques, déterminisme, travail réellement consommé, allocations persistantes,
scratch et sorties disque. Ne pas relever les défauts ou masquer un refus pour
réussir une validation ; conserver les limites de domaine et de budget.

## Migration et clôture

- [ ] Admission individuelle native et transport C/Java concordants.
- [ ] Retrait des API et implémentations collectives C++ et C, ABI qualifiée.
- [ ] Retrait des bindings et façades Java correspondants.
- [ ] Studio individuel : document, contrôles, exécution, rendu et rapports.
- [ ] Nettoyage des schémas, outils, builds, CI, dépendances et tests obsolètes.
- [ ] Réconciliation du suivi, des documents publics et des packages distribués.
- [ ] Qualification individuelle ciblée des propriétaires modifiés, puis audit
  final des parcours, layouts et refus requis par le périmètre V1.

Pendant la migration, un garde d'admission seul ne prouve pas que le code
collectif est supprimé. Les tests individuels pertinents restent des régressions ;
les anciens tests collectifs ne doivent pas devenir les critères de la V1.
Le compteur historique128/222 ne mesure plus ce nouveau périmètre. Le backlog
réconcilié contient95 actions ouvertes :88 obligations individuelles et sept
étapes de retrait. Cette réconciliation ne compte aucun retrait comme une résolution.
