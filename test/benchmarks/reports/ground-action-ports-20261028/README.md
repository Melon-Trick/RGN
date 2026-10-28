# Actions Ground : publication et notifications dans les ports publics

KIN-001 / ARCH-001 / REG-002, base `cf7c5d53`, 28 octobre 2026.
Trois seuls contrats C et le main Java sélectionné par OS. Aucun changement de
production : C++, transport C, ABI, binding Java, schéma et budgets conservés.

## Contrats et propriétaires

Les matrices C++ possédées sont portées via `replace_ground` / `replaceGround` ;
la région n'est ni supprimée ni recréée. Les fixtures historiques partagent
maintenant leur préparation et leur vol avec les nouveaux consommateurs.
Deux fixtures partagées et deux consommateurs de test sont ajoutés ; aucun nouveau fichier de production.
Java ne contient ni recherche ni algorithme de navigation : il échantillonne la
trajectoire native, observe l'hôte, propose un mouvement puis l'acquitte.

L'intention reste le but Engine ; les candidats et certificats restent natifs,
la publication appartient à Engine et l'autorité du vol/contact reste à l'hôte.
Une reconstruction ne renouvelle pas l'action. Une notification après refus
terminal ne soumet aucun travail ni replan automatique. Un nouveau `navigate`
explicite obtient une autre identité, sans promesse de faisabilité depuis l'air.

## Cinq catégories de publication

Chaque scène varie trois échelles, deux translations, deux orientations et
les deux sens : 24 variantes. Les cinq catégories totalisent 144 situations
par port et par OS :

1. Quota public de triangles insuffisant : `BUDGET_EXCEEDED`, ancienne route
   conservée puis arrivée au repos (24).
2. Remplacement accepté pendant le vol : réception fraîche, attente de replan,
   sans deuxième mouvement ou nouvelle requête sur le tick d'acquittement (24).
3. Même remplacement après acquittement mais avant consommation (24).
4. Mauvais plancher : refus physique prioritaire sur la source périmée (24).
5. Contact frais inconnu ou non supporté après publication : refus physique (48).

La publication conserve identifiant, requête, horloge, extrémités et provenance
de l'action en cours. Le plan capturé reste lisible, même après destruction
d'Engine. Les ports n'exposent pas `constraint()->contains` sur la feuille ;
leur preuve porte sur les métadonnées publiques immuables. La vérification du
support retenu reste celle du lot C++ antérieur, pas une capacité inventée ici.
Le refus utilise le quota public de triangles, également transmissible en Java ;
le `cellSize=0` du test C++ initial est arrêté par la validation Java avant FFM.

## Cinq catégories terminales

Support inconnu, non supporté, mauvais plancher, annulation en vol et échec hôte
en vol : 48 variantes chacune, soit 240 par port/OS. Chacune passe avec ou sans
publication/notification avant le refus ; une notification suit toujours le
refus. Annulation/échec sont déclenchés à mi-vol avec vitesse non nulle. Les
autres cas reçoivent un impact simulé explicite, sans arrêt fabriqué par le SDK.

Statut, tick ordinaire, requête, absence de mouvement, compteurs de travaux et
d'état physique sont contrôlés avant/après notification. L'action est consommée
une seule fois ; l'acquittement répété est refusé. L'annulation conserve le
dernier résultat de requête `SUCCESS`, comme Engine ; l'échec conserve `NO_PATH`.
Le port hôte propose uniquement réussite/échec ; l'interruption physique relève
du modèle natif et n'est pas ajoutée comme nouvel acquittement Java.

## Qualification bornée

Windows et Linux : 3/3 contrats C et le main Java ciblé passent. Soit 504
situations par port/OS (2 016 au total), dont 384 nouvelles (1 536 au total).
Les archives C++ et bibliothèques C complètes des deux OS restent identiques
au bit près. Aucun gain CPU ni nouvelle qualification générale n'est déduit.

Memcheck des deux seuls parcours composés C : 886 274 puis 1 195 677 allocations
entièrement libérées, zéro erreur ni octet restant, sans suppression.
Le scratch conservé reste inférieur à 32 Mio, sans copie supplémentaire du SDK.
Les 92 fichiers de preuve bruts (2 123 955 octets) sont archivés en 187 376
octets puis retirés après comparaison intégrale. Les copies temporaires WSL
(531 902 octets) et un cache Gradle créé au mauvais chemin relatif (616 895
octets) sont également retirés. Les builds et caches habituels des deux OS
restent réutilisables ; aucune baisse d'allocation du VHD n'est revendiquée.

![Parcours vérifiés par port et OS](metrics.png)

Les nombres comptent des situations dont toutes les assertions ont passé ; un
refus attendu valide le contrat, pas l'existence d'une route physique.

CTest C prend 1,98 s sous Windows et 2,14 s sous Linux. Les 661,50 s de build
Linux comprennent la régénération CMake dans l'arbre existant, réutilisé.
Après son passage, la seule modification native de configuration est le PATH
DLL sous `if(WIN32)` de la nouvelle entrée terminale ; sa différence exacte
est vérifiée dans l'archive et le lot Windows est rejoué. Aucun code ni
réglage Linux n'est changé, sans seconde régénération Linux inutile.

La fixture historique conserve 120 parcours par port/OS : arrivée, refus de
support inconnu/non supporté, mauvais plancher et annulation (24 chacun).
Le main Java permanent est enregistré dans la suite, mais seule sa sélection
`nativeTest -PnativeTestMain=fr.vriege.rgn.JavaGroundActionPublicationTest` est
exécutée dans ce lot. Aucun test Studio, CBS, benchmark ou suite globale lancé.

La revue stricte et cognitive des deux consommateurs C passe, sans désactiver
une règle ; leurs headers partagés sont analysés avec les consommateurs.
Les quatre fichiers Java modifiés passent le format ciblé et le garde d'imports.
Les échecs initiaux sont conservés : chemin d'inclusion C manquant, argument
Gradle non protégé sous PowerShell, accès privé au record déplacé et DLL non
trouvée par la nouvelle entrée CTest Windows. Ce sont des défauts de fixture
ou de lancement ; aucun changement de production n'a été nécessaire.

## Reproduction et limites

```sh
python tools/test/development.py --scope ground-action-ports --build build/Windows/editor --jobs 2 --path native/tests/c_api_ground_jump_journey_tests.c --path native/tests/include/rgn_test/ground_jump/c_fixture.h --path native/tests/c_api_ground_action_publication_tests.c --path native/tests/CMakeLists.txt --path tools/test/development.json
python test/benchmarks/reports/ground-action-ports-20261028/verify.py --check-source
```

C/Java regroupent déjà `staleVolume` et `noPath` dans `NO_PATH` ; le cycle de vie
`AWAITING_PATH` distingue ici la réception valide périmée de l'échec physique.
Aucun nouvel encodage ABI n'est introduit. Le tick périmé testé n'effectue pas
la replanification ultérieure autorisée par Engine. Les API de ces ports ne
permettent pas de reconstruire directement le provider emprunté ; seule la
région monolithique possédée est qualifiée par les nouvelles matrices.

Contacts/dynamiques arbitraires, corps non sphériques, obstacles apparus dans
le vol, variantes de modèles et Studio restent à qualifier. La fidélité du
rapport historique reste ouverte sous REG-002. Les huit grands optima CBS ne
redeviennent pas un critère de clôture. 127/222 cases cochées, 95 ouvertes,
11 tickets actifs : la case composite KIN-001 reste honnêtement ouverte.
