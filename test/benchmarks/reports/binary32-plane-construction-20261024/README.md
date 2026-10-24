# Construction segment/plan binaire32 — noyau qualifié

Sous ARCH-001/LINT-002, le noyau privé `framework/math` calcule une composante
d'intersection depuis les cinq valeurs binaire32 originales. Il conserve les
extrémités et composantes constantes, sinon arrondit leur intersection rationnelle
au plus proche, avec départage pair. Les entrées invalides, plans hors segment
et environnements non supportés ne produisent pas de certificat.

Le raccordement Ground reste **non intégré** : ses contrôles fonctionnels passent
localement, mais le benchmark streaming dépasse encore son plafond absolu de
320 ms, référence comprise. Ce rapport ne transforme ces mesures ni en réussite
ni en qualification de la rasterisation, de CBS ou du projet entier.

## Contrat et propriétaires

`Binary32PlaneIntersection::admit()` exige IEEE binaire32/64, arrondi au plus
proche et subnormaux graduels. L'appelant conserve cet environnement jusqu'à
l'utilisation, sans callback intermédiaire. Le noyau ne modifie pas le mode
d'arrondi ; les opérations peuvent lever des flags flottants. Il ne possède
aucun monde, allocation, cache, événement ou autorité d'exécution.

Le filtre réutilise les intervalles binaire64 partagés. Une ambiguïté réutilise
le moteur dyadique existant, avec 19 mots justifiés par les exposants binaire32
et les six termes de degré deux. Aucun autre bigint, epsilon, budget utilisateur
ou dépendance externe ajouté. Les cinq contrats de composition restent portés
par le consommateur ; ce helper valeur ne publie aucun candidat.

Le chemin filtré est O(1). Pour F=32 bits de recherche et W=19 mots structurels,
le pire calcul exact est O(F·W²), avec O(W) de scratch et aucune mémoire retenue.
Les coûts et hypothèses sont commentés dans l'implémentation. Aucun gain CPU
global n'est revendiqué.

## Cinq catégories de validation

| Catégorie | Preuve retenue |
| --- | --- |
| Oracle indépendant | 12 053 cas calculés par `Fraction` et arrondi entier indépendant : bits finis variés, annulations, extrémités, subnormaux, zéros signés et milieux pairs/impairs. Zéro différence par OS ; régénération identique au CSV versionné. |
| Refus numériques | Axes égaux, plan extérieur et entrées non finies refusés ; trois modes d'arrondi non supportés refusés sans mutation du mode appelant. |
| Composition et historique | Quatre contrats kernel par OS : framework, arrondi affine, construction segment/plan et position cinématique. La cible neuve ne lie que `rgn_framework` ; le lien instrumenté isolé ne nécessite aucun SDK/Ground/Engine. Dix-sept tests existants du runner passent. |
| Revue stricte | Header, implémentation et fixture passent Clang 22 avec `.clang-tidy` et erreurs strictes conservés. Services partagés réutilisés, aucun algorithme de navigation dans le framework. |
| Mémoire | Primitive et fixture instrumentées ASan/UBSan/float-cast-overflow : 12 053 cas passent. Memcheck sur la cible CMake finale : zéro erreur/fuite, 12 072 allocations libérées. Ces allocations comprennent le lecteur CSV ; elles ne sont pas attribuées au noyau pur. |

Les 193 headers publics, les trois fichiers de configuration contrôlés, l'ABI
1.139 et le baseline numérique 164 restent inchangés. Aucun nouveau mode public
ou algorithme Java ne fait partie de ce lot. La preuve est finie : elle ne vaut
pas qualification universelle de tous les consommateurs ou environnements.

## Rejeu et conservation

```sh
python tools/test/development.py --scope binary32-plane --build build/Windows/editor
python tools/test/development.py --scope binary32-plane --build build/Linux/editor-headless
python test/benchmarks/reports/binary32-plane-construction-20261024/generate_oracle.py /tmp/oracle.csv
python test/benchmarks/reports/binary32-plane-construction-20261024/verify.py
```

`verify.py` vérifie les octets retenus et les reçus de ce périmètre daté ;
`--check-source` vérifie aussi les quatre sources/fixture du noyau courant.
Cela ne relance pas les tests et ne qualifie pas le projet courant globalement.
Les commandes mémoire exactes sont archivées. Les SDK, objets, exécutables,
caches Gradle et clones de sources sont exclus du ZIP.

Les racines VCS IDE redondantes ont été retirées des seuls réglages locaux,
avec sauvegarde ; références Git conservées. Les preuves et références du
raccordement Ground encore ouvert restent sous leur propriétaire de scratch.

[Reçus et limites](qualification.json) · [Empreintes](manifest.json).
