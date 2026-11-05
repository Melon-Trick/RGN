# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T15 : réparation incrémentale et composition

### Contexte et périmètre restant

U05 demande Dijkstra, A*, LPA*, D* Lite et D* ; U02/U07/U18–U22 demandent des
services composables, sobres et accessibles par le builder commun, avec des
mouvements déclaratifs hôtes. Une capacité de solveur seule ne remplace pas son
raccord physique. Le partage de graphes/profils n'est pas une coordination.

[Le socle incrémental](docs/kernel.md#lpa-session), les
[graphes physiques natifs](docs/kernel.md#movement-graph), le
[raccord NavigationSession](docs/kernel.md#navigation-session), le
[domaine de coûts additifs](docs/kernel.md#additive-cost) et
[D* Lite](docs/kernel.md#dstar-lite) sont les entrées actuelles.
Décisions, alternatives, sources et preuves de ces unités restent dans docs/,
pas dans un journal de tâches closes ici. T15 reste ouverte : départ physique
mobile dans le propriétaire haut niveau, puis D* original et ses capacités propres.

### Autorité et invariants applicables

- P01–P08 ont reçu « Oui, implémente ce contrat » : IDs sémantiques stables,
  vues immuables et lots COMPLETS partagés, sessions isolées sous quotas,
  changements et grants explicites, coûts nuls conservés avec départage par
  transitions, préparation physique commune. Leurs réalisations et limites sont
  dans les propriétaires documentaires ci-dessus ; ne pas rouvrir cet accord.
- P09–P12 ont reçu « Session conservant planning + autorité existante » :
  NavigationSession compose planning et au plus une MovementExecution existante.
  Monde courant et snapshot de planning ont des rôles/owners distincts. La
  configuration commune/profil/requête résout les quotas incrémentaux existants.
  Ne pas recréer un framework ou un moteur de domaine.
- L'utilisateur délègue les choix d'architecture dans le périmètre produit :
  documenter raisonnement, alternatives, limites et au moins trois sources
  indépendantes pertinentes ; implémenter sans validation étape par étape.
  Demander seulement une intention produit manquante ou un changement de périmètre.
- D08 est le domaine commun : somme exacte des valeurs binary64 non négatives
  fournies par les arcs, rapports/prefixes arrondis une fois nearest/even.
  Égalité de doubles publiés ne signifie pas égalité des labels exacts.
  Aucun retour à l'ancienne accumulation arrondie ou aux scans compensatoires.
  Overflow fini = refus explicite. La chronologie physique est distincte.
- D09 réalise D* Lite vers le but fixe : km et clés exacts, remise en file
  différée, autre ID de départ canonique avec requête/grant explicites. LPA*
  garde ses ancrages fixes. Les états complets et IDs ne changent pas de sens ;
  remesh/génération/profil/but incompatible exige restart, jamais un matching
  implicite. La borne dirigée stable/triangulaire reste un contrat du provider.
- Une réparation ou annulation de planning ne remplace pas une autorité engagée,
  n'efface pas un effet/reçu inconnu et n'achète pas de nouveaux crédits physiques.
  Retrait du dernier owner et réentrance doivent conserver des métadonnées
  cohérentes ; échec après adoption ne signifie jamais rollback vers V1.

### Prochaine unité prioritaire — départ canonique de NavigationSession

**Contexte.** Le solveur D* Lite peut changer de départ sur le même snapshot,
mais NavigationSession garde encore ses ancrages et MovementSequenceRequest
initiaux. Ses quatre parcours natifs passent à ancrages fixes. Le raccord doit
transporter le changement réel à travers la même préparation et l'autorité,
sans exiger de l'hôte qu'il réécrive le planning ou contourne le builder.

**D10 — Décisions à préciser puis réaliser dans les propriétaires existants.**

1. Exposer le déplacement vers un ID de la source canonique possédée. Résoudre
   son état physique COMPLET sous grant/checks/révision, sans accepter une pose
   approchée ou muter un ID. Un ancrage arbitraire absent exige des données et
   un redémarrage explicites ; pas de faux support universel.
2. Réutiliser reanchor pour le même graphe ; traiter le changement combiné de
   snapshot/lot/départ via update du solveur. Garder les entrées existantes à
   ancrages fixes. Une stratégie incapable renvoie requiresRestart, sans alias,
   reconstruction cachée ou politique fondée sur le texte de sa clé.
3. Prévalider/stager les métadonnées physiques sans affaiblir les quotas. Après
   adoption du solveur, adopter requête, grant et ancrage même si une annulation
   terminale survient pendant un retrait. Détecter l'adoption par épisode/requête,
   aussi quand la révision du graphe ne change pas. Refus préalable conserve les
   données, sans prétendre conserver leur validité dans un monde qui a changé.
4. Repréparer le chemin avec path_preparation et MovementSequenceBuilder communs,
   depuis le nouvel état canonique jusqu'au but. Le monde courant vérifie les
   phases et l'admission exige l'observation initiale exacte. Planning mobile
   n'autorise aucune téléportation ou substitution d'autorité/reçu en attente.
5. Mesurer espace et travail supplémentaires, sans copie de monde/source par
   agent. Garder les prêts PMR/programmes et grants explicites, les fautes
   latentes, annulations et copies atomiques. Supprimer le code remplacé avec
   inscriptions/consommateurs devenus inutiles, sans toucher au steering utilisateur.

**Fondements à confronter avant code.** S08/S66 pour direction, départ et clés
(une seule famille), S67 pour D* original comme alternative distincte, S75 pour
ordre/addition et comparaison indépendante, S77 pour numérique ; S18/S73/S74
pour ownership et ressources, S03 pour validation physique, S01/S55 pour la
frontière planning/autorité. [Catalogue et lectures](docs/research/refoundation_sources.md).
Aucune source ne prouve les callbacks/quotas RGN ou ne qualifie une admission.

Alternatives à comparer explicitement : résoudre l'état depuis la source contre
recevoir deux représentations redondantes ; entrée combinée atomique contre
enchaînement exposant une ancienne requête ; déplacer la session existante contre
forcer un rebuild perdant le travail. Pas de cache global, monde par agent,
contrôleur supplémentaire ou événement par helper. Les consommateurs dépendent
des contrats ; le registre sélectionne la stratégie réelle.

### Cinq catégories de qualification de la prochaine unité

1. **Parcours réels** : Ground et Volume, progression observée vers un état
   canonique, nouveau départ et obstacle changé, route repréparée puis exécutée
   jusqu'au but. Pas seulement un graphe de points ou un départ inchangé.
2. **Identités/révisions** : état complet, ID absent/autre domaine/but/profil,
   monde périmé, no-op et refus LPA*/extension incapable ; aucune pose rapprochée.
3. **Ressources/vies** : grants cumulatifs distincts, refus à chaque allocation
   utile, quotas, retrait des anciens owners et annulation/réentrance au commit.
4. **Autorité** : commande/reçu en attente, effet inconnu et arrêt réellement
   observé ; la nouvelle proposition ne remplace jamais le mouvement engagé.
5. **Composition** : même builder/configuration/profils/registre et package,
   deux sessions isolées sur ressources partagées, contrôle fixe LPA* préservé.

Fixer le scope dans tools/test/DEVELOPMENT.md avant code ; tests du composant
changé et régressions directes seulement. Réutiliser arbres/SDK existants.
Profilage opté/borné si changement mesurable, jamais une campagne implicite.
Conserver les preuves utiles, pas les bruts temporaires ou copies de SDK.

### Sortie attendue puis suite

Documenter le raccord, ses décisions et preuves dans docs/kernel.md, mettre à
jour remaining.md sans cocher toute la famille, commit/push conventionnels.
Puis remplacer ce contexte par la prochaine unité T15 : D* original, avec
récurrence/capacités/qualification distinctes, sans alias D* Lite.
Remesh, Studio dynamique, coordination multi-agent et garanties générales
restent dans leurs périmètres du backlog ; aucun de ces lots ne clôt l'objectif
entier par simple intention ou tests ciblés.
