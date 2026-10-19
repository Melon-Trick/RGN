# Après la guidance : arrivée tardive et blocage persistant

Diagnostic du **19 octobre 2026**, référence livrée `f542a3cc`. Aucun comportement
produit, ABI, défaut ou plafond de solveur modifié. Les neuf refus historiques,
PLAN-001 et ARCH-001 restent ouverts/partiels. Seul le rendu des observations est
étendu pour lire les deux formats de CSV et conserver la plus longue abscisse.

## Ce que montrent les états natifs

Trois observations passives de 1 800 pas reproduisent tous les faits hors durées
des replays livrés. La boucle, les choix, le terrain et les solveurs sont inchangés ;
un client avec seulement `main` instrumenté lit les acteurs/contrôleurs/rapports,
sans oracle de géométrie ni mutation. Le relink sans modification retrouve
l'exécutable original par SHA-256. Les snapshots gardent positions, vitesses,
accélérations, commandes, progression, régions et routes réelles.

Au retour, la publication a lieu au pas 1 088 (18,13 s), avec 23 agents fixes et
41 actifs. Au pas 1 800 : 44 fixes, 20 actifs, **seulement trois stalled**,
14 avec vitesse/accélération non nulle, un seul hors région demandée.
Il était donc faux d'assimiler les 20 acteurs non terminaux à 20 blocages.

Le mélange publie au pas 1 124 (18,73 s), avec 25 fixes et 39 actifs.
À 30 s : 43 fixes, 21 actifs, 18 stalled, sept avec vitesse/accélération non nulle,
15 hors région. Celui-ci nécessite une analyse différente.

## Cinq catégories retenues

1. **Observation sans changement de décision.** Trois replays passifs/5 403
   échantillons, tous les faits natifs hors durées identiques. Aucun contrôle
   du mouvement ou callback de terrain ajouté à la lecture.
2. **Durée et permissions.** Six replays à 3 600 pas d'observation maximale par
   plateforme, sous les mêmes limites de recherche. Chaque préfixe de trajectoire
   original est identique bit à bit ; premières alertes et anciennes arrivées
   sont conservées individuellement. Sweeps, corps et dynamiques restent sûrs.
   Les six rapports Windows/Linux sont entièrement identiques hors durées.
   Les 322 états terminaux finaux Linux sont audités au repos exact et dans la
   région originale, sans fabriquer d'événement d'arrivée.
3. **Capacité spatiale indépendante.** 37 requêtes sur les snapshots de 30 s et
   49 sur les états finaux prolongés : 84 propositions natives, deux refus de
   budget, zéro octet retenu après retour. Seuls les acteurs réellement au repos
   sont interrogés ; aucun acteur mobile n'est artificiellement figé. Chaque
   requête reçoit explicitement un ledger distinct au même plafond utilisateur.
   Cela ne renouvelle aucun budget du produit. Les pairs actifs sont exclus
   explicitement de ce diagnostic : ni fitting collectif, ni admission dynamique,
   ni exécution ne sont certifiés par une route individuelle.
4. **Attribution CPU.** Profil du CLI livré sur le mélange avec les deux
   permissions, 3 600 pas, 49 Hz/DWARF 49 152 octets/1 024 pages : zéro inconnu,
   aucune perte observée, mêmes faits natifs que sans profilage. Environ 65,9 %
   inclusifs dans la prévision d'arrêt, 23,4 % dans l'amélioration par paire,
   26,2 % dans le rollout et 14,6 % dans la certification des paires. Ces parts
   se chevauchent ; ce n'est ni une somme ni une mesure de gain. Le premier
   essai à 99 Hz avait des pertes : conservé, exclu de cette attribution.
5. **Consommateurs et contrats conservés.** L'ancien graphique est reproduit
   à l'identique par SHA-256 ; le nouveau et le flamegraph sont inspectés.
   La bibliothèque native conserve son identité `e1c356b4…9595dad` ; les
   validations C++/C/Java et benchmarks du lot précédent restent datées,
   sans nouvelle qualification globale annoncée. Les propositions natives
   conservent limites, stratégies et contrôles publics.

