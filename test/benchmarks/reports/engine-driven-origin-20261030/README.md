# Reçu du pas dans la façade Engine

30 octobre 2026 — ARCH-001/KIN-001, référence `19eae3b0`. Le reçu interne du
noyau/service traverse désormais les portes existantes de `NavigationEngine`.
Les méthodes et structures publiques gardent leurs déclarations et leurs champs.

## Ownership et publication

`DrivenEngineAccess` appartient à la façade, dans `engine/execution` ; il
réutilise `DrivenStepReceipt` et le propriétaire de service existants. Le
service ne dépend pas de la façade. La nouvelle unité C++ reste classée dans
`rgn_engine`, et non dans le module Runtime : l'inventaire et le vrai build
confirment ce sens de dépendance.

L'adaptateur vide la sortie du caller avant validation et callbacks. Il garde
le reçu préparé dans une variable locale pendant observation asynchrone,
gestion des requêtes/replans, trafic, exécution du service et conversion du
résultat. Il le transmet seulement lorsque la frame finale contient un corps
et une commande applicable. Les transferts finaux sont garantis sans exception
par les contrats de déplacement vérifiés à la compilation.

Cette dernière porte est nécessaire : à la fin d'une destination, la façade
peut conserver `frame.driven` tout en vidant `frame.movement` et en demandant
la destination suivante. Le reçu local ne devient alors pas applicable.
L'absence de reçu ne rembourse pas le travail effectué et ne renouvelle aucun
grant. Aucun état « dernière origine » par agent, verrou, callback, retry ou
autorité physique supplémentaire n'est introduit.

`executeServiceStep` sélectionne une seule commande existante : proposition
externe, update ordinaire ou pas piloté. Il reste séparé des portes asynchrones
et de la publication finale. Les anciennes méthodes publiques sont conservées
et partagent ce chemin ; il n'existe pas de seconde implémentation de navigation.
L'origine reste celle du producteur, sans déduction depuis le statut, le coût
ou une identité de modèle. Le reçu ne constitue pas une permission physique.

La métadonnée coûte O(1) temps/mémoire, sans allocation ou état retenu. Requêtes,
callbacks, ajustement, scheduling et locks gardent leurs coûts/propriétaires.
Aucun gain CPU, mode, défaut, budget ou contrôle de collision/qualité n'est ajouté.

| Contrat | Propriétaire conservé |
| --- | --- |
| Intent | Agent, observation, demandes et file de destinations existants. |
| Candidate | Producteur modèle/parking/action du service ; corps privé. |
| Certificate | Même origine et certificat de segment, sans reclassification par la façade. |
| Admission | Portes Engine et frame finale, après les portes internes du service. |
| ExecutionAuthority | Application/observation hôte uniquement ; aucun World modifié par le reçu. |

## Cinq catégories ciblées par OS

| Catégorie | Résultat vérifié |
| --- | --- |
| Entrées et durées de vie | 18 refus : intervalles zéro/négatif/NaN/infini, modèle absent, observation invalide, handle invalide/périmé et Engine déplacé ; reçu prérempli effacé. Deux pas valides gardent le producteur modèle. |
| Publication de destination | Deux variantes véhicule/6DoF gardent un corps préparé, annulent sa commande et n'émettent aucun reçu applicable. |
| Actions et réception | 16 variantes : deux modèles, deux sens, deux translations et fin/interruption. 16 prédictions, 8 reprises par parking et 8 acquittements observés ; source de terrain conservée ou remplacée au bon segment. Le prédicteur n'est pas rappelé à l'acquittement. |
| Refus, exception et attente | 32 refus/exceptions d'action gardent l'horloge ; 16 appels terminaux effacent le reçu précédent. Quatre attentes réellement bloquées sur worker, dont invalidations, effacent le reçu sans appel au modèle. |
| Consommateurs historiques | Quatre replays continus réservés conservent leurs positions/états et reçoivent les faits de préparation. Les cinq CTests historiques gardent exactement leurs stdout après retrait des seules nouvelles lignes `engine_origin_`. |

![Contrôles de la façade](outcomes.png)

Comptes issus des sorties natives et des assertions parcourues. Les refus et
corps masqués sont des vérifications d'absence de reçu, pas des déplacements réussis.

## Qualification et diagnostics conservés

Le scope `driven-engine-origin` exécute seulement Engine driven, interruption,
trafic composite, publication asynchrone et port C du mouvement piloté. Cinq
CTests passent avant/après sur Windows et Linux, jobs2, arbres/outils en cache
réutilisés. Aucun Lab, Java, Studio, Recast ou benchmark n'est ajouté.
Les anciennes sorties sont comparées par nom de test en LF ; cette identité
ne prouve pas tous les états non imprimés.

Clang-tidy22 strict passe sur quatre unités. Les deux unités de production et
les nouveaux helpers passent le cognitif au seuil 25. `composedReplay` 55 reste
hérité, avec corps LF identique à la référence ; diagnostic conservé sous
LINT-002/ARCH-001/KIN-001, sans suppression ni hausse de seuil. Six fichiers
C++ passent le formatage. Les flags du nouveau fichier reprennent ceux de la
même cible Engine ; la qualification conserve la comparaison au graphe généré.

La première configuration refusait 633 lignes dans le fichier d'agents :
l'exécution est extraite par responsabilité, les anciens blocs sont retirés,
et les deux fichiers font désormais 569/82 lignes brutes, sous 600. La limite et
son ratchet sont inchangés. Ces configurations ratées n'ont exécuté aucun test ;
leurs copies de `LastTest.log` sont des sorties antérieures, jamais utilisées
comme qualification post-changement. Seules les cohortes `after-repair` qualifient.
Les échecs de revue initiaux sont également conservés.

Le contrôle d'index final répare l'encodage UTF-8 de la seule documentation des
scopes : les neuf entrées de code/configuration restent identiques aux tests.
L'archive garde la documentation de la cohorte testée ; le [reçu de correction](documentation_correction.json)
donne les deux empreintes. Seule la description de quatre lignes est ajoutée à
la version HEAD restaurée ; aucun code ni test n'est modifié après qualification.

Neuf tests du seul module de scopes passent sous Windows. L'inventaire de sources
passe quatre tests, avec un skip Windows explicite. Son premier lancement sans
Ninja dans PATH échouait sur un ancien fallback absent ; la reprise utilise
uniquement CMake/Ninja déjà configurés, sans changer l'outillage ou le test.

ABI 1.140, public Engine, C transport, Java et Studio sont conservés. Aucun
nouveau reçu public ou exécuteur de parking/contact n'est livré par ce lot.
Suite : définir un transport compatible du même reçu en C++/C/Java et ses
consommateurs Studio, sans réutiliser les champs réservés ou modifier les
offsets imbriqués V1. Les capacités d'actionnement réelles restent à qualifier.

[Comparaisons](qualification.json), [entrées](inputs.json),
[archive vérifiée](evidence.tar.xz), [manifeste](archive.json),
[stockage](storage.json). Scratchs bornés puis retirés après vérification ;
aucun SDK ou arbre de build recopié. 128/222 cases cochées,94 ouvertes,
11 tickets actifs ; aucune case composite close.
