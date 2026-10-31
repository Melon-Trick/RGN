# Tentative physique World possédée

31 octobre 2026 — ARCH-001/KIN-001, référence `36263cb7`.

`PhysicsWorldAttempt` compose maintenant la capture physique privée avec la vraie
autorité `PhysicsWorld`. Il possède la branche fermée, ses ressources et le droit
de consommer une application. Il n'implémente aucun routage, fitting, contrôleur,
servo ou intégrateur : les services existants gardent ces responsabilités.

## Frontière et propriété

L'appelant fournit tous les plafonds, les threads, le temps source, le ledger de
travail et l'admission de workers. Le devis calcule les octets déclarés du worker
et `sizeof(attempt)+payload`, sans compter deux fois la branche embarquée. Le
constructeur délégant réserve **tous les octets de capture et d'owner avant la
préparation du backend** ; le bail passe ensuite à la branche, qui détruit son
payload avant de le libérer. Une réserve transférée insuffisante est refusée.
L'ancien constructeur autonome de branche utilise les mêmes gardes partagés.

Le worker reste soumis au contrat substituable `IPhysicsWorkerAdmission` et à
ses limites octets/instances/threads. Avec un ledger partagé et un octet de moins
que le devis total, le test constate la réserve complète de capture au moment
où l'admission du worker refuse, avant sa création physique. Les refus libèrent
les octets réellement retenus, jamais les opérations déjà consommées.

Setup, préparation du worker et capture sont trois opérations distinctes. Une
application consomme son opération puis celle de revalidation de source si elle
y parvient. Permission refusée, source périmée, quota, refus physique ou exception
ferment cette application ; aucun reset, renouvellement ou retry implicite.
Le service de preview reste la branche fermée existante et partage ce même ledger.

Aucun World ou borrow de contexte n'est retenu. Les previews survivent à la
destruction du World source et de la façade d'admission ; une application
emprunte son World cible uniquement pendant l'appel sérialisé. Le read-set natif
de la branche vérifie identité/version/observations et le temps fourni par l'hôte.
Ce temps est comparé à la capture, pas observé depuis une horloge externe.
Source, permissions, publication et application ne permettent aucune réentrance
ou mutation concurrente ; les providers d'admission ne peuvent modifier le World.

Les déplacements C++ de World conservent les mêmes corps sans Update mais
invalident maintenant les captures pendantes, y compris après déplacement retour.
Le World déplacé à vide reçoit un refus typé par le nouveau read-set. Aucun
accès au backend ou aux corps n'est ajouté à l'API publique de World ; seul ce
propriétaire de composition privé a accès à sa frontière interne.

## Application et acquittement

La commande exige une permission explicite positive. Le résultat distingue les
refus d'application, la cause de source/travail originale et le `PhysicsStepResult`
original renvoyé par l'unique `World::stepWithReceipt`. Ce dernier conserve phase,
cause, observation, durée consommée et bits backend : un refus avant Update vaut
zéro temps ; une erreur terminée consomme son intervalle réel. Une exception
remonte telle quelle, sans reçu inventé ni preuve d'absence d'effet physique.

Les 48 tentatives natives historiques passent maintenant par le vrai World et
ce propriétaire, avec le même pas natif de suivi/support et le même rollout.
Les perturbations de fixture changent seulement la permission ou font réellement
avancer le World. Le résultat typé d'application décide du chemin de publication.
World garde son autorité existante ; le curseur privé est publié après son reçu
réussi. Les refus gardent le checkpoint de suivi ; aucun World n'est restauré.
Cette observation/acquittement n'est pas une transaction atomique de physique
externe, ni une autorisation tirée d'un booléen de modèle.

L'exception de rollout existante est déplacée, sans changer son contrat, dans
le contexte commun ; pas de deuxième conversion des causes. Native et physique
gardent leurs propriétaires : le nouveau type n'est ni un Engine parallèle,
ni une façade qui renomme World, ni un modèle stateless contenant un World.

SOLID : orchestration de tentative sous `physics/world_attempt`, capture/rejeu
et read-set sous `JoltPhysicsBranch`, mutations/version sous le contexte, unique
exécution sous World ; règles natives de suivi/fitting/support inchangées.
Le rollout consomme son contrat de branche existant. L'admission réelle et son
provider observateur testent la même frontière ; aucun catalogue de champs ou
algorithme Jolt n'est recopié dans le coordinateur.

## Qualification ciblée

![Cinq catégories World](outcomes.png)

