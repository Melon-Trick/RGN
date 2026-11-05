# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T15 : réparation incrémentale et composition

### Contexte et périmètre restant

U05 demande Dijkstra, A*, LPA*, D* Lite et D*. Les quatre premières stratégies
sont disponibles dans leurs périmètres documentés ; **D* original reste absent**.
Une capacité de solveur seule ne remplace pas sa composition physique. U02/U07/
U18–U22 demandent des services sobres, substituables et accessibles par le builder,
avec mouvements déclaratifs hôtes. Le partage de données n'est pas une coordination.

Entrées actuelles : [LPA*](docs/kernel.md#lpa-session),
[graphes physiques natifs](docs/kernel.md#movement-graph),
[NavigationSession](docs/kernel.md#navigation-session),
[domaine additif exact](docs/kernel.md#additive-cost),
[D* Lite](docs/kernel.md#dstar-lite) et
[départ physique canonique mobile](docs/kernel.md#mobile-navigation).
Décisions, alternatives, résultats et preuves des unités réalisées restent dans
docs/ ; ce fichier garde uniquement le contexte de la tâche à poursuivre.

### Autorité et invariants applicables

- P01–P08 sont approuvés : IDs sémantiques stables, vues immuables et lots COMPLETS
  partagés, sessions isolées bornées, changements/grants explicites, coûts nuls
  conservés avec départage par transitions et préparation physique commune.
  Remesh sans mapping de sens impose restart ; pas de correspondance par proximité.
- P09–P12 sont approuvés : NavigationSession compose planning et au plus une
  MovementExecution existante. Mondes de planning/courant et leurs owners ont des
  rôles distincts ; configuration commune/profil/requête et quotas sont résolus.
- L'utilisateur délègue les choix d'architecture dans le périmètre produit :
  documenter contexte, choix, alternatives, limites et au moins trois sources
  indépendantes pertinentes, puis réaliser sans validation étape par étape.
  Demander seulement une intention produit manquante ou un changement de périmètre.
- D08 : somme exacte des valeurs binary64 non négatives fournies par les arcs ;
  rapports/préfixes doubles arrondis une fois nearest/even, jamais clés exactes.
  Overflow fini = refus explicite, pas de saturation, quantum, epsilon ou remise
  à zéro. Chronologie physique et produits de tarification restent distincts.
- D09 : D* Lite réel vers le but fixe, km/clés exacts et rekey différé. LPA* garde
  ses ancrages fixes. Pas d'alias entre les algorithmes, pas de snapshot inventé.
- D10 : départ = ID canonique dont l'état complet est résolu dans la source.
  Changement seul ou combiné au snapshot/lot, même préparation et autorité.
  Adoption par épisode/requête/graphe, métadonnées installées avant retrait des
  owners, annulation après adoption ne signifie pas rollback. work mesure la
  composition, search.work le solveur ; ni refund ni grant physique renouvelé.
- Une proposition réparée n'efface pas un effet/reçu inconnu et ne remplace pas
  une autorité engagée. Premier begin sur observation exacte, pas de téléportation,
  snap de pose ou contrôleur supplémentaire. Les capacités sont décidées par les
  contrats/registre réels, jamais par comparaison du texte d'une clé.

### Prochaine unité prioritaire — D* original réel

**Résultat attendu.** Réaliser la stratégie demandée D* original, puis la composer
avec la même API incrémentale et NavigationSession. Ne pas enregistrer la clé avant
que sa récurrence existe. D* Lite n'est pas une implémentation de D* sous un autre nom.

**Décisions à prendre à partir des sources et du code.**

1. Relire S67, définitions et PROCESS-STATE/MODIFY-COST/propagation, puis distinguer
   D* original et sa variante focalisée. Déclarer précisément la variante réalisée,
   ses conditions de terminaison/publication et le sens des arcs dirigés ; ne pas
   attribuer à 1994 la récurrence D* Lite ou les performances d'une autre variante.
2. Confronter tags NEW/OPEN/CLOSED, clés, distances et backpointers aux graphes
   dirigés à actions parallèles, présences/suppressions, changements de coûts et
   départ canonique mobile. Coûts nuls et prix binary64 suivent D08 ; démontrer les
   invariants de l'adaptation coût/transitions et les tester contre un oracle
   indépendant. Ni epsilon, interdiction cachée des zéros ou coût modifié.
3. Réutiliser les mécanismes de propriété, quotas, callbacks et file quand ils
   correspondent vraiment, sans forcer une récurrence dans un simple booléen.
   Comparer propriétaire privé cohésif contre mécanismes communs limités ; éviter
   une copie du contrôle de session ou une abstraction/classe par helper.
   Les consommateurs haut niveau ne doivent pas connaître les tables du solveur.
4. Respecter mises à jour/refus/adoption, révisions et grants existants. Résultat
   complet avec actions originales et préfixes exacts, bornes et dépassements
   explicites, copie tout-ou-rien. Aucun graphe inverse complet par agent, ancien
   moteur, CBS ou ABI restauré. Source/monde restent partageables, état isolé.
5. Raccorder la stratégie au registre, configuration résolue, builders/package
   et parcours physiques Ground/Volume, y compris départ mobile réellement
   observé. Toute capacité non supportée reste explicite ; pas de fallback.

**Sources à confronter avant code.** S67/Stentz 1994 (algorithme original),
S08/S66 (alternative D* Lite/LPA*, une seule famille), S75 (ordre/addition et
comparaison statique), S77 (numérique), S18 (propriété/ressources), S03/S55
(validité et autorité). [Catalogue](docs/research/refoundation_sources.md).
Trois travaux indépendants minimum par choix, alternatives et limites expliquées.
Les papiers à coûts strictement positifs ne prouvent pas l'adaptation aux zéros,
les quotas PMR, callbacks ou corps hôtes. Aucun code externe importé par défaut.

### Cinq catégories de qualification de cette unité

1. **Réparation/coût** : graphes dirigés, actions parallèles, hausses/baisses,
   ajouts/retraits, cycles nuls déconnectés/reconnectés, prix extrêmes et séries
   aléatoires comparées à Bellman-Ford exact indépendant, pas seulement A* RGN.
2. **Identités/capacités** : présence, départ mobile, but/domaine incompatibles,
   révisions/deltas incomplets, refus explicites et clés de stratégie réellement
   enregistrées. Pas de réutilisation d'un ID changeant de sens.
3. **Ressources/vies** : états/file/résidence/scratch, grants exacts/refus,
   chaque allocation utile et nettoyage, callbacks/réentrance/adoption/retrait
   de versions sans historique illimité. Mesurer contrôles et payloads séparés.
4. **Composition** : sessions isolées sur données/lots communs, annulation locale,
   configuration/profils/registre/package et régressions directes LPA*/D* Lite.
5. **Physique réelle** : Ground/Volume, préparation commune, obstacle changé,
   départ observé canonique et suffixe exécuté jusqu'au but ; autorité/reçus
   préservés, admission initiale exacte et refus hors capacités.

Fixer le scope dans tools/test/DEVELOPMENT.md avant code. Tester le composant et
ses régressions directes seulement ; réutiliser arbres/SDK/consommateurs.
Commenter les optimisations avec tailles/complexités/assumptions et mesurer
avant de revendiquer un gain. Profilage FlameGraph opté/borné sur workload réel,
pas une campagne ou des fichiers implicites en production. Préserver le steering
utilisateur et Foxglove, supprimer les chemins remplacés et dossiers devenus vides.

### Sortie attendue puis suite

Documenter dans docs/kernel.md les décisions, preuves, mesures et limites,
mettre remaining.md à jour seulement dans les périmètres effectivement qualifiés,
commit/push conventionnels par unités cohérentes. Auditer alors T15 entière avant
de la clore : chaque stratégie et son raccord requis doivent être prouvés.
La suite du backlog (smoothing/steering/évitement, coordination, dimensions,
très longue distance, bindings) conserve son périmètre. Aucune tranche ciblée
ne clôt l'objectif global par simple intention ou compatibilité supposée.
