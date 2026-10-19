# Captures privées de contrôleur — 19 octobre 2026

Lot ARCH-001/PUB-001, consommateurs PLAN-001/KIN-001. Référence de comportement
`9b229bc9`, dernier diagnostic livré `aa781923`. Ce lot extrait la propriété des
snapshots ; **la coopération reste un prototype**. Aucun défaut, seuil, quota,
mode public, ABI ou algorithme de recherche modifié. Les échecs existants restent
visibles ; aucune case de `remaining.md` ni aucun ticket n'est clos.

## Contrat et architecture

`IntentControllerCapture`, privé sous `motion/avoidance/intents`, possède le
contrôleur et ses deux réservations d'identifiants local/partagé. Une capture
constante prête un contrôleur constant ; les rollouts utilisent leur copie
mutable. Les plans/supports immuables gardent leur contrat de partage existant.
La copie refuse explicitement une capacité absente et ne déclenche aucun reclaim.

Le remplacement admet les nouveaux tableaux avant de libérer l'ancien snapshot.
Un refus ou une exception conserve l'ancien propriétaire et ses crédits. La
destruction et l'affectation libèrent le contrôleur avant les crédits ; les
déplacements vident leur source. Une auto-capture compte les deux copies pendant
leur coexistence. La duplication du mécanisme d'admission dans le forecaster est
retirée ; préparation, détours, rollouts et invalidation consomment ce propriétaire.
Le reset d'un candidat rend aussi les crédits de ses identifiants détruits,
au lieu de les conserver jusqu'à la capture suivante.

Il s'agit d'un contrat de données et de durée de vie, sans nouvelle stratégie ni
hiérarchie virtuelle. Pour I identifiants, le snapshot existant et la nouvelle
admission coûtent O(1+I) en temps et stockage d'identifiants, hors coûts distincts
d'allocation/destruction et éventuelle libération du dernier propriétaire partagé.
Les deux admissions sont atomiques, sans callback de récupération. Le commentaire
d'interface distingue les opérations de ledger de la copie et du coût des owners.
Les petits objets temporaires restent sous le contrat de stack de l'appelant ;
les métadonnées PMR sont admises par leur propriétaire. Aucun gain CPU global
ni amélioration asymptotique n'est revendiqué.

Les tailles privées GCC13 x86_64 sont conservées : `IntentForecast` 1136,
`MovementController` 752, `MotionIntentCache` 424 octets. Ce n'est pas une promesse
de layout sur toutes les plateformes, ni une nouvelle taille d'ABI publique.

## Cinq catégories de validation

1. **Propriété et refus.** Le nouveau contrat natif vérifie quotas exacts sur
   les deux ledgers, un octet manquant, remplacement refusé sans mutation,
   remplacement réussi, auto-capture, source non supportée, déplacement dans un
   owner déjà occupé, emprunt constant et survie après fermeture du contrôleur
   hôte. Un deleter de support vérifie que les crédits sont encore présents à la
   destruction du dernier graphe capturé. Le profil « all domains » vérifie le
   cas sans tableau d'identifiants et sans ledger partagé.
2. **Petites capacités et sanitaires.** Seize frontières exactes avant/après
   sont identiques : capture seule/pas complet × quota local/partagé × quatre
   profils de 1/0/4/134 identifiants. Les seuils mesurés couvrent 2004 à 5076
   octets ; chaque seuil est accepté et son prédécesseur refusé. Cette campagne
   finie ne démontre pas une monotonie générale des sélections multi-agents.
   GCC13 et Clang22 stricts passent le contrat propriétaire ; ASan/UBSan et
   Memcheck ciblés passent, zéro erreur et zéro bloc restant. Seuls la nouvelle
   source et son test sont instrumentés ; leurs dépendances gelées ne le sont pas.
3. **Consommateurs et transports.** 110 contrats Windows et 110 Linux passent,
   puis Java FFM et publication locale par plateforme. La sélection reprend les
   109 gardes du lot précédent et ajoute le nouveau propriétaire ; elle conserve
   Recast, mondes édités, deux sens et les consommateurs de suivi/réservations.
   `nearby-arrivals` et `motion-tracking` conservent leurs anciens tests et ajoutent
   ce contrat ; aucune ancienne assertion n'est retirée. Les premiers contrôles
   sont conservés : une erreur de compilation du pointeur de ledger a été réparée,
   puis le nouveau test a été corrigé pour demander explicitement un profil sans
   identifiants, plutôt que de supposer vide le profil Ground par défaut.
4. **Replays, y compris anciens rouges.** Les 24 rapports capsules par plateforme
   restent identiques à la référence livrée, tous faits hors temps compris :
   20 navigations, 24 audits sûrs et quatre identités lentes refusées au pas 554.
   Le rejeu séparé `editor-nearby-arrivals` reste rouge sur trois flux rapides en
   rotation : 3/4 arrivées puis stagnation au pas 601, dans les trois ordres.
   Le binaire gelé livré reproduit exactement leurs faits Windows avec la nouvelle
   capture ; le binaire pré-arrondi les termine tous trois au pas 583. Cette
   régression de comportement du lot affine est donc antérieure à l'extraction
   de propriété. Le contrôle 110 ne contient pas ce test supplémentaire ; sa
   réussite ne devient pas une qualification globale et les trois refus restent
   sous KIN-001/PLAN-001. Aucun seuil ni scénario n'est modifié pour les faire passer.
