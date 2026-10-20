# Continuation de mouvements réservés

`ReservedMovementContinuation` exécute ensemble des contrôleurs indépendants
dont les occupations sont **déjà publiées** dans `NavigationReservations`.
Il ne choisit ni ordre, ni départ, ni trajectoire. Le contrat de formation mobile
reste distinct : aucun guide ou transform commun n'est imposé à ces routes.

## Capture et autorité

Le consommateur fournit le pas explicite, les contrôleurs initiaux, les états
complets, les identités et révisions d'intention, les sphères physiques et leurs
offsets. Chaque membre utilise la même table et génération. Un contrôleur nul
promet une occupation immobile, avec vitesse et accélération nulles. Les autres
participants physiques doivent respecter leurs propres réservations acceptées.

La capture possède ses contrôleurs et ses buffers. Les contrôleurs sources peuvent
être détruits ; la table et les plans/supports immuables sont retenus. Conserver
un propriétaire mutable de la table pour avancer son horloge. Les copies C++ du
résultat partagent un seul curseur et une seule révocation.

`ready` signifie que la capture est disponible, pas que les positions sont déjà
certifiées ni qu'un mouvement est autorisé. Pour chaque frame :

1. Avancer la table à `info().nextSeconds`.
2. Fournir une observation par identité, dans un ordre quelconque, et la même
   révision d'intention. L'état complet doit être identique bit à bit à l'état
   initial ou au dernier `next` autorisé, y compris les zéros signés.
3. Appeler `step` avec une capacité de sortie couvrant tous les membres.
4. Sur succès seulement, appliquer tous les résultats contrôlés ensemble.
   Les membres immobiles n'émettent aucune commande artificielle.

Le noyau emploie `executeReservedMovement`, le checkpoint commun
`ControllerTrackingState` et l'intégrateur natif. Après les callbacks, il vérifie
encore toutes les occupations, y compris immobiles, avant de valider le groupe.
Un refus ne publie aucun préfixe et restaure la progression des contrôleurs.
Il ne freine pas les corps, ne les téléporte pas, ne libère pas leur occupation
et ne relance pas une recherche. L'hôte doit gérer une récupération sûre, en
tenant compte de l'élan déjà présent.

## Limites et refus

Ce contrat correspond à un hôte cinématique exact. Il n'introduit aucune
tolérance de suivi ni politique de resynchronisation. Les états mesurés d'une
physique externe ou une modification de commande par l'avoidance demandent un
autre contrat avant réutilisation. Les actions, plans composites, modèles pilotés
et observateurs de requête sont explicitement non pris en charge.

L'horloge absolue binary64 doit représenter chaque intervalle complet sans trou.
Le noyau compare le compteur entier multiplié par le pas au prochain intervalle
additif certifié exact par le framework. Comparer deux résultats arrondis égaux
ne suffit pas : la soustraction au plus grand opérande prouve aussi que le petit
opérande n'a pas été perdu. Perte de représentabilité :
`unsupportedCapability`, sans epsilon.
Une observation valide mais différente, une intention/support périmé, une horloge
incorrecte, une annulation, une échéance ou un refus physique révoquent le groupe.
Les tableaux mal formés et la capacité de sortie insuffisante sont corrigeables
sans consommer de frame. Les exceptions étrangères révoquent puis se propagent.

Sérialiser les opérations de toutes les copies, les mutations de table/monde et
l'application des commandes. Les supports conservent leur contrat de snapshot
stable. `revoke()` est autorisé depuis un callback synchrone ; une récursion de
`step` est refusée. Détruire le propriétaire pendant une opération est interdit.
Aucune API ne peut révoquer rétroactivement une commande déjà rendue à l'hôte.

## Mémoire et coûts

Pour M membres, K contrôleurs, I identifiants copiés et F signaux d'annulation,
le stockage retenu est O(M + K + I + F). Les corps fixes ne possèdent pas de
contrôleur vide. La capture construit l'index immuable en O(M log M + I + F).
Chaque frame relit les observations en O(M log M), sauvegarde/restaure les K
trackers en O(K) et réutilise ses buffers. Les recherches géométriques,
prédictions, certifications de table, callbacks, allocations et destructions
gardent leurs coûts propres : aucune borne O(M) du pipeline complet n'est annoncée.

Le ledger optionnel admet les nouveaux propriétaires, buffers, identifiants et
tableaux de signaux. Le deadline absolu et les signaux restent retenus, sans
réinitialisation entre les frames. Les tables/plans/supports préexistants gardent
leur admission propre ; buffers du transport et de l'hôte et coûts des callbacks
ne constituent pas une nouvelle qualification mémoire globale ou RSS.

## C et Java

Le contrôle C/Java fournit une durée relative (`maximum_seconds` /
`maximumSeconds`). Elle est convertie une seule fois en échéance absolue à
l'entrée de la capture et couvre toute la vie du propriétaire, sans redémarrer
à chaque `step`.

ABI 1.136 ajoute cinq entrées après le préfixe 1.135, inchangé. Les quatre
structures de continuation exigent leur header complet. Une capture refusée
logiquement renvoie un handle de diagnostic à détruire. Une sortie C trop petite
renvoie `RGN_NAVIGATION_BUDGET_EXCEEDED` sans frame ; un refus logique renseigne
`info` et laisse tous les éléments de sortie inchangés. Le contrat C++ renvoie
`invalidRequest` pour une capacité trop petite. Les deux sont corrigeables.

Java expose `Reservations.continuation`, les records d'entrée/sortie et
`ReservedMovementContinuation`. Les handles sources et le contrôle sont empruntés
pendant la capture ; l'algorithme, le rollback et les crédits restent natifs.
Les résultats Java d'une frame refusée contiennent une liste vide. Les contrôles
d'ABI, FFM et publication font partie du scope `movement-continuation`.

Une exception Java de transport révoque également le propriétaire ; les refus
natifs typés `invalidRequest` restent corrigeables. Une exception de décodage ou
d'allocation Java peut survenir après le commit natif : le compteur conserve
alors cette frame native, sans autoriser l'application d'un résultat Java partiel.
Ce compteur n'est jamais un accusé d'application physique par l'hôte.

L'intégration dans les acteurs Studio, le choix générique d'ordre/dépendances
et la résolution des neuf grands refus Ground restent des obligations distinctes
de PLAN-001. Le témoin à ordre explicite ne les clôture pas.
