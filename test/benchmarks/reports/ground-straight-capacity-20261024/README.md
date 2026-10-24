# Ground : capacité exacte et sorties bornées

Qualification du 24 octobre 2026, sous ARCH-001/PLAN-001. Référence complète
`cb16154d3c1c5c72e8d93add5afee96c0033d111`, ABI1.139 conservée.
Ce lot corrige la matérialisation privée des routes ; il ne ferme pas les dettes
Ground globales, la parité de configuration restante ou les neuf grands refus.

## Défaut et contrat

L'émission privée assimilait `count == capacity` à une sortie incomplète,
avant de reconnaître l'extrémité finale ou de fusionner un point égal.
Une branche de corridor partiel ignorait aussi ce statut puis écrivait une
nouvelle extrémité hors du tableau déjà plein. La référence reproduit un compte
de trois pour deux emplacements et des écritures invalides sous Memcheck.

Le contrat existant de `findStraightPath` est conservé : sorties empruntées,
compte borné, indicateurs/références optionnels, extrémités et passages d'action
obligatoires. L'émetteur fusionne d'abord un point égal ; une nouvelle position
distincte est refusée **avant** écriture si aucun emplacement n'est disponible.
Le dernier emplacement peut contenir l'extrémité finale. La branche partielle
conserve PARTIAL_RESULT et propage seulement les omissions réelles comme
BUFFER_TOO_SMALL. L'extracteur public continue à refuser les corridors partiels.

Les portails ALL_CROSSINGS et les échantillons de surface consomment toujours le
budget public. Une longue route plate n'est donc pas forcément représentable en
deux points. Les tests positifs publics utilisent une destination située dans
un intervalle d'échantillonnage ; les longs trajets continuent à refuser les
capacités insuffisantes, sans relever défaut, plafond ou tolérance.

