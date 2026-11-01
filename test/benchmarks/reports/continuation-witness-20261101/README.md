# Premier pas physique refusé conservé dans le certificat privé

1er novembre 2026, ARCH-001/KIN-001, parent `30ab177fa`.
La continuation conservait le premier type de refus, puis seulement les reçus
initial et final. Une erreur intermédiaire perdait donc son index, son état
précédent et son accélération d'entrée ; le dernier reçu ne pouvait pas la
remplacer comme preuve. Le certificat privé possède maintenant ce témoin.
Les décisions, prédictions, applications et crédits restent inchangés.

## Constats depuis les captures actuelles

Les trois certificats inspectés refusent dès le premier pas de leur prévision
sélectionnée, index relatif0. Ce sont des refus dynamiques, distincts d'un
échec du seul prédicat final d'arrivée. Les positions du témoin sont celles
du centre physique, sans conversion en ancre ; les dérivées sont invariantes
par cette translation constante.

| Cas et source | Accélération observée / limite | Jerk observé / limite | Violation native |
| --- | ---: | ---: | ---: |
| natural8, les deux OS, aller tick299 | 30,9825 /64 | 4659,2143 /4096 | 0,0189072 |
| natural9, les deux OS, aller tick297 | 69,2798 /64 | 4846,9917 /4096 | 0,0404220 |
| natural4, Linux, retour tick294 | 34,6982 /32 | 1314,6018 /2048 | 0,00177740 |

Les témoins complets des deux premiers cas sont identiques entre OS. Les
vitesses restent sous leurs limites. Ces faits concernent la séquence choisie :
ils ne prouvent ni l'infaisabilité de toutes les commandes ni une impossibilité
de s'arrêter avec une autre préparation. Aucun refus transformé en succès.

## Contrat, architecture et ressources

Propriétaire partagé : `test/lab/src/physics/continuation.h`. Le témoin en valeur
`PhysicsContinuationStepFailure` contient index relatif au rejeu, état précédant
le pas, accélération précédente et reçu exact. Le producteur conserve seulement
le premier rejet observé, même si une autre cause survient ensuite. Il ne
rafraîchit aucune source et ne conserve ni World ni callback. Les copies restent
exploitables après destruction de la branche.

Une absence de reçu sur quota/restart ne fabrique pas de pas fautif. Un échec
terminal seul utilise toujours `last/finalAcceleration` ; une entrée invalide
n'exécute rien. Les erreurs de replay restent distinctes dans leur propriétaire.
Les anciennes affectations de refus par pas sont remplacées par un seul helper
de certificat ; les autres refus ne sont pas des chemins concurrents à retirer.

Le CLI privé consomme ces valeurs après le parcours et recalcule la violation
avec le helper natif existant. Il produit une seule ligne supplémentaire par
refus doté d'un témoin, sans prévision, recherche, application ou crédit ajouté.
L'include du propriétaire natif est direct. Aucune écriture automatique du SDK,
nouveau mode, API/ABI, configuration, réglage ou valeur de défaut introduit.

Intent, Candidate, Admission et ExecutionAuthority gardent leurs propriétaires.
Seul Certificate gagne la provenance de son premier pas refusé. Le contrat
statique de policy/replay reste substituable : mêmes appels, ordre, résultats,
exceptions et quotas. SRP/DIP : le producteur possède les faits ; l'adaptateur
Ground vérifie le domaine ; le CLI possède le texte et les fichiers. Aucune
hiérarchie ou bus ajouté. Cette revue porte sur ces trois fichiers privés.

Pour N commandes : O(N) orchestration, O(1) stockage auxiliaire/retour et une
seule copie de taille fixe lors du premier rejet. Aucune allocation propre ou
seconde prévision. Le certificat mesure416 octets sur les deux compilations ;
ce coût en valeur n'est pas un plafond de pile/RSS. Les allocations du backend,
callbacks, formatage/IO et libération restent exclus. Aucun gain CPU ou mémoire
annoncé ; aucun nouveau profil nécessaire à une revendication de performance.
Les octets déclarés des workers restent exactement ceux du parent dans les
rejeux inspectés. Le profil du [lot précédent](../control-objective-20261101/README.md)
garde son périmètre, sans qualification de ce changement par extrapolation.

## Validation ciblée

Un seul CTest par OS, `rgn.lab-physics-branch`, dans les arbres configurés.
Les phases `final-*` reconstruisent effectivement son unité depuis les trois
sources identifiées, puis passent le contrat. Le stdout historique entier est
identique au parent après retrait de l'unique nouveau résumé de witness.

Les vérifications renforcent les fixtures existantes, sans les compter comme
de nouveaux scénarios :

| Catégorie | Preuve |
| --- | --- |
| Continuation complète | 12 variantes réelles, aucun faux témoin,64 pas et65 opérations conservés |
| Support refusé | 12 variantes réelles, premier pas0 et reçu exact conservés après63 autres observations |
| Refus terminal seul | 12 variantes réelles, refus final sans faux pas fautif |
| Entrée vide | 12 variantes, aucun callback/travail/témoin inventé |
| Protocole | Quatre cas : dynamique/support puis autre cause, backend et quota ; deux copies survivent à leur branche |

Rouge de contrat conservé : `red-contract-windows` échoue à la compilation
par absence du membre requis. `red-windows` est un échec de configuration du
harness avant build, exclu de cette preuve. Les copies de `native.log` dans ces
deux phases sont de l'historique périmé : aucun CTest n'y a été exécuté ; seul
le log de compilation établit le rouge du contrat. La revue initiale du CLI a trouvé
un include transitif ; il est corrigé, le CLI seul revu de nouveau, et les
validations finales reconstruites. Quatre revues strictes/cognitives des deux
autres sources et deux finales du CLI passent, sans relâcher les seuils.
Les trois fichiers passent aussi le format. L'entrée Lab de revue est capturée
dans le compile_commands existant ; aucune reconfiguration.

Cinq seuls parcours rejoués par OS : plat linéaire0 et natural1/4/8/9 avec
obstacle. Les deux témoins nouveaux et le refus Linux distinct sont couverts,
ainsi que des réussites historiques. Les dix CSV, résultats, compteurs,
octets déclarés et stdout historiques sont exacts ; seule la ligne de witness
est ajoutée quand elle existe. Les mêmes références CSV sont extraites et
vérifiées octet par octet avant de retirer les copies locales.
Les phases `green-*` et `journeys-*` sont des prévalidations ; `final-*` et
`journeys-final-*` identifient la variante avec include direct. Aucun autre
contrat natif, Java, Studio, campagne48 cas ou benchmark global lancé.

`qualification.json` contient les comparaisons, témoins, entrées et revues.
Les commandes, sources, sorties et contrôles exclus sont conservés dans
`evidence.tar.xz`, indexés/vérifiés via `archive.json`. Scratch prévu16MiB par
owner Windows/Linux, builds réutilisés ; aucun SDK/worktree/exécutable copié.
Le retrait exact après vérification est consigné dans `storage.json`. Une
absence finale de `/tmp` n'est pas une preuve de sa rétention historique.

Suite : vérifier séparément l'existence d'un pas immédiat admissible depuis ces
captures, puis l'adéquation de la commande d'approche et de repos à la séquence
complète. Examiner ensuite la continuation avant les frontières de support.
Ne pas ajouter de phase de recherche sans contre-exemple faisable. Les refus
et cas composites restent ouverts ; compteur128/222 et11 tickets inchangés.
