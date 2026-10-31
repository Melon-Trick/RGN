# Évaluation du rollout séparée de la recherche d'actuateurs

31 octobre 2026 — ARCH-001/KIN-001, référence `2cd47b20`.
Le driver possède maintenant le contrat privé `IMotionDriverRollout` et son
adaptateur stateless. Les appels publics, modèles, réglages, budgets et headers
ABI restent conservés. Aucun backend de contacts ou parking supplémentaire livré.

## Propriétaire et composition

`MotionDriverRolloutInput` emprunte les réglages, l'environnement et l'observation
immuables d'un fit, avec son intervalle. `evaluate` calcule d'abord l'horizon à
contrôle tenu, puis le pas immédiat indépendant depuis cette même observation.
`immediate` produit le pas final du contrôle sélectionné, avec le même appel
supplémentaire qu'avant. Chaque intégration est comptée avant callback, y compris
si elle lève ou renvoie un pas invalide. Aucun reset, remboursement ou retry.

L'ancienne entrée `driveMotionTarget(model, ...)` compose sur pile
`StatelessMotionDriverRollout`, puis appelle le noyau commun prenant le contrat.
La validation, l'objectif, les raffinements, les égalités de coût et la sélection
restent dans `navigation_motion_driver.cpp`. L’ancienne lambda locale `run`
est retirée ; les entrées modèles existantes utilisent le même adaptateur. Les parties de
calcul des coûts et de recherche sont identiques après normalisation des blancs.

Le port ne retient ni vue d'entrée ni référence au compteur après l'appel. Pour
P pas d'horizon, l'adaptateur conserve P+1 intégrations par évaluation et une
pour la sélection finale, en O(1) stockage auxiliaire. Il n'alloue pas ; les
modèles gardent leurs coûts propres, allocations, exceptions et durée de vie.
Le coût de dispatch/retour est mesuré ci-dessous ; aucune optimisation revendiquée.

SOLID : le driver consomme un contrat adapté à l'évaluation, la composition
choisit l'adaptateur, et les modèles existants restent stateless. La deuxième
implémentation de test utilise ses propres curseurs de branche sous la même
suite ; aucune logique d'hôte ou branche par modèle ajoutée au noyau. Le futur
backend de contacts devra posséder son état solveur, son horloge et ses ressources
bornées ; ce contrat privé n'admet pas implicitement ces capacités.

Intent garde l'observation et les choix du caller ; Candidate porte les
prévisions. L'admissibilité sous profil ne devient pas un Certificate de route
ou de collision. Les contrôles des propriétaires de mouvement restent avant
Admission, et l'hôte garde ExecutionAuthority. Aucune autorité ou événement
global supplémentaire pour ce calcul pur.

## Qualification ciblée

![Cinq catégories du contrat de rollout](outcomes.png)

Par OS : 36 variantes de branche/travail, 24 fits comparés entre les deux
implémentations sous objectifs ordinaires et contraints, 10 exceptions et 10
pas invalides aux cinq positions horizon/immédiat, 20 refus d'entrée avant toute
intégration. Sources conservées, crédits initiaux non nuls et validation en
court-circuit restent vérifiés. Les deux modèles natifs véhicule/6-DoF sont utilisés.

Le scope `motion-driver-evaluation` lance seulement `motion-model-api` et
`driven-motion`. Ils passent avant/après sur les deux OS. Les 36 traces de fit
conservent comptes, digests des entrées/sorties de chaque callback et résultat
final ; les stdout historiques restent identiques hors nouvelle ligne de
conformité. Les CSV sont exactement conservés par OS : 9453 octets Windows,
9252 Linux. Les digests sont des témoins de régression, pas une preuve universelle
d'identité numérique ; les assertions de valeurs des contrats restent actives.

Après les réparations de revue, les deux contrats repassent par OS. Une dernière
correction de type arithmétique dans le seul témoin et l'ajout du scope fin
`motion-model-api` sont rejoués sur ce seul CTest. La production est identique à
la cohorte précédente. Les 13 tests du seul fichier `test_development_scopes.py`
passent par OS. L'essai Python Windows initial échoue sur le TEMP du sandbox,
puis passe sous un scratch explicite du lot ; ses deux CTests étaient déjà verts.
Ce premier reçu n'est pas présenté comme entièrement passant.

Deux unités finales passent la revue stricte, avec leurs headers. Les fonctions
de fixture passent la revue cognitive. La recherche conserve une complexité
héritée **60→58**, seuil 25 inchangé : ARCH-001/LINT-002 restent ouverts, sans
revue cognitive globale passante. Les autres diagnostics introduits sont réparés
sans suppression : includes directs, initialisation atomique C++20, calcul de
borne du témoin et défaut explicite du sélecteur de fixture. Cinq fichiers C++
passent le contrôle de format22.

## Coût mesuré du driver

Un seul objet de driver par OS sert de référence ; les autres bibliothèques et
les flags Release sont communs aux deux binaires. Aucun SDK complet n'est copié.
Les deux binaires lient explicitement leur objet de driver ; les définitions
locales des fonctions sont vérifiées sur Linux. Le premier montage utilisait
une liaison partagée pour le candidat Linux ; il est corrigé avant cette
qualification finale et ses résultats restent conservés.
Le framework de régression existant effectue un warmup et huit triplets alternés
référence/candidat/contrôle, après arrêt des builds/revues. Chaque exécution fait
4608 fits, 887808 intégrations et garde la même signature de résultat.

| Timer interne médian | Référence | Candidat | Écart observé |
| --- | ---: | ---: | ---: |
| Windows | 277,039 ms | 274,407 ms | −1,0 % |
| Linux | 213,262 ms | 216,327 ms | +1,4 % |

Temps de processus et timer interne passent, avec contrôles de référence stables,
sous les limites 10 %/5 ms inchangées du profil commun. Cette mesure synthétique
ne qualifie pas les 21 benchmarks historiques, la physique de contacts ou la
mémoire totale. Aucun gain CPU ou relèvement de seuil annoncé.

## Preuves et suite

Les rapports/CSV Linux vivent sous `/tmp`. Une petite vue CTest reprend les deux
recettes configurées, leurs propriétés et leur répertoire de travail, en
redirigeant seulement le CSV vers ce scratch ; les métadonnées du build ne sont
pas modifiées. Objets et arbres configurés sont réutilisés après échec. Logs,
sources pertinentes, commandes, comparaisons, métriques et diagnostics initiaux
sont conservés dans l'archive vérifiée avant retrait des seuls scratchs et
binaires reconstructibles. Les builds et références actives restent intacts.
À la reprise finale, le scratch `/tmp` n'existe déjà plus ; les cohortes Linux
et les mesures terminales avaient été copiées dans le scratch du workspace.
Leur copie est archivée ici ; aucun volume Linux libéré ni archivage intégral
du contenu disparu de `/tmp` n'est revendiqué.

Suite : préparer le contexte de contact isolé sous les contrats de source,
horloge, durée de vie et ressources, puis qualifier son raccord au driver et
aux parcours existants. La complexité de recherche reste un lot distinct.
Pas de nouveau mode, API C/Java, passage Studio/Engine général, Recast ou campagne
globale déduit. Les refus Ground restent conservés. **128/222**, 94 ouverts,
11 tickets actifs ; aucune case composite close.
