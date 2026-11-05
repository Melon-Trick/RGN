# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T16e : cibles observées et primitives de translation

### Contexte et besoin

L'[audit T16](docs/navigation.md#audit-après-t16d4--périmètre-réellement-acquis)
confronte les propriétaires et preuves aux exigences. Le premier suivi composé
après smoothing est qualifié dans les deux parcours de développement ; ses
[contrôles et profils](docs/studio.md#profil-du-pipeline-suivi-et-fin-de-t16d4)
ont leurs preuves et limites. Cela ne clôt pas T16, ses 126 intentions ou le produit.

SteeringInput/SteeringTerm porte aujourd'hui une position cible seulement.
U05/U06 demandent notamment FLEE, MATCH_VELOCITY, PURSUE/EVADE et leurs
compositions. Une vitesse/époque cible cachée dans une closure partagée violerait
l'isolation future du multi-agent ; les paramètres d'une stratégie ne doivent
pas devenir des réglages cachés ou réutiliser un rayon au sens différent.
Préparer ces contrats et les réaliser dans motion et le builder commun.

### Autorité et invariants

- Choix techniques délégués : documenter avant code contexte, décision,
  alternatives, limites et trois sources primaires indépendantes pertinentes.
  Pas de validation étape par étape ; demander seulement une intention produit
  manquante ou un changement de périmètre. Travail seul sur main, commits/push
  cohérents. Préserver steering utilisateur, Foxglove, licences et FlameGraph.
- Un kernel, propriétaire de configuration et autorité d'exécution existants.
  Une préférence ne certifie pas de trajectoire, de collision ou d'arrivée.
  Les mouvements appartiennent à l'hôte ; aucun mouvement métier ajouté.
- Données/epochs/vies explicites, état d'agent isolé, unités/repères cohérents,
  mémoire et travail bornés. Pas de vitesse cible supposée nulle faute d'observation
  lorsque l'algorithme la requiert. Zéro reste une valeur, absence reste distincte.
- Algorithmes concrets dans leur .cpp nommé ; prédiction/régulation/validation
  communes partagées, registre/composition séparés, pas de fichier alias ou de
  nouvelle architecture parallèle. Formatter épinglé write/check.
- Configuration commune/profil/requête et surcharges typées existantes : pas de
  réglages comportementaux hardcodés, enum géant ou état d'agent dans les closures.
- Pas de retries/budgets implicites, sécurité relâchée, courbe rejouée ou faux
  succès. Réutiliser arbres/SDK. Tests ciblés seulement, sorties optées bornées.

### Décisions à instruire avant implémentation

1. Relire les sources primaires : Reynolds/S01 pour cibles/prédiction et séparation
   sélection/steering/locomotion ; RVO2/S05–S06 pour observation et préférence
   distinctes de l'évitement ; Nav2/S82 pour entrées pose/vitesse et configuration
   des stratégies. Trois groupes indépendants ; ne pas compter plusieurs pages
   d'un même projet. Confronter les alternatives et limites, pas copier un SDK.
2. Définir le minimum de données cibles par appel : position, vitesse observée,
   repère/époque et validité/prédiction lorsque nécessaires. Comparer données
   typées, champs optionnels et extensions ; capacités manquantes refusées.
   Ne pas figer un nouveau contrat public avant cette analyse sourcée.
3. Définir les paramètres par stratégie et leur passage par le résolveur existant,
   sans multiplier des modules/factories. FLEE et MATCH_VELOCITY constituent les
   prochaines primitives ; PURSUE/EVADE réutiliseront une prédiction bornée commune
   si leurs préconditions sont réellement représentées. Comparer branchements
   typés, closures immuables de configuration et callbacks extensibles.
4. Préciser la couverture native/composée/hôte/différée de chaque entrée du
   catalogue de 126 intentions chez son propriétaire documentaire. Un classement
   par famille n'est pas une preuve de disponibilité ; garder les lacunes visibles.

### Travail et validation attendus

Après documentation des choix : implémenter les primitives et composition dans
les propriétaires existants, retirer les chemins remplacés et garder les trois
stratégies existantes fonctionnelles. Tracer U05/U06 et préparation du multi-agent,
sans annoncer ORCA ou la coordination. Les cinq catégories du lot : sélection et
configuration ; géométrie/cibles/dynamique ; composition/profils ; refus/epochs/
isolation ; ressources/budgets. Inclure les régressions directes du suivi et des
consommateurs modifiés, pas de campagne complète des solveurs.

Préparer une vérification physique et visuelle pertinente pour les nouvelles
préférences ; rester explicite si un endpoint complet ne permet pas de réaliser
une préférence. Mesurer avant/après comparable pour toute optimisation et
commenter tailles, temps/mémoire, hypothèses et coûts exclus à l'implémentation.
Les profils de T16d.4 sont des références Debug à piles partielles, pas une
attribution complète de coût par owner ou un budget Release garanti.

À la fin, conserver contexte/décisions/preuves dans docs/, mettre remaining.md
à jour seulement sur preuve, commit/push, puis remplacer ce bloc par la prochaine
tâche. Pas de journal des tâches terminées ici.

### Prochaine action

Lire les contrats motion/configuration et sources ci-dessus, documenter données
cibles et paramètres par stratégie avant code. L'objectif entier reste actif :
orientation, évitement/ORCA, coordination, autres smoothing, dimensions, longue
distance et bindings demeurent au backlog. Aucun blocage externe identifié.
