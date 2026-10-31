# Politique d’admissibilité du driver séparée

31 octobre2026 — ARCH-001/KIN-001/LINT-002, référence `0a11b632`.
Le driver sépare désormais son objectif numérique, son rollout et l’évaluation
d’admissibilité, dans ses propriétaires existants. Aucune nouvelle recherche,
aucun réglage, défaut, budget ou mode SDK ; pas de changement C/Java/Studio.
Les deux anciennes entrées Native conservent leurs décisions et leur travail
sur les consommateurs directs qualifiés. Aucun nouveau fichier de production.

## Contrat et composition

Le port privé `IMotionDriverConstraint`, dans `motion_driver_target.h`, reçoit
source, prévision immédiate complète et intervalle. Il renvoie une violation
non négative, zéro pour un candidat autorisé, positive ou infinie pour un refus
échantillonné. NaN et valeurs négatives sont des erreurs de contrat, propagées
sans relance. Le nombre de requêtes est borné par celui des évaluations de la
recherche existante ; les coûts propres des politiques ne deviennent pas des
crédits d’intégration de modèle.

Composition possède source/géométrie/capacités fermées, durée de vie, sérialisation
et quota de requêtes. Aucun emprunt ou callback ne sort dans le résultat par
valeur. L’interface ne voit ni World, contrôleur, réservation, Engine, Jolt ni
bus global ; elle n’applique rien. Une requête ne publie pas un état et n’accorde
ni permission, retry, remboursement ni promesse de contact/parking futur.

`TargetMotionConstraint` adapte le calcul dynamique existant. L’entrée originale
compose ce propriétaire final sur pile ; elle conserve le mode non contraint
quand `target.limits` est absent. L’entrée interne avec contrainte explicite
compose une **restriction supplémentaire** avec les limites natives par maximum
des violations. Elle ne permet jamais de remplacer ces limites. La restriction
est évaluée après le calcul natif, y compris si celui-ci refuse ; les valeurs
sont validées avant le maximum, pour ne masquer ni NaN ni résultat négatif.
Le coût et le rollout gardent exactement leur ordre antérieur.

Le port est utilisable par les compositions Native privées, sans identité de
mode, builder public ou transport supplémentaire. La contrainte spatiale du
vrai propriétaire de mouvement reste aujourd’hui après le fit ; ce lot ne la
raccorde pas à la sélection et ne revendique aucune nouvelle arrivée Ground.
Les deux implémentations de rollout et les deux adaptations de contrainte sont
substituées sous les mêmes contrats de test.

| Sémantique | Propriétaire conservé |
| --- | --- |
| Intent | Contrôleur et cible admise |
| Candidate | Rollout fermé, objectif séparé, politique et recherche partagée |
| Certificate | Le score est une évaluation numérique des échantillons, pas un certificat de monde |
| Admission | Validité/support, fraîcheur et transaction restent chez le consommateur |
| ExecutionAuthority | World/hôte applique une fois après son admission |

Le dernier résultat immédiat est réévalué par le rollout selon le protocole
historique ; ce refactor ne transforme pas une politique numérique en contrôle
de fraîcheur, ni en transaction physique. Une réponse finale différente ou une
mutation de source doivent toujours être traitées par l’admission propriétaire.
La provenance observée et les acquittements restent distincts du score.

## Architecture et coûts

SRP : le rollout prédit, le helper d’objectif calcule le coût, la politique
évalue l’admissibilité, le noyau sélectionne. OCP/DIP : le fit consomme le port,
la composition fournit la restriction ; aucun branchement par scène/mode dans
la recherche. LSP : mêmes unités, source fermée, résultat complet, erreur/quota
originaux et absence d’effet. ISP : une seule opération d’évaluation.
Les commandes/résultats de mouvement existants portent leurs transitions ; pas
d’événement par opération mathématique et pas de nouvel owner de corps.

S=sweeps et D=7 actuateurs : la recherche garde sa borne détaillée dans
`motion_driver_search.h`, ses sondages, ordre et tie laws. Chaque candidat ajoute
au plus une requête de politique explicite, O(1) d’orchestration hors coût du
provider. Stockage propre O(1), aucun tableau, cache ou allocation retenue.
Le chemin natif utilise le type final connu de la composition statique ; la
politique explicite conserve son dispatch. Aucune amélioration asymptotique,
mesure CPU/RSS ou optimisation de code généré n’est revendiquée. Les commentaires
d’implémentation excluent explicitement callbacks, allocation et reclamation.

