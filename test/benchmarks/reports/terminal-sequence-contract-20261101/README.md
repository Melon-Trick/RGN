# Séquences terminales possédées derrière deux contrats statiques

1er novembre 2026, ARCH-001/KIN-001, parent `f284ee183`.
Le [diagnostic précédent](../terminal-feasibility-20261101/README.md) avait
confirmé des premiers pas admissibles, sans séquence complète acceptée dans
trois captures. Préparation et exécution dépendaient directement du même type
de commande constante. Ce lot retire ce couplage ; il conserve cette famille,
ses paramètres, résultats et refus. Aucune autre stratégie intégrée.

## Propriétaires et composition

| Propriétaire | Responsabilité |
| --- | --- |
| `test/lab/src/physics/command_sequence.h` | Contrat de valeur possédée `PhysicsCommandSequence` : taille, intervalle uniforme et lecture d'une commande ; copie, durée de vie, déterminisme, sérialisation, erreurs et coûts explicites |
| Même contrat, extension `PhysicsControlSequence` | Validation des paramètres, contrôle normalisé initial et fabrication d'une valeur pour un autre contrôle ; taille/intervalle/réglages conservés |
| `ground_terminal_sequence.h` | Implémentation constante existante, sa configuration et sa validation, extraites sans copier l'algorithme |
| `ground_terminal_candidate.h` | Objectif Ground, recherche existante et certificat de la séquence entière ; candidat générique possédant ses commandes |
| `ground_terminal_execution.h` | Phase/acquittement, revalidation entière restante, application unique via l'Attempt ; ne requiert aucune opération de fabrication |
| `AttemptJourney::TerminalSequence` | Point de composition du consommateur de trajet, toujours lié à la même famille constante |
| `ground_terminal_sequence_fixture.h` | Types opaques de régression et adaptateur hôte d'application partagé ; ancien loop déplacé, pas dupliqué |

`GroundTerminalInput` ne contient plus les coefficients de mapping, commande
de repos et durées spécifiques à une famille. Ces valeurs restent requises à
la composition du prototype. Aucun défaut ajouté : mêmes8/64 pas et mêmes
coefficients explicites dans les fixtures concernées. Le getter d'intervalle
remplace l'accès au champ concret dans les consommateurs génériques.

Une nouvelle famille peut fournir un prototype conforme, dans son propre
fichier, sans recopier recherche, objectif, certification ou exécution.
La composition choisit ce prototype ; aucun dispatcher par famille ajouté
dans les consommateurs et aucun registre nécessaire pour l'unique famille
intégrée. Ce protocole reste privé au Lab, sans nouveau mode SDK/API/ABI.

## Revue d'architecture

S : configuration/calcul de commandes, préparation/certification, exécution
et observation hôte restent séparés dans leurs propriétaires. Les anciens
types et setters concrets sont retirés du préparateur/exécuteur ; la famille
est définie une seule fois. Les paramètres communs ne forcent pas ceux d'une
autre famille. Le loop d'application des tests est partagé aussi par la
substitution, sans second algorithme ni autorité.

O/D : les consommateurs dépendent des concepts ; le prototype est injecté
au point de composition. L : mêmes commandes, résultats, évaluations et
travail backend entre implémentation par défaut et type opaque. Les refus
et exceptions originaux se propagent, sans retry/refund. I : le type utilisé
pour exécuter les régressions ne possède ni `valid`, ni `control`, ni
`withControl` ; il satisfait seulement l'interface de lecture.

Intent demeure l'objectif et les limites du caller. Candidate possède la
séquence produite ; aucun prototype, input emprunté ou callback de fabrication
ne s'échappe. Certificate demeure celui de la continuation physique entière,
avec ses refus et observations. Admission revalide source, continuation et
permission avant l'application ; World conserve la seule ExecutionAuthority.
L'acquittement doit encore égaler la première prévision avant progression.
Une exception de commande marque l'exécution refusée avant toute application ;
le second appel reste sans travail, lecture de commande ou tentative de reprise.
Les callbacks après vraie application gardent leurs anciens tests/contrats.

Les valeurs/purs helpers portent leurs contrats de données/calcul. Les phases
et résultats typés existants portent le cycle de vie ; aucune hiérarchie,
vtable, callback d'événement par calcul ou bus ajouté. Les appels d'une même
séquence sont sérialisés et les copies gardent leur propriété après destruction
du producteur. Un stockage supplémentaire doit porter son ownership admis ;
les crédits backend ne prétendent pas compter CPU/allocations de construction.
Ce lot ne qualifie pas des implémentations futures non auditées.
Les concepts contrôlent les signatures ; les garanties sémantiques restent
obligatoires et sont vérifiées sur les implémentations qualifiées ici.

