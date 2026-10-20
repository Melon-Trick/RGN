# Préparation explicite du mouvement

`prepareMovementController` reçoit un contrôleur avec un `MotionPlan` retenu,
un état initial, une liste ordonnée non vide de politiques autorisées et les
contrats ordinaires de prévision/exécution. Le contrôleur source reste inchangé.
Chaque politique utilise le noyau physique et le support du plan existants ; la
préparation ne recherche ni ne ajuste une nouvelle route.

Le résultat possède le contrôleur **initial**, avec la politique choisie, et la
prévision correspondante. Il ne rend pas le contrôleur avancé pendant l'essai.
Les copies du résultat C++ partagent leur stockage ; ses accès empruntent ce
propriétaire. Le contrôleur exporté en C/Java est une copie indépendante, admise
sur le même ledger, qui peut survivre à la fermeture du résultat et du source.
L'hôte conserve les exigences de stabilité et d'affinité des callbacks/supports.

Un seul plafond de pas physiques, un ledger et une échéance absolue couvrent
tous les essais. Les commandes invalides ou levant une exception consomment leur
pas ; les crédits de travail de l'oracle ne sont jamais remboursés. Les anciennes
et nouvelles allocations simultanées sont admises avant allocation. Les tableaux
d'identifiants, modes, signaux et prévisions ainsi que leurs propriétaires sont
couverts ; la géométrie partagée préexistante, le scratch hôte et la comptabilité
interne de l'allocateur gardent leurs propres contrats. Sans ledger explicite,
le contrat autonome d'allocation reste celui des prévisions ordinaires.

Seul un `noPath` ordinaire sans refus inconnu autorise l'essai de la politique
suivante. Budget, annulation, échéance, source périmée ou entrée invalide arrêtent
la préparation. Un ancien callback booléen refusant reste conservateur pendant
le même essai ; sa provenance inconnue interdit un nouvel essai si celui-ci
échoue. Les exceptions hôtes non typées se propagent. Un refus ne publie ni
contrôleur ni préfixe partiel. Aucun mode alternatif n'est autorisé implicitement.

Les plans sans support retenu, multi-segments ou avec une action de départ sont
explicitement refusés comme non pris en charge. Les observateurs `QueryControl`
ne sont pas pris en charge. Le paramètre `braking` est conservé : son succès
certifie une prévision d'arrêt, qui n'est pas une arrivée à destination.
La préparation ne prouve ni complétude, ni physique hôte, ni absence de collision
avec un monde ou des voisins modifiés après sa capture.

Le C expose un propriétaire `RgnPreparedMovement`, des diagnostics, la copie
transactionnelle de ses points et l'export indépendant du contrôleur. Un succès
de transport ne suffit pas : lire `RgnMovementPreparationInfo.status`. L'ABI 1.134
ajoute cinq entrées en fin de table. Java expose `MovementController.prepare`,
`PreparedMovement` et les mêmes diagnostics ; il ne recopie aucun algorithme.
L'intégration de la permission, de la persistance et de la publication atomique
dans Studio reste à qualifier sous PLAN-001/ARCH-001.
