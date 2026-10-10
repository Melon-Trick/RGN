# CBS : préparation différée avant admission canonique

PLAN-001 / ARCH-001, 10 octobre 2026, référence de production `ca250a7e`.
**Prototype privé rejeté : huit grands exacts encore au quota, zéro arrivée.**
Le CBS de production reste inchangé. Aucun ticket ni cas exact clos.

## Cinq catégories

1. **Optimum indépendant.** Deux politiques de rétention, 64 graines,
   32 ensembles de buts/exclusions et trois échelles : 24 576 recherches exactes
   contre énumération des feuilles. Préparation avec normalisation, exclusion
   et bornes fortes ; coûts et résultats conformes, zéro mémoire PMR vivante.
   Chaque rôle effectue 14 526 préparations immédiates contre 11 388 différées.
   Cette économie abstraite ne prédit ni travail physique ni temps CPU.
2. **Quotas historiques.** 48 contrôles immédiat/différé couvrent trois
   échelles, les deux orientations de la sœur impossible et 1/2/3/4 crédits.
   L'impossible n'est jamais admise ; la sœur faisable garde les deux crédits,
   le plafond d'un crédit refuse. Le minimum des branches en attente possède
   aussi son contre-exemple dédié : un but prêt à coût100 ne masque pas une
   partition à coût1. Deux mutants compilés sont rouges sur ces contrats :
   admission prématurée et oubli du minimum en attente.
3. **Refus et ownership.** 18 interruptions et 23 allocations refusées
   s'échappent ; aucune solution de secours, zéro PMR vivant après retour.
   GCC13 strict passe. Clang22 ASan/UBSan passe les 24 576 résultats, quotas
   et refus avant l'ajout du contre-exemple dédié, ensuite qualifié par GCC.
   La première compilation Clang refusait des conversions de fixture ; elles
   sont corrigées. La revue stricte refusait des imports directs et les membres
   spéciaux du propriétaire. Corrections préparées, mais revue complète et
   cognition non requalifiées : ce prototype n'est pas intégrable sur ces preuves.
4. **Anciens consommateurs physiques.** Les objets retenus de
   `rgn.cbs-catalog`, `rgn.cbs-reservations` et `rgn.cbs-domain-composition`
   passent après relink contre l'archive privée. Le premier inclut les
   72 catalogues historiques aux plafonds 1/2/3 et les deux directions jusqu'à
   128 acteurs. Pas de nouvelle qualification Java/Recast/desktop ou globale.
5. **Huit scènes Studio et provenance.** Scènes exactement identiques à la
   référence, 1 800 pas, timeout120 s, contrôles physiques de sécurité rejoués.
   Caps inchangés : 1 000 000 contrôles / 4 096 nœuds / 64 MiB. Les huit refusent
   encore au million. Le pic PMR augmente sur certains cas ; aucun gain CPU,
   mémoire totale ou progrès général annoncé. L'archive remplace un seul objet
   CBS, ses383 autres payloads sont identiques ; bibliothèque et runner de
   production inchangés. Les contrôles de référence sont les sorties datées
   du [lot de suivi des contacts](../cbs-contact-following-20261010/README.md).

| Exact24 | Admissions production → essai | PMR production → essai |
| --- | ---: | ---: |
| Aller | 521 → 517 | 5 323 400 → 5 322 296 |
| Aller, corps variés | 602 → 599 | 5 868 968 → 5 873 584 |
| Aller, ordre | 524 → 518 | 5 326 964 → 5 324 716 |
| Aller, repère | 539 → 529 | 5 257 836 → 5 251 056 |
| Retour | 416 → 416 | 5 281 836 → 5 281 000 |
| Retour, corps variés | 427 → 426 | 5 769 124 → 5 772 564 |
| Retour, ordre | 399 → 398 | 5 280 364 → 5 280 620 |
| Retour, repère | 411 → 408 | 5 284 388 → 5 284 520 |

## Contrat et décision

Le domaine certifie une borne unaire avant normalisation. La file temporaire
possède les branches non admises ; elle ne modifie aucune clé canonique.
Une branche extraite termine sa préparation avant admission et n'y passe qu'une
fois. Le minimum prêt peut être traité seulement s'il ne dépasse pas le minimum
temporaire. Les priorités restent immuables dans chaque file. Capacité temporaire
et admissions cumulées partagent le plafond ; à capacité pleine, préparer les
attentes avant de traiter un nouvel enfant. Tout stockage reste dans le PMR de
la requête. Aucune exemption pour les états en attente ni hausse de quota.

Un port de préparation reçoit deux implémentations ; la boucle CBS reste unique.
La composition privée choisit le différé seulement pour le domaine relatif
certifiant la borne unaire. Les recherches bornées et domaines sans ce contrat
gardent la préparation immédiate. Ce port ne certifie pas un checkpoint partiel
sur les deux files. Les sources du runner précèdent leur formatage de revue ;
les résultats abstraits et mutants sont ensuite recompilés.

[Li et al., IJCAI2019, §6](https://www.ijcai.org/Proceedings/2019/0063.pdf)
décrivent le calcul différé d'heuristiques, puis raffinement lors du retrait.
Leurs mesures sur grille ne remplacent pas nos preuves de domaines physiques,
normalisation, allocations et quotas. Ce nouvel essai évite le refus historique
d'admission prématurée, mais ses huit grands refus ne justifient pas son activation.

Prochaine action : comparer une propagation de départs depuis l'extrémité d'une
contrainte ajoutée, sous preuve de parent déjà satisfait et matrice enfant fermée.
Vérifier sauts unaires, épuisements, refus et repli complet avant les grands cas.
PLAN-001, ARCH-001, les huit exacts et les autres limites restent ouverts.

[Mesures](measurements.json), [provenance](receipt.json),
[sorties/refus](evidence.zip), [producteurs privés](producers.zip).
