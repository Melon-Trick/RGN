# Interpolation de contrôles avec refus infinis

31 octobre2026 — ARCH-001/KIN-001, référence `f208d278`.
Le noyau borné autorisait explicitement une violation positive infinie, mais
ses interpolations pouvaient calculer `inf/inf` puis envoyer un actuateur NaN
au provider. Le domaine normalisé exige des contrôles finis dans[-1,1].
Ce correctif traite ce contrat mathématique dans le noyau commun ; aucun
traitement de scène, nouveau mode, réglage, tolérance ou crédit supplémentaire.

## Défaut et correction

Le raccord spatial préparé utilise le port d’admissibilité déjà qualifié.
Sur le corpus Ground, son prototype avance au-delà d’un ancien refus puis le
provider physique signale `physical driver input differs from its closed source`
(cas barrière linéaire2). La matrice s’arrête sur cet échec sans le déclarer
passant. Le patch de raccord, son hash binaire et le log sont conservés comme
entrée de diagnostic ; ce raccord n’est pas intégré dans ce commit.

Un témoin numérique indépendant reproduit la commande invalide sur les deux OS,
avant la correction. Les paraboles de raffinement peuvent avoir une courbure
infinie ; celles d’axe peuvent avoir des coefficients infinis/NaN, y compris
lorsque toutes les évaluations individuelles sont finies mais leur combinaison
déborde. Un clamp ne rend pas un NaN admissible.

Le noyau vérifie maintenant la finitude de la courbure et des coefficients avant
la division. Il conserve les sondages évalués, leur ordre d’acceptation et leurs
crédits consommés ; il écarte seulement l’interpolation non définie. Le meilleur
échantillon connu demeure sélectionné. Des évaluations toutes infinies gardent
leur refus explicite ; aucune solution ni preuve d’infaisabilité globale inventée.
Les coefficients finis conservent leur seuil/loi antérieurs.

Les deux gardes coûtent O(1) de temps/mémoire auxiliaire, sans rappel du provider,
allocation, retry ou remboursement. Pour S sweeps/D actuateurs, les bornes de
recherche et de callbacks restent celles de `motion_driver_search.h` ; leurs
coûts propres restent exclus du seul garde scalaire. Aucun gain CPU ou amélioration
asymptotique revendiqué. Ce contrôle de validité n’est pas une tolérance numérique
permettant d’accepter une violation positive.

## Architecture et autorités

Le noyau reste consommateur du contrat statique `MotionControlEvaluator` ; objectif,
rollout, politique et ledger gardent leurs propriétaires. Aucun World, contrôleur,
oracle géométrique ou événement global dans ce calcul. Le résultat par valeur
est un candidat échantillonné, pas un Certificate de monde ni une Admission.
Le consommateur revalide sa source, publie sous sa transaction puis conserve
l’unique autorité physique et l’acquittement hôte. Aucune API/ABI C++/C/Java/Studio,
configuration générée ou plafond n’est changé.

SRP/DIP : le garde appartient à la validité de l’interpolation, pas au backend
physique ou à un adaptateur Ground. Substituabilité : tous les actuateurs envoyés
au provider restent valides, l’infini de refus conserve sa signification et les
exceptions/quotas gardent leurs causes. Le noyau existant suffit ; aucun autre
algorithme, cache ou chemin de recherche ajouté.

## Qualification ciblée

Le seul contrat `motion-model-api` reproduit le rouge sur chaque OS : compilation
et catalogue passent, le nouveau test échoue sur la commande invalide. Après
correction, quatre seuls CTests passent par OS : `motion-model-api`, `driven-motion`,
`driven-motion-api` et `lab-physics-branch`. Les modèles/API, le mouvement public,
le transport C et le consommateur physique direct restent ainsi exercés.

Quatre catégories nouvelles,42 cas chacune et par OS :

| Cas | Variations et garanties |
| --- | --- |
| Frontière infinie pendant le raffinement | Sept axes, deux signes, sweeps1/2/4 ; candidat fini admissible conservé |
| Coefficient d’axe infini | Mêmes variations ; aucun NaN envoyé au provider |
| Overflow depuis des évaluations finies | Mêmes variations ; garde avant division, pas de clamp d’un NaN |
| Refus partout infini | Mêmes variations ; aucun candidat admissible fabriqué |

Chaque callback vérifie le domaine des sept actuateurs et la borne de requêtes
existante ; les catégories avec témoin fini conservent une sélection admissible.
Les tests historiques couvrent toujours exceptions originales et quotas parent
sans remboursement. Les36 traces du driver et les sorties des quatre contrats
sont identiques au parent, après retrait du seul nouveau bloc. Le CSV modèle
est également identique par OS. Les deux trajets permanents Lab restent dans leur
scope ; aucune nouvelle qualification de la matrice48 cas déduite.

La première version du nouveau témoin avait une complexité cognitive26 pour un
seuil25. Son calcul de violation est extrait en helper pur de fixture, sans
changer ses données ni attentes. Ensuite seul `motion-model-api` est recompilé/
rejoué par OS. Les quatre revues strictes/cognitives des deux headers passent,
LLVM22 vérifie leur format. Diagnostics initiaux conservés, aucun seuil ni linter
désactivé ; aucune nouvelle campagne des trois consommateurs inchangés.

Arbres et outils configurés réutilisés. Aucun Java, Studio, Recast ou benchmark
général exécuté. Les temps des runners restent des faits de validation, sans
comparaison de performance. La correction est scalaire et les sorties de route
qualifiées sont identiques : aucune nouvelle trajectoire synthétique à dessiner.
[qualification.json](qualification.json) relie sources, rouge/vert, résultats,
CSV et quatre revues. Aucun nouveau profil lancé ; REG-002 conserve les limites
de compatibilité déjà observées pour perf/Callgrind.

## Suite et stockage

Reprendre le raccord spatial séparé et son rejeu d’origine, puis les variantes
pertinentes avant intégration. Ce commit ne qualifie pas le prototype de support,
une nouvelle arrivée Ground, le dense, une source mutée, un corps inconnu ou une
capacité publique de contact/parking. Le ledger et les refus historiques restent
actifs. ARCH-001/KIN-001 demeurent ouverts ;128/222 et11 tickets actifs.

Scratch de ce lot limité à16 MiB, archive dédupliquée et vérifiée avant retrait
du seul owner exact. Le scratch de raccord en attente garde son plafond32 MiB
et sa référence/failure utiles ; pas de SDK, objet ou worktree copié. `archive.json`
et `storage.json` décrivent les preuves retenues et le retrait effectué.

Stockage clos :161 fichiers/3 885 843 octets Windows vérifiés puis retirés ;
archive74 408 octets. Scratch Linux final absent, zéro fichier à cette vérification,
sans prétendre à une rétention historique complète de `/tmp`. La comparaison
spatiale en attente conserve3 854 333 octets avant sa métadonnée de passation.