| Ordre / permissions choisies | Maximum observé | Pas final réel | Arrivées | États terminaux |
| --- | ---: | ---: | ---: | ---: |
| Aller / guidance | 3 600 | 3 600 | 26 | 46 |
| Aller / guidance + finalisation | 3 600 | 1 677 | 26 | 64 |
| Retour / guidance | 3 600 | 3 600 | 15 | 56 |
| Retour / guidance + finalisation | 3 600 | **1 840** | 15 | **64** |
| Mélange / guidance | 3 600 | 3 600 | 21 | 46 |
| Mélange / guidance + finalisation | 3 600 | 3 600 | 21 | 46 |

Tous les verdicts restent `failed`. Au retour avec finalisation, il manque seulement
40 pas à la limite précédente de 1 800 : 30,67 s au total. La campagne originale
n'est pas requalifiée comme succès. Sans permission de finalisation, les huit
agents restants sont dans la région demandée, mais restent actifs/stalled.
Au mélange à 60 s, 18 acteurs restent actifs/stalled, dont 15 hors région et
16 exactement au repos. Les deux derniers ont encore des oscillations physiques.
Les 16 acteurs au repos obtiennent tous une proposition spatiale native contre
les 46 occupations fixes : cela n'établit pas la faisabilité du mouvement collectif.

![Progression native et activité physique](progress.png)

Vert : arrivés/garés ; orange/gris : classement du moniteur pour les actifs ;
bleu pointillé : vitesse ou accélération réellement non nulle. Les pointillés
verticaux marquent une publication. Même échelle 0–64 agents et 0–60 s.
Ces trois panneaux concernent la guidance **sans** permission de finalisation.

![Attribution CPU du mélange](flamegraph.png)

[SVG interactif](flamegraph.svg). Largeur : CPU utilisateur échantillonné inclusif ;
hauteur : appels. La capture porte sur le replay complet, pas seulement sa fin.
Les piles et sorties sont retenues ; les données `perf.data` brutes restent privées.

## Interprétation et suite

Les admissions finales réussissent : la prévision d'arrêt certifie un mouvement
sûr, y compris l'arrêt, sans garantir une arrivée. Le contrat actuel d'amélioration
optionnelle remplace deux trajectoires et préserve chaque projection locale.
L'hypothèse à évaluer est une coordination des composantes actives dépassant la
paire ; une hausse des plafonds ou une nouvelle relance spatiale aveugle ne découle
pas de ces observations. Les intersections exactes de chords de visée avec les
corps, retenues séparément, restent des diagnostics géométriques sans causalité
ou impossibilité prouvée pour la trajectoire réellement exécutée.

Les [auteurs d'ORCA](https://gamma-web.iacs.umd.edu/ORCA/) décrivent la sécurité
réciproque locale. [PIBT](https://arxiv.org/abs/1901.11282) impose des hypothèses
de cycles sur son graphe pour sa garantie de progression. Le
[code des auteurs ORCA/MAPF](https://github.com/PathPlanning/ORCA-algorithm)
illustre une coordination de sous-groupes après blocage.
[C-ORCA*, juin 2026](https://arxiv.org/html/2606.22757v1) utilise des dépendances
spatiales et peut faire céder un agent déjà à son but. Cette dernière règle
est incompatible avec notre contrat d'immobilité des corps garés. Aucun code,
algorithme ou garantie de ces travaux n'est transposé ici.

Prochaine unité : contractualiser le remplacement atomique d'un sous-groupe sous
les mêmes certificats, ledgers et contrôles, en conservant l'adaptateur par paire
et ses régressions ; ensuite seulement évaluer une coordination bornée. Pas de
déplacement de corps garé ni d'exception par scène. `qualification.json` et le
manifeste décrivent les sorties retenues et leurs empreintes ; recettes et sources
de diagnostic dans `evidence.tar.xz`, sans binaire.
