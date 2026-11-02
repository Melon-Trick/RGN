# Publication terminale Service préparée

Correctif ARCH-001/KIN-001 depuis `e290fba16f93aa26566146e684b1ece96a857b0f`.
L’ancien `completeDestination` invalidait le reçu, libérait le contrôleur et
marquait le succès **avant** l’affectation potentiellement levante du diagnostic.
La nouvelle régression échoue sur le premier refus d’allocation terminale sous
les deux OS. Le contrat commun de Service rend pourtant les diagnostics facultatifs
sous pression mémoire, sans empêcher l’observation de l’issue terminale.

`MovementStep::DestinationCompletion` prépare maintenant le diagnostic via
`Implementation::setDiagnostic` et lie la retraite du contrôleur avant mutation.
`publish()` réinitialise le contrôleur, invalide le reçu, publie le succès et
swappe le message, sans allocation, query ou destruction de payload. Les deux
chemins existants — fin ordinaire et acquittement modèle — gardent le même
propriétaire et appellent ce noyau partagé ; l’ancien corps concurrent est retiré.

Le contrat privé `ControllerPreparationAccess::ClearPublication` reste dans le
propriétaire d’accès/préparation existant, sans nouveau fichier ou ami public.
Il capture un follower vide aux réglages actuels, puis transfère follower,
trajectoire et plan dans sa rétention avant le `clear()` scalaire existant.
Profil, réglages utilisateur et sémantique de destination finale restent sur le
contrôleur original. Un second publish refuse ; l’abandon ne change rien.
La dernière libération de support intervient après publication, à la destruction
du propriétaire préparé. Aucune copie des identifiants ou de la géométrie.

## Campagne ciblée

Le scope [préparé séparément](../service-destination-scope-20261102/README.md)
sélectionne cinq seuls CTests : navigation-service, movement-controller,
engine-driven, engine-driven-interruption et lab-physics-branch. Référence5/5
et final5/5 par OS. Les replays rouges/focalisés ne sélectionnent que
navigation-service via une politique explicite retenue, sans répéter Lab.

| Clôture native | Cas/OS | Issue |
| --- | ---: | --- |
| Ordinaire | 6 | Succès et diagnostic historique |
| Ordinaire, prochaine allocation refusée | 6 | Succès, diagnostic vide |
| Modèle | 6 | Claim consommé, succès, aucun second mouvement |
| Modèle, prochaine allocation refusée | 6 | Même issue, diagnostic vide |
| Modèle, toutes allocations refusées | 6 | Même issue et observation publique disponible |

Trois échelles et deux directions, **30 clôtures/18 refus d’allocation par OS**.
Le témoin fournit des observations ordonnées le long de la vraie route native,
avec le producteur de test existant ; aucun World physique externe n’est simulé
dans cette matrice de protocole. Il ne faut pas confondre ces entrées de test
avec une attestation de physique réelle. Les anciennes suites Lab du scope,
avec leurs vrais parcours World/Service et refus physiques, sont rejouées intactes.

| Rétention du contrôleur | Cas/OS | Issue |
| --- | ---: | --- |
| Chemin discret | 6 | Clear unique, réglages conservés |
| Trajectoire ajustée | 6 | Clear unique, géométrie transférée |
| Plan sous support retenu | 6 | Dernière libération après clear publié |
| Même plan en freinage | 6 | Même garantie, freinage réinitialisé |
| Préparation abandonnée | 6 | Payload et progression inchangés |

**30 cas/24 publications/6 abandons par OS**, dont12 dernières libérations de
support observées après publication. Les constructeurs et publications sont
exercés avec refus persistant de toute allocation scalaire ; aucune allocation
injectée, aucun payload restauré par un second publish. L’oracle analytique
de support est une fixture d’espace libre ; son destructeur ne fait qu’observer
les getters du contrôleur, sans allocation, mutation ou simulation.

Les anciennes sorties natives des cinq CTests restent exactes par OS après
normalisation des fins de ligne ; comptes/empreintes par test dans la qualification
archivée. La sortie du contrat ciblé final égale celle du rejeu focalisé.
Les huit décisions Clang22 strictes/cognitives sur quatre unités correspondent
aux empreintes LF exécutées. Aucune limite ou baseline relâchée.

## Échecs et causalité conservés

Le premier nouveau candidat passe quatre anciens contrats mais son nouveau témoin
saute directement au but, sans consommation du préfixe aux plus grandes échelles.
Cette erreur de fixture est conservée puis corrigée par les observations ordonnées ;
aucune garde d’arrivée/progression ni tolérance changée. Le témoin remet également
à zéro l’historique du hook d’allocation entre cas, sans modifier ce hook partagé.
La première revue refuse les déclarations de membres spéciaux ; destructeur par
défaut du propriétaire et copie/mouvement interdits de l’oracle sont explicités.

