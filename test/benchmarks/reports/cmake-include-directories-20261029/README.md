# Résolution des includes — contexte de répertoires possédé

Lot ARCH-001, 29 octobre 2026, base `20b973447069817b3b8d97a9ba0878969ec896d1`. Aucun ticket global clos ;
remaining reste à128/222. Le coût observé de configuration Linux479,3s dans le
lot Lab a motivé cette mesure, sans campagne de navigation supplémentaire.

Le garde observe toujours chaque fichier candidat et les liens symboliques
finaux. Son propriétaire `validate_architecture.cmake` capture seulement les
chemins canoniques des répertoires de ses arbres déjà matérialisés et immuables.
La résolution live et celle sous contexte partagent le même kernel ; seules les
deux boucles existantes du garde empruntent ce contexte. Aucun cache global de
fichiers, seconde découverte des modules, exception de frontière ou nouvel ABI.

## Contrat et architecture

Le contexte est publié après capture complète, emprunté dans sa portée de
configuration et refuse un propriétaire vide, une réinitialisation ou une
résolution sans capture. Racines et répertoires capturés doivent rester stables
pendant cet emprunt. L'inventaire propriétaire impose déjà des arbres immuables ;
`CONFIGURE_DEPENDS` conserve son observation sur les builds suivants.
Le point d'entrée live n'acquiert pas cette précondition supplémentaire.

Un fichier ordinaire sous un parent capturé utilise son chemin canonique partagé.
Les liens finaux, parents non capturés, chemins avec points, antislashs ou
syntaxes non ordinaires gardent `file(REAL_PATH)`. Pas de modification de CMP0152 :
les traversées de liens/`..` suivent l'oracle de la version/politique configurée.
Les sondes d'existence restent par appel ; les tests vérifient également un
fichier nouveau et un fichier ordinaire devenu lien puis redirigé.

Les clés SHA256 nomment des slots dont chaque hit revérifie le chemin brut :
une collision ne peut pas donner une résolution différente. Pour N fichiers,
D parents et L longueur maximale, capture attendue O(N L), stockage O(D L),
au plus D+3 canonicalisations propres au contexte ; les filtres de l'inventaire
ont leurs coûts/probes distincts. Déduplication stable de C candidats : borne
CPU conservatrice O(C² L), mémoire O(C L), conditions C→U chemins distincts.
Ce sont des réductions d'opérations filesystem ; copies/allocation CMake,
latence, profondeur des scopes, index de basenames et destruction restent séparés.

## Mesure du même build Linux

| Trace instrumentée | Référence | Candidat |
| --- | ---: | ---: |
| Résolutions | 11 424 | 11 424 |
| Conditions candidates EXISTS/IS_DIRECTORY | 42 212 | 37 236 |
| Répétitions exactes dans un appel | 4 976 | 0 |
| REAL_PATH du helper, captures incluses | 15,148 | 268 |
| REAL_PATH de l'inventaire de sources, toutes opérations | 120 | 123 |
| RELATIVE_PATH pendant les résolutions | 8 938 | 8 938 |
| Durée du wrapper instrumenté, secondes | 650.615 | 465.252 |
| Temps propre cumulé du helper, secondes | 395.200 | 211.488 |

Les11 424 tuples source/spelling/racines et sorties namespace/visibilité, dans
leur ordre original, ont la même empreinte `34dde5e47551002cb12e28f2bab543830495709996b242c94f6144e70d2c4554`.
Les9 119 entrées de racines répétées restent dans les entrées : seule leur
répétition de candidat est éliminée sans changer la priorité.
Cet oracle scalaire n'est pas une comparaison des contenus complets des sources.
Les268 REAL_PATH du helper sont262 parents, trois racines et trois résolutions
non réutilisables. Le constructeur ajoute également trois REAL_PATH dans le
filtre d'inventaire (120→123), hors helper : ne pas les masquer dans le bilan.

Profil Google et trace expand/json-v1 filtrée au helper, mêmes flags et chemins,
même build `build/Linux/editor-headless` Release ; CMake `/usr/bin/cmake`3.28.3,
Ninja `/usr/bin/ninja`, compilateur `/usr/bin/c++` préservés avant/après.
Une seule paire instrumentée : latence DrvFS, charge et coût de trace inclus.
Ces temps ne prouvent pas un gain CPU, une médiane/p95 ou un gain global de build.
Le temps propre «generate» hors script de référence159,316s n'est pas la durée
13,8s de génération affichée par CMake : ne pas confondre ces horloges/phases.

