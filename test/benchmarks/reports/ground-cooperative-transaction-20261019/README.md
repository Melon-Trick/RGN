# Coopération locale et remplacement atomique des prévisions

Qualification ciblée du 19 octobre 2026, référence `bc783ac5`.
PLAN-001/KIN-001 ; PLAN-001 et ARCH-001 restent partiels.

## Problème et contrat livré

Une prévision individuelle pouvait rester bloquée contre la trajectoire sûre d’un
voisin alors qu’une modification simultanée de deux trajectoires était admise.
Les quatre capsules lentes en identité étaient refusées au pas 582 sur le parent.
Sur leurs mêmes entrées et sans augmenter aucun plafond, les deux plateformes
terminent maintenant aux pas 1357, 1463, 1359 et 1453. Le watchdog, les rayons,
régions finales, tolérances, budgets et contrôles de collision sont conservés.

La stratégie d’arrêt conserve les témoins des conflits ordinaires avant que ses
détours ne les remplacent. Après admission de tous les points de maintien du
groupe ordinaire, elle emprunte chaque paire et capture ses deux sources tardives.
Elle réutilise la préférence du premier acteur et les six directions tangentes
existantes pour le second. Le mérite local préserve la projection de chacun sur
sa propre préférence et exige une amélioration stricte d’au moins une projection.
Ce critère ne promet ni arrivée ni optimum global.

`improveStoppingPair` porte le contrat de cette politique optionnelle.
`replaceIntentForecastPair` porte la transaction commune : entrées de slots et
allocateurs compatibles, prévisions physiques complètes, paire candidate contre
elle-même puis contre chaque autre participant. Les deux nouveaux points de
maintien sont réservés avant mutation ; l’échange final des charges utiles et des
commandes ne contient ni allocation ni callback. Les maintiens stationnaires
inchangés sont prolongés en place. Aucun état hôte n’est publié par ce helper.
Refus, interruption ou exception d’allocation laissent l’ancien groupe complet
et ses commandes intacts ; les essais et compteurs de travail peuvent changer.
Le propriétaire conserve ce groupe après refus optionnel et propage l’annulation.
Un témoin fixe ou sans capture est ignoré sans abandonner les témoins suivants.

Le journal des B conflits, B≤N acteurs, est PMR et admis pendant le passage
ordinaire : O(B) stockage, O(B·N) résolution des identifiants par scans. Ce coût
précède l’admission des maintiens et peut lui-même refuser au quota. Seules les
captures et simulations coopératives sont postérieures au groupe complet.
Deux sources immuables et deux essais mutables sont nécessaires par paire ; les
N captures ordinaires restent présentes. Pas de promesse de « deux contrôleurs au
total ». Les commentaires séparent O(D·(F+N·C)) de la politique, avec D directions,
F rollout borné et C oracle de paire, des copies, callbacks et destructions.
La transaction ajoute O(N) appels d’oracle et écritures, O(1) comptabilité et
O(P1+P2) croissance possible des points d’essai. Pas de gain asymptotique ou CPU
global revendiqué.

Les primitives de comparaison d’entrée, préparation/reset d’un essai et
normalisation du verdict restent partagées. La politique appartient à son fichier
de stratégie ; la certification/publication appartient au service transactionnel.
Les anciens corps locaux dupliqués ont été retirés. Aucun mode public, ABI,
réglage, défaut, retry, quota ou algorithme Java n’est ajouté.

## Cinq catégories de validation

1. **Contrats transactionnels et ressources.** Nouveau contrat maintenu
   `rgn.intent-forecast-replacement`, inclus dans les scopes de développement
   propriétaires. 88 scénarios : six axes signés, trois échelles, deux ordres,
   collisions mutuelles ou contre le troisième corps, erreurs de métadonnées,
   alias/allocateurs, premier/deuxième refus d’allocation des maintiens,
   annulation pendant allocation, quotas locaux/partagés et témoin fixe suivi
   d’une paire mobile. Les refus vérifient les anciennes trajectoires et commandes.
   Les 32 frontières exactes de quotas sont identiques au parent, sur deux
   familles de prévision, quatre catalogues d’identifiants, local/partagé et
   capture seule/prévision complète. Cette sonde finie ne prouve pas un pic mémoire
   universel inchangé en présence de nouveaux conflits. GCC/Clang, ASan/UBSan et
   Memcheck passent ; les cinq unités comportementales et le test sont instrumentés,
   les autres dépendances gelées ne le sont pas. Pas de qualification sanitaire
   globale. Le premier diagnostic GCC sur une construction conditionnelle
   d’optional dans le test est conservé puis corrigé sans suppression de warning.
2. **Consommateurs, architecture et portabilité.** 113 contrats Windows et
   113 Linux avec FFM et publication locale Gradle, corpus externes Recast édités
   aller/retour, réservations/CBS, contrôleurs, incrémental et consommateurs C/C++.
   Cinq contrats finaux par plateforme après les dernières corrections mécaniques
   et de fixture. L’archive et le rapporteur Linux finaux sont identiques aux
   exécutables gelés utilisés pour les campagnes. Windows utilise une copie PE
   gelée avec ses trois DLL MinGW ; ne pas déduire son identité depuis un relink
   ultérieur. Six unités passent les douze contrôles Clang strict/clang-tidy.
   Les 88 scénarios fins sont natifs ; leur parité spécifique C/Java reste ouverte.
   Les huit tests du runner de développement et la garde des racines IDE passent.
