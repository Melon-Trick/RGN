# Propagation des départs CBS fermés

9 octobre 2026. Référence `afeafd0f64f6d06e1195cd5e55f4294f5c02e883`.
Windows x86_64, GCC 13 Release strict, arbre Studio réutilisé ; analyses ciblées
Clang 22 sous Linux. Ce lot corrige une dépense superflue de quota, sans ajouter
de scratch ni changer les capacités, le domaine relatif ou les modes publics.

Le mode borné 1,25 arrive sur **10/10** grands replays. EES 1,25 reste à
**7/10** : les trois retours à 24 standard/ordre/repère refusent au million de
contrôles, avec sorties vides et corps sûrs. Ces refus restent des échecs
d'arrivée. L'exact large n'est pas requalifié par ce lot.

## Cause et contrat

La propagation refaisait tout le balayage N² dès qu'un départ était augmenté,
même lorsque cette augmentation installait exactement la borne demandée dans
une matrice déjà fermée. La chaîne de 24 participants chargeait ainsi 1 152
arêtes au lieu de 576, dans les deux ordres. Le même nouveau test compile sur
l'ancienne implémentation et échoue sur cette assertion ; il passe après.
[Rouge/vert](red-green.json), [refus initial](reference.log).

Pour une matrice max-plus fermée D et les départs initiaux u, l'enveloppe
C(u) vaut `max_i(u_i + D_ij)`. Elle est extensive et idempotente. Durant un
balayage asynchrone, des augmentations exactes restent inférieures ou égales à
C(u) ; chaque composante visitée atteint au moins C(u), donc le balayage finit
exactement sur C(u), indépendamment de l'ordre. Un saut unaire au-delà de la
demande introduit une nouvelle graine et exige un autre balayage.

Le contrat statique `ReservationDifferenceDeparturePropagation` décrit les
vues empruntées, un oracle unaire monotone retournant le premier départ admis,
les ticks finis bornés, les arêtes payées/annulables et les refus sans
publication. L'implémentation unique `ReservationClosedDeparturePropagation`
appartient à `cbs/difference_bounds` ; `ReservationDelayBands` la compose sous
ce contrat. L'ancien corps de propagation est supprimé. Aucun dispatch de
scène, cache additionnel, copie Java ou changement ABI. La fermeture et les
capacités restent admises par leurs services existants.

Cette preuve suppose une matrice fermée et l'oracle unaire du contrat. Elle ne
certifie pas une matrice arbitraire non fermée ni des départs continus hors de
ce domaine fini. Les sauts causés par des trous unaires restent propagés ; un
callback déclarant un succès sans installer la demande est refusé.

## Cinq catégories validées

| Catégorie | Résultat retenu |
| --- | --- |
| Oracle indépendant et refus | 512 cas de trous unaires, quatre layouts dense/int64/int16/int8 ; solutions admissibles énumérées indépendamment et minima composante par composante. Deux chaînes à 24 : 576 arêtes chacune. Quatre refus typés à l'arête 17. Rouge avant, vert après ; ASan/UBSan propres. |
| Anciens contrats CBS et Recast | Scope final `cbs-scale` 25/25, précédé de `cbs-bounds` 22/22. Dungeon/Undulating, routes aller/retour et mondes édités du corpus existant conservés. |
| Régression de ressources | Deux corpus de 3 456 paires ; 103 680 valeurs contrôlées par le framework natif. Seul le travail optimisé peut diminuer ; toutes les autres valeurs comparées, dont coûts/admissions/pics PMR, sont identiques. |
| Consommateurs et parité | Coordination 41/41 ; suite Java FFM, Spotless, Javadoc et publication Maven locale passent dans le même graphe Gradle. Aucun changement C/Java ou numéro ABI. |
| Grands replays bornés | 10/10 arrivées au facteur 1,25 : deux catalogues à 12, huit à 24 ; allers/retours, gabarits mixtes, ordre et repère variés, configurations et quotas d'origine. Audit des corps balayés et des sorties natifs conservé. |

[CBS/Recast](cbs-scale/regression.json), [CBS ciblé](cbs-bounds/regression.json),
[consommateurs](coordination/regression.json), [sanitizers](sanitizers.log),
[corpus](corpus-regression.json), [borné](bounded-large/receipt.json).

Le corpus configuré passe de 1 160 426 à 1 124 615 contrôles cumulés (-3,09 %),
EES de 1 175 776 à 1 139 920 (-3,05 %). Les sept grands succès EES gardent
coût d'arrivée, admissions, routes, requêtes fines et pics scratch ; seul le
travail baisse. Les comparaisons sont dans [large-regression.json](large-regression.json).
Les trois retours refusés ont été rejoués sur le binaire de référence conservé,
puis sur le candidat ; pas de reset ou relèvement de quota. À la limite du
budget, davantage de nœuds peuvent être admis après l'économie de contrôles.
[Référence](reference-returns/receipt.json), [EES actuel](ees-large/receipt.json).

![Trois replays EES, échelle commune](work.png)

Bleu : arrivée auditée ; rouge : refus au quota. Les deux barres désignent avant
et après. Les dix résultats complets restent dans les résumés ; l'image montre
trois cas représentatifs, pas une nouvelle campagne. Le rendu réutilise
`tools/visualization/render_cbs_policy_comparison.py` avec la configuration
mesurée explicitement renseignée.

Revue au seuil cognitif 17 : unité de tests et unité native strictes propres.
Le premier contrôle est conservé dans [tidy-before.log](tidy-before.log) : deux
helpers nouveaux et un ancien helper de largeur dépassaient le seuil. Leurs
responsabilités ont été séparées sans suppression de test ou hausse du seuil.
[Test final](tidy-final.log), [consommateur natif](tidy-native.log).

## Reproduction et limites

Les hashes des sept sources modifiées sont dans [inputs.json](inputs.json).
Les workflows retiennent commandes, build, XML CTest et résultats Java. Les
producteurs `red_green.py` et `compare_corpus.py` se lancent depuis la racine ;
le rouge requiert la référence Git conservée. `replay_large.py` réutilise les
entrées historiques sous `build/cbs-ees-20261009/history-inputs`, les audits du
framework et le runner choisi ; les scènes correspondantes sont conservées
dans les rapports antérieurs. `render.py` produit uniquement l'image depuis
les résumés natifs retenus, sans simulation.

Le desktop Studio a été relinké après le lot natif. Aucun nouveau contrôle
GUI interactif ou macOS. Le passage Studio 22/22 du déplacement de panneau
reste qualifié dans son propre rapport antérieur. Aucun benchmark CPU contrôlé,
mesure de mémoire processus, campagne globale ou progrès universel n'est établi.
Les trois grands retours EES, les huit refus exacts historiques, les capacités
mixtes hors corpus, le GPU et l'architecture globale restent ouverts. Prochaine
action : mesurer le comportement du modèle EES quand l'erreur moyenne de
distance atteint un ; caractériser séparément les caches/minima de paires.