![Profil de référence](baseline.png)

![Comptes comparés](comparison.png)

Légende : orange référence, bleu candidat ; mêmes échelles par panneau. Le
premier graphique localise la latence instrumentée ; le second compte les
opérations, captures des répertoires comprises dans REAL_PATH.

## Cinq catégories de validation ciblée

1. Résolution/priorité/visibilité live et contexte ; dépendances privées,
   relatives, framework, vendor, système et includes possédés non résolus.
2. Observations fraîches : nouveaux fichiers, liens finaux redirigés et alias
   de répertoires non capturés, traversées comparées à l'oracle live.
3. Propriété : contexte opaque nommé OFF accepté, captures absentes/invalides
   et réinitialisation refusées ; inventaire de sources et son fallback conservés.
4. Coût : même régression unitaire rouge7!=4 sur l'original puis verte4 sondes ;
   huit requêtes ordinaires ne canonicalisent que six répertoires de fixture.
5. Intégration : garde réel Linux profilé et configuration réelle Windows
   avec CMake/Ninja/compilateur exactement issus de chaque cache, aucun rebuild C++.

`tools/test/development.py --scope tools` avec les seuls `--python-test
test_native_include_architecture.py --python-test test_native_source_inventory.py`,
trois chemins déclarés et `--jobs 2` :17+5 tests sélectionnés par OS.
Windows :18 exécutés, quatre skips de liens faute de permission (trois dans
include, un dans inventaire). Linux :22 exécutés, aucun skip. Ces passages ne
qualifient pas les algorithmes natifs, Java, Studio ou benchmarks : aucune de
ces campagnes n'a été lancée pour ce lot.

Les premiers essais gardent leurs diagnostics : Ninja de fallback absent,
fixture `-P` incompatible avec `CONFIGURE_DEPENDS`, diagnostic refusé enveloppé
sur plusieurs lignes. Le contrat final utilise une vraie configuration minimale,
le Ninja déjà installé et compare le texte de diagnostic normalisé en espaces.
Le rouge unitaire isolé final prouve7→4 indépendamment de ces erreurs d'outillage.

## Preuves et stockage

`qualification.json` lie sources finales, sources mesurées, outils, reçus et
archive. L'unique différence ultérieure de source mesurée est un commentaire
final reliant cette preuve ; aucun corps/numéro de ligne profilé n'a changé.
`evidence.tar.xz` contient les snapshots originaux/candidats, scripts de mesure,
profils/traces compressés, manifeste et essais rouges. Pas de paire de JSON
métier complète et pas de copie SDK/arbre de compilation supplémentaire.
La petite trace d'essai valide aussi le parseur streaming contre `json.loads`.

Writer possédé explicitement sous Linux `/tmp`, une seule paire brute à la fois,
512Mio maximum par flux,1Gio total, limite1800s ; chaque wrapper archive, vérifie
chaque hash puis retire son scratch dans le même processus. Les limites de
parseur/agrégats sont dans `ownership.json`, sans modification de budget produit.
Après vérification de l'archive finale et de chaque fichier courant, le scratch
Windows fermé est retiré :22 925 634 octets logiques dans60 fichiers ; reçu dans
`storage.json`. L'archive de référence/candidat conservée pèse20 472 340 octets,
sans revendication de gain disque net ou de retrait de toutes les preuves.
Les références physiques/historiques actives restent conservées. Aucune
contraction du VHD ou qualification globale des writers n'est déduite.

```sh
python test/benchmarks/reports/cmake-include-directories-20261029/verify.py --check-source
```

Suite fonctionnelle inchangée : KIN-001 contacts/support après publication,
mutations et autres corps/modèles ; erreur Jolt tardive et autres scalaires Lab
ouverts. Aucun point physique de remaining n'est coché par cette optimisation.

Sources primaires : [profiling/trace CMake](https://cmake.org/cmake/help/latest/manual/cmake.1.html),
[REMOVE_DUPLICATES et ordre conservé](https://cmake.org/cmake/help/v4.0/command/list.html).