## Qualification ciblée

Trois seuls CTests par OS, via `motion-driver-evaluation` et
`lab-physics-branch` : modèle/API, mouvement piloté et branche physique Lab.
Arbres configurés réutilisés ; aucune campagne Java, Studio, Recast, benchmark
ou catalogue48 cas relancée. Le CSV modèle et les sorties historiques des trois
contrats sont identiques avant/après, après retrait du seul bloc de test ajouté.
Les36 traces historiques du driver et les deux trajets complets permanents Lab
restent ainsi conservés. Le résultat9/48 de la campagne Ground précédente garde
son périmètre daté ; il n’est pas une nouvelle qualification globale de ce lot.

Cinq catégories nouvelles par OS :

| Contrat | Variantes |
| --- | ---: |
| Politique dynamique indépendante et politique permissive ne relâchant pas les limites, deux modèles, trois échelles/deux sens |12 |
| Restriction spatiale générique, trois axes/échelles/deux sens, progrès et source inchangée |18 |
| Refus positif/infini, deux rollouts, aucun candidat final fabriqué |4 |
| Valeurs invalides−1/−inf/NaN, deux rollouts, échec au premier forecast sans retry |6 |
| Exception originale/quota de requêtes aux appels1/3/7, deux rollouts, travail consommé conservé |6 |

Les tests de refus comparent le travail rendu aux appels effectifs, et vérifient
l’absence de finalisation. Les exceptions ne remboursent aucun appel de modèle ;
le fournisseur instrumenté conserve leur compte même sans résultat de fit.
Les demi-espaces de test sont relatifs à la source : aucune identité de scène,
coordonnée spéciale ou catalogue d’exception dans le comportement de production.

Six revues strictes/cognitives des trois unités passent au seuil25 inchangé ;
LLVM22 vérifie leur format. Les includes directs manquants de l’ancien header
et du nouveau témoin sont corrigés, l’ancien include `optional` inutilisé retiré.
Diagnostics initiaux conservés ; aucune règle désactivée.

La phase `before-linux` a démarré tard dans WSL et compilé des sources modifiées :
elle est explicitement exclue comme référence malgré son passage. Les trois
sources parentes exactes sont restaurées pour `reference-linux`, son processus
est attendu jusqu’à terminaison, puis le candidat est remis avant `final-linux`.
La référence Windows est `before-windows`. Les snapshots, commandes, journaux,
hashes et réconciliation sont retenus ; pas de copie SDK ou nouvel arbre.
La première variante du port a aussi été renforcée avant intégration pour que
la politique supplémentaire ne puisse pas effacer les limites natives.

[qualification.json](qualification.json) vérifie les sorties exactes, sources
finales, cinq catégories, CSV et six revues. Les temps du runner sont conservés
comme faits de validation, sans comparaison de performance. Aucun nouveau profil
lancé : le défaut de compatibilité de l’outillage du lot Ground reste sous REG-002.
Aucune courbe synthétique fabriquée pour cette extraction sans changement de route.

## Suite et limites

Composer maintenant la restriction dynamique/support au propriétaire Ground,
avec ses hypothèses/source, budget et admission, avant toute modification de la
sélection. Les refus initiaux et retours, trois plafonds avant fin ordonnée,
perturbations, dense et ports publics restent ouverts. Le comportement actuel
n’a pas gagné de solution par cette seule extraction.

ARCH-001/KIN-001/LINT-002 restent ouverts ;128/222 et11 tickets actifs. Aucun
score de test ne qualifie une capacité publique ou le projet entier. Le scratch
est limité à32 MiB, puis vérifié/archivé/dédupliqué et retiré sous son owner exact ;
les arbres configurés et références utiles restent en place. L’inventaire de
l’archive et le bilan de retrait sont dans `archive.json` et `storage.json`.

Stockage clos :148 fichiers/4 308 791 octets Windows vérifiés puis retirés ;
archive69 068 octets. Scratch Linux final absent, zéro fichier à cette vérification ;
aucune rétention historique complète de `/tmp` déduite.
