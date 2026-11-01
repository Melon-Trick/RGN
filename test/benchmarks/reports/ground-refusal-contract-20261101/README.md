# Expliquer les refus avec le véritable échantillon du driver

1er novembre 2026, ARCH-001/KIN-001, parent `0836cdecf`.
Le [préparateur terminal ordonné](../terminal-family-preparation-20261101/README.md)
conserve25/48 allers-retours Windows et24/48 Linux. Les rapports versionnés
distinguent maintenant les autres causes :18/19 refus du driver natif, quatre
refus de support par OS, et un refus terminal par OS. Ce lot enrichit leur
diagnostic ; il ne change aucun déplacement ni ne résout ces situations.

Le score scalaire ne permettait pas de savoir quelle limite échouait.
`DriverSelectionObservation` conserve désormais le premier échantillon qui
améliore strictement la violation native, avec son index, ses sept contrôles,
source/accélération précédentes, réponse immédiate, intervalle et quatre limites.
Ce témoin possède ses valeurs ; il ne garde ni World, profil, buffer ou delegate.
Ce n'est ni le contrôle sélectionné, ni une permission de support/application.
Un minimum sur des échantillons finis ne prouve pas l'infaisabilité du problème.

## Mesures retenues

| Limites dépassées par le meilleur échantillon natif | Windows | Linux |
| --- | ---: | ---: |
| Jerk seul |5 |5 |
| Vitesse et jerk |8 |7 |
| Vitesse, accélération et jerk |3 |3 |
| Vitesse seule |2 |4 |
| Natif admissible, mais parcours refusé par le support |4 |4 |

Tous les refus natifs observés dépassent au moins une de ces trois limites ;
aucun de ces cas n'est expliqué uniquement par la borne de continuation.
Les plafonds d'accélération/décélération sont égaux dans ces fixtures ; aucune
classification générale de modèles asymétriques n'est déduite de cette table.
Les quatre cas de support ont des échantillons natifs admissibles, sans
autoriser leur segment géométrique ou remplacer le mouvement refusé.

Exemple flat-linear-1, identique sur les deux OS : le meilleur échantillon
atteint une vitesse0,989261 pour une limite1 et une accélération12,906903
pour une limite16, mais un jerk1127,691272 pour une limite1024. La violation
scalaire vaut seulement0,000640861977. Sa normalisation par l'intervalle
explique cette petite valeur ; elle ne justifie pas de relever les limites
ou d'appeler cet écart une simple erreur d'arrondi.

La prochaine vérification utile est une réponse admissible depuis cette
capture, sous le véritable actionneur, son amortissement, sa gravité et ses
contacts. Elle doit précéder une modification de la recherche. Une proposition
analytique en mouvement libre reste à rejouer sur la branche fermée : elle ne
certifie ni contact ni support. Aucune nouvelle phase, tolérance, grille,
famille par fixture, hausse de budget ou application de témoin n'est intégrée.

