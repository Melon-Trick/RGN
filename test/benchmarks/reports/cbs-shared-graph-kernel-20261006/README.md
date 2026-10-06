# Noyau partagé de graphe entier CBS

PLAN-001 / ARCH-001, 6 octobre 2026, référence `6d4a78d0`.

Le raffinement retenu mélangeait la collecte des observations du cache, la
conversion des coûts unaires et la certification par affectation/cycles. Ces
deux derniers calculs ont maintenant leurs contrats et stratégies propriétaires
dans `coupling_bounds`. Le collecteur possède ses stratégies injectées et les
invoque const ; sa composition par défaut sélectionne les mêmes calculs.
Le solver d'affectation et le certificat de cycles existants restent uniques.

Le contrat du graphe ne prétend aucune provenance canonique de cache. Son
consommateur fournit une matrice symétrique à diagonale zéro, dont les demandes
entières sont certifiées avec la même preuve objective que la base. Une inconnue
contribue zéro ; un refus de forme, de numérique ou d'affectation ne devient
jamais `noPath`. Le graphe est emprunté pour l'appel, le scratch est PMR et
libéré sur exception. Les étapes du solver conservent leur admission de travail.
Le solver injecté demeure emprunté const pendant la vie de sa stratégie ;
la preuve est possédée par valeur. La conversion unaire lit une fois par acteur.
La matrice nulle conserve la base originale, y compris le zéro signé.

Les identités positives du cache, observations payées, premier scalaire primé,
minima canoniques et normalisation restent dans leurs consommateurs existants.
Cette extraction n'active aucun historique hérité ni nouveau mode public,
ABI, algorithme Java ou branche spécifique dans Studio.

## Cinq catégories bornées

1. **Certification numérique indépendante.** Fixture CI active sous NDEBUG :
   9 216 matrices, 64 graphes binaires, 24 permutations et six échelles dyadiques
   de −1074 à 900. Les bornes sont comparées à l'énumération indépendante des
   demandes entières. Les anciens 288 cas pondérés, deux layouts de cache et
   six échelles sont rejoués. Sept refus, matrice vide et zéro signé sont inclus.
2. **Contrats, ownership et budgets.** Deux compositions substituent réellement
   les ports : stratégie de graphe possédée/non copiable, invocation const,
   refus unaire sans appel au graphe. Les anciens 12 modes, 78 préfixes de
   travail, huit seuils PMR et dix substitutions d'affectation conservent
   leurs résultats et libérations. Clang22/GCC13 Linux, ASan/UBSan et GCC13
   Windows donnent les mêmes sorties ; aucun test désactivé par NDEBUG.
3. **Architecture.** Contrats distincts des implémentations, collecte séparée
   du calcul ; aucune copie du solver ou de la certification des cycles.
   Deux unités réelles passent Clang-tidy strict. Complexité des nouvelles
   stratégies au plus5, collecteur7, fixtures8 ; seuil17 inchangé. Le premier
   pilote de test omettait deux imports directs : son refus, ses sources et
   ses sorties sont conservés. La variante finale injectée possède sa revue.
4. **Consommateurs historiques et Studio.** Runner de développement sur l'arbre
   réutilisé : CBS11, CBS/Recast18 avec mondes édités et deux sens,
   coordination35 et Gradle nativeTest/Javadoc/publication passent. Cinq replays
   Studio conservent tous les champs non temporels, travail et scratch compris :
   deux12 arrivent, trois24 restent au quota. Le vrai Studio est reconstruit
   sur main via `tools/editor/run.ps1` ; ses trois contrôles passent, avec
   chemins relatifs, espaces, import et refus sans build. Les images sont inspectées.
5. **Régressions contrôlées.** Dix-neuf benchmarks sur vingt ont des binaires
   identiques. Navigation-engine et les catalogues physiques sont comparés sur
   huit tours alternés avec contrôles de référence ; gardes fonctionnels,
   ressources, temps natifs et seuils10%/5ms originaux passent. Les workloads
   et baselines sont vérifiés inchangés. Aucun gain CPU revendiqué, ni verdict
   du profil global streaming/GPU.

Les sources originales et bibliothèques de référence restent conservées dans
la validation locale. Les 1 488 entrées natives préexistantes sont hashées ;
les 1 486 hors deux fichiers modifiés sont vérifiées intactes. Six nouveaux
headers propriétaires sont ajoutés. Les versions initiales de l'extraction,
la composition finale, commandes, sorties, campagnes et producteurs figurent
dans `evidence.zip`. `manifest.json` vérifie chaque entrée par SHA-256 et le CRC
de l'archive. Les exécutables locaux sont décrits par leurs hashes, sans être
publiés dans l'archive. La référence Git metadata WSL reste intentionnellement
`2c63cb3b` ; elle ne remplace pas la référence des sources `6d4a78d0`.

## Suite

Essayer séparément l'historique de16 minima complets à ticks zéro dans le même
preview immuable, avec stockage PMR, lectures admises et publication atomique
après préparation complète. Son plancher hérité doit utiliser ce noyau partagé
et garder une provenance distincte du minimum canonique. Mesurer charges,
refus et replays avant toute activation. Les huit refus Studio24, les onze
tickets, Placement.validate35, Ground/GPU/streaming et la revue globale ARCH-001
restent ouverts ; aucune conformité universelle ni dossier propriétaire vidé.

![Écarts de ressources natifs](resources.png)

Vert : baisse ou égalité ; rouge : hausse interdite. Les cinq écarts sont nuls.

![Import ouvert dans le vrai Studio](studio-import.png)
