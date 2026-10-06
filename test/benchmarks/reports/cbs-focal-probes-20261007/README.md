# Sélection CBS focal : preuve privée et séparation de garantie

PLAN-001 / ARCH-001, **7 octobre 2026**. Production conservée : `97da8b22`,
cache relatif compact direct. Linux x86_64 Clang22 Release, GCC Linux/Windows13,
ASan/UBSan. Aucun comportement focal intégré ni mode public exposé.

## Diagnostic et architecture

Le [papier ECBS/EECBS](https://arxiv.org/pdf/2010.01367), §2.3–3, distingue
l'enveloppe admissible de la priorité vers un but. Cet essai utilise une seule
fenêtre focal, sans estimations apprises ni les trois files EES : **ce n'est pas
EECBS**. Aucun solver externe benchmarké, aucune vitesse publiée transférée.
Le modèle RGN garde ses catalogues, départs quantifiés, corps, horizon et occupation.

Contrat d'Open, propriétaire heap et propriétaire focal distincts. Admission,
déduplication, transfert de clé, rétention, budgets et moteur CBS restent partagés.
Contrat numérique/priorité séparé ; l'écart de coût a son propre fichier. La
priorité n'est pas une preuve physique, aucun nom/ordre de scène ni coordonnée
ne sélectionne un comportement. Stockage PMR, refus numériques avant allocation,
clear/libération et propriété sont vérifiés.

Chaque nœud sélectionné a un plancher admissible≤facteur×minimum des planchers
ouverts. Ces feuilles et partitions sont finies et exhaustives sous le contrat
du domaine, leur clé canonique conserve les descendants ; le minimum ouvert
borne l'optimum restant. Un but conserve son coût exact : la fenêtre permet
donc une garantie **bornée**, conditionnelle à ces contrats. L'ordre ordinal
peut accélérer ou ralentir la recherche et un quota peut toujours refuser.
Le résultat publié ne certifie pas tous les chemins géométriques possibles.

## Cinq catégories vérifiées, avec refus explicites

1. **Queues et propriété** :256 traces/12288 pops, quatre facteurs et deux ordres,
   identité unique, plafond respecté, facteur1 même ordre que le heap d'origine
   pour les deux priorités. Propriété des payloads, clear, refus PMR et zéro fuite.
   Ancien contrat canonique :56 cas identité/refus,60 matrices, alias fort,
   transform refusée, clé absente et transfert terminal sans allocation.
2. **Objectif indépendant** :384 substitutions de graphes/49152 combinaisons
   exhaustives par essai, trois échelles et deux sélections de conflits.
   Faisabilité, infeasibilité, coût≤facteur×optimum, charge et refus conservés.
   Facteur1 reprend les contrats exacts et six bornes héritées,56745 estimations
   de sous-ensembles conservées (compte exact dans les logs).
3. **Numérique et plateformes** :4096 plafonds comparés par fractions exactes,
   frontières zéro/subnormal/max, Clang/GCC Linux, ASan/UBSan et GCC Windows pour
   la priorité coût1,25. Le produit naïf donne1626 dépassements : rouge conservé,
   arrondi conservateur vert. Facteur1,5 vérifié séparément4096 fois sous Linux.
   Deux unités strictes pour le premier essai, nouvelles fonctions moteur≤11,
   fixture≤7/seuil17. Le premier refus de base multi-TU conservé puis réparé.
   La fonction de recherche historique22 reste sous ARCH-001 ; pas de revue
   stricte fraîche/Windows des variantes Écart et facteur1,5.
4. **Studio physique** :trois séries figées de cinq scènes, budgets et oracle
   inchangés. Priorité coût1,25 :quatre arrivées, dont deux grands cas24 auparavant
   au quota ; retour24 toujours refusé. Priorité écart :deux arrivées12, trois24
   toujours au quota. Facteur1,5 :tous les champs non temporels égaux à1,25 sur
   ces cinq scènes ; aucun argument observé pour élargir davantage la garantie.
   Sécurité vérifiée pour les arrivées, destinations≤tolérance originale.
5. **Anciens consommateurs** :prototype borné18/21, dix Recast/catalogues et
   ancien Studio passent ; les trois minima exacts refusent, sans seuil changé.
   Variante facteur1 :**21/21**, y compris ces trois minima. Ce contrôle garde
   l'obligation de séparer la famille publique, pas de remplacer CBS exact.

| Scène | Travail exact | Coût1,25 : travail / arrivées | Écart1,25 : travail / arrivées |
| --- | ---: | ---: | ---: |
| 12 aller | 690750 | 220537 /12 | 143842 /12 |
| 12 retour | 163975 | 273689 /12 | 178399 /12 |
| 24 aller | 1000000 | 920890 /24 | 1000000 /0 |
| 24 retour | 1000000 | 1000000 /0 | 1000000 /0 |
| 24 transformé | 1000000 | 853290 /24 | 1000000 /0 |

Sommes des arrivées12 :exact57.516670 ; priorité coût62.500003/62.900003,
priorité écart59.266670/58.733336. Les deux24 résolus coûtent134.833340 ; leur
optimum exact n'est pas mesuré. Retour12 priorité coût :travail+109714,
pic PMR+7072 octets ; cette priorité n'est pas un gain uniforme.

![Travail et mémoire mesurés, deux priorités privées](resources.png)

Vert :baisse/égalité ; rouge :hausse. Échelle commune par métrique. Les routes et
coûts changent volontairement dans l'essai borné : le comparateur exact reste
rouge et n'est pas transformé en garde vert. Aucun timing contrôlé, benchmark
CPU, parité publique C/Java ni session desktop de ces modes qualifiés. Le launcher
et les benchmarks de production restent ceux du [lot compact](../cbs-relative-key-layout-20261006/README.md).

La première série a chevauché une reconstruction privée :supersédée et conservée.
Les mesures retenues viennent ensuite d'un binaire figé avec snapshot des sources,
commandes et SHA avant le premier replay. Les erreurs initiales de préparation
et de liaison du harness sont conservées. Configuration réelle dans les receipts ;
ancien libellé console1,25 du build facteur1,5 corrigé dans le producteur.

## Suite autorisée et limites

Préparer une composition de queues sous contrat conservant le heap exact, puis
un mode borné explicite avec facteur et diagnostic de garantie dans C++/C/Java
et Studio. Préserver les anciens préfixes ABI, les constructeurs Java et les
documents Studio par défaut exacts ; valider hors-capacités, annulation, PMR,
publication et rendu. Compléter variations de corps/dynamique/topologie, les
huit grands cas, anciens lots et mesures contrôlées avant toute activation.

Les huit grands refus de **production exacte** restent ouverts :les deux arrivées
privées ne les ferment pas. Onze tickets, Ground/modèles mixtes, GPU, streaming
et revue globale ARCH-001 restent ouverts. Aucun dossier propriétaire vidé.
Archive CRC/SHA Linux-Windows ; aucune qualification universelle.