## Coûts et validation ciblée

Pour N commandes et E évaluations : même O(E*N) d'orchestration de préparation,
même O(N²) de revalidation d'exécution. La valeur générique occupe O(V) octets
propres, V étant sa taille ; la famille constante garde O(D) pour D=7 actuateurs,
sans allocation propre. Validation/mapping/copie constants par cette dimension
déclarés dans l'implémentation ; coûts des autres implémentations et du backend,
callbacks, allocations/libération et IO séparés. Aucun gain CPU/RSS annoncé.
Les références de source, limites, budgets et publication ne changent pas.
V décrit la représentation de valeur ; un éventuel payload alloué exige
son coût et son admission propres, hors de cette borne de stockage local.

Les métadonnées partagées du type opaque sont allouées par le setup de test ;
elles ne sont pas de la mémoire de production ou du travail physique facturé.
Leur coût de copie/refcount ne constitue pas une promesse de performance.
Les octets déclarés des workers restent exacts dans les parcours comparés.

Un seul CTest `rgn.lab-physics-branch` par OS, phases finales `final-*`.
Après retrait du nouveau bloc de substitution, le stdout historique entier
est identique au parent retenu. Les sources natives du parent documentaire et
de sa référence sont contrôlées ; les sept entrées exécutées sont identifiées.
Pas de nouveau passage Java/Studio/Recast, autre contrat natif ou benchmark.

Six variantes réelles, trois échelles et deux sens, en cinq catégories :

| Catégorie | Vérification par variante |
| --- | --- |
| Substitution possédée | Préparation opaque : mêmes évaluations, crédits backend et chaque commande ; prototype/réglages modifiés puis détruits, application par un type en lecture seule après destruction de l'Attempt producteur |
| Configuration refusée | `valid=false` : invalid_argument, zéro travail backend, source intacte |
| Fabrication en exception | Exception originale de `withControl`, zéro travail backend, source intacte |
| Lecture en exception | Pendant préparation puis exécution : exception originale, un restart facturé chacune ; aucun mouvement, exécution durablement refusée sans retry |
| Horizon | Deux appels refusés : ni lecture des commandes, ni travail, ni application |

36 vérifications nommées par OS et six contrôles de durée de vie ;432 vrais
updates supplémentaires acquittés via le même adaptateur hôte par OS. Les96
anciennes variantes terminales gardent leurs sorties et864 updates historiques.
Les autres contrôles du même CTest sont conservés, sans nouveau scan global.

Trois seuls CLI directs par OS : natural4/8/9 avec obstacle, mêmes paramètres.
Les six stdout, CSV, résultats, compteurs et octets déclarés sont exacts au
parent. Les trois captures refusées restent refusées ; natural4 Windows garde
son aller-retour. La matrice complète48 cas n'est pas rejouée ni requalifiée.

Quatorze revues strictes/cognitives et format des sept headers passent, seuils
inchangés. Les gardes initiaux ont relevé l'include direct de `std::nullopt`, puis
deux includes inutilisés après déplacement du helper ; corrections conservées,
aucune suppression de garde. Les phases `green-*` et `journeys-*` sont des
prévalidations avant le contrôle d'exception d'exécution ; la qualification
finale utilise `final-*`, `journeys-final-*` et les dernières revues concernées.

`qualification.json` porte commandes, entrées, comparaisons et revues retenues.
`evidence.tar.xz` conserve les sources exécutées, références, scripts et sorties,
vérifiés via `archive.json`. Scratch16MiB par owner Windows/Linux, deux arbres
configurés réutilisés, aucun SDK/worktree/exécutable copié ; retrait exact après
archivage vérifié dans `storage.json`. Une absence finale de `/tmp` ne prouve
pas sa rétention historique. Références et échecs originaux conservés.

Suite : comparer une autre forme d'approche derrière ce contrat sous les mêmes
horizons/plafonds ; exiger une séquence entière admissible avant son intégration.
Le constat de couplage privé est corrigé dans ce périmètre. Les cas physiques,
ARCH-001/KIN-001 et leurs parités plus larges restent ouverts ;128/222 inchangé.
