# Composition de capture et observation physique

Depuis `5471d535a`, sous ARCH-001/KIN-001, le pipeline privé
`physics/observation/capture.h` compose lecture cohérente, opération de snapshot
et revalidation complète. Le consommateur choisit la source et l’opération de
capture par leurs contrats statiques ; le noyau ne dépend pas de Jolt.

La branche existante et le propriétaire de capture de la fixture partagée
utilisent ce même ordre. La lecture tardive séparée de l’actionnement est
retirée de la branche. Les mécanismes de snapshot restent chez le backend,
les ressources/phases chez leurs propriétaires, les fixtures dans `tests/support`.
Cette organisation applique le principe des services techniques possédés
observé dans RFUI ; aucun code RFUI ni dossier transversal fourre-tout ajouté.

## Contrat et ressources

Une seule admission de travail précède les lectures, refus et exceptions.
Les substages internes exigent une opération déjà admise ; les API de lecture
indépendantes conservent leur admission propre. Aucun remboursement, retry ou
renouvellement d’instant. Le snapshot et les observations sont un staging privé :
seule la réussite des trois étapes rend les métadonnées utilisables. Un échec
peut laisser des octets privés partiels ; le propriétaire garde leur nettoyage
et empoisonne la branche lorsqu’une tentative de snapshot a commencé.

Le contrat exige une source et des bindings sérialisés et immuables pendant
l’appel, sans réentrance. Les tests injectent volontairement des mutations pour
vérifier leur détection ; cela ne qualifie pas l’accès concurrent. L’instant
reste fourni par l’hôte, sans mesure de son horloge physique externe.

Pour N corps : O(N) lectures/comparaisons locales, O(1) état auxiliaire et N
slots de staging fournis par le consommateur. Capture, allocations, locks,
références et réclamation gardent leurs coûts propres. Aucun gain CPU/RSS ou
asymptotique revendiqué ; les coûts et limites sont commentés à l’implémentation.
La branche conserve ses champs et sa taille ; la capture/relecture fermée
de cinq corps conserve ses36 crédits et ses32 frames après destruction source.
Aucun défaut, quota, réglage, API/ABI ou capacité publique ajouté.

## Qualification bornée

Onze seuls CTests par OS, sur les sources initiales puis finales : cinq scènes
partagées, la branche et cinq cohortes historiques sur Worlds indépendants.
Les anciennes sorties sont exactement égales à la référence conservée du
[lot précédent](../cohort-physical-observation-20261102/README.md), sans exclusion
de métrique CPU ni normalisation des tailles/ressources. Les seules nouvelles
lignes sont celles des probes `cohort_capture_*`.

90 cas scriptés par OS : cinq catégories, deux adaptateurs de source,
trois échelles et cohortes de1/3/6 corps. Succès complet, refus de lecture
avant snapshot, stockage refusé, binding changé après snapshot, exception
originale ; chaque tentative consomme un crédit et refuse tout nouvel appel
sur le même quota épuisé, sans query ou callback supplémentaire.

120 cas Jolt par OS, cinq catégories ×24 variantes existantes. Snapshot réel
et post-lecture, masse de binding changée, epoch invalidée, stockage nul et
exception après snapshot. Les refus gardent leur cause et ne publient aucun
préfixe valide ; les octets du solveur restent identiques.210 crédits de probes
au total par OS, aucun Update supplémentaire. Les120 captures fermées et
3840 Updates détachés historiques restent actifs et identiques.

Dix revues strictes/cognitives qualifiées et cinq formats. Les diagnostics
initiaux (copie de token et effets de bord dans des assertions) sont conservés,
puis corrigés. Les sources, commandes et vrais rebuilds des deux consommateurs
sont retenus. Aucun Java, Studio, benchmark ou campagne globale sans rapport.

![Crédits et lectures des captures réelles](captures.png)

La table montre les mesures par cas Jolt, identiques Windows/Linux : nombre de
cas, crédit consommé, lectures de corps et Updates supplémentaires. Le refus
d’epoch précède la seconde lecture ; le binding changé est détecté au corps2.

## Autorités et suite

Ce read-set certifie des faits physiques à la capture. Il n’accorde ni trajet
sans collision, ni admission collective, ni publication ou mouvement. Le
Context public reste mono-agent et son refus des corps supplémentaires reste
actif. Le propriétaire d’application conserve la permission de l’hôte et la
revalidation avant son unique Update ; aucun rollback du monde vivant ajouté.

Suite : retenir bindings/read-set chez le propriétaire d’application existant,
puis qualifier admission native et parcours collectifs complets/perturbés.
Parités et qualification générale restent ouvertes sous ARCH-001/KIN-001 ;
remaining reste à128/222,11 tickets actifs.

## Rejeu et stockage

`python tools/test/development.py --build build/Windows/editor --scope lab-shared-scene --scope lab-physics-branch --scope lab-physical-cohort --path test/lab/src/physics/observation/capture.h --jobs 1 --output build/capture-check`

Sous Linux, utiliser l’arbre configuré `build/Linux/editor-headless` et une
sortie `/tmp` copiée après fermeture. Les scripts exacts et références sont dans
`evidence.tar.xz`, indexés par `archive.json`. Vérification sans reconstruction :
`python test/benchmarks/reports/cohort-capture-composition-20261102/verify.py`.

Scratch dédié plafonné à16 Mio, builds existants réutilisés sans copie de SDK
ou binaire. Archive vérifiée fichier par fichier avant retrait du seul scratch
possédé. `storage.json` conserve les tailles et le contrôle final Linux ; son
absence finale ne prouve pas la rétention de tous les scratchs `/tmp` historiques.