5. **Performance et revue.** Les 21 clients protégés sont recompilés pour les
   deux rôles avec leurs headers et options configurés. Vingt ELF sont identiques,
   seul `avoidance` change. Les contrats absolus des deux rôles passent tous.
   Le premier comparatif donne 20 passages et un résultat inconclusif sur
   `navigation-pipeline` : le contrôle de référence dérive de 565,515 à 636,969 ms,
   au-delà de son garde de 622,066 ms. Les deux ELF de ce cas sont identiques.
   Les compilations/tests natifs étaient terminés ; la publication Java encore
   active figure parmi les charges concurrentes observées. Elle ne démontre pas
   à elle seule la cause du bruit. Le résultat est conservé, jamais compté vert.
   Le contrôle ciblé suivant emploie les mêmes binaires, protocole et seuils.

Le contrôle ciblé de `navigation-pipeline` passe ensuite : référence 440.128981 ms, candidat 443.073085 ms, garde 484.141879 ms, contrôles de référence passants. Le bilan combine les 20 comparatifs initiaux passants et cette reprise ciblée ; le premier résultat inconclusif reste archivé. Les 21 contrats/comparatifs ont ainsi une preuve positive retenue, sans modification des seuils.

L'entrée modifiée `avoidance` passe : médianes référence 64,970929 ms,
propriétaire 65,600908 ms, garde inchangé 71,468022 ms ; ses contrôles passent.
Il s'agit d'une absence de régression mesurée dans ce périmètre, sans gain revendiqué.
Les profils du correctif affine appartiennent au lot parent ; aucun nouveau
flamegraph n'est annoncé par cette extraction de propriété.

## Coopération : résultat privé et suite

Quatre ablations supplémentaires rejouent les 24 scènes historiques inchangées,
au plafond initial de 1800 pas et avec les six directions existantes :

| Variante privée | Navigations | Audits sûrs | Conclusion |
| --- | ---: | ---: | --- |
| Captures après les essais ordinaires, conflits conservés | 24/24 | 24/24 | Évite de capturer avant le passage ordinaire |
| Conflits recalculés après les détours | 22/24 | 24/24 | Ne répare que deux des quatre identités lentes ; exclue |
| Un dernier conflit ordinaire conservé sur stack | 24/24 | 24/24 | Aucun tableau de conflits supplémentaire avant l'ordinaire |
| Ce conflit et seulement deux captures tardives | 24/24 | 24/24 | 192 arrivées, sans perte historique dans cette campagne |

Les deux dernières variantes gardent les mêmes pas d'arrivée ; les quatre
identités lentes terminent aux pas 1396/1502/1403/1497. Le nombre de captures
devient constant pour une paire, pas leur coût total : chaque copie reste
proportionnelle à ses identifiants. L'allocation optionnelle doit commencer après
admission du groupe ordinaire complet et conserver celui-ci sur refus de mémoire.
La certification/publication atomique, les points de maintien et les annulations
restent à intégrer sous contrat partagé. Les owners `IntentForecast` de ces essais
privés ne sont pas livrés comme captures stables : le nouveau propriétaire dédié
permet de retirer ce détournement lors de l'intégration. Ordres/tailles/topologies
élargis, budgets contraints et profils de la coopération restent à qualifier.

Les anciens prototypes coopératifs, précoces ou tardifs, ne réparent pas les
trois flux `nearby-arrivals` : ils restent tous au pas 601. Trois traces privées
de suivi, 7050 observations chacune, conservent les faits natifs hors temps.
Elles montrent, en fin de flux, une intention vers la destination située à 1,30 m
et une vitesse physique surtout latérale d'environ 0,15 m/s près d'un voisin
arrivé et immobile. Le sélecteur laisse alors passer le réactif (`not_requested`).
L'attribution au critère de reprise/progrès reste à vérifier par un correctif
générique ; ceci ne prouve ni impossibilité géométrique ni défaut du moteur CBS.

Prochaine action : réparer ces trois anciennes régressions avec leurs variations,
puis intégrer la coopération à deux captures, sans modifier la borne affine exacte,
les budgets, les watchdogs, les précisions ni les refus documentés. Les huit grands
optimums CBS exacts restent hors clôture selon le périmètre accepté.

## Conservation et reproduction

L'archive conserve code des sondes/prototypes, entrées, rapports, témoins négatifs,
logs et commandes. Les huit copies temporaires d'anciens runs `nearby-arrivals`
sont exclues : seul `run-4it4w3pd` appartient au contrôle Windows courant. Les
objets/exécutables sont exclus et leurs identités conservées. Les caches privés
des prototypes isolés sont ceux de `9b229bc9`, pas ceux du nouveau propriétaire ;
ne pas mélanger leurs layouts ou bibliothèques lors d'une reconstruction.

Extraire dans `build/ground-cooperative-integration-20261019`. Les recettes
`windows-policy.json`/`linux-policy.json` s'utilisent avec `development.py
--scope capture-integration --policy ... --publication` et l'arbre configuré de
la plateforme. `capture_floor_final.py`, `capture_safety_complete.py`,
`nearby_controls.py` et `benchmark_gate.py` conservent leurs commandes exactes ;
les chemins de runtime `/home/riege` et temporaires désignent cette machine.
Les deux références gelées précédentes sont préservées. Les sources retenues et
chaque membre de l'archive sont contrôlés par taille et SHA-256.
