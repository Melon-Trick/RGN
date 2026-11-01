# Parcours physique privé avec admission réservée

1er novembre 2026, ARCH-001/KIN-001 ; parent `81292e134`.

Le lot précédent qualifiait un candidat physique ordinaire derrière l'admission
réservée native. Le parcours Lab utilise aussi des séquences certifiées d'arrêt
et d'arrivée. Leur application directe ne présentait aucun point de composition
pour une admission de coordination. Le diagnostic dépend maintenant du contrat
privé `IGroundStepAdmission`, emprunté par sa composition, avant chaque application
de suivi, d'arrêt ou d'arrivée. Le gate reçoit la source capturée, le centre cible
prédit et l'intervalle exact ; il ne prépare pas de mouvement.

La préparation de capture, le fit, la sélection des séquences, leurs certificats
complets et les contrôles natifs de support/dynamique restent chez leurs owners.
`PhysicsWorldAttempt` garde permission, validation de source, application unique
et acquittement réel. La transaction extérieure garde la publication du curseur.
Le gate ne possède ni World ni autorité et n'est pas chargé dans un modèle public
stateless/thread-safe. Les références de requête ne survivent pas à son appel.
Le parcours emprunte le gate pendant sa propre durée de vie ; la séquence et la
capture ne le retiennent pas entre deux appels.

Sans gate, les fixtures historiques omettent explicitement ce contrôle de
coordination supplémentaire ; cela ne fournit aucune permission physique ou
réservation implicite. Avec un gate, la préparation ne peut plus avancer le corps
après son refus. Le résultat de suivi distingue désormais refus d'application,
continuation effectivement appliquée et arrivée. La continuation n'acquitte pas
une application refusée et devient terminale. Le propriétaire de séquence passe
en état terminal avant les callbacks ; seul un acquittement réussi le réarme.
Un refus de gate ne consomme aucune commande. Son nouveau statut
privé `admissionRejected` est ajouté après les identités existantes, conservées.
L'adaptateur de coordination garde la cause brute du refus ; aucun retry,
recapture, renouvellement de permission ou remboursement de travail n'est ajouté.

Deux implémentations substituables exercent le même port : enregistrement borné
de référence et admission par la table native `NavigationReservations::checkStep`.
Le parcours indépendant de référence effectue réellement les deux jambes ; les
assertions existantes comparent chaque prédiction à sa réponse World. La fixture
conserve les états source, cibles préparées, horloges, catégories et crédits avant
application. Ce sont des valeurs de test, sans pin d'un backend ni écrivain SDK.

Le rejeu construit ensuite une réservation entière depuis cette référence, avant
la première application. Il ne réserve jamais le candidat venant d'être choisi
et ne modifie pas la réservation pour absorber une divergence. Le rayon est la
sphère englobante réelle de la capsule, rayon + demi-hauteur, utilisée à la fois
dans la réservation et dans sa requête ; marge de tracking nulle. Chaque source,
cible, intervalle, catégorie et crédit de préparation doit correspondre exactement
à la référence, puis le même contrôle natif vérifie le segment entier. Le ledger
physique reste cumulatif ; les requêtes de réservation ont leur portée distincte,
bornée par les échéances de fixture, sans opération physique ou rollout ajouté.

Cinq cas passent sur chaque OS : trois allers-retours individuels réservés
(linéaire à échelle0,5 ; Hermite tourné/inversé à échelle1 ; spline naturelle
inversée à échelle2), puis deux invalidations explicites de l'hôte. La première
change la révision pendant le suivi ; la seconde libère la réservation pendant
une séquence certifiée. Les deux témoins commencent avec un corps effectivement
en mouvement. Le statut brut `stale` ou `invalidRequest` est conservé ; aucun
nouveau pas physique, faux repos ou modification de l'état du corps au refus.
Une nouvelle interrogation du gate terminal n'effectue ni requête ni travail.
Cela ne prétend pas immobiliser le corps dans le monde hôte après le retour :
l'hôte garde son temps physique et sa politique de réaction.

