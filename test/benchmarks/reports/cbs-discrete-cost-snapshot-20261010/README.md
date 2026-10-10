# CBS : marge certifiée du graphe payé

PLAN-001 / ARCH-001, **10 octobre 2026**, code livré `fbf12659`, suivi
`9ad9a5cb`. Les huit grands exacts restent ouverts. Le modèle discret du
graphe complet déjà payé a un optimum certifié de **287 ticks**, soit seulement
**0,00833333283662796 s** de plus que la borne native sur cette même capture.
Ce résultat ne justifie pas l'ajout d'un solveur de couverture discret dans
le moteur. Il ne prouve aucun optimum ni aucune faisabilité physique.

## Cinq catégories

1. **Capture et provenance.** Observer privé sous contrat readonly/noexcept,
   copie bornée de valeurs dans un propriétaire alloué avant le verrou ;
   sérialisation après sa libération. Preuve dyadique, unaires, masques, bases
   de routes et graphe proviennent de la même préparation de racine ; le coût
   et le plancher sont confirmés après admission. 576 captures varient les
   tailles1/2/4/16/63/64, routes1/2/4/64, masques, échelles et horloges.
   Huit refus de capacité/forme/provenance, données source non modifiées.
   Le buffer privé ajoute **67144 octets sur le heap hors PMR** ; aucune
   qualification de mémoire processus ou de performances.
2. **Calcul hors ligne et certificat indépendant.** Graphe24 sommets,
   32 arêtes positives, composantes11/1/12. Les coûts de chaque route active
   et chaque tick0–100 constituent une relaxation : occupations et capacités
   d'attente sont omises. Le clipping au premier coût couvrant toute demande
   incidente préserve le minimum de ce modèle ; les domaines retenus sont
   des intervalles entiers en ticks. Cela ne prouve pas que toutes les autres
   routes physiques sont sur cette grille. SciPy1.11.4 propose une solution
   et un dual avec coupes de cycles impairs de tailles3/5/7. Un vérificateur
   sans SciPy reconstruit les domaines, vérifie les coupes, le primal et les
   multiplicateurs rationnels exacts. Borne duale arrondie et primal entier
   égalent287. La précision vient des entiers natifs, pas des anciens logs
   à six chiffres. Pas de nouvelle bibliothèque de production.
3. **Oracles, corruptions et mémoire.** 192 petits modèles exhaustifs
   indépendants contrôlent le clipping et les coupes. Cinq corruptions du
   certificat sont rejetées : fausse borne, primal infaisable, dual invalide,
   fausse coupe, domaine altéré. Clang22.1.8 avec ASan/UBSan : capture et
   contrats de recherche verts ; ceux-ci rejouent576 modèles/1152 recherches,
   94 interruptions, huit refus d'allocation et18 cas de ports. Ces derniers
   contrôles concernent les deux portées payées ; ils ne prouvent pas tous
   les préfixes ni la substituabilité de toute la physique.
4. **Consommateurs et replay.** Trois anciens consommateurs reliés à l'archive
   privée passent : catalog, reservations, domain-composition. Sur le même
   aller24, tous les champs catalogue égalent la référence à collecte racine :
   million de contrôles,280 états,5152708 octets PMR, zéro arrivée, exit1
   attendu pour le refus au budget. Racine244072 contrôles ; coût
   115,60000602900982 s, plancher120,3750062789768 s. La première lecture JSON
   a été refusée après intercalage du statut stdout dans stderr. Le log et
   sa récupération provisoire sont conservés ; le rejeu final utilise deux
   flux distincts et donne exactement la même capture. Aucun refus de
   lecture compté comme une réussite.
5. **Architecture et isolation.** Port, valeur, propriétaire de sortie et
   adaptateur physique dans leurs fichiers propriétaires. Les kernels de
   recherche, coûts, conversions et collecte payée du lot précédent restent
   partagés. Archive384 objets,383 identiques à la référence ; seul l'objet
   CBS est substitué. Archive principale inchangée. CRC des ZIP et SHA de
   chaque entrée vérifiés. Aucun mode public, ABI ou code Java ajouté.

## Décision et limites

Le gain discret est `1118481/134217728` seconde sur cette relaxation.
Les conflits de routes et les contraintes d'ordre supérieur restent absents
de ce modèle. Le prototype de capture reste hors production. La suite utile
est de mesurer une sélection des conflits exploitant les preuves complètes
déjà retenues, sans repayer de minima ni muter les nœuds admis.

Caps originaux conservés :1000000 contrôles,4096 états,64MiB,1800 pas,120 s.
Sept autres grands cas, Java/Recast/GUI, timings contrôlés, RSS et revue
stricte/complexité ne sont pas requalifiés. ARCH-001 et PLAN-001 restent ouverts,
notamment `constrainedPairBounds` à22. Aucun ticket clos ni progrès universel.

![Comparaison des champs natifs](work.png)

Rouge : refus au quota, à gauche sans capture, à droite avec capture.
Les barres affichent les contrôles et arrivées mesurés ; les autres champs
figurent dans les mesures JSON. Ni durées contrôlées ni heap diagnostique.

[Mesures](measurements.json), [capture exacte](snapshot.json),
[certificat](cover-analysis.json), [vérification](cover-verification.json),
[isolation](archive-isolation.json), [reçu](receipt.json),
[preuves et refus](evidence.zip), [producteurs](producers.zip),
[manifestes SHA](manifest.json).

Rejeu depuis la racine après extraction des producteurs sous `build/` :
`python build/cbs-discrete-cost-snapshot-20261010/verify_cover.py` pour le
certificat indépendant. Les compilations/replays privés nécessitent l'arbre
Windows editor et l'archive de référence datés ; ils ne remplacent pas les
scopes de `tools/test/development.py`. SciPy sert uniquement à proposer le
certificat hors ligne, dont la vérification ne dépend pas de cette librairie.
