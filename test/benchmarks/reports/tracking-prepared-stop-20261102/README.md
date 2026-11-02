# Suivi privé : préparation et application de l’arrêt séparées

ARCH-001/KIN-001 — 2 novembre 2026 ; parent `b7517599b`.

`GroundTrackingContinuation` expose le même arrêt en trois phases privées :
préparation depuis source/accélération/frame/échéance explicites sans World,
application par le port hôte, ou rejet terminal sans effet physique. Les contrats
de préparation du suivi, préparation d’arrivée et application sont séparés et
instanciés indépendamment dans la régression. Le Journey historique les agrège
et compose les nouvelles phases ; aucun chemin algorithmique concurrent ajouté.

La lease reste non copiable/non déplaçable, liée à l’exécution et à la tentative
vivantes. Les erreurs d’owner/tentative précèdent callbacks et effets, sans effacer
la lease étrangère. Après application, la lease consommée est détruite avant
l’exécution propriétaire. Les refus typés et reçus de replay restent accessibles ;
abandon, exception et refus ne remboursent aucun travail et n’immobilisent pas
instantanément le corps. La revalidation physique vivante reste chez WorldAttempt.

## Validation ciblée

Les arbres configurés Windows et Linux sont réutilisés via
`tools/test/development.py`, scopes explicites `lab-physics-branch` et
`lab-terminal-profile` : trois CTests avant/après, puis uniquement
`rgn.lab-physics-branch` après les deux dernières corrections include/const.
Les sources finales sont reliées par leurs empreintes à la reconstruction
effective du test et aux huit décisions strictes/cognitives propres.

Par OS :42 cas, cinq catégories, trois échelles et deux axes.42 pas de suivi
réels et444 pas d’arrêt donnent486 applications physiques. Six arrêts complets
comportent chacun72 pas ; les douze contrôles de liaison appliquent ensuite un
seul pas par l’owner légitime. Les autres catégories vérifient abandon,
source vivante modifiée, gate refusant ou lançant une exception. Deux workers
simultanés sont explicitement admis uniquement pour le témoin de tentative
étrangère ; aucun défaut de production n’est modifié.

Les anciennes sorties des trois CTests sont exactement conservées :11045 lignes
Windows et11267 Linux. Les deux CSV par OS sont identiques. La branche finale
reproduit exactement la branche candidate, hors ajout des seuls diagnostics de
la nouvelle régression. L’ancien bloc application/comptabilité/acquittement est
comparé au nouveau bloc, à normalisation des espaces et retour typé près.

## Limites et ressources

Ce lot qualifie le protocole privé Lab, sans nouveau mode public ni changement
C++/C/Java/Studio. L’arrêt physique observé ne constitue pas une arrivée logique
ou une autorisation de parking indéfinie. Le contrôle initial complet et le replay
du suffixe sont conservés ; aucune optimisation ou amélioration CPU annoncée.
La préparation possède O(1) de faits/stockage supplémentaires et conserve les
replays O(H) pour H pas, hors coûts de séquence/backend/policy/callback et
allocation/libération, explicités dans l’implémentation.

Le raccord suivi et alternatives arrêt/arrivée dans la frame Service effective,
le parcours complet, le dense et l’enveloppe continue restent à qualifier.
`remaining` reste128/222,11 tickets actifs ; aucune clôture globale déduite.

Scratch dédié plafonné à16MiB, builds configurés conservés, aucun SDK/source
dupliqué. Les sorties terminées sont compressées et vérifiées avant archivage
et retrait du seul scratch possédé. `storage.json` rapporte la mesure et le
statut final ; son contrôle Linux décrit uniquement le scratch final observé.

Exécuter `python -B -X utf8 verify.py` depuis ce dossier pour vérifier l’archive,
les comparaisons, les provenances et les décisions de revue conservées.