3. **Replays historiques et Studio.** Par plateforme : 24/24 capsules et
   192 arrivées, contre 20/24 navigations sur le parent ; aucun succès individuel
   perdu et entrées identiques octet par octet. `parent-capsule-comparison.json`
   compare explicitement le parent livré ; les champs `old_steps` du replay brut
   désignent une référence historique plus ancienne et ne doivent pas être confondus.
   Le contrat Studio maintenu passe 36/36 scènes et 288 arrivées ; les anciennes
   scènes proches passent 18/18 et 72 arrivées. Les 48 variantes supplémentaires
   sur counterflow64, doorway64 et ring64 passent avec 288 arrivées : quatre/huit
   agents, deux dynamiques, deux hauteurs, rotation et ordre inversé/mélangé.
   Elles préservent les succès de leurs références gelées. Les audits restent ceux
   des capsules verticales égales sur Ground plat ; pas de promesse de corps
   inclinés/hétérogènes ni de physique hôte externe. Ground conserve par plateforme
   27 rapports identiques hors CPU, 96 arrivées et 82 296 vérifications natives
   des tubes. Les neuf refus de cette collection restent refusés ; huit catalogues
   CBS bornés gardent leurs 192 arrivées et limites originales. Pas de session GUI
   interactive ni de qualification globale des tests Studio.
4. **Performances protégées.** Les 21 clients sont recompilés séparément par rôle,
   avec les déclarations de ce rôle, mêmes workloads et flags. Vingt ELF identiques ;
   seul avoidance diffère. Les 21 contrats absolus et comparatifs passent avec le
   framework de régression natif, warmup, huit paires et contrôles de référence.
   Avoidance : médianes 63,675→64,589 ms, plafond conservé 70,042 ms ; contrôle
   65,384 ms. Aucun seuil relâché, résultat inconclusif ou gain CPU revendiqué.
5. **Profils et visualisation.** Quatre profils réels perf cpu-clock 499 Hz,
   DWARF 64K ; faits natifs ordinaires/profilés identiques et compteurs de perte et
   symbolisation vérifiés dans `profiles/summary.json` : zéro perte signalée et zéro
   symbole inconnu ; prévision d’arrêt 73,27–83,32 %, contrôleur 49,95–51,42 %
   en attribution inclusive (piles imbriquées, pourcentages non additionnables). Les profils attribuent du
   travail, sans prouver une accélération : les anciens refus et nouvelles arrivées
   accomplissent des durées simulées différentes. Les quatre comparaisons d’images
   proviennent des sorties natives via `tools/visualization` ; échelles communes,
   région finale en pointillé, vert arrivé, rouge alerte conservée, orange non
   terminé. Les quatre images et les quatre flammes PNG ont été inspectées avant intégration.

## Expériences refusées et limites

Les recettes et sorties négatives sont conservées. La première intégration à un
seul dernier témoin passait 112/113 contrats et seulement 30/36 capsules maintenues.
Les prototypes de journal/arrêt au premier succès perdent respectivement neuf et
dix-huit navigations ; ils ne sont pas la production intégrée. Le prototype de
journal quittait toute la fonction sur un partenaire sans capture et exposait un
verdict optionnel périmé. Une ablation ne changeant que ce `return` en `continue`
rétablit le cas témoin, huit arrivées au pas 639 ; le test maintenu protège la
continuation et la normalisation du verdict. La copie de toutes les sources n’a
pas résolu le témoin lent testé ; aucune refonte spéculative du contrôleur n’en
est déduite. La correction d’arrondi affine précédente est préservée.

Cette livraison traite l’évitement local, pas un nouvel arbre de recherche CBS.
Les huit grands optimums exacts restent hors critères de clôture acceptés,
avec modes et refus conservés. Les neuf grands refus Ground, les corps inclinés,
la physique hôte, l’ordre d’accès général et les autres chantiers PLAN-001 restent
ouverts. Prochaine action : rejouer la matrice historique conservée sur ce noyau,
comparer ses issues individuelles et traiter les causes restantes communes.
Aucune case large de `remaining.md` n’est clôturée par cette campagne finie.

## Preuves et rejeu

`qualification.json` porte les assertions agrégées, `manifest.json` les identités
des sources et de l’archive. `evidence.tar.xz` conserve les politiques, commandes,
sorties natives, comparatifs, prototypes refusés, logs et piles repliées ; chaque
membre est relu et vérifié par taille/SHA-256. Les exécutables, archives objets,
DLL et traces perf brutes sont exclus ; leurs identités restent dans les rapports.
Les recettes sont sous `build/ground-cooperative-transaction-20261019` et dans
l’archive ; les identités des binaires de référence et candidat sont gelées dans
`runtime-identity.json`, `runner-identity.json` et les manifestes de plateforme.
Les passages development utilisent `pair-integration` et `pair-core` avec les
politiques conservées, les arbres configurés Windows/editor et Linux/editor-headless.
Les recettes supplémentaires sont `replay_production_capsules.py`,
`replay_maps_production.py`, `run_catalogues.py`, `audit_tubes.py`,
`run_bounded_catalogues.py`, `capture_floor.py`, `check_safety.py`,
`build_fresh_benchmarks.py`, `benchmark_gate.py`, `review_source.py` et
`profile_views.py`. Les rapports Linux sont produits dans `/tmp` puis copiés.
