# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T113 — Raccorder l'itinéraire régional aux bindings C et Java

### Contexte et exigences

U07 et U08 demandent une navigation très longue distance à
mémoire bornée. Le [noyau régional](docs/kernel.md#regional-route-topology)
sépare déjà le choix abstrait des ports du détail physique.
Les [fenêtres natives](docs/kernel.md#regional-movement-window)
limitent les données détaillées à la zone nécessaire. Le premier raccord
C et Java couvre le guide abstrait et la résolution d'un pas.

### P01 — Transporter la topologie et détailler une étape à la demande

Identifier la frontière C commune au registre de recherche,
aux consultations d'ancres et au chargement borné d'une fenêtre.
La topologie hôte doit préserver les IDs d'état et d'action,
les ports parallèles, le coût abstrait et la révision. Les
données physiques restent détaillées par le builder natif
avec les mêmes contrôles que les plans locaux. Charger toute
la géométrie au début ferait dépendre le pic de la distance.
Reconstruire la recherche en Java dédoublerait les quotas et
le traitement de la fraîcheur. Un guide abstrait ne suffit
pas à autoriser le corps ou confirmer son arrivée.
[Botea, Müller et Schaeffer, HPA*](https://webdocs.cs.ualberta.ca/~mmueller/ps/2004/hpastar.pdf) ·
[Dellin et Srinivasa, recherche et évaluations coûteuses](https://arxiv.org/abs/1603.03490) ·
[OpenJDK, génération des bindings](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

### P02 — Séparer la lecture du guide de la préparation physique

Le binding fournit au registre existant une topologie hôte et un tampon
réutilisé plafonné par expansion. Le premier accès au chemin met en cache
la suite exacte des actions sous son propre quota. Résoudre un pas réutilise
`resolveRegionalStep` avec au plus deux consultations d'ancres et une de port.
Cette voie évite une copie complète du graphe et conserve les arcs parallèles,
au prix d'un rappel hôte par consultation. Le budget cumule le travail natif
et le travail déclaré par l'hôte. La publication d'une révision rend le guide
caduc sans le réparer implicitement. Voir les trois sources de P01 et le
[contrat du guide](docs/build.md#java-regional-route).

### P03 — Charger une fenêtre de déclarations locales sous deux plafonds

Le fournisseur hôte livre les états et les transitions déclarées d'une
région révisée, dans le repère commun. Les IDs locaux sont les ordinaux
des états. Une fenêtre ne demande que les régions du pas choisi. Les
déclarations sont empruntées pendant la conversion et copiées dans la
ressource bornée de la fenêtre. Le plan possède la fenêtre et valide les
propositions avec le même monde que l'exécution. Un plafond séparé limite
les octets transférés par consultation. Chaque essai physique reçoit un
grant explicite distinct du budget cumulé du guide. Le monde et la
révision du guide sont fournis séparément. La fin du guide est une
information structurelle, distincte du reçu de l'autorité.

Un cache hôte peut préparer les déclarations sans les reconstruire à
chaque demande. Emprunter durablement ses tableaux prolongerait la vie du
fournisseur jusqu'à la destruction du plan. Matérialiser les autres régions
augmenterait le coût avec la distance. Le premier raccord accepte des
graphes locaux déclaratifs finis et des mouvements interprétables par
le binding. Il laisse la construction automatique de leurs déclarations
depuis les providers Ground et Volume hors de ce format.
[Botea et al., abstraction par régions](https://citeseerx.ist.psu.edu/document?doi=b0f0432ba69e4d730b93a75e3d19c8e9d811efac) ·
[OMPL, validation des mouvements](https://ompl.kavrakilab.org/stateValidation.html) ·
[OpenJDK, modèle de durée de vie FFM](https://openjdk.org/jeps/454).

### P04 — Faire traverser au reçu la révision de la fenêtre

Le premier banc d'exécution a révélé la perte de la révision régionale
dans le transport de la commande et du reçu. Le noyau refuse déjà de
régler un effet appliqué sans cette preuve. L'ABI passe en version 2
pour transporter la révision, et le JAR vérifie la version au chargement.
L'hôte compare la fenêtre au moment d'appliquer la commande, puis renvoie
la révision vérifiée. Déduire le champ du plan au retour ferait passer
un reçu qui n'a pas fourni cette preuve. Un reçu mal qualifié reste en
attente et le reçu de la même commande peut le régler sans rejouer l'effet.
[OpenJDK, disposition des structures C](https://openjdk.org/jeps/454) ·
[RFC 9110, comparaison forte d'une version](https://www.rfc-editor.org/rfc/rfc9110.html#name-if-match) ·
[OMPL, frontière de validation du mouvement](https://ompl.kavrakilab.org/stateValidation.html).

### Critères de fin

1. C et Java peuvent rechercher et lire un itinéraire de
   ports sous révision et plafonds explicites, avec A* ou
   Dijkstra dans le registre existant.
2. Le raffinement charge le détail de l'étape sélectionnée,
   respecte ses bornes et produit un plan physique sous le
   propriétaire natif. Les ports concurrents et les refus
   de couverture, de fraîcheur et de quota sont distincts.
3. Qualifier un itinéraire de plusieurs régions avec mémoire
   de détail bornée, ainsi que l'exécution et le reçu observé
   d'une étape. Distinguer la fin d'une étape du but global.
4. Rejouer les contrats directs et documenter le périmètre
   de parité et les limites du premier raccord régional.

### Prochaine action

Les quatre critères sont vérifiés dans le [banc de douze régions](docs/build.md#java-regional-route)
sur Windows et Linux. Commiter cette réalisation et passer au transfert
entre fenêtres sous la même autorité.