La cohorte de référence réutilise les sorties validées du code exact de base,
avec son dernier stdout de branche. Les cinq seuls CTests directement affectés
passent sous Windows et Linux : branche, agent/body, update-observation,
physics-admission et ground-physics. Après correction des imports/noms, seuls
branche/admission sont rejoués ; la dernière précision de fixture ne rejoue que
l'admission. Aucun Python, Java, Studio, Recast ou benchmark général lancé.

Cinq catégories nouvelles par OS :

- Trois frontières de ressources et trois destructions de source/provider avant
  teardown ; admission à un octet près, quota nul, overflow et bail conservé.
- Douze prévisions fermées égales au vrai pas World, puis doublons refusés sans
  deuxième Update ou remboursement de travail.
- Soixante refus : permission, véritable mise à jour externe, intervalle nul,
  quota ou horloge ; source inchangée par la commande refusée.
- Douze parcours de déplacement, déplacement retour et remplacement de World,
  avec corps conservés et anciennes préparations refusées.
- Vingt-quatre issues tardives : douze erreurs avec tous leurs bits et douze
  exceptions, livrées **après un vrai Update Jolt réussi et joint**. Elles ne
  simulent pas la résolution d'une saturation réelle des caches. Le témoin
  enregistre une position réellement avancée ; aucun rejeu après l'erreur.

La campagne varie trois échelles, sphères/capsules et deux intervalles physiques.
Le wrapper de faute existant reste limité aux exécutables de test ; son nouveau
cas d'exception est désactivé dans tous les anciens parcours.

Le témoin rouge lie seulement l'ancien objet World de 17 456 octets au nouveau
consommateur : le transfert d'autorité garde à tort la capture fraîche et échoue
l'assertion de déplacement. Le vrai binaire réparé passe. Commande, source de
base, hash d'objet/exécutable et journal sont conservés ; l'objet et le binaire
temporaires sont retirés. Aucune copie de SDK ou d'arbre de build de référence.

Tous les stdout historiques concordent après séparation des cinq nouvelles
lignes `world_attempt_*` et des deux CPU dans les JSON. Les 12 CSV restent
identiques ; 92 JSON/57 NDJSON concordent hors ces métriques par OS. La comparaison
utilise les résultats finaux effectivement exécutés de chaque propriétaire.
Les 90 variantes physiques, 15 fits, read-sets et refus antérieurs restent actifs.

Vingt-deux contrôles stricts/cognitifs passent ; 14 fichiers sont vérifiés au
format. Dix-huit régions de comportement sont identiques à la référence après
normalisation des seuls blancs/commentaires, dont le reçu World, capture/rejeu/
read-set et l'exception partagée. Déplacements, réservation transférée et nouveau
propriétaire sont qualifiés séparément, sans normalisation de leurs changements.

Le premier build manque l'import du runtime Jolt dans le nouveau consommateur
de test. Sa dépendance privée est explicite, comme celle de Jolt. La première
revue avait encore les anciens arguments Linux avant reconfiguration ; la revue
finale reprend la base configurée. Includes/noms sont corrigés ; la fixture garde
une vue const de la façade encore vivante avant le transfert de son payload.
Aucune suppression ni seuil relâché. Les mêmes arbres/outils sont réutilisés.

## Limites et suite

Ces octets couvrent seulement worker déclaré et stockage d'owner/capture :
World source vivant, pools Jolt dynamiques, referents partagés, control-blocks,
overhead d'allocateur, piles et RSS exclus. La construction d'un worker est
explicite par tentative et non par évaluation ; aucun pool réutilisé entre ticks
ou débit de production n'est qualifié. L'arena et ses plafonds hérités, dont son
épuisement fatal, restent sous ARCH-001/KIN-001. Aucun gain CPU/RSS annoncé.

La récupération après une exception arbitraire au milieu d'Update n'est pas
qualifiée. Le test d'exception intervient après son retour réel et sa quiescence.
L'absence d'acquittement impose le contrat d'observation/resynchronisation de
l'hôte ; elle n'autorise ni retry implicite, ni arrêt instantané, ni restauration.
Formes/matériaux/filtres conservent leur contrat partagé immuable/sans extension.

Qualifier maintenant les parcours physiques complets Ground et leurs perturbations
sous ce propriétaire, puis la composition dense et le raccord service/ports avant
exposition. Les actions externes gardent leur protocole d'acquittement distinct.
Aucun nouveau mode SDK/C/Java/Studio livré. 128/222 cases cochées, 94 ouvertes ;
11 tickets actifs, aucun clos.

`qualification.json` et `inputs.json` portent les identités finales. L'archive
vérifiée déduplique commandes, sources et preuves ; son index et le retrait du
seul scratch possédé sont dans `archive.json`/`storage.json`. Références actives et
arbres configurés conservés, aucun writer ajouté à la navigation.