Compteurs observés sur chaque OS ; les crédits ci-dessous sont ceux du même
ledger physique, sans convertir leur nombre en coût CPU :

| Cas | Applications du rejeu / référence | Crédits du rejeu | Réservation |
| --- | ---: | ---: | --- |
| Linéaire, échelle0,5 | 704 / 704 | 312 550 | succès |
| Hermite tourné/inversé, échelle1 | 1 133 / 1 133 | 928 461 | succès |
| Spline inversée, échelle2 | 654 / 654 | 307 717 | succès |
| Révision changée pendant le suivi | 1 / 1 163 | 612 | stale |
| Réservation libérée pendant la séquence | 37 / 1 015 | 97 888 | invalidRequest |

Trois seuls CTests passent avant/après sur Windows et Linux :
`rgn.lab-physics-branch`, `rgn.lab-terminal-linear`, `rgn.lab-terminal-natural`.
Les anciennes sorties restent exactes après retrait du seul nouveau bloc de
fixture ; les deux CSV CLI terminaux restent identiques octet pour octet par OS.
Les anciennes sorties représentent8 034 lignes Windows et8 256 Linux.
`qualification.json` conserve les compteurs observés et empreintes, sans déduire
une équivalence entre OS. Douze décisions finales strictes/cognitives et le format
couvrent les six sources. Le premier build signalait un champ masquant le nom
d'une transaction locale ; le champ emprunté est renommé `stepAdmission`. Les
includes directs manquants de la fixture sont ajoutés. Les diagnostics initiaux
sont archivés ; aucun seuil cognitif ou avertissement relâché.

Le port ajoute O(1) temps/stockage propres de dispatch et aucune allocation.
Ses implementations gardent séparément leurs coûts de requête, diagnostic,
allocation et libération. L'enregistrement de H frames garde O(H) valeurs bornées
par les deux échéances ; la construction de son tube fixe garde H+1 points. Le
rejeu terminal conserve sa complexité et ses coûts de backend existants. Aucun
gain CPU annoncé, aucun algorithme, défaut, budget ou ABI publique changé ; aucune
campagne Java/Studio, Recast externe ou benchmark non concernée lancée.

La responsabilité de préparation reste séparée de la coordination : le port de
candidat physique du lot précédent est conservé, ce gate agit après le choix du
candidat ou la revalidation de séquence. Le parcours ne copie pas l'admission
native et n'ajoute pas un second Engine. Les consommateurs ne dépendent que du
contrat ; le type de réservation et les invalidations restent dans la fixture.

Limite de certificat : `checkStep` contrôle le segment sphérique proposé à vitesse
constante dans le temps. Les réponses physiques et dérivées sont vérifiées aux
observations ; cette preuve ne borne pas l'enveloppe Jolt entre deux observations,
ne qualifie pas des collisions continues multi-corps, ni un autre corps/modèle.
Il faut expliciter cette limite et les capacités du port capturé avant exposition
Engine/C/Java/Studio. Dense, actions et autres perturbations restent ouverts.
ARCH-001/KIN-001 restent partiels ; compteur128/222 inchangé.

Rejeu ciblé : `python -B -X utf8 tools/test/development.py --build <build-existant>
--scope lab-physics-branch --scope lab-terminal-profile
--path test/lab/tests/support/ground_step_admission.h
--path test/lab/tests/support/ground_attempt_journey.h
--path test/lab/tests/support/ground_tracking_continuation.h
--path test/lab/tests/support/ground_terminal_execution.h
--path test/lab/tests/support/reserved_physical_journey_contract.h
--path test/lab/tests/physics_branch_tests.cpp`.

Scratch16MiB par plateforme, builds/outils configurés réutilisés. Logs terminés
compressés et vérifiés ; archive vérifiée avant retrait du seul scratch possédé.
Aucun SDK, binaire ou worktree copié. `storage.json` borne le contrôle final Linux
sans prétendre reconstituer toute la rétention historique de `/tmp`.
`python -B verify.py` vérifie les preuves retenues sans compiler.
