# Préparation terminale sous le contrôleur Service réel

2 novembre 2026, ARCH-001/KIN-001 ; parent `b96de66e4`.

La préparation du suffixe peut maintenant avoir lieu pendant le callback natif
du Service, avec son contrôleur actif. `GroundTerminalServicePreparation` lie
l’exécuteur existant, la tentative capturée, la carte, l’offset, la dérivée source
et la règle terminale explicites. Il construit la policy depuis le profil et
le support du contrôleur reçu, puis réutilise le producteur capturé et sa
finalisation Motion. Aucun contrôleur cloné ne décide cette nouvelle préparation.

`GroundTerminalExecution::prepareInto` construit la même lease non déplaçable
dans un `std::optional` vide possédé par la frame appelante. Un passkey privé
C++20 protège son constructeur de placement ; les anciens points prepare/step,
la préparation, l’application/acquittement et les membres de l’owner restent
inchangés. Ce slot permet l’application après le retour du callback, avec
exécuteur/tentative toujours vivants. Aucune policy ou vue du contrôleur n’y
est retenue, aucune allocation de slot ou copie/mouvement de lease ajouté.

Un slot occupé n’est ni effacé ni remplacé : la tentative de préparation termine
le nouvel owner capable d’avancer et conserve une éventuelle lease étrangère.
L’abandon est explicite, sans refund. Une exception pendant la construction laisse
le slot vide et l’owner refusé avec ses crédits dépensés. Le refus de quota
conserve son workLimit brut dans le résultat, sans candidat, origine ou relance.
Le garde de capacité est partagé avec le producteur capturé initial ; politiques
non supportées refusent avant replay. Le même exécuteur garde l’autorité physique.

Les cinq contrats restent composés : intention/curseur du Service, candidat privé
et certificat du suffixe préparés sous ce contrôleur, admission logique native
réservée, puis application/acquittement World par l’owner d’origine. Le producteur
ne reçoit aucun World, ne retient aucun callback, n’intègre rien de plus et ne
transforme pas un refus en retry ou parking. La règle terminale est une valeur
explicite ; les budgets, sources et permissions gardent leurs propriétaires.

Pour H commandes et R octets de règle : O(H) pour le replay conservé, O(1) de
dispatch/contrôle et O(R) de valeur propre plus références constantes. Le slot
ajoute une taille fixe sans heap propre. Construction/copie de règle, séquence,
native intent/support/recording, backend, callbacks, allocations et reclamation
gardent leurs coûts. Le parcours complet conserve O(H²) de revalidation du
suffixe. Chaque appel mesure un restart plus H opérations de replay sur le même
ledger ; aucun replay ni débit doublé. Aucun gain CPU ou borne RSS revendiqué.

Le parcours de fixture est maintenant partagé derrière `TerminalPhysicalFrame` :
grant complet fixé avant exécution, prédicat de préfixe mobile, boucle finie,
critères terminaux et setup uniques. Les producteurs préparé avant Service et
préparé pendant Service sont substitués dans ce même protocole. Aucun nouvel
algorithme de navigation ou second owner World n’est introduit.

Soixante-six cas/cinq catégories par OS : six séquences complètes, réservation
refusée/périmée, mutation World, observation/intervalle incohérent, carte non
représentable. Trente refus suivent une observation réellement mobile ;462 pas
réels par OS. Toutes les commandes/certificats et réponses sont contrôlés dans
le code ; les66 coûts cumulatifs et nombres de pas sont EXACTEMENT ceux du
producteur préparé avant Service. Le dernier repos reste model/advanced sans
promesse de parking indéfini : aucune arrivée logique Service n’est synthétisée.

Vingt-quatre contrôles supplémentaires : slot occupé du même owner, slot d’un
autre owner, exception d’oracle pendant construction puis tentative refusée sans
replay, et quota indisponible via Service. Six contextes d’échelle/axe ; aucun
pas de navigation appliqué par ces contrôles. Non-copiabilité/non-déplaçabilité
et absence de constructeur général sont aussi vérifiées à la compilation.

Trois seuls CTests passent avant/après sur Windows/Linux : lab-physics-branch,
lab-terminal-linear et lab-terminal-natural. Après complétion du témoin et partage
de la boucle, seul lab-physics-branch est reconstruit/rejoué. Les10 899 lignes
historiques Windows et11 121 Linux sont exactes ; les deux CSV CLI sont comparés
sur la cohorte qui les exécute effectivement. Dix revues strictes/cognitives
couvrent les cinq sources, point d’entrée limité à un include/un appel.
La première compilation a révélé une ambiguïté ADL entre fonctions de fixture ;
ses échecs sont retenus, puis appels explicitement résolus. Un import direct
manquant est corrigé ; aucun échec n’est compté comme un passage.

Rejeu ciblé : `python -B -X utf8 tools/test/development.py --build <arbre-existant>
--scope lab-physics-branch --scope lab-terminal-profile`, avec les six chemins
du plan archivé. Pour les seuls témoins finaux : lab-physics-branch. Aucun Java,
Studio ou benchmark implicite. `python -B verify.py` vérifie les preuves sans
reconstruire. Scratch16MiB par plateforme, sorties closes compressées sans perte,
archive vérifiée avant retrait exact Windows. Le scratch Linux final est absent ;
voir la portée bornée de cette observation dans `storage.json`. Builds configurés
conservés, aucun SDK, binaire ou worktree copié.

Suite : séparer sélection/application dans GroundTrackingContinuation, puis
composer le parcours Service complet et qualifier l’autorité finale. Dense,
actions, enveloppe physique continue et parités publiques restent ouverts.
API/ABI/défauts/budgets publics inchangés ; ARCH-001/KIN-001 partiels,
compteur128/222 et11 tickets inchangés.
