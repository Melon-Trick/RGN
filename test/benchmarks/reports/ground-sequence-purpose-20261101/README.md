# Un noyau de préparation, deux portées de candidat

1er novembre 2026, ARCH-001/KIN-001. Parent de source `c1a234df2` ;
le commit documentaire `9213833fb` est indépendant de cette extraction.

La recherche de séquence privée est maintenant partagée entre arrivée au but
et arrêt physique. Le même noyau conserve l'ordre des échantillons, le replay
sur la capture fermée, la préférence pour les contrôles entièrement certifiés,
la réévaluation finale et les crédits cumulatifs sans refund. Les implémentations
de séquences constante/rampe/profil raccordé restent chez leurs propriétaires.
L'arrivée conserve exactement sa validation et son coût distance/rayon au carré.
L'arrêt n'invente ni destination ni rayon : son coût est la vitesse finale au
carré, avec les mêmes portes natives, support et repos réel complet.

Le contrat statique `GroundSequencePurpose` sépare règle terminale et objectif
purs de l'orchestration commune. `GroundSequenceInput` porte les seules données
physiques communes ; le constructeur agrégé historique d'arrivée reste valide.
`GroundSequenceCandidate<Sequence,Rule>` encode la propriété vérifiée dans son
type, sans champ supplémentaire ou World emprunté. Les alias sémantiques
`GroundTerminalCandidate`/`GroundStoppingCandidate` distinguent les usages.
L'exécuteur existant reçoit le même paramètre de règle ; sa machine d'état,
ses revalidations du suffixe entier, les refus terminaux et son unique application
World sont conservés. Un candidat d'arrêt ne construit pas l'exécuteur d'arrivée.
Ces faits ne créent pas de permission ni de transaction externe de physique.

Pas de nouvel algorithme, fichier de production, valeur par défaut ou mode SDK.
Les trois headers existants possèdent contrats, composition et régressions ;
aucun ancien moteur ou chemin concurrent n'est retenu. Les exceptions de
source/commande/backend/quota gardent leur type et leur travail déjà consommé.
Les références physiques restent synchrones ; candidats et règles sont possédés.
Le contrat de coût O(E*N), valeurs O(V+D), exclut solveur/oracle/callbacks,
allocations et récupération comme auparavant. L'exécution conserve le coût
conservateur O(H²) de ses suffixes, sans gain CPU annoncé.

## Vérification ciblée

Trois seuls CTests par OS via `tools/test/development.py` : branche physique et
ses deux régressions terminales. Six nouvelles variantes à trois échelles et
deux sens partent d'une vitesse réellement produite par World. Cinq catégories :
préparation sans application, repos hors but refusé comme arrivée, type non
convertible, validation sans crédit consommé et valeur possédée exécutée après
destruction de sa tentative productrice. Chacune revalide72 suffixes et applique
72 commandes réelles, soit432 applications par OS. Les dérivées réelles/support
restent vérifiés ; aucun reset de pose/vitesse ou parking synthétique.

Les six revues strictes/cognitives finales des trois headers passent. La première
revue conserve trois dépendances directes manquantes ; elles sont ajoutées sans
modifier les calculs. Les trois CTests sont rejoués sur les headers finaux.
Les48 anciens parcours par OS gardent métriques, prédictions et CSV exacts.
Le rejeu Windows a commencé avant les seuls includes ajoutés ; son binaire et
ses inputs propres restent tracés. Linux utilise les headers finaux. Les sorties
historiques des six CTests restent exactes après retrait des deux compteurs
ajoutés,des douze lignes de configuration/destination des six nouveaux cas,
et la normalisation de48→60 vérifications du lot de propriétés précédent.
Le premier normaliseur avait omis ces douze nouvelles lignes ; son diff est
retenu,puis le bloc ajouté est identifié et vérifié explicitement, sans supprimer
de ligne historique ou relâcher les comparaisons physiques.
Après qualification,le commentaire de coût distingue explicitement arrivée et
arrêt ; tous les autres octets hors commentaires de ligne sont identiques.
Ce constat,le snapshot final et les deux seules revues du header sont conservés ;
aucune nouvelle campagne n'est déclenchée pour cette clarification documentaire.
Les références canoniques vérifiées évitent de recopier les96 CSV identiques.

## Ce qui reste à faire

Le [diagnostic sur les sources précédentes](../ground-stop-window-20261101/README.md)
trouve des arrêts certifiés avant le refus. Cette unité fournit leur préparateur
et leur exécution typés ; elle ne conserve pas encore un arrêt de secours avant
chaque nouveau suivi. La suite est une candidature composée suivi+arrêt, un
suffixe retenu après acquittement exact, puis continuation explicitement choisie
et revalidée. Pas de replan implicite, nouvelle autorité, budget renouvelé ou
qualification du dense/mutations. Matrice corporelle14/15 par OS toujours ouverte,
compteur128/222 et11 tickets inchangés. Aucune capacité publique physique livrée.

Sources, commandes, logs, revues et comparaisons vivent dans l'archive SHA-256
indexée. Scratch16MiB par plateforme, builds réutilisés, aucun SDK/binaire/worktree
copié. `storage.json` décrit les scratchs exacts retirés après vérification et
les limites du dernier contrôle `/tmp`. `python -B verify.py` vérifie les preuves
sans compilation. Aucun autre domaine, Native/CBS, Java ou Studio testé ici.
