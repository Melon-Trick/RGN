# Composition native de plusieurs providers et actions

KIN-001 / REG-002, base `144352ab`, 28 octobre 2026.

Le contrat de cycle de vie est vérifié par une même fixture, adaptée aux deux
propriétaires publics `NavigationService` et `NavigationEngine`. Trois providers
de test implémentent `INavigationProvider`, avec des domaines Ground, Volume et
Surface et deux actions externes distinctes. Les liens sont bidirectionnels.
Les adaptateurs sélectionnent les API existantes ; aucun second moteur, chemin
de publication, réglage ou algorithme de production n'est ajouté.

Intent appartient à la requête, Candidate aux routes des providers et à leur
composition. L'admission et l'identité de l'exécution restent natives ; l'hôte
propose ses observations puis acquitte explicitement la réception supportée.
Les providers de cette fixture ne fournissent pas de certificat corporel retenu :
il s'agit du contrat discret de composition, pas de la qualification géométrique
ou physique de ces trois domaines. Les dix parcours existants du même exécutable
restent rejoués : deux directions et variantes de routage retenu/flow field,
une action et 33 propositions refusées chacun.

## Cinq catégories

Pour chaque propriétaire et OS :

- 24 arrivées avec deux actions acquittées dans l'ordre du trajet : trois
  échelles, deux repères, deux directions et transition avec/sans déplacement.
  La transition stationnaire est exécutée pendant 64 ticks hôte ; elle n'est
  pas supprimée en raison de ses endpoints identiques.
- 12 requêtes invalides refusées avant acceptation, au milieu d'une action :
  identités et horloge conservées, puis arrivée sur le trajet original.
- 12 nouvelles destinations acceptées pendant une action : nouvelle requête,
  ancien acquittement et ancienne proposition refusés sans avancer son autorité,
  puis arrivée à la nouvelle destination.
- 12 destinations inaccessibles acceptées : échec typé `noPath`, aucune commande
  de mouvement, puis récupération par une requête explicite avec identité neuve.
- 36 annulations aux phases 0/32/64 : état terminal, aucune proposition d'arrêt
  inventée ni reprise implicite ; ancienne autorité refusée, récupération explicite
  jusqu'à l'arrivée. Trois échelles, deux directions/repères et les deux types
  de transition sont rejoués dans toutes les catégories d'interruption.

Soit 96 parcours complets par propriétaire, **192 par OS**, plus les dix anciens.
Les arrivées vérifient aussi l'observation au repos, vitesse et accélération nulles.
Le déplacement ordinaire intègre la vitesse commandée ; il ne téléporte pas le
corps vers la cible. L'action suit une quintique analytique indépendante sur deux
secondes, avec vitesse et accélération nulles à ses endpoints. Cela ne qualifie
pas le jerk continu à la frontière des deux intégrateurs, un contact arbitraire,
les collisions corporelles ou les mutations de monde après publication.

Les deux premiers reçus Windows conservent un défaut de fixture : l'ancien
oracle hôte imposait un arrêt brutal avec accélération résiduelle, et la reprise
était correctement refusée. Le diagnostic conserve cette observation. La
quintique corrige l'oracle ; la matrice de base, les interruptions puis le seul
exécutable final passent. Aucun défaut du noyau n'est déduit de ces deux échecs.

Seul `rgn.engine-action-execution` est construit/testé par OS, via
`tools/test/development.py`, scopes et chemins explicites. Le contrôle mémoire
porte sur ce même exécutable Linux : 61 610 allocations/libérations, zéro erreur,
zéro octet restant. Aucun benchmark, test Java, Studio ou autre
campagne native n'est exécuté. Les deux archives C++ sont comparées à la
capture initiale ; aucune modification de production, d'ABI ou de budget.

La revue stricte de l'unité finale passe. Les nouvelles fonctions passent le
contrôle cognitif à 25 ; l'ancien `exercise` à 53 reste une dette préexistante,
conservée dans le diagnostic, sans annoncer une revue globale propre.

![Parcours mesurés](metrics.png)

Les nombres représentent des parcours aboutis de cette fixture finie, par OS ;
ils ne représentent pas un nombre de mondes certifiés. Les contacts physiques,
Surface/Volume corporels, ports C/Java et Studio gardent leurs qualifications
et lacunes distinctes dans `remaining.md`. KIN-001 et REG-002 restent ouverts.

Rejeu : `python tools/test/development.py --scope action-composition
--path native/tests/engine_action_execution_tests.cpp
--path native/tests/include/rgn_test/action_composition.h --build <build-existant>`
(sur une seule ligne). Le scope permanent a exactement la sélection du scope
ponctuel retenu par les reçus. `verify.py --check-source` vérifie l'archive,
les reçus, les cinq catégories, les identités de sources et le résultat mémoire.
Les preuves sont compressées et comparées intégralement avant retrait des copies
générées ; builds configurés et référence historique ouverte restent conservés.
L'archive conserve 64 fichiers/3 382 656 octets en 76 136 octets. Le
[retrait vérifié](cleanup.json) supprime 60 copies générées/3 195 808 octets ;
le scratch WSL est rapatrié, comparé par SHA-256 puis retiré dans la même invocation.
