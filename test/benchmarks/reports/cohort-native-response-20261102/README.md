# Admission native de réponses physiques partagées

Depuis `43fa401f8`, sous ARCH-001/KIN-001, le noyau privé
`motion/control/driven_preparation.h` partage l’admission des réponses déjà
préparées : requête intrinsèque, réponse appelée une fois, limites de vitesse/
accélération/jerk, intention géométrique, support balayé et suivi/origine.
Le producteur terminal existant et le producteur de réponse commune satisfont
le même contrat statique. Les contrôles dupliqués et leur ancienne garde sont
retirés ; arrêt, suivi et arrivée réutilisent la garde native.

## Pipeline et propriétaires

La fixture conserve ses trois agents dans un même Context Jolt. Après32 vrais
pas de chauffe dans les scènes existantes, sa capture fermée produit un seul
pas commun sur worker. Aucune commande ou réponse n’est recalculée par un modèle
stateless. Chaque réponse est soumise au même noyau natif ; les trois contrôleurs
restent sous leurs checkpoints extérieurs jusqu’à la décision de groupe.

La porte physique existante revalide toute la source et la permission avant
publication native sans exception, puis l’unique Update vivant. Refus natif,
source périmée ou permission refusée ne publient aucun préfixe et restaurent
les suivis provisoires. L’observation effective des trois corps et de leurs
contacts doit être exactement celle du worker. Une erreur/exception physique
après publication n’est jamais présentée comme un rollback du monde.

Les types/helpers de capture sont regroupés dans le package de fixture
`tests/support/shared_scene` : capture/horloge/worker d’une part, composition
native et contrats d’autre part. L’ancien propriétaire concurrent dans le CPP
est retiré ; les replays existants utilisent la même restauration de racine.
Le target de test possède explicitement son include interne Engine.

## Qualification ciblée

Onze seuls CTests par OS : cinq scènes, branche, cinq cohortes historiques.
Les cinq scènes ont d’abord servi au feedback Windows ; les autres régressions
directes sont ensuite incluses dans la qualification finale.
Les anciennes sorties sont **exactes sans normalisation**, métadonnées de
fixture6912 octets et36 crédits compris. Branche1376, Context1408 Windows/
1568 Linux conservés ; aucun champ de production, défaut, budget ou ABI ajouté.

120 groupes par OS, cinq catégories ×24 variantes de géométrie, échelle,
rotation, ordre d’insertion et sphère/capsule.360 réponses natives examinées :
24 groupes publient72 corps avant24 Updates ;96 groupes refusent sans publication
ou Update. Refus dynamique et support sur le dernier membre, politique source
changée après toutes les préparations, puis permission refusée. Les propositions
corrompues de test ne sont jamais qualifiées de réponse physique certifiée.
Les public snapshots de progression des trois contrôleurs reviennent à leur
référence initiale après refus, et chaque sortie reste inapplicable.

Nouveaux coûts physiques par OS :3840 Updates de chauffe,120 prédictions fermées,
24 applications vivantes, soit3984. Les projections natives par corps ne sont
pas comptées comme des Updates supplémentaires du solveur. Les120 captures/
3840 frames détachées historiques et les refus mono-agent restent actifs.

Seize revues strictes/cognitives qualifiées, huit formats. Diagnostics de
compilation de fixture et includes retirés conservés. La configuration Linux
initiale est arrêtée sur son PID CMake vérifié après les erreurs Windows prouvées,
puis le même arbre est repris ; aucun échec initial n’est requalifié en passage.
Commandes, snapshots d’inputs, vrais rebuilds et revues gardent leur provenance.

![Admission et publication par groupes](native.png)

La table sépare groupes, corps natifs vérifiés, corps publiés et Updates vivants.
Chaque groupe a une prévision commune ; chauffe et prédictions sont comptées
séparément. Les valeurs Windows/Linux doivent être identiques.

## Hypothèses et suite

La source est sérialisée, linéaire sans rotation, ses bindings/commandes restent
immutables jusqu’à l’application. Le repère natif est le centre physique ; la
sphère conservatrice couvre la capsule entière. L’oracle de support est une
boîte convexe exacte de fixture, sans certificat de voisinage ou de Ground.
Profils de fixture choisis avant préparation : vitesse2×échelle, accélération/
décélération32×échelle, jerk4096×échelle ; ils ne modifient aucun défaut produit.

Ce lot qualifie un pas de Motion natif partagé, pas une arrivée générale ni le
cycle de vie collectif Service. Raccorder ensuite les requêtes/publications/
acquittements Service à cette source commune, puis les parcours complets et
perturbés avec support réel. Aucun mode public, parking, nouvelle stratégie CBS
ou gain CPU/RSS annoncé. ARCH-001/KIN-001 ouverts, remaining128/222,11 tickets.

## Rejeu et stockage

`python tools/test/development.py --build build/Windows/editor --scope lab-shared-scene --scope lab-physics-branch --scope lab-physical-cohort --path modules/rgn-engine/internal/rgn/motion/control/driven_preparation.h --jobs 1 --output build/native-response-check`

Linux réutilise `build/Linux/editor-headless`, sorties `/tmp` copiées seulement
après fermeture. `evidence.tar.xz`/`archive.json` conservent sources, commandes,
sorties et revue. Vérification sans rebuild :
`python test/benchmarks/reports/cohort-native-response-20261102/verify.py`.
Scratch possédé plafonné à16 Mio, sans copie de SDK/binaire ; archive vérifiée
avant retrait. Le contrôle Linux final ne prétend pas établir la rétention
historique des scratchs `/tmp` disparus entre invocations WSL.