Après passage focalisé avec le témoin final, le **seul ancien
`movement_departure.cpp`** est rétabli : le même échec d’allocation réapparaît
sur chaque OS. Les autres en-têtes et la fixture finale restent identiques.
Le source corrigé est ensuite restauré ; la vraie recompilation de cet objet
et du SDK, puis les cinq contrôles finaux, sont retenus. Aucun test vert sur
un objet ancien n’est accepté. La reconfiguration Linux du premier rouge prend
547,59s de build au total après découverte de l’en-tête ; même arbre/outillage
conservés, aucun SDK/worktree supplémentaire.

Après les cinq contrats finaux, le seul témoin est ajusté pour compter les
allocations réellement refusées : une autre bibliothèque C++ peut garder le
court diagnostic dans son buffer interne. Il exige toujours une issue terminale
valide et garde le texte lorsqu’aucune allocation n’est tentée. Un seul CTest
navigation-service supplémentaire par OS et les deux revues de cet en-tête
passent ; sa sortie reste identique,18 refus effectivement mesurés ici.
Les trois unités de production restent strictement inchangées. Ce rejeu ne
constitue pas une qualification de macOS ou d’une autre bibliothèque standard.

## Architecture, coût et limites

Intent, candidats et certificats route/support/réservation ne changent pas.
Admission reste dans `admitCompletion` ou le suivi ordinaire existant ; la
publication terminale et sa rétention ont un contrat propre réutilisable par
la composition. Une préparation ne vaut ni admission ni autorisation physique.
L’agent et le contrôleur restent exclusivement empruntés, non remplacés et
non réentrés jusqu’au publish et à la destruction du scope.

SRP : calcul/admission, publication et réclamation sont séparés. OCP/DIP :
les deux consommateurs composent le même propriétaire, sans branche par algo.
LSP : mêmes réglages, progrès réinitialisé, sortie et refus hors diagnostic
facultatif ; retours et ownership d’application externe conservés. ISP : le
noyau de clear ne dépend pas de Service, d’un World, d’une stratégie ou d’un bus.
Un fait terminal reste le résultat Service existant, sans événement par helper.

Pour G éléments de géométrie, préparation/transfert de clear en O(1), stockage
fixe sur la pile, sans copie de G. La préparation du texte de longueur D coûte
O(D) temps/mémoire de diagnostic ; le texte est ici la constante historique.
Ancien/nouveau texte peuvent coexister jusqu’à la fin du scope. L’allocation
diagnostique garde son contrat best-effort existant ; un refus donne un message
vide même si un ancien buffer aurait pu être réutilisé. Destruction des buffers,
dernier refcount et réclamation conservent leurs coûts et leurs crédits mémoire
jusqu’à la libération réelle ; aucun remboursement de travail. Pas de nouvelle
allocation de géométrie, de champ d’agent ou de gain CPU/RSS revendiqué.

**L’acquittement reste individuel.** La prochaine action est de préparer tous
les contrôles/admissions d’une cohorte, puis de publier ses faits ensemble dans
l’autorité Service existante en gardant toutes les rétentions jusqu’à la fin.
Ce noyau seul ne rend pas atomique une boucle de clôtures. Les contacts World
denses partagés, autres perturbations/actions et parités physiques publiques
restent ouverts ; aucune nouvelle API/ABI, capacité, politique, budget ou mode.
ARCH-001/PLAN-001/KIN-001 partiels ; **128/222,94 ouvertes,11 tickets** inchangés.

Revue étendue : `ActionStep::interrupt` conserve le clear direct et une affectation
de message potentiellement levante après `cancelled`. Constat hérité suivi sous
ARCH-001/KIN-001, sans injection dédiée ni correction dans ce lot. Les resets et
interruptions des autres propriétaires ne deviennent pas qualifiés par ce passage.

## Preuves et rejeu

![Clôtures et refus d’allocation](terminal.png)

![Publication et abandon des contrôleurs](retirement.png)

Les tables réutilisent `tools/visualization/render_metric_table.py` sur les comptes
natifs des deux matrices. Commandes, sources, rouges, candidat refusé, replays
focalisés/finals, revues et données de rendu sont dans `evidence.tar.xz`, avec
index/déduplication dans `archive.json`. Les images sont inspectées.

```text
python -B test/benchmarks/reports/service-destination-publication-20261102/verify.py
python -B tools/test/development.py --scope service-destination --build build/Windows/editor --jobs 4 --output build/service-destination-replay --path modules/rgn-engine/src/engine/session/execution/movement_departure.cpp --path modules/rgn-engine/internal/rgn/motion/control/schedule/controller_preparation_access.h
```

Linux : réutiliser `build/Linux/editor-headless`, écrire les journaux vivants sous
`/tmp`, copier les résultats terminés puis retirer le scratch exact. Stockage
prévu16Mio, archive vérifiée puis scratch retiré (`storage.json`). Aucun writer
SDK, rapport runtime, build ou profil implicite ajouté.