Le [code primaire Jolt](https://jrouwe.github.io/JoltPhysics/_motion_properties_8inl_source.html)
applique forces/gravité puis amortissement et clamp des vitesses ; l'ordre est
également vérifié dans la copie vendue de `MotionProperties.inl`, non modifiée.
La [documentation Ruckig](https://docs.ruckig.com/tutorial.html) rappelle que
vitesse et accélération initiales comptent pour la faisabilité future avec jerk
borné. Cela ne remplace pas notre contrat discret sur les observations réelles,
et aucune formule continue ou bibliothèque externe n'est intégrée par ce lot.

## Contrat du diagnostic

Le décorateur continue de transmettre chaque evaluate/immediate une seule fois,
avec contrôle, entrées, deux résultats horizon/immediate et référence du travail
originaux. Il ne lance pas d'autre prévision. Ses exceptions restent celles du
fournisseur, avec leur travail factuel, sans capture fictive d'une réponse absente.
L'ancien résumé, l'ordre et la sélection restent exacts ; seules deux lignes de
faits sont ajoutées sur refus. Une égalité de score conserve le premier témoin.

Le getter retourne une copie possédée. Le rapport lit cette copie de faits,
sans rappeler la physique ; un stream fourni par le test évite toute capture
globale de stdout. Les préconditions de profil/intervalle et l'immutabilité
sérialisée restent chez le propriétaire du fit. Ni un score nul ni la survie
d'une copie ne renouvelle source, permission ou validité d'un futur pas.

Pour E évaluations et D=7 champs d'actionneur : O(E×D) de calcul/copie propre,
O(D) de stockage propre, sans allocation ni historique de tous les appels.
La copie ne remplace le témoin que sur amélioration stricte. Le témoin fait128
octets sur les deux builds. Coûts du backend, stream, allocations/libération
et callbacks restent séparés ; aucune borne de pile/RSS globale ni gain CPU
n'est annoncée. Les ensembles extensibles du profil ne sont pas copiés.

## Cinq catégories de contrats

| Catégorie | Vérification |
| --- | --- |
| Transmission | Contrôle complet, intervalle, source et réponses horizon/immediate distinctes ; appels et travail exacts |
| Minimum et égalités | Remplacement sur amélioration stricte, index factuel, premier contrôle conservé sur égalité |
| Erreurs | Avant premier résultat ou après un témoin, evaluate/immediate propagent le type et leurs crédits sans inventer/modifier une capture |
| Durée de vie | Copie lisible après destruction de l'observer, du delegate, des entrées et du profil |
| Rapport/capacités | Absence de témoin avant évaluation, validité déléguée ; rendu des faits sans nouvel appel ou travail, score natif nul sans grant |

Douze variantes par OS : trois échelles, deux signes et deux intervalles.
Le seul CTest `rgn.lab-physics-branch` final passe sur chaque OS après vraie
recompilation du TU ; ancien stdout entier exact hors nouveau résumé et deux
lignes de témoin. Quatre revues strictes/cognitives des deux headers passent,
et le format des trois sources est vérifié. Le TU préexistant ne reçoit que
deux lignes de raccord ; aucune qualification statique globale de ce fichier
ou du projet n'est déduite de ces revues de headers.

Deux seuls CTests préparatoires supplémentaires passent ; un précontrôle
Windows échoue à compiler une promotion float/double dans le nouveau test,
puis est corrigé par conversion explicite. Ce build rouge n'exécute aucun
CTest et n'est pas présenté comme une reproduction fonctionnelle.

Les CLI ciblés comprennent tous les refus de tracking concernés, plus deux
contrôles positifs par OS :24 Windows et25 Linux. Les49 CSV, mesures,
résultats et anciens stdout sont exacts au parent, avec coûts inchangés.
Après renforcement du contrat horizon/immediate, les mêmes49 cas sont rejoués
sur l'image finale et restent entièrement exacts à la première phase :98
invocations CLI au total,49 configurations distinctes dans ce périmètre.
Le cas terminal natural9 n'appelle pas ce rapport du driver et n'est pas
relancé par cette campagne. Aucun rejeu Java, Studio, Recast ou benchmark
global, ni nouvelle matrice complète48 cas, n'est déduit de ces contrôles.

## Autre outil CPU essayé, résultat inconclusif

Le [collecteur GNU gprofng](https://www.sourceware.org/binutils/docs/gprofng.html)
est déjà installé. Une seule collecte est tentée sur flat-linear-1 Linux,
sans suivre d'autre processus, sans traçage heap/IO et avec archivage des
binaires **désactivé**. Intervalle demandé1ms, sorties bornées à8MiB et4MiB
par fichier. Aucun SDK, exécutable ou bibliothèque n'est recopié.

Le parcours retrouve exactement son stdout et son CSV, y compris son refus
normal ; cela ne valide pas la collecte. Le header signale
`Initializing clock-profiling failed` et le journal `itimer could not be set`.
Les commandes d'affichage retournent0 mais leurs tables sont vides : **aucun
échantillon CPU exploitable, temps CPU ou flamegraph valide**. L'expérience
est explicitement marquée inconclusive ; ses fichiers font moins de1MiB.
Cette99e invocation CLI est séparée de la campagne de98 rejeux ci-dessus.
L'échec Callgrind antérieur reste conservé dans son propre rapport ; aucun
profil partiel n'est transformé en mesure de performance.

## Lecture et rétention

[Témoins natifs mesurés](native-bound-witnesses.png) : chaque point est le
meilleur échantillon natif observé d'une capture refusée. Rouge : refus natif ;
bleu : natif admissible dans un cas refusé par le support. Triangle : limite
d'accélération aussi dépassée. Axes identiques Windows/Linux, ratios aux limites
de chaque profil et lignes pointillées à1. La figure n'est pas un espace de
faisabilité complet ; elle ne montre ni mouvement synthétique ni commande appliquée.
La légende est placée hors des mesures ; image inspectée.

`qualification.json` contient sources, images exécutables identifiées, contrats,
histogrammes et échec du collecteur. `evidence.tar.xz`/`archive.json` vérifient
les commandes, sources, diagnostics et références CSV. Les sources parent
sont lues directement dans leurs archives vérifiées. Arbres CMake réutilisés,
scratch16MiB par owner Windows/Linux ; retrait exact après archivage dans
`storage.json`. L'absence finale de `/tmp` ne prouve pas sa rétention historique.

ARCH-001/KIN-001 restent ouverts ;128/222 et11 tickets inchangés. Le nombre
d'arrivées qualifiées ne change pas :25/48 Windows,24/48 Linux dans le lot
précédent, sans nouvelle qualification complète de la navigation.