La sémantique des détails de statut est confrontée aux sources primaires
[DetourStatus.h](https://raw.githubusercontent.com/recastnavigation/recastnavigation/main/Detour/Include/DetourStatus.h)
et [DetourNavMeshQuery.cpp](https://raw.githubusercontent.com/recastnavigation/recastnavigation/main/Detour/Source/DetourNavMeshQuery.cpp).
Aucune bibliothèque ou implémentation externe ajoutée ; correctif dans le
kernel adapté déjà possédé par RGN.

## Composition et coût

| Rôle | Propriétaire conservé |
| --- | --- |
| Intent | Requête et configuration publiques capturées par le provider Ground |
| Candidate | Query/funnel privé puis matérialisation du corridor dirigé |
| Certificate | Statuts de complétude/capacité, géométrie et validité de source existants |
| Admission | Propriétaire existant du résultat, sans préfixe publié sur refus |
| ExecutionAuthority | Aucun transfert ou avancement du corps dans cette opération pure |

Pas de nouvel Engine, registre, événement par point ni algorithme Java.
Le contrat statique privé reste le seul producteur de ces sommets ; les bindings
transportent les résultats natifs. O(1) temps et espace auxiliaire par émission,
sans allocation, rétention ni callback ; la traversée funnel/portails nécessaire
pour décider d'une fusion ultérieure reste distincte. Aucun gain asymptotique ou
CPU revendiqué. Le buffer plein peut nécessiter cette traversée avant le verdict.

## Cinq catégories de validation

1. **Régression bornée** :912 replays privés par OS, deux échelles/deux origines,
   deux sens applicables, corridor simple/chaîne/rupture/extrémités confondues,
   trois options de traversée, capacités inférieure/exacte/supérieure et quatre
   combinaisons de métadonnées. Canaris et préfixes comparés au témoin avec réserve.
   Dix-huit cas d'action collinéaire conservent les assertions historiques2/8 et
   ajoutent4 ;8306 tokens du reste de l'ancien fichier sont identiques.
2. **Ports publics** :19 contrats natifs et5 de ports par OS, soit48 passages
   sur Windows/Linux ; Gradle check/nativeTest/build/verifyPublication dans un seul
   graphe par OS. Chaque port natif/FFM conserve12 routes à capacité exacte et24
   vrais refus.58 cas des bornes nulles et48 constructions/48 publications Engine/
   96 directions FFM par OS conservés. La référence FFM échoue au nouveau cas
   exact sur les deux OS ; elle n'est pas présentée comme un passage.
3. **Mémoire et revue** :la référence écrit hors tampon sous Memcheck(code99).
   SDK candidat complet, cas partiel exact et fixture complète :zéro erreur/fuite.
   ASan/UBSan instrumente le fichier Query modifié et toute la fixture ;reste du
   SDK non instrumenté. Trois unités C++ passent Clang22 strict après correction
   d'une conversion d'index dans le nouveau test.
4. **Consommateurs historiques** :Dungeon/nav_test/undulating, mondes originaux/
   édités et deux directions,208 paires natives concordantes après exclusion des
   quatre seules durées et bijection contrôlée des identités de source propres
   au processus. Aucun autre écart accepté. Les deux vues de la même route éditée
   undulating sont inspectées :axes communs, légende monolithique orange/streaming
   bleu,241/252 points et77,30/77,26m conservés. Les durées de ces vues ne constituent
   pas un comparatif de performance.
5. **Performance protégée** :21 contrats absolus Linux et comparatifs des
   exécutables modifiés dans les seuils originaux, sans inconclusif retenu comme
   passage. 18 exécutables identiques ;SDK complets de référence/candidat,
   mêmes recettes, aucune substitution d'objet pour ce verdict. Aucun gain CPU
   global revendiqué.

| Processus (médiane ms) | Référence | Candidat |
| --- | ---: | ---: |
| ground-navigation | 239.119 | 229.312 |
| ground-streaming | 410.240 | 389.832 |
| ground-scenarios | 18.282 | 18.135 |


## Preuves et limites

`qualification.json` sélectionne les reçus finaux ; `manifest.json` décrit chaque
fichier retenu dans `evidence.zip` (un tar.xz interne, sans extraction nécessaire).
Rejeu : `python verify.py --check-source` depuis ce dossier ou avec son chemin.
Les scripts, recettes, sources avant/après et sorties originales y sont conservés.

Les essais de feedback mélangeant l'unité modifiée et l'ancienne archive ne
qualifient ni SDK complet ni performance. Les premières fixtures publiques
supposaient à tort qu'une longue route ou une simplification nulle donnait un
seul polygone/deux points ; leurs refus restent retenus comme erreurs de fixture.
La fixture finale vérifie ses préconditions et conserve les vrais refus de
portails/échantillonnage. Les références rouges retenues utilisent cette fixture
finale. Les revues initiales et leur correction sont également conservées.

Le premier contrôle d'identité des quatre binaires après revue a refusé :une
ligne retirée déplaçait un diagnostic d'assertion. Les lignes sont rétablies et
les deux archives SDK retrouvent leur identité ;la DLL C Windows rééditée garde
un SHA différent. Les deux transports C ont donc été entièrement requalifiés
avec leurs binaires finaux (CTest,FFM/publication),contrôlés immuables avant/après.
Ce refus d'identité n'est pas converti en preuve d'identité. La fixture et les
fichiers du rapport utilisent les fins de ligne LF enregistrées par Git ;les
probes finaux sont recalculés avec ces octets canoniques.

La régression collinéaire historique quitte `ground_tests.cpp` pour le nouveau
test de capacité : mêmes assertions aux capacités2/8, plus capacité exacte4.
Aucune régression supprimée. Le helper Java commun remplace la fabrique privée
du test des bornes nulles ; ses trois constructeurs,58 cas et parcours Engine
restent vérifiés.193 headers publics, schéma, défauts générés et baseline164
inchangés. La validation GUI globale, les autres kernels et les futures capacités
de configuration ne sont pas qualifiés par ce lot.

Suite : réintégrer séparément le lot Java/catalogue figé dans
`build/ground-domain-bounds-20261024/parked-work.json`, préserver la nouvelle
régression FFM et corriger ses préconditions de route minimale. Ensuite reprendre
la rasterisation verticale, les conversions et identités restantes sous les
propriétaires existants. Aucun ticket global ni case globale clos ici.
