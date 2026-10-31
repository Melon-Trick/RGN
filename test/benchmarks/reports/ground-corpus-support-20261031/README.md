# Ground Corpus : dépendance au support de tests partagé

31 octobre2026 — ARCH-001/REG-002, parent `7719889d`.
`rgn.ground-corpus` ne reconstruisait plus : `obj_mesh.h` introuvable sur Windows
et Linux. Le lecteur existe sous `tools/scene` ; le target manuel ne consommait
pas l’interface déjà fournie par `rgn_test_support`. Un ancien exécutable encore
présent ne constitue pas une validation du source actuel.

Le target dépend maintenant de ce support existant. Celui-ci fournit Native,
les fixtures publiques et le lecteur de scène ; le répertoire local `include`
n’est plus recopié sur ce consommateur. Aucun nouveau target, include global,
réglage, algorithme ou code SDK. Le fichier C++ du corpus reste inchangé.
Le contrat de composition est celui déjà employé par `rgn_native_test` ; aucune
API interne Native dans la commande compilateur du corpus. Pas de hiérarchie,
registre, événement ou autorité de navigation ajouté pour une dépendance de build.

Validation : `tools/test/development.py`, politique explicite conservée et arbres
configurés existants. Les défauts/scopes de la politique racine restent intacts.
Deux rouges de compilation conservés, puis le seul target reconstruit et les trois
contrats Ground épinglés Dungeon/Walk/Links. Leurs CSV couvrent les mondes de base
et édités, deux sens et monolithique/streaming. Les arrivées sont celles depuis
les ancres de fixture ; les refus initiaux des entrées brutes restent présents.

| OS | Build | Dungeon | Walk | Links |
| --- | --- | --- | --- | --- |
| Windows | Passe |32 arrivées |32 arrivées |Timeout600 s, échec conservé |
| Linux | Passe |32 arrivées |32 arrivées |32 arrivées |

Aucun timeout, budget, seuil ou fixture modifié. Le cas Windows Links reste
ouvert sous REG-002 ; aucun passage global/performance ou96 arrivées Windows
déduit. L’étude du raccord de coin continue dans son lot indépendant ; sa
régression rouge non intégrée ne fait pas partie de ce commit CMake.
ARCH-001/REG-002 et les autres tickets restent ouverts,128/222 et11 actifs.

`qualification.json` conserve identités, flags publics et résultats ; l’archive
contient commandes, source CMake avant/après, JUnit, erreurs et logs d’origine.
Le wrapper Linux externe utilise le vrai sous-répertoire CTest Native ; son log
a été récupéré à cet emplacement après vérification des trois résultats, puis
le wrapper de conservation corrigé. Aucune preuve déduite d’un fichier absent.
Les exécutables de corpus sont identifiés dans `baseline-binaries.json`, sans
copie. CMake/Ninja viennent du cache existant ; aucune copie de SDK ou worktree.
Scratch sous32 MiB à l’archivage, puis retrait exact après vérification des
artefacts. Les arbres et la référence active du correctif de coin sont conservés.
Le dernier scratch Linux absent ne prouve pas sa rétention historique complète.

Stockage clos :56 fichiers/2 356 294 octets Windows vérifiés puis retirés ; archive87 368 octets. Scratch Linux final absent ; référence active du noyau conservée.
