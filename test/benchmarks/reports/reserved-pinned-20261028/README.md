# Observations Ground figées et compteurs explicites

Lot de tests à partir de `05ead6d8`, 28 octobre 2026. Les **96 observations
d'octobre** terminent depuis leur ancre explicite sur Windows et Linux :
Dungeon 32/32, Undulating walk 32/32, Undulating links 32/32. Les premiers pas
bruts conservent **60 acceptations et 36 refus**. Aucun déplacement implicite
de l'observation hôte, correctif du SDK, défaut ou budget changé.

| Catégorie | Preuve et portée |
| --- | --- |
| Provenance | Les neuf coordonnées start/goal/anchor de chaque ligne reproduisent les binaire32 de `initial-pose-contract-20261028/evidence.zip`, membre `scratch/analysis.json`. Les centres d'édition sont explicites. Les 32 IDs par fichier sont uniques ; aucun nouveau tirage ne remplace un cas refusé. |
| Frontière d'entrée | 17 contrôles par OS : trois formats valides, huit champs invalides, deux cardinalités, trois identités/éditions et un fichier absent. Refus attendu avec code 1, jamais un crash accepté comme refus. Fichiers temporaires dans le répertoire de test explicitement possédé. |
| Parcours complets | 96 arrivées déclarées par Engine par OS après réservation, replanification, destination collective et placement fin. Providers monolithique/streaming, avant/après édition. Les bornes et le segment du premier pas brut accepté sont contrôlés indépendamment. |
| Consommateurs historiques | Windows : ancien Dungeon et Undulating walk passent dans le premier run ; ancien links dépasse 600 s en concurrence, puis passe seul en 572,025 s sous les mêmes 600 s. Dernier contrôle Windows : garde d'entrée et Dungeon passent. Linux : trois parcours figés, garde et ancien Dungeon passent. Aucun passage du premier run 6/6 revendiqué. |
| Revue et identité | Revue stricte de la fixture et du lecteur passe. Les nouveaux helpers n'ajoutent aucun dépassement cognitif ; les dépassements hérités restent rouges. Archives SDK entières identiques avant/après sur chaque OS ; schéma inchangé. Un seul exécutable privé de capture, retiré après vérification des preuves. |

![Mesures des sorties natives](metrics.png)

Le compteur historique `congestion_arrivals` comptait les requêtes routées même
si le helper physique rendait un refus initial ou ignorait une transition. Il
s'appelle désormais `congestion_routes`. Seule la sortie d'exécution terminale
est comptée comme arrivée. Les archives historiques restent intactes.
Les empreintes des CSV dans `provenance.json` sont normalisées en LF ; Git peut
exposer des CRLF sur Windows sans modifier les observations.

L'audit de `motion-prediction-20260924/validation.tar.xz` retrouve **41 arrivées,
20 refus initiaux, 35 routes ignorées avant exécution**, zéro refus en cours de
route dans les trois cas réservés. Il vérifie l'empreinte du source original
`8c344e79`. Ce corpus choisissait ses observations parmi les centres de polygones
et les premières requêtes réussies : conserver la graine ne conserve pas les
poses lorsque géométrie/recherche changent. Aucun manifeste complet de ses
96 poses brutes n'a été retrouvé dans les 290 fichiers de cette archive.
Ce lot daté ne démontrait pas leur identité. La [reconstruction contrôlée](../historical-reserved-20261028/README.md)
retrouve ensuite les mêmes 96 départs/buts et éditions dans le producteur commité ;
les dix écarts de points et sept empreintes divergentes restent explicites.
La reproduction intégrale du run ancien demeure partielle sous REG-002/KIN-001.

Les premiers essais et leurs limites restent dans `evidence.zip` : timeout
Windows parallèle, garde d'entrée refusé par les permissions du Temp virtuel,
dépendance directe manquante et diagnostics cognitifs. Le répertoire temporaire
explicite corrige la frontière du writer de test ; les 17 contrôles passent
ensuite. Aucun plafond CTest ni navigation relevé. Le contrôle séquentiel ne
constitue ni gain CPU ni qualification des durées en concurrence.

Les réglages de construction/streaming et le prédicat d'édition sont partagés
avec l'ancien corpus, sans duplication. Le lecteur réutilise `rgn_test/csv_fields.h`.
La préparation de candidats, les certificats, l'admission et l'autorité Engine
restent leurs propriétaires existants ; ce lot n'ajoute aucun pipeline de production.

Rejeu ciblé, avec l'arbre configuré de l'OS :

```sh
python tools/test/development.py --scope ground-reserved-inputs --jobs 1 --build build/Windows/editor --path native/tests/ground_corpus_tests.cpp --path native/tests/include/rgn_test/reserved_corpus_cases.h --path tools/test/check_reserved_corpus_cases.py --path native/tests/CMakeLists.txt --path test/fixtures/coordination/reserved-ground-20261028
python tools/test/development.py --scope ground-reserved-pinned --jobs 1 --build build/Windows/editor --path native/tests/ground_corpus_tests.cpp --path native/tests/include/rgn_test/reserved_corpus_cases.h --path native/tests/CMakeLists.txt --path test/fixtures/coordination/reserved-ground-20261028
python test/benchmarks/reports/reserved-pinned-20261028/verify.py --check-source
```

Le scope Linux conservé est limité aux cinq cas listés, pas aux six du scope
public. Corps ponctuels hérités, source stable pendant le mouvement et monde
édité **avant** chaque navigation ; aucune mutation d'un plan publié. Les
parcours complets vérifient les commandes valides et l'état terminal Engine,
sans second oracle physique indépendant à chaque pas. Autres corps, contacts
arbitraires, jerk continu et sauts entre providers ne sont pas qualifiés ici.
Les dettes cognitives préexistantes restent sous ARCH-001 : `verifyBatch` 64,
`compare` 50, `run` 60→58, et helpers inclus inchangés. Aucun baseline élargi.

Le vérificateur contrôle le manifeste intégral de l'archive, les reçus et leurs
politiques exactes, les 96 identités/arrivées par OS, les 17 contrôles, les
résultats négatifs conservés et l'identité SDK. `--check-source` vérifie aussi
les sources courantes ; sans cette option, il vérifie le lot daté.
**127/222 cases cochées, 95 ouvertes, 11 tickets actifs** : la case composite
historique/contacts/corps/mutations reste ouverte.
